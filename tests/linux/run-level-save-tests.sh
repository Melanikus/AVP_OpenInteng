#!/usr/bin/env bash
# run-level-save-tests.sh <a stock .rif> [build folder]: builds the two level-save tests for Linux (the Windows test of the save, and the Linux hostile cases) and runs them over a COPY of the stock level, in a folder
# of their own. Written 2026-12-20. They open no window. Add the sanitizers to the build by configuring it with CMAKE_CXX_FLAGS="-fsanitize=address,undefined -g" and the same CMAKE_EXE_LINKER_FLAGS.
set -u
level="${1:?a stock level (.rif)}"; build="${2:-build}"
ninja -C "$build" host_level_save_linux_test level_save_linux_test || exit 2
# the level is only used as a copy, and only when it is a plain .rif file (a link, a pipe or a folder is refused); the new test is given no path at all: it opens "stock-level.rif" in its own folder
case "$level" in *.rif|*.RIF|*.Rif) ;; *) echo "run-level-save-tests: $level is not named .rif"; exit 2 ;; esac
[ -f "$level" ] && [ ! -L "$level" ] || { echo "run-level-save-tests: $level is not a plain file"; exit 2; }
cp -- "$level" "$build/stock-level.rif" || exit 2
status=0
echo "== host_level_save_linux_test"
(cd "$build" && ./host_level_save_linux_test stock-level.rif) || status=1
echo "== level_save_linux_test"
(cd "$build" && ./level_save_linux_test) || status=1
exit $status
