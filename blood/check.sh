#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

# Runs the checks of the Blood migration, see "Checks" in blood/AGENTS.md:
#   blood/check.sh          Blood only, for changes that the C++ engine does not call
#   blood/check.sh bridge   and the C++ tests of the build with USE_BLOOD=ON
#   blood/check.sh full     and everything that needs the builds without it
# The builds stay in build/blood-check, so only changed files are compiled again.

set -euo pipefail
cd "$(dirname "$0")/.."

mode=${1:-blood}
case $mode in
	blood | bridge | full) ;;
	*) echo "usage: $0 [blood|bridge|full]" >&2; exit 2 ;;
esac

builds=$PWD/build/blood-check

step() {
	local start=$SECONDS
	echo "== $*"
	"$@" || { echo "FAILED after $((SECONDS - start)) s: $*" >&2; exit 1; }
	echo "== $((SECONDS - start)) s"
}

build() { # build <name> <cmake options...>
	local dir=$builds/$1
	shift
	cmake -S . -B "$dir" -G Ninja -DUSE_TESTS=ON "$@" > "$dir.log" 2>&1 &&
		cmake --build "$dir" >> "$dir.log" 2>&1 || { tail -n 40 "$dir.log" >&2; return 1; }
}

step blood check
step blood lint
# with the guard, T190, T193 and T198 of gemrb.formats take 60 to 90 s, and the default limit is 60 s
step blood test --guard --skip-tag slow --timeout 180
step blood test --tag slow
step python3 blood/ie/generate.py --check
[ "$mode" != blood ] || exit 0

mkdir -p "$builds"
if command -v ccache > /dev/null; then
	export CMAKE_C_COMPILER_LAUNCHER=ccache CMAKE_CXX_COMPILER_LAUNCHER=ccache
fi

step build blood -DUSE_BLOOD=ON -DGEMRB_TRACE=ON
if [ "$mode" = bridge ]; then
	step xvfb-run -a ctest --test-dir "$builds/blood" --output-on-failure
	exit 0
fi

step blood test --guard --tag slow
step build cpp -DGEMRB_TRACE=ON
step cmake --build "$builds/cpp" --target blood_vectors
step build default
step python3 blood/e2e/test_generate.py
step python3 blood/e2e/vectors_e2e.py "$builds/cpp/gemrb/blood_vectors"
step xvfb-run -a ctest --test-dir "$builds/cpp" --output-on-failure
# runs CTest in both builds
step xvfb-run -a python3 blood/e2e/builds_e2e.py "$builds/default" "$builds/blood"
step xvfb-run -a python3 blood/e2e/host_e2e.py
step xvfb-run -a python3 blood/e2e/bridge_e2e.py "$builds/cpp/gemrb/gemrb" "$builds/cpp/gemrb/plugins" \
	"$builds/blood/gemrb/gemrb" "$builds/blood/gemrb/plugins"
