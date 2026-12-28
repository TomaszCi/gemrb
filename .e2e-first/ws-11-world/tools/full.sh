#!/usr/bin/env bash
# All steps of blood/check.sh full with the same commands, independent ones at the same time. The logs are in full/.
set -u
cd /home/dev/orca/workspaces/gemrb/ws-11-stg-6 || exit 2
S=$(cd "$(dirname "$0")" && pwd); L=$S/full; rm -rf "$L"; mkdir -p "$L"
b=$PWD/build/blood-check; mkdir -p "$b"
export CMAKE_C_COMPILER_LAUNCHER=ccache CMAKE_CXX_COMPILER_LAUNCHER=ccache
run() { local n=$1 t=$SECONDS; shift; "$@" > "$L/$n.log" 2>&1; local e=$?; echo "$e $n $((SECONDS - t)) s" | tee -a "$L/result"; return $e; }
build() { local d=$b/$1; shift; cmake -S . -B "$d" -G Ninja -DUSE_TESTS=ON "$@" && nice -n 19 cmake --build "$d" -- -j6; }
builds() {
  run build-blood build blood -DUSE_BLOOD=ON -DGEMRB_TRACE=ON
  run build-cpp build cpp -DGEMRB_TRACE=ON && run build-vectors cmake --build "$b/cpp" --target blood_vectors
  run build-default build default
}
builds & p1=$!
run gate "$S/gate.sh" & p2=$!
run generate-check python3 blood/ie/generate.py --check
wait $p1 $p2
grep -q '^[^0]' "$L/result" && { echo "stopped before the second half"; exit 1; }
slow() { cd "$S/gate_c" && blood test --guard --tag slow --timeout 600; }
run guard-slow slow & q1=$!
run test-generate python3 blood/e2e/test_generate.py & q2=$!
run vectors python3 blood/e2e/vectors_e2e.py "$b/cpp/gemrb/blood_vectors" & q3=$!
wait $q1 $q2 $q3
run ctest-cpp xvfb-run -a ctest --test-dir "$b/cpp" --output-on-failure & q4=$!
run builds-e2e xvfb-run -a python3 blood/e2e/builds_e2e.py "$b/default" "$b/blood" & q5=$!
wait $q4 $q5
run host-e2e xvfb-run -a python3 blood/e2e/host_e2e.py
run bridge-e2e xvfb-run -a python3 blood/e2e/bridge_e2e.py "$b/cpp/gemrb/gemrb" "$b/cpp/gemrb/plugins" "$b/blood/gemrb/gemrb" "$b/blood/gemrb/plugins"
grep -q '^[^0]' "$L/result" && exit 1; echo "all steps passed"
