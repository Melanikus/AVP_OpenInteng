#!/usr/bin/env bash
# run-level-save-tests.sh <a stock .rif> [build folder]: builds the two level-save tests for Linux (the Windows test of the save, and the Linux hostile cases) and runs them over a COPY of the stock level, in a folder
# of their own. Written 2026-12-20. They open no window. Add the sanitizers to the build by configuring it with CMAKE_CXX_FLAGS="-fsanitize=address,undefined -g" and the same CMAKE_EXE_LINKER_FLAGS.
set -u
level="${1:?a stock level (.rif)}"; build="${2:-build}"
ninja -C "$build" host_level_save_linux_test level_save_linux_test || exit 2
status=0
for t in host_level_save_linux_test level_save_linux_test; do
	echo "== $t"
	(cd "$build" && ./$t "$level") || status=1
done
exit $status
