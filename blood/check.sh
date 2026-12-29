#!/usr/bin/env bash
# SPDX-FileCopyrightText: 2026 Contributors to the GemRB project <https://gemrb.org>
#
# SPDX-License-Identifier: GPL-2.0-or-later

# Runs the checks of the Blood migration, see "Checks" in blood/AGENTS.md:
#   blood/check.sh          Blood only, for changes that the C++ engine does not call
#   blood/check.sh bridge   and the C++ tests of the build with USE_BLOOD=ON
#   blood/check.sh full     and everything that needs the builds without it
# Steps that do not need each other run at the same time. The builds, the copies of the
# checkout and the logs stay in build/blood-check, so only changed files are compiled again.

set -euo pipefail
cd "$(dirname "$0")/.."

mode=${1:-blood}
case $mode in
	blood | bridge | full) ;;
	*) echo "usage: $0 [blood|bridge|full]" >&2; exit 2 ;;
esac

builds=$PWD/build/blood-check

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

# `blood test` locks its checkout, so tests at the same time need a copy each.
copy() { # copy <name>: the files of the checkout, with the store of the last run
	local dir=$builds/copies/$1
	mkdir -p "$dir"
	git ls-files -coz --exclude-standard | while IFS= read -r -d '' file; do
		[ ! -e "$file" ] || printf '%s\0' "$file"
	done > "$dir.files"
	tar -cf - --null -T "$dir.files" | tar -xf - -C "$dir" || return 1
	(cd "$dir" && find blood gemrb/tests gemrb/unhardcoded gemrb/override demo -type f -print0) | while IFS= read -r -d '' file; do
		[ -e "$file" ] || rm -- "$dir/$file"
	done
}

in_copy() { # in_copy <name> <command...>
	cd "$builds/copies/$1" || return 1
	shift
	"$@"
}

guarded_tests() {
	local want got rest=() world=() part dir
	want=$(blood test --list 2> /dev/null | grep -oE 'listed=[0-9]+' | tail -n 1 | cut -d= -f2)
	[ "${want:-0}" -gt 0 ] || { echo "cannot list the tests" >&2; exit 1; }
	for part in formats slow world1 world2; do start "copy-$part" copy "$part"; done
	finish
	# the tests of blood/streams need the real folders, so what is not in a copy runs here
	for dir in blood/*/; do
		case $dir in blood/world/ | blood/formats/) continue ;; esac
		! compgen -G "${dir}*_tests.blood" > /dev/null || rest+=("${dir%/}")
	done
	world=(blood/world/*_tests.blood)
	# with the guard, T190, T193 and T198 of gemrb.formats take 60 to 90 s, and the default limit is 60 s
	local options=(--guard --skip-tag slow --timeout 180)
	start tests-world1 in_copy world1 blood test "${world[@]:0:${#world[@]}/2}" "${options[@]}"
	start tests-world2 in_copy world2 blood test "${world[@]:${#world[@]}/2}" "${options[@]}"
	start tests-formats in_copy formats blood test blood/formats "${options[@]}"
	start tests-rest blood test "${rest[@]}" "${options[@]}"
	start tests-slow in_copy slow blood test --tag slow
	finish
	# no test may be in none of the parts
	got=$(tail -qn 1 "$logs"/tests-*.log | grep -oE 'passed=[0-9]+' | cut -d= -f2 | paste -sd+)
	echo "== $((got)) of $want tests passed"
	[ "$((got))" -eq "$want" ] || { echo "FAILED: a test did not run" >&2; exit 1; }
}

build() { # build <name> <cmake options...>
	local dir=$builds/$1
	shift
	cmake -S . -B "$dir" -G Ninja -DUSE_TESTS=ON "$@" > "$dir.log" 2>&1 &&
		cmake --build "$dir" >> "$dir.log" 2>&1 || { tail -n 40 "$dir.log" >&2; return 1; }
}

step blood check
start lint blood lint
start generate python3 blood/ie/generate.py --check
finish

if [ "$mode" != blood ] && command -v ccache > /dev/null; then
	export CMAKE_C_COMPILER_LAUNCHER=ccache CMAKE_CXX_COMPILER_LAUNCHER=ccache
fi

if [ "$mode" != full ]; then
	guarded_tests
	[ "$mode" != blood ] || exit 0
	step build blood -DUSE_BLOOD=ON -DGEMRB_TRACE=ON
	step xvfb-run -a ctest --test-dir "$builds/blood" --output-on-failure
	exit 0
fi

all_builds() { # one after the other, as each takes all cores and much memory
	build blood -DUSE_BLOOD=ON -DGEMRB_TRACE=ON || return 1
	build cpp -DGEMRB_TRACE=ON || return 1
	cmake --build "$builds/cpp" --target blood_vectors || return 1
	build default
}

# not in the background with `start`, as guarded_tests waits for all that were started
nice -n 19 bash -c "$(declare -f build all_builds); builds='$builds'; all_builds" > "$logs/builds.log" 2>&1 &
building=$!
trap 'kill "$building" 2> /dev/null || true' EXIT
guarded_tests
wait "$building" || { tail -n 40 "$logs/builds.log" >&2; echo "FAILED: the builds" >&2; exit 1; }
trap - EXIT
echo "== all builds done"

start guard-slow in_copy slow blood test --guard --tag slow --timeout 600
start test-generate python3 blood/e2e/test_generate.py
start vectors python3 blood/e2e/vectors_e2e.py "$builds/cpp/gemrb/blood_vectors"
finish
start ctest-cpp xvfb-run -a ctest --test-dir "$builds/cpp" --output-on-failure
# runs CTest in both builds
start builds-e2e xvfb-run -a python3 blood/e2e/builds_e2e.py "$builds/default" "$builds/blood"
finish
step xvfb-run -a python3 blood/e2e/host_e2e.py
step xvfb-run -a python3 blood/e2e/bridge_e2e.py "$builds/cpp/gemrb/gemrb" "$builds/cpp/gemrb/plugins" \
	"$builds/blood/gemrb/gemrb" "$builds/blood/gemrb/plugins"
