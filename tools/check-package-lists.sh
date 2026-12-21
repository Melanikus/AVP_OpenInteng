#!/usr/bin/env bash
# check-package-lists.sh: EVERY LINE OF A "PACKAGES: >-" LIST IN THE WORKFLOWS IS A PACKAGE AT A VERSION AND NOTHING ELSE. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/check-package-lists.sh [folder of workflow files]       (the default is .github/workflows)
#
# WHY. A folded YAML list ("PACKAGES: >-", the lines under it indented) is ONE string: a "# comment" line inside it is not a comment, it is part of the string, and apt-get is handed its words as package names
# ("E: Unable to locate package #"). That stopped a build once (2026-12-21). Each line under such a key must be name=version (letters, digits . + -, then = and a version of letters, digits : . ~ + -, an architecture
# after the name allowed: name:i386=version), pinned as the builds pin them; anything else is said with its file and line, and the check fails. Exit 0 when every list is clean, 1 when one is not, 2 for a misuse.
set -uo pipefail
folder=${1:-.github/workflows}
[ -d "$folder" ] || { echo "check-package-lists: no folder $folder" >&2; exit 2; }
bad=0; lists=0
for file in "$folder"/*.yml; do
	[ -f "$file" ] || continue
	awk -v file="$file" '
		function indent(s) { match(s, /^ */); return RLENGTH }
		BEGIN { inlist = 0; bad = 0; lists = 0 }
		{
			line = $0; sub(/\r$/, "", line)
			if (inlist) {
				if (line ~ /^[ ]*$/) next
				if (indent(line) > base) {
					text = line; sub(/^ +/, "", text); sub(/ +$/, "", text)
					if (text !~ /^[a-z0-9][a-z0-9.+-]*(:[a-z0-9]+)?=[A-Za-z0-9:.~+-]+$/) { printf "%s:%d: not a package at a version: %s\n", file, NR, substr(text, 1, 100); bad++ }
					next
				}
				inlist = 0
			}
			if (line ~ /^ *PACKAGES: *[>|][-+]? *$/) { inlist = 1; base = indent(line); lists++ }
		}
		END { printf "%d %d\n", lists, bad > "/dev/stderr" }
	' "$file" 2> "$folder/.check-package-lists.$$" || true
	read -r l b < "$folder/.check-package-lists.$$" || { l=0; b=0; }
	rm -f -- "$folder/.check-package-lists.$$"
	lists=$((lists + l)); bad=$((bad + b))
done
[ "$lists" -gt 0 ] || { echo "check-package-lists: no PACKAGES list in $folder, so there is nothing this proves" >&2; exit 1; }
if [ "$bad" -gt 0 ]; then echo "check-package-lists: $bad line(s) that are no package at a version" >&2; exit 1; fi
echo "check-package-lists: $lists list(s), every line a package at a version"
