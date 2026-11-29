#!/usr/bin/env bash
# acceptance-plugin-map.sh <editor exe>: A MAP MADE BY OUR BLENDER PLUGIN, CHECKED ON THE MAPPER'S PATH THROUGH OPEN INTENG (Dietrich 2026-11-28, Bishop's order for the
# owner's goal: "I need to make a map from zero to fully test"; the BlendAvP milestone's checking end). It runs on ANY such map, so every plugin-made map is checked
# the same way: PLUGIN_MAPS names them (one .rif path a line); without it, the two of 11-21, BlendAvP's "hello" level (one room, game textures, a light, a start):
# AvP-blender/blendavp-hello/hello.rif (multiplayer, sha256 d41612ca...) and hello_sp.rif (single player, 6bf2aa96...), the very files then copied into his Steam.
# FOR EACH MAP, all hidden, in a fake game made from the game as Steam ships it, with the release zip's ini (no DataFolder=: the editor finds the game above Tools):
#   1. ITS FILE, as hostile input: a regular file of at most 16 MB whose name (before .rif) keeps to the GAME'S custom maps rule, which Export map keeps too
#      (the owner 11-28: "The game's rule, never rename"; custom_map_name.h, export_map_name.h): 1 to 39 letters, digits, spaces, _ - ( ), no space at either
#      end, not a device name (CON, PRN, AUX, NUL, COM1-9, LPT1-9). A name outside it fails here, saying which part; Export map would refuse it too. (The name
#      also goes into the steps and the paths below: none of those letters is special there.) Its SHA-256 said.
#   2. VALIDATE, BY THE GAME'S OWN LOADER: verify_list_objects reads it (packed or not) and lists what it holds; refused, or no object at all, fails. (Open Inteng has
#      no Validate command of its own, and Strategy's Find Errors always says "No Errors Found", as inteng's does: neither proves anything here.)
#   3. OPEN INTENG OPENS IT as a mapper does, double-clicking the file Blender wrote outside the game (start-args): the hardened loader holds the level, by its name.
#   4. EXPORT MAP (File > Export map...) writes the tree a player pastes into their AvP folder: avp_rifs\Custom\<name>.RIF, the level's own files, README-<name>.txt.
#      The exported level must be the plugin's level, chunk for chunk (verify_level_same, the game's loader again), and the README must hold no whole path.
#   2b. WHAT IT IS MADE FOR, by the game's own rule (verify_level_kind: avpx 3dc/level_kind.h, at least one multiplayer start = a multiplayer map): kept beside
#      the tree as <name>.kind, so the game's half plays a single-player map and says plainly that a multiplayer one isn't played (the single-player page
#      leaves it out by design, custom_maps.cpp, and logs nothing about it).
#   5. THE TREE IS KEPT for the game's half (AvP-docs/tools/dietrich/plugin-map/play-plugin-map.sh: the game loads it from avp_rifs\Custom as a custom map, on lane G,
#      never beside a round): PLUGIN_MAP_KEEP/<name>/, made afresh each run.
# Red first, as positive controls (a check that always passes proves nothing): a copy of hello_sp cut short is refused at 2; a name with a space is refused at 1.
set -u
exe="${1:?editor exe}"
X=/c/Users/Melanikus/source/AvP-builds-excluded
B=/c/Users/Melanikus/source/AvP-blender
tree=$(cd "$(dirname "$0")/../.." && pwd)
from="${GAME_FROM:-$X/AvP-play-release}"
dlls="${DLLS_FROM:-$X/libs-31c9b73c/bin}"
harness="${HARNESS:-$(dirname "$(dirname "$(dirname "$exe")")")/drive_scenario.exe}"   # run-shards puts the shard's harness three folders above the exe
work="${PLUGIN_MAP_WORK:-$(dirname "$harness")/plugin-map}"   # the shard's own (two sweeps never share it); run-shards deletes it at the end
keep="${PLUGIN_MAP_KEEP:-$X/dietrich-harness-out/plugin-map-exports}"
maps="${PLUGIN_MAPS:-$B/blendavp-hello/hello.rif
$B/blendavp-hello/hello_sp.rif}"
game="$work/fake game"
tools="$game/Tools"
zipini="$tree/dist/AVP_OpenInteng.ini"
# THE GAME'S CUSTOM MAP NAME RULE (custom_map_name.h), as whole-string patterns: 1-39 of these letters, and not a device name (tested upper-cased)
NAME_RULE='^[ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 _()-]{1,39}$'
DEVICE_NAME='^(CON|PRN|AUX|NUL|COM[123456789]|LPT[123456789])$'
steps="$tree/tests/scenarios/plugin-map/steps.txt"
steps_rooms="$tree/tests/scenarios/plugin-map/steps-rooms.txt"
# THE CHUNKS AutoLink AND THE PLOT WRITE, which the plugin's level and the saved one may differ in, and nothing else (verify_level_same). Measured on testbase_sp
# 11-28 (Drake's M2-4 map, five modules), every difference listed: each module's MODULEDT/VMDARRAY that AutoLink wrote (its visibility list: sizes and branch
# numbers change), and a WAYPOINT the plot ADDED inside a MODULEDT (so --drop: it leaves that chunk out of both walks). AutoLink's module flag (0x200 in
# OBJHEAD1) is one every plugin module already has (verify_list_objects: flags 200), so OBJHEAD1 is still compared whole.
ROOMS_CHANGE=(--ignore VMDARRAY --drop WAYPOINT)
fail=0
ok() { echo "  ok  $*"; }
bad() { echo "  FAILED  $*"; fail=1; }

# THE FOLDERS DELETED IN PARTS must be inside AvP-builds-excluded FOR REAL (acceptance-fresh-journey.sh's rule: no "..", no backslash, links followed)
realX=$(cd "$X" && pwd -P) || { echo "FAIL: AvP-builds-excluded is not there: $X"; exit 1; }
real_inside() {
	local at=$1 real
	case "$1" in "$X"/*) ;; *) echo "FAIL: $1 has to be inside AvP-builds-excluded: nothing made or deleted"; exit 1 ;; esac
	case "$1" in *..*|*\\*) echo "FAIL: $1 has a \"..\" or a backslash in it: nothing made or deleted"; exit 1 ;; esac
	while [ ! -e "$at" ] && [ "$at" != "/" ] && [ "$at" != "." ]; do at=$(dirname "$at"); done
	real=$(cd "$at" 2>/dev/null && pwd -P)
	case "$real" in
		"$realX"/*) return 0 ;;
		"$realX") [ "$at" != "$1" ] && return 0 ;;
	esac
	echo "FAIL: $1 is not inside AvP-builds-excluded once its links are followed (it is under ${real:-nowhere}): nothing made or deleted"; exit 1
}
real_inside "$work" && mkdir -p "$work" && real_inside "$work"
real_inside "$keep" && mkdir -p "$keep"
[ -f "$exe" ] || { echo "FAIL: no editor at $exe"; exit 1; }
[ -f "$harness" ] || { echo "FAIL: no drive_scenario at $harness (HARNESS=<its path> to name one)"; exit 1; }
[ -f "$zipini" ] || { echo "FAIL: no zip ini at $zipini"; exit 1; }
[ -f "$steps" ] || { echo "FAIL: no steps file at $steps"; exit 1; }
[ -f "$steps_rooms" ] || { echo "FAIL: no steps file at $steps_rooms"; exit 1; }
[ -f "$dlls/OpenAL32.dll" ] || { echo "FAIL: no OpenAL32.dll in $dlls"; exit 1; }

# THE GAME'S LOADER, as two programs built from this tree's own sources (build-verifier.sh: cl @args, objects beside them)
verifiers="$work/verifiers"
for v in list_objects level_same level_kind; do
	bash /c/Users/Melanikus/source/AvP-docs/tools/po/build-verifier.sh "$tree" "$v" "$verifiers" > "$work/build-$v.txt" 2>&1 || { echo "FAIL: verify_$v didn't build ($work/build-$v.txt)"; cat "$work/build-$v.txt"; exit 1; }
done
list="$verifiers/verify_list_objects.exe"
same="$verifiers/verify_level_same.exe"
kindof="$verifiers/verify_level_kind.exe"

# The fake game, made once and kept: the game as Steam ships it, but no levels (avp_rifs holds only what the run puts there), no shape_rifs and no Tools
if [ ! -f "$game/made.txt" ]; then
	real_inside "$game"; rm -rf "$game"; mkdir -p "$game/avp_rifs"
	for p in "$from"/*; do
		case "$(basename "$p")" in avp_rifs|FMVs|obj|bin|MelPyth|licences|shape_rifs|Tools|*.md|*.txt) ;; *) cp -r "$p" "$game/" || { echo "FAIL: copying $p"; exit 1; } ;; esac
	done
	cp "$from/language.txt" "$game/" 2>/dev/null
	date > "$game/made.txt"
fi

n=0
while IFS= read -r map; do
	[ -n "$map" ] || continue
	n=$((n + 1))
	echo "== map $n: $map"

	# 1. ITS FILE, as hostile input
	file=$(basename "$map")
	name=${file%.*}
	case "$file" in *.rif|*.RIF|*.Rif) ;; *) bad "its name doesn't end in .rif: $file"; continue ;; esac
	# the WHOLE name is tested ([[ =~ ]]), never line by line as a grep does (a name with a newline in it would pass a grep on its first line; Frost's NIT
	# 11-28), and each allowed letter is written out, so no language setting can widen a range
	if ! [[ "$name" =~ $NAME_RULE ]]; then
		bad "its name \"$name\" (${#name} letters) isn't 1 to 39 letters, digits, spaces, _ - ( ): the game's custom maps wouldn't list it, and Export map refuses it"
		continue
	fi
	case "$name" in " "*|*" ") bad "its name \"$name\" starts or ends with a space, which the game's custom maps don't take"; continue ;; esac
	if [[ "${name^^}" =~ $DEVICE_NAME ]]; then bad "its name \"$name\" is one Windows keeps for a device"; continue; fi
	# The game takes ( ) in a custom map's name and loads it (measured 11-28: base(night) reached its level), but Open Inteng opens no level whose name holds
	# one: its open takes letters, digits, space and _ - . + & @ only (avpx 3dc/level_file_name.h:50-53). Said so here, plainly, rather than as a failed start
	case "$name" in *"("*|*")"*) bad "its name \"$name\" holds ( or ): the game takes it, but Open Inteng can't open it (level_file_name.h:50-53), so it can't be exported"; continue ;; esac
	if [ ! -f "$map" ] || [ -L "$map" ]; then bad "not a regular file: $map"; continue; fi
	bytes=$(stat -c %s "$map")
	[ "$bytes" -gt 0 ] && [ "$bytes" -le 16777216 ] || { bad "$bytes bytes: not 1 to 16 MB"; continue; }
	ok "$file: $bytes bytes, sha256 $(sha256sum "$map" | cut -c1-64)"

	# the mapper's own copy of the file, outside the game, as Blender left it
	mine="$work/maps/$name.rif"
	real_inside "$work/maps"; mkdir -p "$work/maps"; cp "$map" "$mine"

	# 2. VALIDATE, by the game's own loader
	inv=$("$list" "$(cygpath -w "$mine")" 2>&1); code=$?
	count=$(printf '%s\n' "$inv" | grep '^count |' | tail -1)
	objects=$(printf '%s\n' "$count" | sed -n 's/^count | objects \([0-9]*\) .*/\1/p')
	if [ "$code" != 0 ] || [ -z "$objects" ] || [ "$objects" -lt 1 ]; then
		bad "the game's loader doesn't take it, or it holds no object (verify_list_objects exit $code): $(printf '%s\n' "$inv" | tail -2 | tr '\n' ' ' | cut -c1-200)"
		continue
	fi
	ok "the game's loader takes it: $count"
	printf '%s\n' "$inv" | grep -v '^count |' | cut -c1-200 | sed 's/^/      /'

	# WHAT IT IS MADE FOR, by the game's own rule (level_kind.h): the game's half plays a single-player one; the single-player page leaves a multiplayer one out
	kind=$("$kindof" "$(cygpath -w "$mine")" 2>&1); code=$?
	[ "$code" = 0 ] || { bad "the game's rule for a level's kind refuses it (verify_level_kind exit $code): $kind"; continue; }
	ok "made for: $kind (the game's rule, level_kind.h)"

	# 3 and 4. OPEN INTENG opens it and exports it, from a new player's state: the editor alone in Tools with the zip's ini, no copy of the level made before
	docs="$work/documents-$name"
	for d in "$tools" "$game/avp_rifs/OpenedByEditor" "$docs"; do real_inside "$d"; rm -rf "$d"; done
	mkdir -p "$tools" "$docs"
	cp "$exe" "$tools/AVP_OpenInteng.exe" || { echo "FAIL: the program could not be copied to $tools"; exit 1; }
	cp "$zipini" "$tools/AVP_OpenInteng.ini"
	# the steps, the paths written in with forward slashes (a sed replacement never reads them as escapes), quoted in the steps (a space, as Steam's folder has)
	mm=$(cygpath -m "$mine"); dm=$(cygpath -m "$docs")
	# ONE ROOM: the open and Export map; SEVERAL (M2-5): AutoLink, Alien auto waypoint and a save between them (plugin-map/steps-rooms.txt). The objects
	# verify_list_objects counted are the map's modules: a plugin map holds no placed object until Open Inteng places one
	these="$steps"; rooms=0
	[ "$objects" -ge 2 ] && { these="$steps_rooms"; rooms=1; }
	sed -e "s|{map}|$mm|g" -e "s|{name}|$name|g" -e "s|{docs}|$dm|g" -e "s|{modules}|$objects|g" "$these" > "$work/steps-$name.txt"
	rec="$work/record-$name"; real_inside "$rec"; rm -rf "$rec"; mkdir -p "$rec"
	out=$(cd "$tools" && PATH="$dlls:$PATH" timeout 600 "$harness" "$(cygpath -w "$tools/AVP_OpenInteng.exe")" "$(cygpath -w "$rec")" "$(cygpath -w "$work/steps-$name.txt")" 2>&1); code=$?
	printf '%s\n' "$out" > "$work/$name.log"
	printf '%s\n' "$out" | grep -E '^  (ok|FAILED|NOTE)  ' | cut -c1-200 | sed 's/^/  /'

	if ! printf '%s\n' "$out" | grep -q "^All checks passed" || [ "$code" != 0 ]; then
		bad "Open Inteng's open and Export map of $name (the harness ended with $code); its whole output:"
		printf '%s\n' "$out" | sed 's/^/  | /'
		continue
	fi

	ok "Open Inteng opened $name with its hardened loader, and Export map wrote its tree"

	# THE TREE: the level where the game lists custom maps, the same level the plugin made, and a README with no whole path in it
	tree_out="$docs/AVP_OpenInteng/Export/$name"
	exported=$(find "$tree_out/avp_rifs/Custom" -maxdepth 1 -iname "$name.rif" 2>/dev/null | head -1)
	readme="$tree_out/README-$name.txt"

	if [ -z "$exported" ]; then bad "no avp_rifs/Custom/$name.RIF in the export tree"; continue; fi

	if [ "$rooms" = 0 ]; then
		cmpout=$("$same" "$(cygpath -w "$mine")" "$(cygpath -w "$exported")" 2>&1); code=$?
		[ "$code" = 0 ] && ok "the exported level is the plugin's level: $(printf '%s\n' "$cmpout" | head -1)" ||
			bad "the exported level isn't the plugin's (verify_level_same exit $code): $(printf '%s\n' "$cmpout" | head -6 | tr '\n' ' ' | cut -c1-300)"
	else
		# SEVERAL ROOMS: AutoLink and the plot change the level, so the export is held to the SAVED level, and the saved level to the plugin's but for
		# the chunks those two write (ROOMS_CHANGE, below). WHICH SAVE (Drake's question, 11-29): <name>-edited.rif is the one file the editor's saves
		# write (SaveTheCopy), and it saves at inteng's own points too (editor_main.cpp's SaveAtIntengsPoint: the end of AutoLink, every mode's Exit).
		# In steps-rooms.txt it is written at AutoLink's end ("Saved a copy: <name>-edited.rif"), at Module Linking's Exit, by save-copy after the plot
		# (the harness copies that one on to <name>-edited-stage1.rif), and last by the Waypoint mode's Exit before Export map: the file read here
		# holds the links and the plot
		saved="$docs/AVP_OpenInteng/edited/$name-edited.rif"

		if [ ! -s "$saved" ]; then bad "no saved level at $saved"; continue; fi

		cmpout=$("$same" "$(cygpath -w "$saved")" "$(cygpath -w "$exported")" 2>&1); code=$?
		[ "$code" = 0 ] && ok "the exported level is the level as saved after AutoLink and the plot: $(printf '%s\n' "$cmpout" | head -1)" ||
			bad "the exported level isn't the saved one (verify_level_same exit $code): $(printf '%s\n' "$cmpout" | head -6 | tr '\n' ' ' | cut -c1-300)"

		cmpout=$("$same" "$(cygpath -w "$mine")" "$(cygpath -w "$saved")" "${ROOMS_CHANGE[@]}" 2>&1); code=$?
		[ "$code" = 0 ] && ok "the saved level is the plugin's but for AutoLink's and the plot's chunks (${ROOMS_CHANGE[*]}): $(printf '%s\n' "$cmpout" | head -1)" ||
			bad "the saved level differs from the plugin's beyond AutoLink's and the plot's chunks (verify_level_same exit $code): $(printf '%s\n' "$cmpout" | head -21 | tr '\n' ' ' | cut -c1-1400)"
	fi

	if [ ! -s "$readme" ]; then
		bad "no README-$name.txt in the export tree"
	elif grep -qE '[A-Za-z]:\\|\\Users\\' "$readme"; then
		bad "README-$name.txt holds a whole path (it travels with the map to every player)"
	else
		ok "README-$name.txt is there, with no whole path"
	fi

	# 5. KEPT for the game's half, afresh
	real_inside "$keep/$name"; rm -rf "$keep/$name"; mkdir -p "$keep/$name"
	printf '%s\n' "$kind" > "$keep/$name.kind"   # beside the tree, never in it (the tree is pasted into a game folder)
	cp -r "$tree_out/." "$keep/$name/" && ok "the export tree kept for the game's half: $keep/$name ($(cd "$keep/$name" && find . -type f | wc -l) files)" ||
		bad "the export tree couldn't be kept in $keep/$name"
done <<< "$maps"

[ "$n" -gt 0 ] || bad "no map named (PLUGIN_MAPS empty)"
[ $fail = 0 ] && { echo "acceptance-plugin-map: all $n passed"; exit 0; }
echo "acceptance-plugin-map: FAILED"; exit 1
