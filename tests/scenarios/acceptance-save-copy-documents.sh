#!/usr/bin/env bash
# acceptance-save-copy-documents.sh <editor exe>: Melanikus 2026-11-16 ~11:2x (through Bishop): OpenInteng is installed in the game's own Tools folder, as inteng was (<AvP>\Tools\), so the
# program's folder is inside the game's; Save a copy writes to <Documents>\AVP_OpenInteng\edited\ and never inside the game's folder (save_copy.h). This run puts the editor in a FAKE game
# folder's Tools folder (the exe, its DLLs and its ini with DataFolder = the fake game folder, whose name has a space as "Aliens versus Predator Classic" has), opens Invasion from that
# folder's avp_rifs as a double click does, and does Save a copy (the harness's save-copy: File > Save a copy) with a TEST Documents folder (-documents, taken only by a hidden -picture
# run, so a test never writes into the user's own Documents). PASS: the copy is <test Documents>\AVP_OpenInteng\edited\Invasion-edited.rif, the game's loader took it (the editor checks
# every copy with it before it is put in place), and no .rif and no "edited" folder was made anywhere in the fake game folder, but the editor's own working copies named in
# ALLOWED below, each with its reason; and the opened level itself is exactly as it was.
# EXACT, BY NAME (Dietrich 2026-11-27, alpha.8's round RED, settled with Vasquez): the check was by write time alone (find -newer), and CopyFile keeps the source's time,
# so the open's own copy (avp_rifs\OpenedByEditor\Invasion.rif, made at every open since 11-14) was never seen. Now every .rif and "edited" in the fake game folder is
# listed by name before and after the run, with any one written after the marker, and the editor's OpenedByEditor folder is taken away first, as a fresh install has none.
# The harness: $DRIVE, else AvP-builds-excluded\bishop-harness-out\drive_scenario.exe. Written 2026-11-16 by Melanikus (Dietrich).
set -u
exe="${1:?editor exe}"
X=/c/Users/Melanikus/source/AvP-builds-excluded
drive="${DRIVE:-$X/bishop-harness-out/drive_scenario.exe}"
here=$(dirname "$exe")
work="$X/dietrich-harness-out/save-copy-documents"
game="$work/fake game"
docs="$work/test documents"
[ -f "$drive" ] || { echo "FAIL: no harness at $drive"; exit 1; }
data=$(grep -m1 '^DataFolder=' "$here/AVP_OpenInteng.ini" | sed 's/^DataFolder=//; s/\r$//')
[ -n "$data" ] || { echo "FAIL: no DataFolder= in $here/AVP_OpenInteng.ini"; exit 1; }
src=$(cygpath -u "$data")

# The fake game folder: the game's data without its levels, and Invasion (made once and kept: about 65 MB)
if [ ! -f "$game/avp_rifs/Invasion.RIF" ]; then
	mkdir -p "$game/avp_rifs"
	for p in "$src"/*; do [ "$(basename "$p")" = avp_rifs ] || cp -r "$p" "$game/"; done
	cp "$src/avp_rifs/Invasion.RIF" "$game/avp_rifs/" || { echo "FAIL: no Invasion.RIF in $src/avp_rifs"; exit 1; }
fi

# The program in the fake game's Tools folder, as it is installed now
rm -rf "$game/Tools" "$docs" "$work/record"
mkdir -p "$game/Tools" "$docs" "$work/record"
cp "$exe" "$here"/*.dll "$game/Tools/" || { echo "FAIL: the program and its DLLs could not be copied"; exit 1; }
gw=$(cygpath -w "$game")
gwe=$(printf '%s' "$gw" | sed 's/\\/\\\\/g')
grep -v -e '^CameraSpeed=' -e '^KeyLayout=' "$here/AVP_OpenInteng.ini" | sed "s|^DataFolder=.*|DataFolder=$gwe|; s|^Level=.*|Level=Invasion|" > "$game/Tools/AVP_OpenInteng.ini"
grep -q "^DataFolder=$gwe\$" "$game/Tools/AVP_OpenInteng.ini" || { echo "FAIL: the ini's DataFolder is not the fake game folder"; cat "$game/Tools/AVP_OpenInteng.ini"; exit 1; }

# Each run as from a fresh install: none of the editor's own copies in the TEST's fake game folder (its avp_rifs\OpenedByEditor; never a real game folder)
rm -rf "${game:?}/avp_rifs/OpenedByEditor"

# Every .rif and every "edited" in the fake game folder, by its path inside it, one a line, sorted
listed() {
	(cd "$game" && find . \( -iname '*.rif' -o -iname 'edited' \) -print | sed 's|^\./||' | LC_ALL=C sort)
}

listed > "$work/before.txt"
marker="$work/marker"; : > "$marker"; sleep 1
dw=$(cygpath -w "$docs")
scenario="$work/save-copy-documents.txt"
printf '%s\n' "# written by acceptance-save-copy-documents.sh" "start-args \"$gw\\avp_rifs\\Invasion.RIF\" -documents \"$dw\"" "pictures off" "state" "save-copy" > "$scenario"
out=$("$drive" "$(cygpath -w "$game/Tools/AVP_OpenInteng.exe")" "$(cygpath -w "$work/record")" "$(cygpath -w "$scenario")" 2>&1); code=$?
echo "$out" | tail -12

want="$dw\\AVP_OpenInteng\\edited\\Invasion-edited.rif"
fail=0
echo "$out" | grep -q "^  FAILED" && { echo "FAIL: the run had a failed step"; fail=1; }
# the harness keeps each save under a stage name beside it (Invasion-edited-stage1.rif) and says that name; the copy itself is checked just below
echo "$out" | grep -qF -- "save-copy -> $dw\\AVP_OpenInteng\\edited\\Invasion-edited" || { printf 'FAIL: the copy was not saved in %s\n' "$dw\\AVP_OpenInteng\\edited"; fail=1; }
[ -s "$docs/AVP_OpenInteng/edited/Invasion-edited.rif" ] || { echo "FAIL: no copy at $docs/AVP_OpenInteng/edited/Invasion-edited.rif"; fail=1; }
# WRITTEN INSIDE THE FAKE GAME FOLDER: each .rif or "edited" there now that wasn't before, and each one written after the marker (a file changed in place keeps its name)
listed > "$work/after.txt"
made=$( { LC_ALL=C comm -13 "$work/before.txt" "$work/after.txt"; (cd "$game" && find . -newer "$marker" \( -iname '*.rif' -o -iname 'edited' \) -print | sed 's|^\./||'); } | LC_ALL=C sort -u)

# ALLOWED: the editor's own working copies, which the game's loader needs because it opens a level only by a name under avp_rifs. They sit in OpenedByEditor, the folder
# of the editor's own where only the editor puts files (open_with.h), and are never the level the user opened nor a save of it. One path a line, as listed() gives it:
# - avp_rifs/OpenedByEditor/Invasion.rif: the open's copy of the level, its bytes as they are (open_with.cpp:217, Drake 11-14), checked byte for byte below;
# - avp_rifs/OpenedByEditor/View/Invasion.rif: the view's own copy, every placed object in every game (level_save.h LevelSave_ViewEveryObjectCopy, Vasquez's 4e9ec3f2 for
#   alpha.8, the owner's "Every object, always"), written at the open when the level holds an object the Medium view leaves out (Invasion holds two).
# Each may be written; neither must be (a build before 4e9ec3f2 writes no View copy).
ALLOWED="avp_rifs/OpenedByEditor/Invasion.rif
avp_rifs/OpenedByEditor/View/Invasion.rif"

while IFS= read -r m; do
	[ -n "$m" ] || continue
	printf '%s\n' "$ALLOWED" | grep -qxF -- "$m" && continue
	echo "FAIL: written inside the fake game folder: $m"
	fail=1
done <<< "$made"

# The opened level itself, byte for byte the data folder's; and the open's copy, when it was made, byte for byte the opened level
cmp -s "$game/avp_rifs/Invasion.RIF" "$src/avp_rifs/Invasion.RIF" || { echo "FAIL: the opened level, avp_rifs/Invasion.RIF, isn't the data folder's any more"; fail=1; }

if [ -f "$game/avp_rifs/OpenedByEditor/Invasion.rif" ] && ! cmp -s "$game/avp_rifs/OpenedByEditor/Invasion.rif" "$game/avp_rifs/Invasion.RIF"; then
	echo "FAIL: the open's copy, avp_rifs/OpenedByEditor/Invasion.rif, isn't the opened level's bytes"
	fail=1
fi
[ "$code" = 0 ] || { echo "FAIL: the harness ended with $code"; fail=1; }
[ "$fail" = 0 ] || exit 1
echo "PASS: the program in <game>\\Tools saved its copy to $want; inside the game folder only the editor's own copies ($(echo ${made:-none})), the opened level as it was"
