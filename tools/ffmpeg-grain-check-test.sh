#!/usr/bin/env bash
# ffmpeg-grain-check-test.sh: tests tools/ffmpeg-grain-check.sh with STAND-IN tools: a probe whose picture "hash" is the clip's bytes with the SEI marker taken out when it is asked for the grain as side data, and
# applied (kept) when it is not. Written 2026-12-21 for AVP_OpenInteng. No FFmpeg is used. A probe that applies the grain when asked, one that ignores the SEI, and one that never reads it are each a row that must fail.
#   bash tools/ffmpeg-grain-check-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
check=$here/ffmpeg-grain-check.sh
t=$(mktemp -d); trap 'rm -r -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }
mkdir -p "$t/clips"
printf 'PICTURE-BYTES' > "$t/clips/control-clip.mp4"
printf 'GRAIN-SEI:PICTURE-BYTES' > "$t/clips/film-grain-sei.mp4"
# FAKE_PROBE: good | applies-when-asked | ignores-sei | reads-no-sei
cat > "$t/probe" <<'P'
#!/usr/bin/env bash
data=$(cat); mode=$1
sei=0; case "$data" in GRAIN-SEI:*) sei=1 ;; esac
pic=${data#GRAIN-SEI:}
case "${FAKE_PROBE:-good}" in
	good)               if [ "$mode" = on ]; then side=$sei; else side=0; [ "$sei" = 1 ] && pic="grained-$pic"; fi ;;
	applies-when-asked) side=$sei; [ "$sei" = 1 ] && pic="grained-$pic" ;;
	ignores-sei)        side=0 ; [ "$mode" = on ] && side=$sei ;;
	reads-no-sei)       side=0 ;;
esac
h=$(printf '%s' "$pic" | sha256sum | cut -c1-16)
printf 'picture 320 x 180 format 0 hash %s grain_side_data %s\n' "$h" "$side"
P
cat > "$t/runner" <<'R'
#!/usr/bin/env bash
data=$(cat "$1"); pic=${data#GRAIN-SEI:}; [ "${FAKE_RUNNER:-good}" = grained ] && [ "$data" != "$pic" ] && pic="grained-$pic"
printf 'P6\n%s\n' "$pic"
R
chmod +x "$t/probe" "$t/runner"
go() {   # <name> <pass | words> [VAR=value ...]
	local name=$1 want=$2; shift 2
	local out rc=0
	out=$(env "$@" bash "$check" "$t/probe" "$t/runner" "$t/clips" 2>&1) || rc=$?
	if [ "$want" = pass ]; then [ "$rc" -eq 0 ] && ok "$name" || bad "$name (exit $rc): $out"
	else if [ "$rc" -eq 1 ] && printf '%s' "$out" | grep -qF -- "$want"; then ok "$name"; else bad "$name (exit $rc, wanted '$want'): $out"; fi; fi
}
go "a decoder that keeps the grain as side data and never applies it passes (the positive control)" pass FAKE_PROBE=good
go "a decoder that applies the grain even when asked for it as side data fails row 3" "THE GRAIN WAS APPLIED" FAKE_PROBE=applies-when-asked
go "a decoder that does not apply the grain when it is not asked fails the positive control (row 5)" "POSITIVE CONTROL" FAKE_PROBE=ignores-sei
go "a decoder that never reads the SEI fails row 4" "the decoder did not read the SEI" FAKE_PROBE=reads-no-sei
go "the editor's decoder giving another first picture fails row 6" "6. the editor's decoder gives a different first picture" FAKE_PROBE=good FAKE_RUNNER=grained
rc=0; out=$(bash "$check" "$t/probe" "$t/runner" "$t/nothing" 2>&1) || rc=$?
[ "$rc" -eq 2 ] && ok "a folder without the two clips is refused" || bad "a missing folder was not refused (exit $rc): $out"
if [ "$fails" -ne 0 ]; then echo "ffmpeg-grain-check-test: $fails FAILED" >&2; exit 1; fi
echo "ffmpeg-grain-check-test: all passed"
