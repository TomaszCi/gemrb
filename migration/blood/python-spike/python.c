// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

// Embeds CPython for the spike of WS-15. Blood calls the spike_* functions.
//
// Script code reaches Blood only through `dispatch`, and only while Blood waits in `spike_call`,
// `spike_call_name` or `spike_load`: those get a closure of Blood and its context, which are valid until they return.
// `host.callback` is that of the innermost such call, and NULL while Blood code runs. So script code that runs by
// accident in another function here, for example a __del__ in Py_DECREF, gets a Python error, and cannot reach a
// state that the running Blood code holds as `mut`.

#define PY_SSIZE_T_CLEAN
// `include_dirs` and `c_flags` of Blood refuse a path outside of the package, so the version is written here.
#include <python3.13/Python.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>

typedef int32_t (*Callback)(void* ctx, int32_t function);

typedef struct {
	PyObject* const* args;
	Py_ssize_t count;
	PyObject* result; // owned
} Frame;

#define MAX_FUNCTIONS 64
// Scripts inside of each other. Python counts only its own frames, and those of Blood on the same stack can be larger.
#define MAX_DEPTH 100

static struct {
	pthread_t owner;
	int running;
	Callback callback;
	void* ctx;
	Frame* frame;
	int depth;
	PyObject* callables; // number: callable
	int64_t lastCallable;
} host;

static atomic_uint_fast64_t strangers;

static struct {
	PyMethodDef def;
	char name[48];
} functions[MAX_FUNCTIONS];
static int functionCount;

// Written in Blood with @c_fn. It has no state.
extern int32_t spike_direct(int32_t function);

// True on the thread that started Python. Others are counted and refused.
static int is_owner(void)
{
	if (host.running && pthread_equal(host.owner, pthread_self())) return 1;
	atomic_fetch_add(&strangers, 1);
	return 0;
}

static PyObject* dispatch(PyObject* self, PyObject* const* args, Py_ssize_t count)
{
	const int32_t function = (int32_t) PyLong_AsLong(self);
	if (!is_owner()) {
		PyErr_SetString(PyExc_RuntimeError, "GemRB was called on another thread");
		return NULL;
	}
	const Callback callback = host.callback;
	void* const ctx = host.ctx;
	const int direct = functions[function].def.ml_doc != NULL;
	if (!callback && !direct) {
		PyErr_Format(PyExc_RuntimeError, "GemRB.%s was called while the engine does not wait for a script", functions[function].name);
		return NULL;
	}

	if (host.depth >= MAX_DEPTH) {
		PyErr_SetString(PyExc_RecursionError, "too many scripts of GemRB inside of each other");
		return NULL;
	}

	Frame frame = { args, count, NULL };
	++host.depth;
	Frame* const outer = host.frame;
	host.frame = &frame;
	host.callback = NULL;
	host.ctx = NULL;
	const int32_t failed = direct ? spike_direct(function) : callback(ctx, function);
	host.callback = callback;
	host.ctx = ctx;
	host.frame = outer;
	--host.depth;

	if (failed || PyErr_Occurred()) {
		Py_XDECREF(frame.result);
		if (!PyErr_Occurred()) PyErr_SetString(PyExc_SystemError, "GemRB failed without an error");
		return NULL;
	}
	if (!frame.result) Py_RETURN_NONE;
	return frame.result;
}

static struct PyModuleDef moduleDef = { PyModuleDef_HEAD_INIT, "GemRB", NULL, -1, NULL, NULL, NULL, NULL, NULL };

static PyObject* init_module(void)
{
	PyObject* module = PyModule_Create(&moduleDef);
	if (!module) return NULL;
	for (int i = 0; i < functionCount; ++i) {
		PyObject* self = PyLong_FromLong(i);
		PyObject* function = self ? PyCFunction_New(&functions[i].def, self) : NULL;
		Py_XDECREF(self);
		if (PyModule_Add(module, functions[i].name, function) < 0) {
			Py_DECREF(module);
			return NULL;
		}
	}
	return module;
}

// Before spike_start. The number of the function is what the callback gets.
int32_t spike_add_function(const uint8_t* name, size_t length, int32_t direct)
{
	if (host.running || functionCount == MAX_FUNCTIONS || length >= sizeof(functions[0].name)) return -1;
	memcpy(functions[functionCount].name, name, length);
	functions[functionCount].name[length] = 0;
	functions[functionCount].def = (PyMethodDef) {
		functions[functionCount].name, (PyCFunction) (void (*)(void)) dispatch, METH_FASTCALL, direct ? "direct" : NULL
	};
	return functionCount++;
}

int32_t spike_start(void)
{
	if (host.running) return -1;
	if (PyImport_AppendInittab("GemRB", init_module) < 0) return -1;
#if defined(__has_feature)
#if __has_feature(address_sanitizer)
	// the allocator of Python hides its objects from the sanitizer
	PyPreConfig early;
	PyPreConfig_InitIsolatedConfig(&early);
	early.allocator = PYMEM_ALLOCATOR_MALLOC;
	if (PyStatus_Exception(Py_PreInitialize(&early))) return -1;
#endif
#endif
	PyConfig config;
	PyConfig_InitIsolatedConfig(&config);
	const PyStatus status = Py_InitializeFromConfig(&config);
	PyConfig_Clear(&config);
	if (PyStatus_Exception(status)) return -1;
	host.owner = pthread_self();
	host.callables = PyDict_New();
	host.lastCallable = 0;
	host.running = 1;
	return host.callables ? 0 : -1;
}

// 0 if Python ended without an error.
int32_t spike_stop(void)
{
	if (!is_owner() || host.callback || host.frame) return -1;
	Py_CLEAR(host.callables);
	const int32_t result = Py_FinalizeEx();
	host.running = 0;
	functionCount = 0;
	return result;
}

uint64_t spike_strangers(void) { return atomic_load(&strangers); }

// If the arguments could be made, which Blood does before the call. Otherwise the error is that of the call.
static int has_arguments(PyObject* args)
{
	if (args && !PyErr_Occurred()) return 1;
	Py_XDECREF(args);
	return 0;
}

// Calls into scripts. All give a new reference, or 0 with the Python error set.

typedef struct {
	Callback callback;
	void* ctx;
} Waiting;

static Waiting wait_for_script(Callback callback, void* ctx)
{
	const Waiting outer = { host.callback, host.ctx };
	host.callback = callback;
	host.ctx = ctx;
	return outer;
}

static void script_returned(Waiting outer)
{
	host.callback = outer.callback;
	host.ctx = outer.ctx;
}

// Takes the tuple of arguments.
uint64_t spike_call(Callback callback, void* ctx, int64_t callable, uint64_t arguments)
{
	if (!is_owner()) return 0;
	PyObject* args = (PyObject*) arguments;
	if (!has_arguments(args)) return 0;
	PyObject* key = PyLong_FromLongLong(callable);
	PyObject* found = key ? PyDict_GetItemWithError(host.callables, key) : NULL;
	Py_XDECREF(key);
	if (!found) {
		Py_DECREF(args);
		if (!PyErr_Occurred()) PyErr_Format(PyExc_LookupError, "no callable %lld", (long long) callable);
		return 0;
	}
	Py_INCREF(found); // the script can release its own number
	const Waiting outer = wait_for_script(callback, ctx);
	PyObject* result = PyObject_CallObject(found, args);
	Py_DECREF(found);
	Py_DECREF(args);
	script_returned(outer);
	return (uint64_t) result;
}

// Takes the tuple of arguments.
uint64_t spike_call_name(Callback callback, void* ctx, const uint8_t* module, size_t moduleLength, const uint8_t* name, size_t nameLength, uint64_t arguments)
{
	if (!is_owner()) return 0;
	PyObject* args = (PyObject*) arguments;
	if (!has_arguments(args)) return 0;
	PyObject* moduleName = PyUnicode_DecodeUTF8((const char*) module, (Py_ssize_t) moduleLength, NULL);
	PyObject* functionName = PyUnicode_DecodeUTF8((const char*) name, (Py_ssize_t) nameLength, NULL);
	PyObject* result = NULL;
	const Waiting outer = wait_for_script(callback, ctx);
	if (moduleName && functionName) {
		PyObject* imported = PyImport_Import(moduleName);
		PyObject* function = imported ? PyObject_GetAttr(imported, functionName) : NULL;
		if (function) result = PyObject_CallObject(function, args);
		Py_XDECREF(function);
		Py_XDECREF(imported);
	}
	Py_DECREF(args);
	script_returned(outer);
	Py_XDECREF(moduleName);
	Py_XDECREF(functionName);
	return (uint64_t) result;
}

// Runs the source as the module of this name, which is imported afterwards.
uint64_t spike_load(Callback callback, void* ctx, const uint8_t* name, size_t nameLength, const uint8_t* source, size_t sourceLength)
{
	if (!is_owner()) return 0;
	if (memchr(source, 0, sourceLength)) {
		PyErr_SetString(PyExc_ValueError, "the source has a zero byte");
		return 0;
	}
	PyObject* nameBytes = PyBytes_FromStringAndSize((const char*) name, (Py_ssize_t) nameLength);
	PyObject* sourceBytes = PyBytes_FromStringAndSize((const char*) source, (Py_ssize_t) sourceLength);
	PyObject* module = NULL;
	const Waiting outer = wait_for_script(callback, ctx);
	if (nameBytes && sourceBytes) {
		PyObject* code = Py_CompileString(PyBytes_AS_STRING(sourceBytes), PyBytes_AS_STRING(nameBytes), Py_file_input);
		if (code) module = PyImport_ExecCodeModule(PyBytes_AS_STRING(nameBytes), code);
		Py_XDECREF(code);
	}
	script_returned(outer);
	Py_XDECREF(nameBytes);
	Py_XDECREF(sourceBytes);
	if (!module) return 0;
	Py_DECREF(module); // sys.modules has it
	return (uint64_t) Py_NewRef(Py_None);
}

// The Python error with its traceback as a new text, and clears it.
uint64_t spike_take_error(void)
{
	if (!is_owner()) return 0;
	PyObject* error = PyErr_GetRaisedException();
	if (!error) return (uint64_t) PyUnicode_FromString("no error");
	PyObject* text = NULL;
	PyObject* module = PyImport_ImportModule("traceback");
	PyObject* lines = module ? PyObject_CallMethod(module, "format_exception", "O", error) : NULL;
	PyObject* empty = PyUnicode_FromString("");
	if (lines && empty) text = PyUnicode_Join(empty, lines);
	if (!text) {
		PyErr_Clear();
		text = PyUnicode_FromFormat("%s", Py_TYPE(error)->tp_name);
	}
	Py_XDECREF(empty);
	Py_XDECREF(lines);
	Py_XDECREF(module);
	Py_DECREF(error);
	return (uint64_t) text;
}

// Callables that the engine keeps by number.

int64_t spike_keep(uint64_t callable)
{
	if (!is_owner()) return 0;
	if (!PyCallable_Check((PyObject*) callable)) return 0;
	PyObject* key = PyLong_FromLongLong(host.lastCallable + 1);
	const int failed = !key || PyDict_SetItem(host.callables, key, (PyObject*) callable) < 0;
	Py_XDECREF(key);
	if (failed) {
		PyErr_Clear();
		return 0;
	}
	return ++host.lastCallable;
}

int32_t spike_release(int64_t callable)
{
	if (!is_owner()) return 0;
	PyObject* key = PyLong_FromLongLong(callable);
	const int released = key && PyDict_DelItem(host.callables, key) == 0;
	Py_XDECREF(key);
	if (!released) PyErr_Clear();
	return released;
}

int64_t spike_kept(void) { return is_owner() ? (int64_t) PyDict_Size(host.callables) : -1; }

// The arguments of the running call. The objects are borrowed from its caller.

int64_t spike_count(void) { return is_owner() && host.frame ? (int64_t) host.frame->count : 0; }

uint64_t spike_argument(int64_t index)
{
	if (!is_owner() || !host.frame || index < 0 || index >= host.frame->count) return 0;
	return (uint64_t) host.frame->args[index];
}

// 0 for None, 1 bool, 2 int, 3 float, 4 text, 5 tuple, 6 dictionary, 7 for others.
int32_t spike_kind(uint64_t object)
{
	PyObject* o = (PyObject*) object;
	if (!is_owner() || !o) return -1;
	if (o == Py_None) return 0;
	if (PyBool_Check(o)) return 1;
	if (PyLong_Check(o)) return 2;
	if (PyFloat_Check(o)) return 3;
	if (PyUnicode_Check(o)) return 4;
	if (PyTuple_Check(o)) return 5;
	if (PyDict_Check(o)) return 6;
	return 7;
}

// 1 if it is a whole number that fits, which is then in `out`.
int32_t spike_int(uint64_t object, int64_t* out)
{
	PyObject* o = (PyObject*) object;
	if (!is_owner() || !o || !PyLong_Check(o)) return 0;
	int overflow = 0;
	*out = PyLong_AsLongLongAndOverflow(o, &overflow);
	return overflow == 0;
}

double spike_float(uint64_t object)
{
	return is_owner() && object && PyFloat_Check((PyObject*) object) ? PyFloat_AS_DOUBLE((PyObject*) object) : 0;
}

// The length in UTF-8, or -1 if it is no text or has lone surrogates.
int64_t spike_text_length(uint64_t object)
{
	if (!is_owner() || !object || !PyUnicode_Check((PyObject*) object)) return -1;
	Py_ssize_t length;
	if (PyUnicode_AsUTF8AndSize((PyObject*) object, &length)) return length;
	PyErr_Clear();
	return -1;
}

void spike_copy_text(uint64_t object, uint8_t* out, size_t size)
{
	Py_ssize_t length;
	const char* text = is_owner() ? PyUnicode_AsUTF8AndSize((PyObject*) object, &length) : NULL;
	if (text) memcpy(out, text, size < (size_t) length ? size : (size_t) length);
}

int64_t spike_size(uint64_t object)
{
	PyObject* o = (PyObject*) object;
	if (!is_owner() || !o) return 0;
	return PyTuple_Check(o) ? PyTuple_GET_SIZE(o) : PyDict_Check(o) ? PyDict_GET_SIZE(o) : 0;
}

uint64_t spike_tuple_item(uint64_t tuple, int64_t index)
{
	return is_owner() && tuple && index >= 0 && index < PyTuple_GET_SIZE((PyObject*) tuple) ? (uint64_t) PyTuple_GET_ITEM((PyObject*) tuple, index) : 0;
}

// Gives the next pair. `position` starts at 0.
int32_t spike_dict_next(uint64_t dict, int64_t* position, uint64_t* key, uint64_t* value)
{
	if (!is_owner() || !dict) return 0;
	Py_ssize_t at = *position;
	PyObject *k, *v;
	if (!PyDict_Next((PyObject*) dict, &at, &k, &v)) return 0;
	*position = at;
	*key = (uint64_t) k;
	*value = (uint64_t) v;
	return 1;
}

// New objects, 0 with the Python error set if there is no memory.

uint64_t spike_new_none(void) { return is_owner() ? (uint64_t) Py_NewRef(Py_None) : 0; }
uint64_t spike_new_bool(int32_t value) { return is_owner() ? (uint64_t) PyBool_FromLong(value) : 0; }
uint64_t spike_new_int(int64_t value) { return is_owner() ? (uint64_t) PyLong_FromLongLong(value) : 0; }
uint64_t spike_new_float(double value) { return is_owner() ? (uint64_t) PyFloat_FromDouble(value) : 0; }
uint64_t spike_new_text(const uint8_t* text, size_t length)
{
	return is_owner() ? (uint64_t) PyUnicode_DecodeUTF8((const char*) text, (Py_ssize_t) length, "replace") : 0;
}
uint64_t spike_new_tuple(int64_t size) { return is_owner() ? (uint64_t) PyTuple_New(size) : 0; }
uint64_t spike_new_dict(void) { return is_owner() ? (uint64_t) PyDict_New() : 0; }

// Takes the item.
void spike_tuple_set(uint64_t tuple, int64_t index, uint64_t item)
{
	if (!is_owner()) return;
	if (tuple) PyTuple_SET_ITEM((PyObject*) tuple, index, (PyObject*) item);
	else Py_XDECREF((PyObject*) item);
}

// Takes the key and the value.
int32_t spike_dict_set(uint64_t dict, uint64_t key, uint64_t value)
{
	if (!is_owner()) return -1;
	const int32_t result = dict && key && value ? PyDict_SetItem((PyObject*) dict, (PyObject*) key, (PyObject*) value) : -1;
	Py_XDECREF((PyObject*) key);
	Py_XDECREF((PyObject*) value);
	return result;
}

void spike_drop(uint64_t object)
{
	if (is_owner()) Py_XDECREF((PyObject*) object);
}

// Takes the object as the result of the running call.
void spike_give(uint64_t object)
{
	if (!is_owner() || !host.frame) return;
	Py_XDECREF(host.frame->result);
	host.frame->result = (PyObject*) object;
}

// Sets the Python error of the running call: 0 RuntimeError, 1 TypeError.
void spike_raise(int32_t kind, const uint8_t* text, size_t length)
{
	if (!is_owner()) return;
	PyObject* message = PyUnicode_DecodeUTF8((const char*) text, (Py_ssize_t) length, "replace");
	if (!message) return;
	PyErr_SetObject(kind == 1 ? PyExc_TypeError : PyExc_RuntimeError, message);
	Py_DECREF(message);
}
