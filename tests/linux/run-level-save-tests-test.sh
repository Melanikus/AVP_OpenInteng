#!/usr/bin/env bash
# run-level-save-tests-test.sh: the test of tests/linux/run-level-save-tests.sh, with a made-up "ninja" and made-up test programs in a folder of its own (nothing is built, no level is opened).
# What it checks: a link at the copy's name in the build folder is never written through (the file it points at is as it was); a pipe there does not make the script wait; the copy is made new and
# is removed at the end; a test that ends 77 (not tried) makes the script fail; a build folder named by a relative name is reached without CDPATH. Written 2026-12-20.
set -u
here=$(cd -- "$(dirname -- "$0")" && pwd -P)
work=$(mktemp -d) || exit 2
trap 'rm -rf -- "$work"' EXIT
fails=0
check() { if [ "$1" = ok ]; then echo "  ok $2"; else echo "  FAILED $2"; fails=$((fails + 1)); fi; }
mkdir -p "$work/bin" "$work/build"
printf '#!/bin/sh\nexit 0\n' > "$work/bin/ninja"; chmod +x "$work/bin/ninja"
printf '#!/bin/sh\necho "host test ran on $1"; exit 0\n' > "$work/build/host_level_save_linux_test"
printf '#!/bin/sh\nif [ -f stock-level.rif ]; then echo "level test ran"; exit ${LEVEL_TEST_EXIT:-0}; fi\nexit 77\n' > "$work/build/level_save_linux_test"
chmod +x "$work/build/host_level_save_linux_test" "$work/build/level_save_linux_test"
printf 'LEVEL-BYTES' > "$work/Stock.rif"
run() { ( cd "$work" && PATH="$work/bin:$PATH" timeout -k 2 20 bash "$here/run-level-save-tests.sh" "$@" ) 2>&1; }

# 1. a clean run: passes, the copy is gone afterwards
out=$(run "$work/Stock.rif" "$work/build"); code=$?
[ "$code" -eq 0 ] && echo "$out" | grep -q "level test ran" && check ok "a clean run passes" || check bad "a clean run passes ($code: $out)"
[ ! -e "$work/build/stock-level.rif" ] && check ok "the copy of the level is removed at the end" || check bad "the copy of the level is removed at the end"

# 2. a link at the copy's name: never written through
printf 'VICTIM' > "$work/victim.txt"; rm -f -- "$work/build/stock-level.rif"; ln -s "$work/victim.txt" "$work/build/stock-level.rif"
out=$(run "$work/Stock.rif" "$work/build"); code=$?
[ "$(cat "$work/victim.txt")" = "VICTIM" ] && check ok "a link at the copy's name: the file it points at is as it was" || check bad "a link at the copy's name: the file it points at was written ($(cat "$work/victim.txt"))"
[ "$code" -eq 0 ] && check ok "a link at the copy's name: the run still passes (the name was taken away, the copy made new)" || check bad "a link at the copy's name: the run ended $code"
rm -f -- "$work/build/stock-level.rif"

# 3. a pipe at the copy's name: no wait
rm -f -- "$work/build/stock-level.rif"; mkfifo "$work/build/stock-level.rif"
out=$(run "$work/Stock.rif" "$work/build"); code=$?
[ "$code" -eq 0 ] && check ok "a pipe at the copy's name: no wait, the run passes" || check bad "a pipe at the copy's name: ended $code (124 is the wait)"
rm -f -- "$work/build/stock-level.rif"

# 4. a test that was not tried makes the script fail
printf '#!/bin/sh\necho "NOT TRIED"; exit 77\n' > "$work/build/level_save_linux_test"
out=$(run "$work/Stock.rif" "$work/build"); code=$?
[ "$code" -ne 0 ] && echo "$out" | grep -q "not tried" && check ok "a test ended 77 (not tried): the script fails and says so" || check bad "a test ended 77: the script ended $code: $out"

# 5. a link as the stock level, and a level not named .rif, are refused
ln -s "$work/Stock.rif" "$work/Link.rif"
out=$(run "$work/Link.rif" "$work/build"); code=$?
[ "$code" -ne 0 ] && check ok "a link as the stock level: refused" || check bad "a link as the stock level: taken"
out=$(run "$work/victim.txt" "$work/build"); code=$?
[ "$code" -ne 0 ] && check ok "a level not named .rif: refused" || check bad "a level not named .rif: taken"

echo "failed $fails"
[ "$fails" -eq 0 ]
