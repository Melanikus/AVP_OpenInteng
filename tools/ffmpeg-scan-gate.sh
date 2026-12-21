#!/usr/bin/env bash
# ffmpeg-scan-gate.sh: the GATE on FFmpeg's scan set (tools/ffmpeg-scan-set.sh makes it). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/ffmpeg-scan-gate.sh <the scan-set folder> <a folder for the reports>
#
# It FAILS (exit 1) on ANY of these, and says every one it finds, not only the first:
#   1. a finding of Snyk Code on <set>/code/ (the files the build compiled or read, as patched);
#   2. a C or C++ file of <set>/code/ that Snyk Code did not analyse: the count it analysed (read from its SARIF report) must be exactly the number of C/C++ files SCAN-SET.txt lists, and nothing may be
#      reported as not analysed (a file the scanner cannot read is a blind spot, and a blind spot fails);
#   3. a finding of Snyk Open Source (unmanaged) on <set>/sca/ (the whole tarball, none removed);
#   4. a scan of <set>/sca/ that tested no dependency (a scan that recognised nothing is not a clean scan);
#   5. a scanner error that does not clear after three tries, a missing report, a comment or a file that tells a scanner to look away.
# Exit 1 from a scanner is findings: not retried. Exit 2 or more is an error such as a service failure: retried twice more, and it fails if it never clears.
# LOOK_AWAY_WORDS (a pattern for grep -E) is handed in by the workflow: the words that tell a scanner to look away are named in checks.yml and nowhere else.
# The scanner is the one on the path (the workflow installs the pinned CLI and checks its SHA-256); SNYK_BIN and SNYK_RETRY_SLEEP name another program and a shorter wait, for tools/ffmpeg-scan-gate-test.sh only.
# The reports are kept in <reports>: code.sarif, sca.log, sca.json.
set -uo pipefail
snyk=${SNYK_BIN:-snyk}
nap=${SNYK_RETRY_SLEEP:-30}
[ $# -eq 2 ] || { echo "usage: bash tools/ffmpeg-scan-gate.sh <scan-set folder> <reports folder>" >&2; exit 2; }
set=$1; reports=$2
# the words that tell a scanner to look away are handed in by the workflow (checks.yml names them, once): no script of the repository holds a copy
words=${LOOK_AWAY_WORDS:-}
[ -n "$words" ] || { echo "refused: the workflow hands in the words that tell a scanner to look away (LOOK_AWAY_WORDS), and none were given" >&2; exit 2; }
failed=0
bad() { echo "::error::$1"; failed=1; }

[ -d "$set/code" ] && [ -d "$set/sca" ] && [ -f "$set/SCAN-SET.txt" ] || { echo "refused: $set is not a scan set (no code/, sca/ and SCAN-SET.txt)" >&2; exit 2; }
mkdir -p -- "$reports"
set=$(cd "$set" && pwd -P); reports=$(cd "$reports" && pwd -P)

# the number of C and C++ files the scan set says it holds in code/ (a line "  <sha256>  <path>" of SCAN-SET.txt)
types='\.(c|cc|cpp|cxx|c\+\+|h|hh|hpp|hxx|h\+\+|inl|ipp|tpp|inc)$'
expected=$(sed -n 's/^  [0-9a-f]\{64\}  \(.*\)$/\1/p' "$set/SCAN-SET.txt" | grep -ciE "$types" || true)
[ "$expected" -gt 0 ] || bad "SCAN-SET.txt lists no C or C++ file: there is nothing to scan"

# nothing may tell a scanner to look away
if grep -rIliE -- "$words" "$set/code" > "$reports/ignore-comments.txt" 2>/dev/null && [ -s "$reports/ignore-comments.txt" ]; then
	cat "$reports/ignore-comments.txt"; bad "a file of the scan set has a comment that suppresses a scanner"
fi
settings=$(find "$set/code" "$set/sca" \( -name .snyk -o -name .dcignore \) -print)
if [ -n "$settings" ]; then echo "$settings"; bad "the scan set has a file that tells a scanner to look away"; fi

# ---- 1 and 2: Snyk Code on code/
rc=1
for attempt in 1 2 3; do
	if "$snyk" code test "$set/code" --sarif-file-output="$reports/code.sarif"; then rc=0; else rc=$?; fi
	[ "$rc" -lt 2 ] && break
	echo "Snyk Code error (exit $rc) on attempt $attempt"
	[ "$attempt" -lt 3 ] && sleep "$nap"
done
if [ "$rc" -eq 1 ]; then bad "Snyk Code reports findings in FFmpeg's code (see $reports/code.sarif)"
elif [ "$rc" -ne 0 ]; then bad "Snyk Code did not finish (exit $rc): a scan that did not finish is not a clean scan"; fi

if [ -s "$reports/code.sarif" ]; then
	counts=$(python3 -I - "$reports/code.sarif" "$types" <<'PY'
import json, re, sys
try:
    run = json.load(open(sys.argv[1]))["runs"][0]
    cov = run.get("properties", {}).get("coverage", []) or []
except Exception:
    print("0 0 unreadable")
    sys.exit(0)
types = re.compile(sys.argv[2], re.I)
analysed = sum(c.get("files", 0) for c in cov if c.get("type") == "SUPPORTED" and types.search(str(c.get("lang", "")).lower()))
unparsed = sum(c.get("files", 0) for c in cov if c.get("type") != "SUPPORTED")
print(analysed, unparsed, "ok")
PY
	)
	read -r analysed unparsed state <<< "$counts"
	echo "C/C++ files in the scan set: $expected, analysed by Snyk Code: ${analysed:-0}, not analysed: ${unparsed:-0}"
	[ "${state:-}" = ok ] || bad "Snyk Code's report could not be read"
	[ "${unparsed:-0}" = 0 ] || bad "Snyk Code reports $unparsed files it did not analyse"
	[ "${analysed:-0}" = "$expected" ] || bad "Snyk Code analysed ${analysed:-0} C/C++ files and the scan set holds $expected: every one must be read"
else
	bad "Snyk Code made no report"
fi

# ---- 3 and 4: Snyk Open Source (unmanaged) on sca/
rc=1
for attempt in 1 2 3; do
	if ( cd "$set/sca" && "$snyk" test --unmanaged --print-dep-paths --json-file-output="$reports/sca.json" ) | tee "$reports/sca.log"; then rc=0; else rc=${PIPESTATUS[0]}; fi
	[ "$rc" -lt 2 ] && break
	echo "Snyk Open Source error (exit $rc) on attempt $attempt"
	[ "$attempt" -lt 3 ] && sleep "$nap"
done
if [ "$rc" -eq 1 ]; then bad "Snyk Open Source reports findings in the FFmpeg tarball (see $reports/sca.log)"
elif [ "$rc" -ne 0 ]; then bad "Snyk Open Source did not finish (exit $rc): a scan that did not finish is not a clean scan"; fi
tested=$(grep -oE 'Tested [0-9]+ dependenc' "$reports/sca.log" 2>/dev/null | grep -oE '[0-9]+' | head -n 1 || true)
[ "${tested:-0}" -ge 1 ] || bad "Snyk Open Source tested no dependency in the FFmpeg tarball: it did not recognise it, and a scan that recognised nothing is not a clean scan"

if [ "$failed" -ne 0 ]; then echo "ffmpeg-scan-gate: FAILED"; exit 1; fi
echo "ffmpeg-scan-gate: clean: $expected C/C++ files analysed, no finding in the code, no finding in the tarball (tested ${tested} dependencies)"
