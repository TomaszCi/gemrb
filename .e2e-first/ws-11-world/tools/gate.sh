#!/usr/bin/env bash
# All guarded tests in three parts at once: blood/world and the slow tests in warm copies, as `blood test` locks a checkout, the rest in the repo,
# because the tests of blood/streams need its real folders.
set -u
repo=/home/dev/orca/workspaces/gemrb/ws-11-stg-6
base=$(cd "$(dirname "$0")" && pwd)
cd "$repo" || exit 2
blood check || exit 1
want=$(blood test --list 2>/dev/null | grep -oE 'listed=[0-9]+' | tail -1 | cut -d= -f2)
[ "${want:-0}" -gt 0 ] || { echo "cannot list the tests"; exit 2; }
for part in a c; do
  mkdir -p "$base/gate_$part"
  git -c core.quotepath=off ls-files -co --exclude-standard | while read -r f; do [ -e "$f" ] && printf '%s\n' "$f"; done > "$base/gate_files"
  tar -cf - -T "$base/gate_files" | tar -xf - -C "$base/gate_$part" || exit 2
  # sources that are gone from the repo go away in this copy too
  (cd "$base/gate_$part" && find blood -name '*.blood' -type f) | while read -r f; do [ -e "$f" ] || rm -- "$base/gate_$part/$f"; done
done
rest=$(for d in blood/*/; do case $d in blood/world/) ;; *) ls "$d"*_tests.blood >/dev/null 2>&1 && echo "${d%/}";; esac; done)
start=$SECONDS
(cd "$base/gate_a" && exec blood test blood/world --guard --skip-tag slow --timeout 180) > "$base/gate_a.log" 2>&1 & a=$!
(exec blood test $rest --guard --skip-tag slow --timeout 180) > "$base/gate_b.log" 2>&1 & b=$!
(cd "$base/gate_c" && exec blood test --tag slow) > "$base/gate_c.log" 2>&1 & c=$!
blood lint > "$base/gate_lint.log" 2>&1 & l=$!
bad=0
wait $a || { echo "world failed"; bad=1; }; echo "world done after $((SECONDS - start)) s"
wait $b || { echo "rest failed"; bad=1; }; echo "rest done after $((SECONDS - start)) s"
wait $c || { echo "slow failed"; bad=1; }; echo "slow done after $((SECONDS - start)) s"
wait $l || { echo "lint failed"; bad=1; }
tail -qn1 "$base/gate_a.log" "$base/gate_b.log" "$base/gate_c.log"
got=$(tail -qn1 "$base/gate_a.log" "$base/gate_b.log" "$base/gate_c.log" | grep -oE 'passed=[0-9]+' | cut -d= -f2 | paste -sd+); got=$((got))
echo "$got of $want tests passed in $((SECONDS - start)) s"
[ "$got" -eq "$want" ] || bad=1
exit $bad
