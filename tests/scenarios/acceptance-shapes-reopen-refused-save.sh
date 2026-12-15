#!/usr/bin/env bash
# acceptance-shapes-reopen-refused-save.sh <editor exe>: THE SHAPES SEARCH'S REOPEN AFTER A REFUSED SAVE KEEPS THE EDIT (red first, 2026-12-12; a regression
# scene, to land after the fix that asks the editor's own "changed since its last save").
# The bug, in every release from alpha.6 to alpha.13: after the first search for object shapes wrote any, the editor opens the level again so they are drawn
# (editor_main.cpp ShapesReopenTheLevel), only when it has no changes not saved. It asked the level's own record of its edits (AllStockMaps_ChangesNotSaved:
# HasChanges). A save writes the level to "<file>.saving" first, and that write clears the record; when the save is then refused (the copy didn't load back,
# the file changed on disk meanwhile, or the replace failed), the record says "nothing unsaved" while the edit is in no file. So a refused save during the
# search, and the search's end opened the level again from its file over the edit. The fix asks LevelChangedSinceSave too (the answer every Exit asks).
# THE RUN, hidden, in shard 1's stock run folder (run-shards' step 6), on Genshd1 opened by name from the shard's data copy:
#   - the ini gets ShapesInTests=1, as a scenario's "#ini ShapesInTests=1" does, so the FOUND form opens at the start (no list of maps searched yet);
#   - a hidden run's Save writes a stand-in, <the editor's folder>\AVP_OpenInteng\edited\Genshd1-edited.rif (save_copy.h). This script makes it first, as a
#     copy of the level, and HOLDS it open from before the editor starts: read access, others may read only (PowerShell's own FileStream, no other program).
#     The editor reads it as before (its reads ask for read access and let others read), but no one can rename or delete it, so the replace fails AFTER the
#     level was written to its temporary file: the refusal this bug needs. A rename of it is tried first, and must fail;
#   - THE SEARCH MADE LONGER. It takes one map a frame (shapes_start_screen.cpp ShapesStartScreen_Frame), and the first run of this scene (2026-12-12,
#     06f199d4.exe) showed the shard's 234 maps all taken about 13 maps before the save, so the order this bug needs was not had. So this script puts
#     kPads copies of one small stock map (avp_rifs\SentinelMissile.rif, 3716 bytes) in the data copy's avp_rifs\Custom, a folder the search lists after
#     avp_rifs (shapes_start.cpp kMapFolders). Each copy costs the search one frame and changes nothing it writes: the map itself is met first, in avp_rifs,
#     and a copy of a map met before is passed over (shapes_trigger.cpp Take). 2000 frames are over half a minute at 60 frames a second, and the steps from
#     Yes to the save take a few seconds. The copies, and the Custom folder when this script made it, are taken away on every way out;
#   - the steps (shapes-reopen-refused-save/steps.txt): Yes on the form, an edit (bypass's shape rescaled to 2), Mode > Save refused as "the level file could
#     not be replaced" while the search still runs, then the search's end. levelchanged (the state line's LevelChangedSinceSave) must still read 1.
# RED on exe-cache/06f199d4.exe (the editor at 492577fb): the reopen opens the level again, and levelchanged reads 0. GREEN on the fix's exe.
# A run where the save is refused for another reason, or after the search ended, FAILS at that step: it proves nothing either way.
# THE HOLD NEVER OUTLIVES THIS SCRIPT (a held stand-in left behind would make the next scene's save of Genshd1 refuse, and read like a real red): every way
# out stops it, and the last check is that the stand-in can be renamed again. Then what the run made is taken away: the stand-in and its files, and the data
# copy's shape_rifs when it wasn't there before.
# RUN IT THROUGH run-shards: its exe is then shard 1's, beside that shard's harness, and the data folder is that shard's own copy.
set -u
exe="${1:?editor exe}"
X=/c/Users/Melanikus/source/AvP-builds-excluded
tree=$(cd "$(dirname "$0")/../.." && pwd)
run=$(cd "$(dirname "$exe")" && pwd)
harness="${HARNESS:-$(dirname "$(dirname "$(dirname "$exe")")")/drive_scenario.exe}"   # run-shards puts the shard's harness three folders above the exe
shard=$(dirname "$harness")
work="$shard/shapes-reopen-refused-save"
ini="$run/AVP_OpenInteng.ini"
steps="$tree/tests/scenarios/shapes-reopen-refused-save/steps.txt"
fail=0
ok() { echo "  ok  $*"; }
bad() { echo "  FAILED  $*"; fail=1; }

# EVERY FOLDER THIS SCRIPT MAKES OR DELETES IS INSIDE AvP-builds-excluded FOR REAL (acceptance-first-launch.sh's rule: no "..", no backslash, and each
# folder's real place, links followed, under the real AvP-builds-excluded)
realX=$(cd "$X" && pwd -P) || { echo "FAIL: AvP-builds-excluded is not there: $X"; exit 1; }
real_inside() {
	local at=$1 real
	case "$1" in *..*|*\\*) echo "FAIL: $1 has a \"..\" or a backslash in it: nothing made or deleted"; exit 1 ;; esac
	while [ ! -e "$at" ] && [ "$at" != "/" ] && [ "$at" != "." ]; do at=$(dirname "$at"); done
	real=$(cd "$at" 2>/dev/null && pwd -P)
	case "$real" in
		"$realX"/*) return 0 ;;
		"$realX") [ "$at" != "$1" ] && return 0 ;;
	esac
	echo "FAIL: $1 is not inside AvP-builds-excluded once its links are followed (it is under ${real:-nowhere}): nothing made or deleted"; exit 1
}
[ -f "$exe" ] || { echo "FAIL: no editor at $exe"; exit 1; }
[ -f "$harness" ] || { echo "FAIL: no drive_scenario at $harness (HARNESS=<its path> to name one)"; exit 1; }
[ -f "$ini" ] || { echo "FAIL: no AVP_OpenInteng.ini beside the editor: $ini"; exit 1; }
[ -f "$steps" ] || { echo "FAIL: no steps file at $steps"; exit 1; }
real_inside "$run"; real_inside "$work"

# THE DATA FOLDER: the one the ini's DataFolder= names, and it must be this shard's own copy (as run-shards checks for every scenario)
data=$(grep -i -m1 '^DataFolder=' "$ini" | sed 's/^[^=]*=//' | tr -d '\r')
[ -n "$data" ] || { echo "FAIL: the ini names no DataFolder: $ini"; exit 1; }
data=$(cygpath -u "$data")
case "$(cd "$data" 2>/dev/null && pwd -P)" in "$(cd "$shard" && pwd -P)"/*) ;; *) echo "FAIL: the data folder is not this shard's own copy: $data"; exit 1 ;; esac
real_inside "$data"
level=$(ls "$data/avp_rifs" 2>/dev/null | grep -i -m1 '^genshd1\.rif$')
[ -n "$level" ] || { echo "FAIL: no Genshd1.RIF in $data/avp_rifs"; exit 1; }
grep -qi '^\[ShapesScanned\]' "$ini" && { echo "FAIL: the ini already holds a list of maps searched, so no first search would run: $ini"; exit 1; }
hadshapes=no; [ -e "$data/shape_rifs" ] && hadshapes=yes
padfrom=$(ls "$data/avp_rifs" 2>/dev/null | grep -i -m1 '^sentinelmissile\.rif$')
[ -n "$padfrom" ] || { echo "FAIL: no SentinelMissile.rif in $data/avp_rifs to make the search longer with"; exit 1; }
custom="$data/avp_rifs/Custom"
real_inside "$custom"
[ -L "$custom" ] && { echo "FAIL: avp_rifs\\Custom is a link: $custom: nothing made or deleted"; exit 1; }
hadcustom=no; [ -e "$custom" ] && hadcustom=yes
kPads=2000
padded=no
# the copies, named so that no map of the data's own can be one of them, taken away (and Custom with them when this script made it); safe to call twice
unpad() {
	[ "$padded" = yes ] || return 0
	padded=no
	rm -f "$custom"/zz-search-longer-*.rif
	[ "$hadcustom" = no ] && rmdir "$custom" 2>/dev/null
	return 0
}

# the ini: ShapesInTests=1, the file's own line winning (run-shards' way for "#ini" keys); no camera file of an earlier run
grep -v -i '^ShapesInTests=' "$ini" > "$ini.new" && echo "ShapesInTests=1" >> "$ini.new" && mv "$ini.new" "$ini" || { echo "FAIL: the ini could not be written: $ini"; exit 1; }
real_inside "$run/camera"; rm -rf "$run/camera"

# the work folder (the steps, the logs, the holder's two flag files) and the stand-in, made afresh
rm -rf "$work"; mkdir -p "$work"
standin="$run/AVP_OpenInteng/edited/Genshd1-edited.rif"
# its FOLDER is checked (real_inside follows folders, by going into them: a file already at the stand-in's name, as an earlier hidden run's save leaves
# it, reads as "under nowhere"), and the name itself must not be a link (rm -f below takes the link away, never what it points to, but none is expected)
real_inside "$(dirname "$standin")"
[ -L "$standin" ] && { echo "FAIL: the stand-in's name is a link: $standin: nothing made or deleted"; exit 1; }
mkdir -p "$(dirname "$standin")"
rm -f "$standin" "$standin.try" "$standin.bak" "$standin.saving" "$standin.bak.saving"
cp "$data/avp_rifs/$level" "$standin" || { echo "FAIL: the stand-in could not be made: $standin"; exit 1; }
sed -e "s|{data}|$(cygpath -m "$data")|g" "$steps" > "$work/steps.txt"

# THE HOLD: PowerShell's own FileStream, read access, others may read only. It makes the "held" file once it holds, and lets go when the "stop" file is
# there, or when its own clock has run hold_for seconds, whichever comes first. The paths go to it in its environment, never inside its command.
# HOW LONG, AND WHY IT IS ENOUGH: 960 s (16 minutes). The hold is needed until the Save step's replace, which is inside the drive, and the drive is cut at
# 900 s by its own timeout. Before the drive, this script waits at most 15 s for the "held" file, then tries one rename and one compare. So the hold outlasts
# the whole drive in every run: no run passes or fails because the hold ended early.
# HOW IT IS STOPPED, on every way out (finish below, and the EXIT trap, which bash runs too when a TERM, INT or HUP ends this script): the "stop" file
# first; if the holder still runs 10 s later, it is killed by the pid kept when it was started, and only while bash's own list of its running jobs still
# holds that pid, so no other process is ever touched. Only an end no script can see (a kill -9 of this script, the PC stopping) leaves the hold to its
# own clock: then it lets go at most 16 minutes after it began.
hold_for=960
held="$work/held.flag"; stop="$work/stop.flag"; hpid=
holder_runs() { [ -n "$hpid" ] && jobs -rp | grep -qx "$hpid"; }
stop_holder() {
	[ -n "$hpid" ] || return 0
	touch "$stop" 2>/dev/null
	local i
	for i in $(seq 100); do holder_runs || return 0; sleep 0.1; done
	echo "  NOTE  the holder (pid $hpid) had not let go 10 s after it was asked: killed"
	kill "$hpid" 2>/dev/null
	for i in $(seq 50); do holder_runs || return 0; sleep 0.1; done
}
trap 'stop_holder; unpad' EXIT

# THE END, on every way out once the holder was started: the holder stopped and gone, the stand-in renamed (so nothing holds it any more) and deleted,
# then what the run made taken away, and the verdict
finish() {
	stop_holder
	holder_runs && bad "the holder (pid $hpid) still runs after it was asked to stop and killed"
	if [ ! -e "$standin" ]; then
		bad "the stand-in is not there to rename: $standin"
	elif node -e "const fs=require('fs');fs.renameSync(process.argv[1],process.argv[1]+'.try');fs.unlinkSync(process.argv[1]+'.try')" "$(cygpath -w "$standin")" 2> "$work/rename.log"; then
		ok "the stand-in can be renamed again: nothing holds it any more (renamed, then deleted)"
	else
		bad "the stand-in still can't be renamed, so something still holds it: $(head -c 300 "$work/rename.log")"
	fi
	rm -f "$standin" "$standin.try" "$standin.bak" "$standin.saving" "$standin.bak.saving"
	unpad
	ls "$custom"/zz-search-longer-*.rif > /dev/null 2>&1 && bad "copies that made the search longer are still in $custom"
	if [ "$hadshapes" = no ] && [ -e "$data/shape_rifs" ]; then real_inside "$data/shape_rifs"; rm -rf "$data/shape_rifs"; fi
	[ $fail = 0 ] && { echo "acceptance-shapes-reopen-refused-save: all passed"; exit 0; }
	echo "acceptance-shapes-reopen-refused-save: FAILED"; exit 1
}

H=$(cygpath -w "$standin") F=$(cygpath -w "$held") S=$(cygpath -w "$stop") T=$hold_for powershell -NoProfile -NonInteractive -Command \
	'$f = [IO.File]::Open($env:H, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::Read); try { [IO.File]::WriteAllText($env:F, "held"); $end = [DateTime]::UtcNow.AddSeconds([int]$env:T); while (-not (Test-Path -LiteralPath $env:S) -and [DateTime]::UtcNow -lt $end) { Start-Sleep -Milliseconds 200 } } finally { $f.Close(); Remove-Item -LiteralPath $env:F -ErrorAction SilentlyContinue }' \
	< /dev/null > "$work/holder.log" 2>&1 &
hpid=$!
for i in $(seq 150); do [ -f "$held" ] && break; sleep 0.1; done
[ -f "$held" ] || { bad "the stand-in was not held within 15 s: $(cat "$work/holder.log" 2>/dev/null)"; finish; }
ok "the stand-in is held (read access, others may read only) by the holder, pid $hpid: $standin"

# THE HOLD'S CONTROL: a rename (what ReplaceFile needs: delete access) must fail now, and a read must still work
if node -e "const fs=require('fs');try{fs.renameSync(process.argv[1],process.argv[1]+'.try')}catch(e){console.log('    the rename was refused: '+e.code);process.exit(0)}fs.renameSync(process.argv[1]+'.try',process.argv[1]);process.exit(1)" "$(cygpath -w "$standin")"; then
	ok "the hold refuses a rename of the stand-in"
else
	bad "the hold does not refuse a rename of the stand-in, so the save's replace would not fail: nothing run"; finish
fi
cmp -s "$standin" "$data/avp_rifs/$level" && ok "the stand-in still reads, byte for byte the level" || { bad "the held stand-in can't be read as the level"; finish; }

# THE SEARCH MADE LONGER (see the top): kPads copies of SentinelMissile.rif in avp_rifs\Custom, made by one program, never written over
padded=yes
mkdir -p "$custom"
rm -f "$custom"/zz-search-longer-*.rif   # an earlier run's, killed before its end (the names are this script's own)
if node -e "const fs=require('fs'),p=require('path');const [from,dir,n]=[process.argv[1],process.argv[2],+process.argv[3]];for(let i=0;i<n;i++)fs.copyFileSync(from,p.join(dir,'zz-search-longer-'+String(i).padStart(4,'0')+'.rif'),fs.constants.COPYFILE_EXCL);console.log('    '+n+' copies of '+p.basename(from)+' made in '+dir)" "$(cygpath -w "$data/avp_rifs/$padfrom")" "$(cygpath -w "$custom")" "$kPads"; then
	ok "the search made longer: $kPads copies of $padfrom in avp_rifs\\Custom (each one frame of the search, nothing written)"
else
	bad "the copies that make the search longer couldn't be made in $custom"; finish
fi

# THE STEPS, hidden: the shard's harness drives the editor in its run folder, as run-shards runs a scenario (its record folder made first)
mkdir -p "$work/record"
echo "== the steps: $(grep -c '^[a-z]' "$work/steps.txt") of them, hidden, Genshd1 by name from $data"
out=$(cd "$run" && timeout 900 "$harness" "$(cygpath -w "$exe")" "$(cygpath -w "$work/record")" "$(cygpath -w "$work/steps.txt")" 2>&1); code=$?
printf '%s\n' "$out" > "$work/steps.log"
echo "$out" | grep -E '^  (ok|FAILED|NOTE|ALLOWED)  ' | cut -c1-220 | sed 's/^/  /'
if echo "$out" | grep -q "^All checks passed" && [ "$code" = 0 ]; then
	ok "every step passed: the save was refused during the search, and the level kept its edit through the search's end"
else
	bad "the steps failed (the harness ended with $code)"
	# run-shards deletes the shard at the end: so a red run's WHOLE harness output goes into this script's own output, which run-shards keeps
	echo "  ---- the harness's whole output:"
	printf '%s\n' "$out" | sed 's/^/  | /'
fi

# the held file itself: nothing was put in its place, and the refused save left no ".saving" of its own
cmp -s "$standin" "$data/avp_rifs/$level" && ok "the stand-in is byte for byte as it was made: nothing replaced it" || bad "the stand-in was changed while it was held"
[ -e "$standin.saving" ] && bad "the refused save left $standin.saving" || ok "the refused save left no .saving beside the stand-in"

finish
