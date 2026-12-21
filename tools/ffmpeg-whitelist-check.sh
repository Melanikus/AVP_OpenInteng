#!/usr/bin/env bash
# ffmpeg-whitelist-check.sh: THE WHITELISTS HOLD IN THE PROBE, measured on the system's FFmpeg. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/ffmpeg-whitelist-check.sh <whitelist_probe> <folder of the hostile files made by tests/ffmpeg-hostile/make-hostile-mp4.js>
#
# tests/ffmpeg-hostile/whitelist_probe.c opens a file the way the editor's library does and counts the lines FFmpeg says when its codec or format whitelist refuses something. THE ROWS (all must hold):
#   1. control-clip           no refusal in either mode, and it opens: our own codecs (H.264, AAC) are never refused, so the rows below cannot pass because the whitelist refuses everything
#   2. lock-video-*           a picture stream whose sample entry names another codec (MPEG-4, VP9, HEVC, Motion JPEG): with the whitelist given to each stream's probe ("perstream") FFmpeg refuses its decoder at least once
#   3. probe-second-video-*   a second picture stream of another codec beside the H.264 one: refused in the probe the same way
#   4. swap-audio-*           a sound stream of another codec (MP3, ALAC, AC-3): refused in the probe the same way. It also holds when FFmpeg did not take the swap at all (every codec it names is h264 or aac: no other
#                             decoder was asked for, so there was nothing to refuse); the row says which of the two it was, and the pictures' rows never hold that way
#   5. lock-container-*       another demuxer's file under an .mp4 name (Matroska, FLV, MPEG-TS, GIF): not opened at all (the format whitelist)
# The same files are also opened with the whitelist given to the format only ("formatonly"), the way the library did until the per-stream option was added: NOT a row. What it says is printed, as a hint
# for whoever reads the log: when it is 0 refusals, the format's whitelist does not reach the probe's decoders on this FFmpeg and the per-stream option is the only thing that holds the lock.
# Exit 0 when every row holds, 1 when one does not (each failing row is said), 2 for a misuse.
set -uo pipefail
[ $# -eq 2 ] || { echo "usage: bash tools/ffmpeg-whitelist-check.sh <whitelist_probe> <folder>" >&2; exit 2; }
probe=$1; folder=$2
[ -x "$probe" ] && [ -d "$folder" ] || { echo "ffmpeg-whitelist-check: the probe and the folder must be there" >&2; exit 2; }
failed=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; failed=$((failed + 1)); }
seen=0

# run <mode> <file>: sets line, opened, refusals, codecs; false when the probe did not print a line this check reads
run() {
	line=$("$probe" "$1" < "$2" 2>&1) || { opened=""; refusals=""; codecs=""; return 1; }
	codecs=$(printf '%s\n' "$line" | sed -n 's/^probe [a-z]* opened [01] streams [0-9]* refusals [0-9]* codecs \(.*\)$/\1/p')
	opened=$(printf '%s\n' "$line" | sed -n 's/^probe [a-z]* opened \([01]\) streams [0-9]* refusals \([0-9]*\) codecs .*$/\1/p')
	refusals=$(printf '%s\n' "$line" | sed -n 's/^probe [a-z]* opened \([01]\) streams [0-9]* refusals \([0-9]*\) codecs .*$/\2/p')
	[ -n "$opened" ] && [ -n "$refusals" ]
}

control=$folder/control-clip.mp4
[ -f "$control" ] || { echo "ffmpeg-whitelist-check: no control-clip.mp4 in $folder" >&2; exit 2; }
for mode in formatonly perstream; do
	if run "$mode" "$control" && [ "$opened" = 1 ] && [ "$refusals" = 0 ]; then ok "1. control-clip ($mode): opens, and the whitelist refuses nothing of it"
	else bad "1. control-clip ($mode): wanted opened 1 and refusals 0, got '${line:0:200}'"; fi
done

for file in "$folder"/lock-video-*.mp4 "$folder"/probe-second-video-*.mp4 "$folder"/swap-audio-*.mp4; do
	[ -f "$file" ] || continue
	name=$(basename "$file"); seen=$((seen + 1))
	if run perstream "$file" && [ "$opened" = 1 ] && [ "$refusals" -ge 1 ]; then ok "$name (perstream): the probe's decoder open was refused by the whitelist ($refusals time(s))"
	elif [[ "$name" == swap-audio-* ]] && [ "$opened" = 1 ] && [ "$refusals" = 0 ] && [ -n "$codecs" ] && [ -z "$(printf '%s' "$codecs" | tr ',' '\n' | grep -vx -e h264 -e aac)" ]; then ok "$name (perstream): FFmpeg did not take the swap (it names only $codecs), so no other decoder was asked for: nothing to refuse"
	else bad "$name (perstream): wanted opened 1 and at least one refusal, got '${line:0:200}': THE WHITELIST DID NOT STOP THE PROBE'S DECODER"; fi
	if run formatonly "$file"; then
		if [ "$refusals" -ge 1 ]; then echo "note: $name (formatonly): $refusals refusal(s): the format's whitelist reaches the probe on this FFmpeg"
		else echo "note: $name (formatonly): 0 refusals: the format's whitelist does NOT reach the probe's decoders here; the per-stream option is what holds the lock"; fi
	else echo "note: $name (formatonly): the probe said '${line:0:200}'"; fi
done

for file in "$folder"/lock-container-*.mp4; do
	[ -f "$file" ] || continue
	name=$(basename "$file"); seen=$((seen + 1))
	if run perstream "$file" && [ "$opened" = 0 ]; then ok "$name: not opened (the format whitelist refuses it)"
	else bad "$name: wanted opened 0, got '${line:0:200}': ANOTHER DEMUXER OPENED A FILE UNDER AN .mp4 NAME"; fi
done

[ "$seen" -ge 1 ] || bad "no hostile file of the lock rows was in $folder: the rows prove nothing"
if [ "$failed" -ne 0 ]; then echo "ffmpeg-whitelist-check: $failed FAILED" >&2; exit 1; fi
echo "ffmpeg-whitelist-check: all rows hold ($seen files)"
