#!/usr/bin/env bash
# check-package-lists-test.sh: tests tools/check-package-lists.sh on made-up workflow files: a clean one (the positive control), a "# comment" inside the list (the 2026-12-21 failure), a line that is no package, a list with an
# architecture, a folder with no list at all. Written 2026-12-21 for AVP_OPENINTENG.
#   bash tools/check-package-lists-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd); check=$here/check-package-lists.sh
t=$(mktemp -d); trap 'rm -rf -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }
mk() { rm -rf "$t/w"; mkdir "$t/w"; printf '%s\n' "$1" > "$t/w/a.yml"; }
go() {   # <name> <pass | words> <file text>
	mk "$3"; local rc=0 out
	out=$(bash "$check" "$t/w" 2>&1) || rc=$?
	if [ "$2" = pass ]; then [ "$rc" -eq 0 ] && ok "$1" || bad "$1 (exit $rc): $out"
	else [ "$rc" -eq 1 ] && printf '%s' "$out" | grep -qF -- "$2" && ok "$1" || bad "$1 (exit $rc, wanted '$2'): $out"; fi
}
clean=$'        env:\n          PACKAGES: >-\n            libx11-dev=2:1.8.7-1ubuntu0.1\n            g++-13=13.3.0-6ubuntu2~24.04.2\n        run: |\n          echo hi'
go "a list of packages at versions passes (the positive control)" pass "$clean"
go "a comment inside the list is found" "a.yml:4: not a package at a version: # the system" $'        env:\n          PACKAGES: >-\n            libx11-dev=2:1.8.7-1ubuntu0.1\n            # the system words\n            g++-13=13.3.0-6ubuntu2~24.04.2\n        run: |\n          echo hi'
go "a package with no version is found" "not a package at a version: libgl-dev" $'          PACKAGES: >-\n            libgl-dev\n        run: x'
go "a package with an architecture passes" pass $'          PACKAGES: >-\n            libx11-dev:i386=2:1.8.7-1ubuntu0.1\n        run: x'
go "a comment ABOVE the list is not part of it and passes" pass $'        env:\n          # the words are here\n          PACKAGES: >-\n            libx11-dev=2:1.8.7-1ubuntu0.1\n        run: x'
go "a folder with no list proves nothing and fails" "no PACKAGES list" $'name: x'
rc=0; bash "$check" "$t/nothing" > /dev/null 2>&1 || rc=$?
[ "$rc" -eq 2 ] && ok "a folder that is not there is refused" || bad "a missing folder was not refused (exit $rc)"
if [ "$fails" -ne 0 ]; then echo "check-package-lists-test: $fails FAILED" >&2; exit 1; fi
echo "check-package-lists-test: all passed"
