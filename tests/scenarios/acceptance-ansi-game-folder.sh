#!/usr/bin/env bash
# acceptance-ansi-game-folder.sh <editor exe>: A GAME FOLDER WHOSE NAME HAS A LETTER OUTSIDE ASCII (2026-12-12). Rename texture and Export map in it.
# The editor holds its paths as ANSI text in the machine's code page (GetModuleFileNameA, the ini, SHGetFolderPathA). On a Western or Brazilian Windows
# (code page 1252) a c-cedilla is one byte, 0xE7. Four readers read those paths back as UTF-8, where that byte alone is not a letter, so the path came
# out empty (the unit test is tests/host_ansi_paths_test.cpp; the fix: each reads them in the code page they were made in). This run is the player's side:
#   the editor alone in the Tools folder of a fake game whose folder's name ends in a c-cedilla, with the release zip's AVP_OpenInteng.ini (no DataFolder=:
#   the game's folder is found above the editor's, as a player's install has it), started on Statue as a double click starts it, with a Documents folder
#   of the run's own (plain ASCII, outside the game). Then the steps, ansi-game-folder/steps.txt:
#   1. Replace texture... gives Statue a picture of its own, graphics\Custom\Statue\wallnew.RIM in the fake game;
#   2. File > Export map... exports the level with that picture (found in the game's folder);
#   3. Rename texture... renames it to wallren.RIM: a copy under the new name, the old file left.
# After the steps, this script checks the files themselves: the picture in the export, the same bytes as the game's; wallren.RIM the same bytes as wallnew.RIM.
# RED on exe-cache/06f199d4.exe (the editor at 492577fb: the commits after it change only scenes): 2 exports the level without its picture (0 textures of its
# own, and the picture NOT FOUND), and 3 is refused as if the picture were Rebellion's.
# The run needs code page 1252 (the letter is written into the steps as that code page's byte): on any other code page it FAILS, saying so, and runs nothing.
# The fake game is made once in the shard's own work folder and kept there (its folders from $GAME_FROM, the game as Steam ships it, without avp_rifs, FMVs,
# obj, bin, MelPyth, licences, shape_rifs or Tools; Statue.RIF alone in avp_rifs), as acceptance-fresh-journey.sh makes its own. Before each run the editor's
# own folders, the pictures the last run made, avp_rifs\OpenedByEditor and the run's Documents are taken away. No DLL is copied: OpenAL32.dll is found on PATH
# in $DLLS_FROM (our own vcpkg build), as acceptance-first-launch.sh does.
# RUN IT THROUGH run-shards: its work folder is then the shard's own, which run-shards deletes at the end. Run by hand, the work folder goes beside
# whatever harness HARNESS= names, outside any shard, and is kept there: give ANSI_GAME_FOLDER_WORK a folder of your own inside AvP-builds-excluded.
set -u
exe="${1:?editor exe}"
X=/c/Users/Melanikus/source/AvP-builds-excluded
tree=$(cd "$(dirname "$0")/../.." && pwd)
from="${GAME_FROM:-$X/AvP-play-release}"
dlls="${DLLS_FROM:-$X/libs-31c9b73c/bin}"
harness="${HARNESS:-$(dirname "$(dirname "$(dirname "$exe")")")/drive_scenario.exe}"   # run-shards puts the shard's harness three folders above the exe
# the work folder is the SHARD'S OWN (beside its harness), never one shared folder; run-shards deletes the shard, and it, at the end
work="${ANSI_GAME_FOLDER_WORK:-$(dirname "$harness")/ansi-game-folder}"
cedilla=$'\xc3\xa7'   # the letter as this script's file names take it (UTF-8: Git Bash turns it into Windows' own letter, U+00E7)
cedilla1252=$'\xe7'   # the same letter as the editor's ANSI paths hold it in code page 1252: the steps file is written with this byte
game="$work/fake game $cedilla"
tools="$game/Tools"
docs="$work/documents"
zipini="$tree/dist/AVP_OpenInteng.ini"
steps="$tree/tests/scenarios/ansi-game-folder/steps.txt"   # (in a folder of its own: a full sweep runs every tests/scenarios/*.txt, and this one runs only here)
fail=0
ok() { echo "  ok  $*"; }
bad() { echo "  FAILED  $*"; fail=1; }

# THE WORK FOLDER IS DELETED IN PARTS, so it must be inside AvP-builds-excluded FOR REAL (acceptance-first-launch.sh's rule: no "..", no backslash, and each
# folder's real place, links followed, under the real AvP-builds-excluded before anything is made or deleted)
case "$work" in "$X"/*) ;; *) echo "FAIL: the work folder has to be inside AvP-builds-excluded: $work"; exit 1 ;; esac
case "$work" in *..*|*\\*) echo "FAIL: the work folder has a \"..\" or a backslash in it: $work (nothing deleted)"; exit 1 ;; esac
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
[ -f "$dlls/OpenAL32.dll" ] || { echo "FAIL: no OpenAL32.dll in $dlls"; exit 1; }
grep -qi '^DataFolder=\|^Level=' "$zipini" && { echo "FAIL: the zip's ini names a DataFolder= or a Level=: it is not a new player's file"; exit 1; }

# THE MACHINE'S CODE PAGE: the steps hold the letter as code page 1252's byte, so on any other the run would test something else (a blind spot fails)
acp=$(MSYS_NO_PATHCONV=1 reg query 'HKLM\SYSTEM\CurrentControlSet\Control\Nls\CodePage' /v ACP 2>/dev/null | tr -d '\r' | awk '$1 == "ACP" { print $3 }')
[ "$acp" = 1252 ] || { echo "FAIL: this machine's ANSI code page is ${acp:-unreadable}, not 1252: the run is written for 1252's c-cedilla (nothing run)"; exit 1; }
ok "the machine's ANSI code page is 1252, where a c-cedilla is the one byte 0xE7"

# The fake game folder, made once and kept: no shape_rifs and no Tools come from the copy
real_inside "$game"
if [ ! -f "$game/avp_rifs/Statue.RIF" ] || [ ! -f "$game/made.txt" ]; then
	rm -rf "$game"; mkdir -p "$game/avp_rifs"
	for p in "$from"/*; do
		case "$(basename "$p")" in avp_rifs|FMVs|obj|bin|MelPyth|licences|shape_rifs|Tools|*.md|*.txt) ;; *) cp -r "$p" "$game/" || { echo "FAIL: copying $p"; exit 1; } ;; esac
	done
	cp "$from/language.txt" "$game/" 2>/dev/null
	cp "$from/avp_rifs/Statue.RIF" "$game/avp_rifs/" || { echo "FAIL: no Statue.RIF in $from/avp_rifs"; exit 1; }
	date > "$game/made.txt"
fi

# Before each run: the editor alone in Tools with the zip's ini; no picture, copy or export of an earlier run
for d in "$tools" "$game/graphics/Custom/Statue" "$game/avp_rifs/OpenedByEditor" "$docs"; do real_inside "$d"; rm -rf "$d"; done
mkdir -p "$docs" "$tools"
cp "$exe" "$tools/AVP_OpenInteng.exe" || { echo "FAIL: the program could not be copied to $tools"; exit 1; }
cp "$zipini" "$tools/AVP_OpenInteng.ini"
[ -d "$tools" ] && [ ! -e "$game/graphics/Custom/Statue" ] && ok "the editor alone in the Tools folder of \"fake game\" + a c-cedilla, the zip's ini beside it" ||
	bad "the fake game isn't as a run starts it"

# the steps, with the folders written in: forward slashes (C:/...), which a sed replacement never reads as escapes; the game's folder in code page 1252, as
# the harness takes each byte of the steps file as one letter (drive_scenario.cpp's Widen), so the editor's command line names the real folder
gm=$(cygpath -m "$game"); dm=$(cygpath -m "$docs"); wm=$(cygpath -m "$work")
gm1252=$(printf '%s' "$gm" | iconv -f UTF-8 -t CP1252) || { echo "FAIL: the game folder's name can't be written in code page 1252: $gm"; exit 1; }
case "$gm1252" in *"$cedilla1252"*) ;; *) echo "FAIL: the game folder's name in code page 1252 has no 0xE7 byte: the run would test a plain folder"; exit 1 ;; esac
LC_ALL=C sed -e "s|{game}|$gm1252|g" -e "s|{docs}|$dm|g" -e "s|{work}|$wm|g" "$steps" > "$work/steps.txt"

# drive <steps> <record name> <what>: the shard's harness drives the editor in <game>\Tools through those steps, hidden; its whole output kept as <record name>.log
drive() {
	local rec="$work/$2"
	real_inside "$rec"; rm -rf "$rec"; mkdir -p "$rec"
	echo "== $3: $(grep -c '^[a-z]' "$1") steps, hidden, from the zip's ini in <game>\\Tools"
	out=$(cd "$tools" && PATH="$dlls:$PATH" timeout 1200 "$harness" "$(cygpath -w "$tools/AVP_OpenInteng.exe")" "$(cygpath -w "$rec")" "$(cygpath -w "$1")" 2>&1); code=$?
	printf '%s\n' "$out" > "$work/$2.log"
	echo "$out" | grep -E '^  (ok|FAILED|NOTE|ALLOWED)  ' | cut -c1-220 | sed 's/^/  /'
	if echo "$out" | grep -q "^All checks passed" && [ "$code" = 0 ]; then ok "$3: every step passed"; return; fi
	bad "$3 failed (the harness ended with $code)"
	# run-shards deletes the shard at the end: so a red run's WHOLE harness output goes into this script's own output, which run-shards keeps
	echo "  ---- the harness's whole output ($2):"
	printf '%s\n' "$out" | sed 's/^/  | /'
}

drive "$work/steps.txt" steps "Replace texture, Export map and Rename texture in a game folder with a c-cedilla"

# THE FILES THEMSELVES, read by this script (Git Bash reads the letter in a name as it is)
made="$game/graphics/Custom/Statue/wallnew.RIM"
[ -s "$made" ] && ok "1. Replace texture saved graphics\\Custom\\Statue\\wallnew.RIM in the game's folder" || bad "1. no wallnew.RIM in the game's graphics\\Custom\\Statue"
exported=$(find "$docs/AVP_OpenInteng/Export/Statue" -type f -iname 'wallnew.rim' 2>/dev/null | head -n 1)
[ -n "$exported" ] && [ -s "$made" ] && cmp -s "$made" "$exported" && ok "2. Export map's tree holds the level's own picture, the same bytes as the game's (${exported#"$docs"/})" ||
	bad "2. Export map's tree has no copy of the level's own picture wallnew.RIM (or not the same bytes)"
renamed="$game/graphics/Custom/Statue/wallren.RIM"
[ -s "$renamed" ] && [ -s "$made" ] && cmp -s "$made" "$renamed" && ok "3. Rename texture made wallren.RIM, the same bytes as wallnew.RIM, which is left" ||
	bad "3. no wallren.RIM beside wallnew.RIM with the same bytes"

[ $fail = 0 ] && { echo "acceptance-ansi-game-folder: all passed"; exit 0; }
echo "acceptance-ansi-game-folder: FAILED"; exit 1
