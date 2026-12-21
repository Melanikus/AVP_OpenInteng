#!/usr/bin/env bash
# ffmpeg-hostile-run.sh: every file of a folder through Video mode's import with FFmpeg's decoder behind it, UNDER THE SANITIZERS, and a verdict for each. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
# Made 2026-12-21 from a runner that sorted the verdicts and had a planted-fault control: here the tool, the folders and the control are given on the command line, so it runs anywhere.
#
#   bash tools/ffmpeg-hostile-run.sh <video_ffmpeg_clip_run built with -fsanitize=address,undefined> <folder of video files> <reports folder> <the unbroken clip>
#
# Each file goes through the tool (the same four steps as the editor's Import: read, probe, clip, still), which opens no window, with a hard kill at FFH_TIMEOUT seconds (120: the slowest honest file, a 4096 x 4096 picture of 104 KB, takes 23 s on a developer machine, and the kill must sit far enough above it that a slow or busy runner never turns a pass into HUNG: the verdict must not depend on how fast the machine is). Each is sorted by what the run gave:
#   REFUSED   exit 1 and a FAILED line: the words of the first refusal are kept (what the user would read)
#   IMPORTED  exit 0: every step Done (a hostile file that imports is said as it is, never hidden: it is a lead, to look at)
#   ACCEPTED  a file named lock-* (a file one of the editor's locks must stop: another codec, another container) was IMPORTED: the lock did not hold. A lock-* file that is REFUSED is the right verdict
#   CRASH     AddressSanitizer reported, or a signal killed it
#   UB        UndefinedBehaviorSanitizer reported (it stops at the first)
#   LEAK      LeakSanitizer reported: memory not freed on that path
#   HUNG      the kill (exit 124 or 137)
#   OTHER     anything else (said with its exit)
# (the verdict is read from the report in the log, not from the exit: ASan and LSan share one exit code)
# THE POSITIVE CONTROL, the unbroken clip, is run first and must be IMPORTED, or the whole run FAILS: a runner that refuses everything proves nothing.
# EXIT: 0 only when the control is IMPORTED and no file is ACCEPTED, CRASH, UB, LEAK, HUNG or OTHER; else 1; 2 for a misuse. The reports are kept in <reports>: results.tsv, summary.txt, one log a file.
# FFH_TOOL_IS_PLAIN=1 is for tools/ffmpeg-hostile-run-test.sh only (its stand-in tool is not a sanitizer build).
set -uo pipefail
[ $# -eq 4 ] || { echo "usage: bash tools/ffmpeg-hostile-run.sh <clip-run tool, sanitizer build> <folder of video files> <reports folder> <the unbroken clip>" >&2; exit 2; }
TOOL=$1; FOLDER=$2; R=$3; CONTROL=$4
nap=${FFH_TIMEOUT:-120}
[[ "$nap" =~ ^[0-9]{1,4}$ ]] || { echo "ffh: FFH_TIMEOUT is a number of seconds" >&2; exit 2; }
[ -x "$TOOL" ] && [ ! -L "$TOOL" ] || { echo "ffh: no tool $TOOL" >&2; exit 2; }
[ -n "${FFH_TOOL_IS_PLAIN:-}" ] || LC_ALL=C grep -q -a '__asan_init' "$TOOL" || { echo "ffh: $TOOL is not an AddressSanitizer build" >&2; exit 2; }   # gcc's sanitizer is a shared library the program names: what is in the file is the call __asan_init, not the words AddressSanitizer
[ -d "$FOLDER" ] && [ -f "$CONTROL" ] || { echo "ffh: no folder $FOLDER, or no clip $CONTROL" >&2; exit 2; }
[ ! -e "$R" ] || { echo "ffh: the reports folder $R is there already" >&2; exit 2; }
mkdir -p "$R/logs"
S=$R/summary.txt
say() { echo "$*" | tee -a "$S"; }
export ASAN_OPTIONS=exitcode=86:detect_leaks=1:abort_on_error=0:allocator_may_return_null=1
export UBSAN_OPTIONS=halt_on_error=1:exitcode=87:print_stacktrace=1
export LSAN_OPTIONS=exitcode=88
say "ffmpeg-hostile-run: tool $(basename "$TOOL") ($(sha256sum "$TOOL" | cut -c1-16)), folder $(basename "$FOLDER"), control $(basename "$CONTROL")"
printf 'file\tbytes\tverdict\texit\tseconds\twords\n' > "$R/results.tsv"
one() {
	local file=$1 name log code t0 t1 verdict words
	name=$(basename "$file")
	log="$R/logs/$name.log"
	t0=$(date +%s.%N)
	timeout -k 5 "$nap" "$TOOL" "$file" > "$log" 2>&1; code=$?
	t1=$(date +%s.%N)
	words=""
	if grep -q 'ERROR: AddressSanitizer' "$log"; then verdict=CRASH; words=$(grep -m1 'ERROR: AddressSanitizer' "$log" | cut -c1-160)
	elif grep -q 'runtime error:' "$log"; then verdict=UB; words=$(grep -m1 'runtime error:' "$log" | cut -c1-200)
	elif grep -q 'ERROR: LeakSanitizer' "$log"; then verdict=LEAK; words=$(grep -m1 'SUMMARY: AddressSanitizer' "$log" | cut -c1-160)
	elif [ $code -eq 124 ] || [ $code -eq 137 ]; then verdict=HUNG
	elif [ $code -eq 0 ]; then verdict=IMPORTED; words=$(grep -m1 'the clip is made' "$log" | sed 's/^ *ok  //' | cut -c1-160)
	elif [ $code -eq 1 ] && grep -q '  FAILED  ' "$log"; then verdict=REFUSED; words=$(grep -m1 '  FAILED  ' "$log" | sed 's/^ *FAILED  //' | cut -c1-240)
	elif [ $code -gt 128 ]; then verdict=CRASH; words="killed by signal $((code - 128))"
	else verdict=OTHER; words=$(tail -n 1 "$log" | cut -c1-160)
	fi
	if [[ "$name" == lock-* && "$verdict" == IMPORTED ]]; then verdict=ACCEPTED; words="a file a lock must refuse was imported: $words"; fi
	printf '%s\t%s\t%s\t%s\t%.2f\t%s\n' "$name" "$(stat -c %s "$file")" "$verdict" "$code" "$(awk -v a="$t0" -v b="$t1" 'BEGIN { print b - a }')" "$words" >> "$R/results.tsv"
	echo "$verdict"
}
control_ok=yes
v=$(one "$CONTROL")
say "POSITIVE CONTROL $(basename "$CONTROL"): $v"
[ "$v" = IMPORTED ] || control_ok=no
count=0
for f in "$FOLDER"/*; do
	[ -f "$f" ] || continue
	[ ! -L "$f" ] || { say "skipped a link: $(basename "$f")"; continue; }
	one "$f" > /dev/null
	count=$((count + 1))
done
say "files run: $count"
[ "$count" -gt 0 ] || control_ok=no
for v in REFUSED IMPORTED ACCEPTED CRASH UB LEAK HUNG OTHER; do
	n=$(awk -F'\t' -v v=$v 'NR > 1 && $3 == v' "$R/results.tsv" | wc -l)
	[ "$n" -gt 0 ] && say "  $v: $n"
done
bad=$(awk -F'\t' 'NR > 1 && ($3 == "ACCEPTED" || $3 == "CRASH" || $3 == "UB" || $3 == "LEAK" || $3 == "HUNG" || $3 == "OTHER")' "$R/results.tsv" | wc -l)
column -t -s $'\t' "$R/results.tsv" | cut -c1-250 >> "$S" 2>/dev/null || true
if [ "$control_ok" = yes ] && [ "$bad" -eq 0 ]; then say "HOSTILE LINE: no crash, no UB, no leak, no hang; control IMPORTED"; exit 0; fi
say "HOSTILE LINE: FAILED ($bad bad, control $control_ok, $count files)"
awk -F'\t' 'NR > 1 && ($3 == "ACCEPTED" || $3 == "CRASH" || $3 == "UB" || $3 == "LEAK" || $3 == "HUNG" || $3 == "OTHER") { print "::error::" $1 " " $3 ": " $6 }' "$R/results.tsv"
exit 1
