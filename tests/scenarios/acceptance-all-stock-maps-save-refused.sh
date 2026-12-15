#!/usr/bin/env bash
# acceptance-all-stock-maps-save-refused.sh <editor exe>: ALL STOCK MAPS AFTER A SAVE REFUSED PAST ITS TEMPORARY FILE (2026-12-12, red first).
# A save writes the level to "<file>.saving" first (SaveAs), which unmarks the level's changed chunks, then puts that file in place of the level file. When
# the putting in place is refused (the replace fails, the file changed on disk, the read-back fails, out of memory), the level is NOT saved, but its chunks
# say nothing is changed. All stock maps asked only the chunks (HasChanges), so it ran over the work not saved: its first check, and its own Yes, whose save
# was refused. Since the fix it asks the editor's own answer too (LevelChangedSinceSave, the one every Exit asks).
# HOW: a replace that fails every time. A hidden run's Save replaces its stand-in copy, <its Documents>\AVP_OpenInteng\edited\<level>-edited.rif, never the
# opened file. This script makes that stand-in before the editor starts and holds it open with read sharing only, from a child process of its own, until the
# end: the save can read it (its checks) and write its temporary file beside it, but Windows' ReplaceFile needs to delete it, so the replace is refused and the
# stand-in is left as it was. Then the steps, all-stock-maps-save-refused/steps.txt: a waypoint made (a change), All stock maps, Ok, Yes (the save, refused),
# then All stock maps and Ok again.
# GREEN: Yes says "not started: your level was not saved", and the second Ok asks "Save your level first?" again; nothing runs.
# RED on exe-cache/06f199d4.exe (the editor at 492577fb): the run starts at Yes. The harness's checks fail there, and this script's own checks read the files:
# the shard's Derelict changed (or a .bak beside it) says a run started.
# Nothing outside the shard is written: the game is the shard's own (made once in its work folder, from $GAME_FROM without avp_rifs, FMVs, obj, bin, MelPyth,
# licences, shape_rifs or Tools; Derelict.RIF alone in avp_rifs, the one level a run could reach; acceptance-waypoint-mouse's Genshd1 in its openwith folder), and the run's
# Documents folder is the work folder's own. No DLL is copied: OpenAL32.dll is found on PATH in $DLLS_FROM, as acceptance-ansi-game-folder.sh does.
# RUN IT THROUGH run-shards: its work folder is then the shard's own, which run-shards deletes at the end. Run by hand, give SAVE_REFUSED_WORK a folder of
# your own inside AvP-builds-excluded.
set -u
exe="${1:?editor exe}"
X=/c/Users/Melanikus/source/AvP-builds-excluded
tree=$(cd "$(dirname "$0")/../.." && pwd)
from="${GAME_FROM:-$X/AvP-play-release}"
dlls="${DLLS_FROM:-$X/libs-31c9b73c/bin}"
# acceptance-waypoint-mouse's Genshd1, the very file acceptance-all-stock-maps-save-first opens (its path is read from that scenario, so the two never part)
genshd1=$(grep -o '[^ ]*/acceptance-waypoint-mouse/Genshd1\.rif' "$tree/tests/scenarios/acceptance-all-stock-maps-save-first.txt" | head -n 1)
genshd1=$([ -n "$genshd1" ] && cygpath -u "$genshd1")
harness="${HARNESS:-$(dirname "$(dirname "$(dirname "$exe")")")/drive_scenario.exe}"   # run-shards puts the shard's harness three folders above the exe
work="${SAVE_REFUSED_WORK:-$(dirname "$harness")/all-stock-maps-save-refused}"
game="$work/fake game"
tools="$game/Tools"
docs="$work/documents"
held="$docs/AVP_OpenInteng/edited/Genshd1-edited.rif"   # the hidden run's stand-in (save_copy.cpp SaveCopyPlace: <Documents>\AVP_OpenInteng\edited\<name>-edited.rif)
zipini="$tree/dist/AVP_OpenInteng.ini"
steps="$tree/tests/scenarios/all-stock-maps-save-refused/steps.txt"   # (in a folder of its own: a full sweep runs every tests/scenarios/*.txt, and this one runs only here)
fail=0
ok() { echo "  ok  $*"; }
bad() { echo "  FAILED  $*"; fail=1; }

# THE WORK FOLDER IS DELETED IN PARTS, so it must be inside AvP-builds-excluded FOR REAL (acceptance-first-launch.sh's rule: no "..", no backslash, and each
# folder's real place, links followed, under the real AvP-builds-excluded before anything is made or deleted)
case "$work" in "$X"/*) ;; *) echo "FAIL: the work folder has to be inside AvP-builds-excluded: $work"; exit 1 ;; esac
case "$work" in *..*|*\\*|*\'*) echo "FAIL: the work folder has a \"..\", a backslash or a quote in it: $work (nothing deleted)"; exit 1 ;; esac
realX=$(cd "$X" && pwd -P) || { echo "FAIL: AvP-builds-excluded is not there: $X"; exit 1; }
real_inside() {
	local at=$1 real
	while [ ! -e "$at" ] && [ "$at" != "/" ] && [ "$at" != "." ]; do at=$(dirname "$at"); done
	real=$(cd "$at" 2>/dev/null && pwd -P)
	case "$real" in
		"$realX"/*) return 0 ;;
		"$realX") [ "$at" != "$1" ] && return 0 ;;
	esac
	echo "FAIL: $1 is not inside AvP-builds-excluded once its links are followed (it is under ${real:-nowhere}): nothing made or deleted"; exit 1
}
real_inside "$work" && mkdir -p "$work" && real_inside "$work"
[ -f "$exe" ] || { echo "FAIL: no editor at $exe"; exit 1; }
[ -f "$harness" ] || { echo "FAIL: no drive_scenario at $harness (HARNESS=<its path> to name one)"; exit 1; }
[ -f "$zipini" ] || { echo "FAIL: no zip ini at $zipini"; exit 1; }
[ -f "$steps" ] || { echo "FAIL: no steps file at $steps"; exit 1; }
[ -n "$genshd1" ] && [ -f "$genshd1" ] || { echo "FAIL: no Genshd1 at ${genshd1:-(none named in acceptance-all-stock-maps-save-first.txt)}"; exit 1; }
[ -f "$dlls/OpenAL32.dll" ] || { echo "FAIL: no OpenAL32.dll in $dlls"; exit 1; }
grep -qi '^DataFolder=\|^Level=' "$zipini" && { echo "FAIL: the zip's ini names a DataFolder= or a Level=: it is not a new player's file"; exit 1; }
stock=$(find "$from/avp_rifs" -maxdepth 1 -iname 'derelict.rif' | head -n 1)
[ -n "$stock" ] || { echo "FAIL: no Derelict.RIF in $from/avp_rifs"; exit 1; }

# The game of the shard's own, made once and kept: no shape_rifs and no Tools come from the copy
real_inside "$game"
if [ ! -f "$game/avp_rifs/Derelict.RIF" ] || [ ! -f "$game/made.txt" ]; then
	rm -rf "$game"; mkdir -p "$game/avp_rifs"
	for p in "$from"/*; do
		case "$(basename "$p")" in avp_rifs|FMVs|obj|bin|MelPyth|licences|shape_rifs|Tools|*.md|*.txt) ;; *) cp -r "$p" "$game/" || { echo "FAIL: copying $p"; exit 1; } ;; esac
	done
	cp "$from/language.txt" "$game/" 2>/dev/null
	cp "$stock" "$game/avp_rifs/Derelict.RIF" || { echo "FAIL: copying $stock"; exit 1; }
	date > "$game/made.txt"
fi

# Before each run: the editor alone in Tools with the zip's ini; Derelict as Steam ships it; acceptance-waypoint-mouse's Genshd1 fresh; no copy of an earlier run
for d in "$tools" "$game/openwith" "$game/avp_rifs/OpenedByEditor" "$docs"; do real_inside "$d"; rm -rf "$d"; done
rm -f "$game/avp_rifs/Derelict.RIF.bak" "$game/avp_rifs/Derelict.rif.bak"
cp "$stock" "$game/avp_rifs/Derelict.RIF"
mkdir -p "$docs" "$tools" "$game/openwith" "$(dirname "$held")"
cp "$exe" "$tools/AVP_OpenInteng.exe" || { echo "FAIL: the program could not be copied to $tools"; exit 1; }
cp "$zipini" "$tools/AVP_OpenInteng.ini"
cp "$genshd1" "$game/openwith/Genshd1.rif"
cp "$genshd1" "$held"
cmp -s "$genshd1" "$held" && cmp -s "$stock" "$game/avp_rifs/Derelict.RIF" && ok "the shard's game made: the editor in its Tools, Derelict as shipped, the stand-in copy ready" ||
	bad "the shard's game isn't as a run starts it"

# THE HOLDER: a child of this script's own holds the stand-in open, read only, sharing read only (no write, no delete), until stop.txt is there or 20 minutes
# have gone (the harness's own limit), then lets it go. held.txt says it holds it; nothing starts before it does
heldw=$(cygpath -w "$held"); flagw=$(cygpath -w "$work/held.txt"); stopw=$(cygpath -w "$work/stop.txt")
rm -f "$work/held.txt" "$work/stop.txt"
# the holder let go on every way out of this script (a stop of set -u, run-shards' timeout, Ctrl+C): held, the file would keep run-shards from deleting the shard
let_go() {
	date > "$work/stop.txt"
	for i in $(seq 1 50); do kill -0 "$holder" 2>/dev/null || return 0; sleep 0.2; done
	kill "$holder" 2>/dev/null
}
powershell -NoProfile -NonInteractive -Command "\$f = [System.IO.File]::Open('$heldw', 'Open', 'Read', 'Read'); Set-Content -LiteralPath '$flagw' 'held'; \$n = 0; while (-not (Test-Path -LiteralPath '$stopw') -and \$n -lt 6000) { Start-Sleep -Milliseconds 200; \$n++ }; \$f.Close()" &
holder=$!
trap let_go EXIT
for i in $(seq 1 150); do [ -f "$work/held.txt" ] && break; sleep 0.2; done
[ -f "$work/held.txt" ] || { let_go; echo "FAIL: the stand-in couldn't be held (no held.txt in 30 s): nothing run"; exit 1; }
ok "the stand-in is held, read only, sharing read only: a save can read it, and can't replace it"

# the steps, with the folders written in: forward slashes (C:/...), which a sed replacement never reads as escapes
gm=$(cygpath -m "$game"); dm=$(cygpath -m "$docs")
sed -e "s|{game}|$gm|g" -e "s|{docs}|$dm|g" "$steps" > "$work/steps.txt"

# the shard's harness drives the editor in <game>\Tools through the steps, hidden; its whole output kept as steps.log
rec="$work/steps"
real_inside "$rec"; rm -rf "$rec"; mkdir -p "$rec"
echo "== All stock maps after a save refused past its temporary file: $(grep -c '^[a-z]' "$work/steps.txt") steps, hidden, from the zip's ini in <game>\\Tools"
out=$(cd "$tools" && PATH="$dlls:$PATH" timeout 1200 "$harness" "$(cygpath -w "$tools/AVP_OpenInteng.exe")" "$(cygpath -w "$rec")" "$(cygpath -w "$work/steps.txt")" 2>&1); code=$?
printf '%s\n' "$out" > "$work/steps.log"
let_go
echo "$out" | grep -E '^  (ok|FAILED|NOTE|ALLOWED)  ' | cut -c1-220 | sed 's/^/  /'
if echo "$out" | grep -q "^All checks passed" && [ "$code" = 0 ]; then
	ok "every step passed"
else
	bad "the steps failed (the harness ended with $code)"
	# run-shards deletes the shard at the end: so a red run's WHOLE harness output goes into this script's own output, which run-shards keeps
	echo "  ---- the harness's whole output:"
	printf '%s\n' "$out" | sed 's/^/  | /'
fi

# THE FILES THEMSELVES, read by this script
cmp -s "$genshd1" "$held" && ok "the stand-in is as the script made it: the refused save wrote nothing over it" || bad "the stand-in changed"
left=$(find "$(dirname "$held")" -maxdepth 1 -type f ! -name 'Genshd1-edited.rif' 2>/dev/null | sed 's|.*/||' | tr '\n' ' ')
[ -z "$left" ] && ok "nothing else in the copies folder: no \".saving\", no \".bak\"" || bad "the copies folder holds more than the stand-in: $left"
cmp -s "$genshd1" "$game/openwith/Genshd1.rif" && ok "the opened Genshd1 is byte for byte as it went in (a hidden run never writes it)" || bad "the opened Genshd1 changed"
derelictbak=$(find "$game/avp_rifs" -maxdepth 1 -iname 'derelict.rif.bak' | head -n 1)
cmp -s "$stock" "$game/avp_rifs/Derelict.RIF" && [ -z "$derelictbak" ] && ok "the shard's Derelict is as shipped, with no .bak: no run started" ||
	bad "the shard's Derelict changed or has a .bak: a run started over the work not saved"

[ $fail = 0 ] && { echo "acceptance-all-stock-maps-save-refused: all passed"; exit 0; }
echo "acceptance-all-stock-maps-save-refused: FAILED"; exit 1
