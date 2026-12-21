#!/usr/bin/env bash
# ffmpeg-grain-check.sh: FILM GRAIN IS NEVER APPLIED, shown on the clip with a film-grain SEI. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/ffmpeg-grain-check.sh <grain_probe> <video_ffmpeg_clip_run> <folder holding control-clip.mp4 and film-grain-sei.mp4>
#
# The two clips are made by tests/ffmpeg-hostile/make-hostile-mp4.js: the control is the clip as it is, film-grain-sei.mp4 is the same clip with one valid film-grain SEI (H.264 payload type 19) in
# front of its first picture. tests/ffmpeg-hostile/grain_probe.c decodes the first picture of a clip (from the standard input) with the grain asked for as side data ("on", the editor's way) or not asked for
# ("off": the decoder applies the grain itself) and prints a hash of the picture and whether the frame carries the grain parameters. THE ROWS (all must hold, and each says which):
#   1. on, control            no grain parameters on the frame (the control has no SEI)
#   2. off, control = on, control    asking for the grain changes nothing for a clip with no SEI (the control of the control)
#   3. on, SEI clip = on, control    THE ROW: with the grain asked for as side data the first picture of the SEI clip is the control's picture: the grain was not applied
#   4. on, SEI clip carries the parameters   the decoder kept the SEI's values as side data (it read the SEI: the clip is not just a clip the decoder ignores)
#   5. off, SEI clip != off, control    THE POSITIVE CONTROL: not asked, the decoder DOES apply it and the picture differs: the SEI is one the decoder acts on, so row 3 cannot pass for nothing
#   6. the editor's own decoder (video_ffmpeg_clip_run --ppm 0): the first picture of the SEI clip is byte for byte the control's
# Exit 0 when all hold, 1 when one does not (each failing row is said, with the hashes), 2 for a misuse.
set -uo pipefail
[ $# -eq 3 ] || { echo "usage: bash tools/ffmpeg-grain-check.sh <grain_probe> <video_ffmpeg_clip_run> <folder>" >&2; exit 2; }
probe=$1; runner=$2; folder=$3
[ -x "$probe" ] && [ -x "$runner" ] && [ -f "$folder/control-clip.mp4" ] && [ -f "$folder/film-grain-sei.mp4" ] || { echo "ffmpeg-grain-check: the probe, the clip runner and both clips must be there" >&2; exit 2; }
failed=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; failed=$((failed + 1)); }

# one probe run: sets hash and side from the line it printed
run_probe() {   # <on|off> <clip>
	local line
	line=$("$probe" "$1" < "$2" 2>&1) || { hash=""; side=""; bad "the probe ($1, $(basename "$2")) did not make a picture: ${line:0:200}"; return 1; }
	hash=$(printf '%s\n' "$line" | sed -n 's/^picture .* hash \([0-9a-f]\{16\}\) grain_side_data \([01]\)$/\1/p')
	side=$(printf '%s\n' "$line" | sed -n 's/^picture .* hash \([0-9a-f]\{16\}\) grain_side_data \([01]\)$/\2/p')
	[ -n "$hash" ] && [ -n "$side" ] || { bad "the probe ($1, $(basename "$2")) said something this check does not read: ${line:0:200}"; return 1; }
	return 0
}

hash=""; side=""
run_probe on "$folder/control-clip.mp4" && { cOn=$hash; cOnSide=$side; } || { cOn=""; cOnSide=""; }
run_probe off "$folder/control-clip.mp4" && { cOff=$hash; } || { cOff=""; }
run_probe on "$folder/film-grain-sei.mp4" && { sOn=$hash; sOnSide=$side; } || { sOn=""; sOnSide=""; }
run_probe off "$folder/film-grain-sei.mp4" && { sOff=$hash; sOffSide=$side; } || { sOff=""; sOffSide=""; }

[ -n "$cOn" ] && [ "$cOnSide" = 0 ] && ok "1. the control has no grain parameters on its frame" || bad "1. the control's frame should carry no grain parameters (side data '$cOnSide')"
[ -n "$cOn" ] && [ "$cOn" = "$cOff" ] && ok "2. asking for the grain as side data changes nothing for a clip with no SEI" || bad "2. the control's picture differs between on ($cOn) and off ($cOff)"
[ -n "$sOn" ] && [ "$sOn" = "$cOn" ] && ok "3. with the grain asked for as side data, the SEI clip's first picture is the control's: the grain was not applied" || bad "3. the SEI clip's first picture (on) is not the control's: $sOn against $cOn: THE GRAIN WAS APPLIED"
[ "$sOnSide" = 1 ] && ok "4. the decoder kept the SEI's values as side data (it read the SEI)" || bad "4. the SEI clip's frame carries no grain parameters (side data '$sOnSide'): the decoder did not read the SEI, so row 3 proves nothing"
[ -n "$sOff" ] && [ -n "$cOff" ] && [ "$sOff" != "$cOff" ] && ok "5. POSITIVE CONTROL: not asked for, the decoder applies the grain and the picture differs ($sOff against $cOff)" || bad "5. POSITIVE CONTROL: with the grain not asked for, the SEI clip's picture is the control's ($sOff): this SEI is not one the decoder applies, so row 3 proves nothing"
[ "${sOffSide:-}" != 1 ] || bad "5b. with the grain not asked for, the frame still carries the parameters: the decoder is not applying it itself"

# row 6: the editor's decoder, first picture of each clip as a picture (P6 on the standard output)
t=$(mktemp -d); trap 'rm -r -- "$t"' EXIT
if "$runner" "$folder/control-clip.mp4" --ppm 0 > "$t/control.ppm" 2> "$t/control.err" && "$runner" "$folder/film-grain-sei.mp4" --ppm 0 > "$t/sei.ppm" 2> "$t/sei.err"; then
	if [ -s "$t/control.ppm" ] && cmp -s "$t/control.ppm" "$t/sei.ppm"; then ok "6. the editor's decoder gives the SEI clip's first picture byte for byte as the control's"; else bad "6. the editor's decoder gives a different first picture for the SEI clip"; fi
else
	bad "6. the editor's decoder did not make a picture of both clips: $(head -c 200 "$t/control.err" "$t/sei.err" 2>/dev/null | tr '\n' ' ')"
fi

if [ "$failed" -ne 0 ]; then echo "ffmpeg-grain-check: $failed FAILED" >&2; exit 1; fi
echo "ffmpeg-grain-check: all rows hold"
