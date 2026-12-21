#!/usr/bin/env bash
# ffmpeg-whitelist-check-test.sh: tests tools/ffmpeg-whitelist-check.sh with a STAND-IN probe that says, by the file's name, what a probe of that file says. Written 2026-12-21 for AVP_OpenInteng. No FFmpeg is used.
# One row where it all holds (the positive control), and one for each way a row can fail: a swapped codec the whitelist did not stop, a control that is refused (a whitelist that refuses everything), a container that was
# opened, a probe that says something unreadable, a folder with no lock file. The "formatonly" mode is printed and never fails a row.
#   bash tools/ffmpeg-whitelist-check-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
check=$here/ffmpeg-whitelist-check.sh
t=$(mktemp -d); trap 'rm -r -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }
# FAKE: good | leaky (no refusal for lock-video) | everything (refuses the control too) | container-opens | garbled | not-taken (the swapped sound is still read as AAC) | audio-leaky (another sound codec, not refused)
cat > "$t/probe" <<'P'
#!/usr/bin/env bash
mode=$1; data=$(cat)
case "${FAKE:-good}" in
	garbled) echo "something else"; exit 0 ;;
esac
case "$data" in
	control*) if [ "${FAKE:-good}" = everything ]; then echo "probe $mode opened 1 streams 2 refusals 1 codecs h264,aac"; else echo "probe $mode opened 1 streams 2 refusals 0 codecs h264,aac"; fi ;;
	audio*) case "${FAKE:-good}" in not-taken) echo "probe $mode opened 1 streams 2 refusals 0 codecs h264,aac" ;; audio-leaky) echo "probe $mode opened 1 streams 2 refusals 0 codecs h264,mp3" ;; *) if [ "$mode" = perstream ]; then echo "probe $mode opened 1 streams 2 refusals 1 codecs h264,mp3"; else echo "probe $mode opened 1 streams 2 refusals 0 codecs h264,mp3"; fi ;; esac ;;
	container*) if [ "${FAKE:-good}" = container-opens ]; then echo "probe $mode opened 1 streams 1 refusals 0 codecs gif"; else echo "probe $mode opened 0 streams 0 refusals 1 codecs none"; fi ;;
	*) if [ "${FAKE:-good}" = leaky ]; then echo "probe $mode opened 1 streams 2 refusals 0 codecs h264,mpeg4"; elif [ "$mode" = perstream ]; then echo "probe $mode opened 1 streams 2 refusals 1 codecs h264,mpeg4"; else echo "probe $mode opened 1 streams 2 refusals 0 codecs h264,mpeg4"; fi ;;
esac
P
chmod +x "$t/probe"
mk() { rm -rf "$t/f"; mkdir "$t/f"; printf 'control' > "$t/f/control-clip.mp4"; for n in "$@"; do case "$n" in lock-container-*) printf 'container' > "$t/f/$n" ;; swap-audio-*) printf 'audio' > "$t/f/$n" ;; *) printf 'swapped' > "$t/f/$n" ;; esac; done; }
go() {   # <name> <pass | words> <FAKE value> <files...>
	local name=$1 want=$2 fake=$3; shift 3
	mk "$@"; local rc=0 out
	out=$(FAKE=$fake bash "$check" "$t/probe" "$t/f" 2>&1) || rc=$?
	if [ "$want" = pass ]; then [ "$rc" -eq 0 ] && ok "$name" || bad "$name (exit $rc): $out"
	else if [ "$rc" -eq 1 ] && printf '%s' "$out" | grep -qF -- "$want"; then ok "$name"; else bad "$name (exit $rc, wanted '$want'): $out"; fi; fi
}
all=(lock-video-mp4v.mp4 probe-second-video-mp4v.mp4 swap-audio-mp3.mp4 lock-container-mkv.mp4)
go "a probe that refuses each swapped codec and opens no container passes (the positive control)" pass good "${all[@]}"
go "a swapped codec the whitelist does not stop fails its row" "THE WHITELIST DID NOT STOP THE PROBE'S DECODER" leaky "${all[@]}"
go "a whitelist that refuses the control too fails row 1" "1. control-clip (perstream)" everything "${all[@]}"
go "a container that is opened fails its row" "ANOTHER DEMUXER OPENED A FILE" container-opens "${all[@]}"
go "a swapped sound FFmpeg did not take (still AAC) holds: no other decoder was asked for" pass not-taken "${all[@]}"
go "a swapped sound of another codec that is not refused fails" "swap-audio-mp3.mp4 (perstream)" audio-leaky "${all[@]}"
go "a probe that says something this check cannot read fails" "FAIL" garbled "${all[@]}"
go "a folder with no lock file fails" "prove nothing" good
rc=0; out=$(bash "$check" "$t/probe" "$t/nothing" 2>&1) || rc=$?
[ "$rc" -eq 2 ] && ok "a missing folder is refused" || bad "a missing folder was not refused (exit $rc): $out"
mk lock-video-mp4v.mp4; rm "$t/f/control-clip.mp4"; rc=0; out=$(bash "$check" "$t/probe" "$t/f" 2>&1) || rc=$?
[ "$rc" -eq 2 ] && ok "a folder with no control clip is refused" || bad "no control clip was not refused (exit $rc): $out"
if [ "$fails" -ne 0 ]; then echo "ffmpeg-whitelist-check-test: $fails FAILED" >&2; exit 1; fi
echo "ffmpeg-whitelist-check-test: all passed"
