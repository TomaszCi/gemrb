#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

# Runs the checks of the Blood migration, see "Checks" in blood/AGENTS.md:
#   blood/check.sh          Blood only
#   blood/check.sh full     and everything that needs the C++ builds
# The builds stay in build/blood-check, so only changed files are compiled again.

set -euo pipefail
cd "$(dirname "$0")/.."

mode=${1:-blood}
case $mode in
	blood | full) ;;
	*) echo "usage: $0 [blood|full]" >&2; exit 2 ;;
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

# T700: the C++ engine and the Blood code are not linked, see migration/blood/01-strategy.md
no_bridge() {
	! git grep --untracked -nE 'USE_BLOOD|gemrb_blood|gemrb\.cabi|@export|--emit[ =]staticlib' -- \
		CMakeLists.txt cmake gemrb blood ':!blood/check.sh' ':!*.md'
}

step no_bridge
step blood check
step blood lint
step blood test --guard
step python3 blood/ie/generate.py --check
[ "$mode" != blood ] || exit 0

mkdir -p "$builds"
if command -v ccache > /dev/null; then
	export CMAKE_C_COMPILER_LAUNCHER=ccache CMAKE_CXX_COMPILER_LAUNCHER=ccache
fi

step build cpp -DGEMRB_TRACE=ON
step cmake --build "$builds/cpp" --target blood_vectors
step build default
step python3 blood/e2e/test_generate.py
step python3 blood/e2e/vectors_e2e.py "$builds/cpp/gemrb/blood_vectors"
step xvfb-run -a ctest --test-dir "$builds/cpp" --output-on-failure
step xvfb-run -a ctest --test-dir "$builds/default" --output-on-failure
step xvfb-run -a python3 blood/e2e/host_e2e.py
