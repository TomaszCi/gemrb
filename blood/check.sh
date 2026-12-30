#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

# Runs the checks of the Blood migration, see "Checks" in blood/AGENTS.md:
#   blood/check.sh          Blood only
#   blood/check.sh full     and everything that needs the C++ build
# Steps that do not need each other run at the same time, but the tests use all cores. The build
# and the logs stay in build/blood-check, so only changed files are compiled again.

set -euo pipefail
cd "$(dirname "$0")/.."

mode=${1:-blood}
case $mode in
	blood | full) ;;
	*) echo "usage: $0 [blood|full]" >&2; exit 2 ;;
esac

builds=$PWD/build/blood-check

# without it, `blood test` uses half of the cores
export BLOOD_JOBS=${BLOOD_JOBS:-$(nproc)}

logs=$builds/logs
rm -rf "$logs"
mkdir -p "$logs"

step() {
	local start=$SECONDS
	echo "== $*"
	"$@" || { echo "FAILED after $((SECONDS - start)) s: $*" >&2; exit 1; }
	echo "== $((SECONDS - start)) s"
}

names=()
pids=()

start() { # start <name> <command...>: in the background, with its output in a log
	local name=$1
	shift
	names+=("$name")
	(
		start=$SECONDS
		status=0
		"$@" > "$logs/$name.log" 2>&1 || status=$?
		echo "== $name: exit status $status after $((SECONDS - start)) s"
		exit "$status"
	) &
	pids+=($!)
}

finish() { # waits for all that were started, and shows the logs of those that failed
	local i failed=0
	for i in "${!pids[@]}"; do
		wait "${pids[$i]}" || { failed=1; echo "FAILED: ${names[$i]}, $logs/${names[$i]}.log" >&2; tail -n 40 "$logs/${names[$i]}.log" >&2; }
	done
	names=()
	pids=()
	[ "$failed" = 0 ] || exit 1
}

# one run after the other: runs at the same time share the workers, and all but the first get only one
all_tests() {
	# with the guard, T190, T193 and T198 of gemrb.formats take 60 to 90 s, and the default limit is 60 s
	step blood test --guard --skip-tag slow --timeout 180
	step blood test --tag slow
}

build() { # build <name> <cmake options...>
	local dir=$builds/$1
	shift
	cmake -S . -B "$dir" -G Ninja -DUSE_TESTS=ON "$@" > "$dir.log" 2>&1 &&
		cmake --build "$dir" >> "$dir.log" 2>&1 || { tail -n 40 "$dir.log" >&2; return 1; }
}

# T700: the C++ engine and the Blood code are not linked, see migration/blood/01-strategy.md
no_bridge() {
	! git grep --untracked -nE 'USE_BLOOD|gemrb_blood|gemrb\.cabi|@export|--emit[ =]staticlib' -- \
		CMakeLists.txt cmake gemrb blood ':!blood/check.sh' ':!*.md'
}

step no_bridge
step blood check
start lint blood lint
start generate python3 blood/ie/generate.py --check
finish

if [ "$mode" != blood ] && command -v ccache > /dev/null; then
	export CMAKE_C_COMPILER_LAUNCHER=ccache CMAKE_CXX_COMPILER_LAUNCHER=ccache
fi

if [ "$mode" != full ]; then
	all_tests
	exit 0
fi

# With link-time optimization, although linking blood_vectors takes 44 to 60 s after each edit: without
# it, long walks in world_ticks.txt differ. CMake keeps it off in the cache of build folders that had no
# optimization, so both options are given.
cpp_build() {
	build cpp -DGEMRB_TRACE=ON -DUSE_LTO=ON -DCMAKE_INTERPROCEDURAL_OPTIMIZATION=ON || return 1
	cmake --build "$builds/cpp" --target blood_vectors
}

nice -n 19 bash -c "$(declare -f build cpp_build); builds='$builds'; cpp_build" > "$logs/build.log" 2>&1 &
building=$!
trap 'kill "$building" 2> /dev/null || true' EXIT
all_tests
wait "$building" || { tail -n 40 "$logs/build.log" >&2; echo "FAILED: the C++ build" >&2; exit 1; }
trap - EXIT
echo "== C++ build done"

start guard-slow blood test --guard --tag slow --timeout 600
start test-generate python3 blood/e2e/test_generate.py
start test-mutants python3 blood/e2e/test_mutants.py
start vectors python3 blood/e2e/vectors_e2e.py "$builds/cpp/gemrb/blood_vectors"
finish
step xvfb-run -a ctest --test-dir "$builds/cpp" --output-on-failure
step xvfb-run -a python3 blood/e2e/host_e2e.py
