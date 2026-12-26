#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

"""Writes blood/ie/ie.blood, the Infinity Engine constants with the values that the C++ compiler gives them.

    generate.py [--check] [--root DIR]

--check compares the file instead and exits with 1 if it is not current.
--root names another tree with gemrb/includes and gemrb/core to read the headers from.
"""

import argparse
import os
import re
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
OUTPUT = os.path.join(HERE, "ie.blood")
# the headers and which macros and constants of them to take; enums are taken whole
ALL = r"\w+"
HEADERS = {
	"includes/ie_stats.h": ALL,
	"includes/damages.h": ALL,
	"includes/overlays.h": ALL,
	"includes/ie_cursors.h": ALL,
	"includes/defsounds.h": ALL,
	"includes/opcode_params.h": ALL,
	"includes/ie_feats.h": ALL,
	"includes/strrefs.h": ALL,
	"includes/versions.h": ALL,
	"includes/voodooconst.h": ALL,
	"includes/errors.h": ALL,
	"includes/SClassID.h": r"IE_\w+_CLASS_ID",
	"includes/globals.h": r"CHARGE_COUNTERS",
	"includes/ie_types.h": None,
	"core/Debug.h": None,
}
HEAD = """\
// SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
//
// SPDX-License-Identifier: GPL-2.0-or-later

/// Constants of the Infinity Engine. Written by blood/ie/generate.py, do not edit.
namespace gemrb.ie
"""
PROGRAM = """
#include <cstdint>
#include <cstdio>
#include <type_traits>
%s
using namespace GemRB;
// macros and constants are u32, or i32 if they are negative
static void Constant(const char* name, long long value)
{
	printf("pub const %%s: %%s = %%lld\\n", name, value < 0 ? "i32" : "u32", value);
}
// the values of an enum have its type
template<typename E>
static void Value(const char* name, E value)
{
	using T = std::underlying_type_t<E>;
	printf("pub const %%s: %%c%%zu = %%lld\\n", name, std::is_signed<T>::value ? 'i' : 'u', sizeof(T) * 8, (long long) value);
}
int main()
{
%s
}
"""


def names(text, pattern):
	"""The constants of a header, as lines that print them."""
	text = re.sub(r"//[^\n]*|/\*.*?\*/", "", text, flags=re.S)
	found = []
	if pattern:
		constant = rf"^[ \t]*#[ \t]*define[ \t]+({pattern})[ \t]+\S|^static const (?:unsigned )?int ({pattern}) ="
		for match in re.finditer(constant, text, re.M):
			name = match[1] or match[2]
			found.append(f'Constant("{name}", {name});')
	for enum, body in re.findall(r"^enum class (\w+)[^{;]*\{(.*?)\}", text, re.M | re.S):
		for value in re.findall(r"(?:^|,)\s*(\w+)", body):
			found.append(f'Value("{enum}.{value}", {enum}::{value});')
	return found


def generate(root):
	printers = []
	for header, pattern in HEADERS.items():
		with open(os.path.join(root, "gemrb", header), encoding="utf-8") as f:
			found = names(f.read(), pattern)
		printers.append(f'puts("\\n// {os.path.basename(header)}\\n");')
		printers += found
	includes = "\n".join(f'#include "{os.path.basename(header)}"' for header in HEADERS)
	with tempfile.TemporaryDirectory() as directory:
		source, program = os.path.join(directory, "constants.cpp"), os.path.join(directory, "constants")
		with open(source, "w", encoding="utf-8") as f:
			f.write(PROGRAM % (includes, "\n".join(printers)))
		# CMake writes config.h, and none of the constants depends on it
		open(os.path.join(directory, "config.h"), "w").close()
		paths = [f"-I{directory}"] + [f"-I{os.path.join(root, 'gemrb', part)}" for part in ("includes", "core")]
		subprocess.run([os.environ.get("CXX", "c++"), "-std=c++14", "-w", "-DFMT_HEADER_ONLY", *paths, source, "-o", program], check=True)
		body = subprocess.run([program], check=True, stdout=subprocess.PIPE).stdout.decode()
	return HEAD + body


def main():
	parser = argparse.ArgumentParser()
	parser.add_argument("--check", action="store_true")
	parser.add_argument("--root", default=os.path.join(HERE, "../.."))
	args = parser.parse_args()
	fresh = generate(args.root)
	if not args.check:
		with open(OUTPUT, "w", encoding="utf-8") as f:
			f.write(fresh)
		return 0
	with open(OUTPUT, encoding="utf-8") as f:
		current = f.read()
	if fresh == current:
		return 0
	changed = set(fresh.splitlines()) ^ set(current.splitlines())
	constants = sorted({line.split()[2].rstrip(":") for line in changed if line.startswith("pub const ")})
	print("blood/ie/ie.blood is not current, run blood/ie/generate.py:", *constants, sep="\n")
	return 1


if __name__ == "__main__":
	sys.exit(main())
