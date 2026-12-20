#!/usr/bin/env bash
# run-level-save-tests.sh <a stock .rif> [build folder]: builds the two level-save tests for Linux (the Windows test of the save, and the Linux hostile cases) and runs them over a COPY of the stock level, in a folder
# of their own. Written 2026-12-20. They open no window. Add the sanitizers to the build by configuring it with CMAKE_CXX_FLAGS="-fsanitize=address,undefined -g" and the same CMAKE_EXE_LINKER_FLAGS.
# The copy of the level is made new: the name it is made under in the build folder is taken away first (the NAME only: a link there is never written through), and the copy is made so that it fails
# when anything is there again (set -o noclobber: O_EXCL). A test that was not tried (ends 77) makes this script fail: a run that ran nothing is not a green one. The copy is removed at the end.
# The test of this script is tests/linux/run-level-save-tests-test.sh.
set -u
unset CDPATH   # "cd" with a relative name would otherwise look in folders the environment names
level="${1:?a stock level (.rif)}"; build="${2:-build}"
ninja -C "$build" host_level_save_linux_test level_save_linux_test || exit 2
build=$(cd -- "$build" && pwd -P) || { echo "run-level-save-tests: no build folder $build"; exit 2; }
# the level is only used as a copy, and only when it is a plain .rif file (a link, a pipe or a folder is refused); the new test is given no path at all: it opens "stock-level.rif" in its own folder
case "$level" in *.rif|*.RIF|*.Rif) ;; *) echo "run-level-save-tests: $level is not named .rif"; exit 2 ;; esac
[ -f "$level" ] && [ ! -L "$level" ] || { echo "run-level-save-tests: $level is not a plain file"; exit 2; }
copy="$build/stock-level.rif"
rm -f -- "$copy" || exit 2
trap 'rm -f -- "$copy"' EXIT
( set -o noclobber; cat -- "$level" > "$copy" ) || { echo "run-level-save-tests: the copy of the level could not be made new in $build"; exit 2; }
[ -f "$copy" ] && [ ! -L "$copy" ] || { echo "run-level-save-tests: $copy is not a plain file after it was made"; exit 2; }
status=0
echo "== host_level_save_linux_test"
(cd -- "$build" && ./host_level_save_linux_test stock-level.rif) || status=1
echo "== level_save_linux_test"
(cd -- "$build" && ./level_save_linux_test)
code=$?
[ "$code" -eq 0 ] || { echo "run-level-save-tests: level_save_linux_test ended $code$([ "$code" -eq 77 ] && echo ' (not tried)')"; status=1; }
exit $status
