#!/usr/bin/env bash
# ffmpeg-scan-gate-test.sh: tests tools/ffmpeg-scan-gate.sh with a STAND-IN scanner (a small script that reports what the test tells it to). Written 2026-12-21 for AVP_OpenInteng.
# No real scanner and no network is used. Every way the gate must fail is a row that fails; the clean row is the positive control.
#   bash tools/ffmpeg-scan-gate-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
gate=$here/ffmpeg-scan-gate.sh
# the words that tell a scanner to look away are handed in by the workflow (checks.yml names them once); this test holds no copy of them
: "${LOOK_AWAY_WORDS:?the workflow hands in LOOK_AWAY_WORDS (checks.yml names the words)}"
t=$(mktemp -d); trap 'rm -r -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }

# ---- the stand-in scanner: FAKE_CODE = clean | findings | short | unparsed | error | flaky ; FAKE_SCA = clean | findings | none | error
cat > "$t/fake-snyk" <<'F'
#!/usr/bin/env bash
count_file() { n=$(cat "$FAKE_COUNT" 2>/dev/null || echo 0); echo $((n + 1)) > "$FAKE_COUNT"; echo "$n"; }
if [ "$1" = code ]; then
	dir=$3; out=""; for a in "$@"; do case "$a" in --sarif-file-output=*) out=${a#--sarif-file-output=};; esac; done
	cfiles=$(find "$dir" -type f \( -name '*.c' -o -name '*.h' \) | wc -l)
	case "$FAKE_CODE" in
		error) exit 2 ;;
		flaky) if [ "$(count_file)" -eq 0 ]; then exit 2; fi ;;
	esac
	[ "$FAKE_CODE" = short ] && cfiles=$((cfiles - 1))
	printf '{"runs":[{"properties":{"coverage":[{"type":"SUPPORTED","lang":".c","files":%s}%s]}}]}' "$cfiles" "$([ "$FAKE_CODE" = unparsed ] && echo ',{"type":"UNSUPPORTED","lang":".c","files":1}')" > "$out"
	[ "$FAKE_CODE" = findings ] && exit 1
	exit 0
fi
case "$FAKE_SCA" in
	error) exit 2 ;;
	findings) echo "Testing ."; echo "Tested 12 dependencies for known issues, found 3 issues"; exit 1 ;;
	none) echo "Testing ."; exit 0 ;;
	*) echo "Testing ."; echo "Tested 12 dependencies for known issues, found 0 issues"; exit 0 ;;
esac
F
chmod +x "$t/fake-snyk"

mkset() {   # <folder>
	local d=$1
	mkdir -p "$d/code/source/libavcodec" "$d/code/generated" "$d/sca/ffmpeg-9.1/libavcodec"
	echo 'int a;' > "$d/code/source/libavcodec/a.c"; echo '#define A 1' > "$d/code/source/libavcodec/a.h"; echo '#define C 1' > "$d/code/generated/config.h"
	echo 'int never;' > "$d/sca/ffmpeg-9.1/libavcodec/never.c"
	{
		echo "FFmpeg 9.1"; echo; echo "code/ files and their SHA-256:"
		for f in source/libavcodec/a.c source/libavcodec/a.h generated/config.h; do printf '  %s  %s\n' "$(printf 'a%.0s' $(seq 64))" "$f"; done
		echo; echo "system headers not copied:"
	} > "$d/SCAN-SET.txt"
}
# gate <name> <expected: pass | words> <FAKE_CODE> <FAKE_SCA> [set folder]
gate() {
	local name=$1 want=$2 code=$3 sca=$4 set=${5:-$t/set} rc=0 out
	rm -f "$t/count"
	out=$(FAKE_CODE=$code FAKE_SCA=$sca FAKE_COUNT=$t/count SNYK_BIN=$t/fake-snyk SNYK_RETRY_SLEEP=0 bash "$gate" "$set" "$t/rep-$RANDOM" 2>&1) || rc=$?
	if [ "$want" = pass ]; then [ "$rc" -eq 0 ] && ok "$name" || bad "$name (exit $rc): $out"
	else if [ "$rc" -ne 0 ] && printf '%s' "$out" | grep -qF -- "$want"; then ok "$name"; else bad "$name (exit $rc, wanted '$want'): $out"; fi; fi
}
mkset "$t/set"

gate "clean code and clean tarball pass (the positive control)" pass clean clean
gate "a finding in the code fails" "reports findings in FFmpeg's code" findings clean
gate "a file Snyk Code did not analyse fails (the count is short)" "every one must be read" short clean
gate "a file reported as not analysed fails" "files it did not analyse" unparsed clean
gate "a finding in the tarball fails" "reports findings in the FFmpeg tarball" clean findings
gate "a tarball scan that tested nothing fails" "tested no dependency" clean none
gate "a scanner error that never clears fails" "did not finish" error clean
gate "a scanner error that never clears fails (Open Source too)" "did not finish" clean error
gate "one scanner error that clears on the next try passes" pass flaky clean
gate "both failing says both" "FAILED" findings findings
out=$(FAKE_CODE=findings FAKE_SCA=findings FAKE_COUNT=$t/count SNYK_BIN=$t/fake-snyk SNYK_RETRY_SLEEP=0 bash "$gate" "$t/set" "$t/rep-x" 2>&1 || true)
printf '%s' "$out" | grep -q "findings in FFmpeg's code" && printf '%s' "$out" | grep -q "findings in the FFmpeg tarball" && ok "a failure in the code does not hide a failure in the tarball" || bad "only one of two failures was said: $out"

# a comment that tells a scanner to look away, and a file that does
mkset "$t/set-ign"; printf '/* %s XSS: x */\n' "${LOOK_AWAY_WORDS%%|*}" >> "$t/set-ign/code/source/libavcodec/a.c"   # the first of the handed-in words, in a comment
gate "a comment that suppresses a scanner fails" "suppresses a scanner" clean clean "$t/set-ign"
mkset "$t/set-dc"; : > "$t/set-dc/sca/ffmpeg-9.1/.snyk"
gate "a file that tells a scanner to look away fails" "look away" clean clean "$t/set-dc"
rc=0; out=$(env -u LOOK_AWAY_WORDS bash "$gate" "$t/set" "$t/rep-w" 2>&1) || rc=$?
[ "$rc" -eq 2 ] && printf '%s' "$out" | grep -q "hands in the words" && ok "a gate that is handed no look-away words is refused" || bad "the gate ran without the look-away words (exit $rc): $out"
# a folder that is not a scan set, and a scan set that lists no C file
rc=0; out=$(bash "$gate" "$t/nothing" "$t/rep-y" 2>&1) || rc=$?
[ "$rc" -ne 0 ] && printf '%s' "$out" | grep -q "not a scan set" && ok "a folder that is not a scan set is refused" || bad "not-a-scan-set was not refused: $out"
mkset "$t/set-empty"; sed -i '/^  [0-9a-f]\{64\}/d' "$t/set-empty/SCAN-SET.txt"
gate "a scan set that lists no C or C++ file fails" "lists no C or C++ file" clean clean "$t/set-empty"

if [ "$fails" -ne 0 ]; then echo "ffmpeg-scan-gate-test: $fails FAILED" >&2; exit 1; fi
echo "ffmpeg-scan-gate-test: all passed"
