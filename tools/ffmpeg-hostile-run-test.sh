#!/usr/bin/env bash
# ffmpeg-hostile-run-test.sh: tests tools/ffmpeg-hostile-run.sh with a STAND-IN tool that gives, for each file, the result its NAME says (ok, refuse, crash, ub, leak, hang, signal, other). Written 2026-12-21 for AVP_OpenInteng.
# One row for each verdict, a clean row as the positive control, and the rules that make the whole run fail. No FFmpeg and no sanitizer is needed.
#   bash tools/ffmpeg-hostile-run-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
run=$here/ffmpeg-hostile-run.sh
t=$(mktemp -d); trap 'rm -r -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }
cat > "$t/tool" <<'T'
#!/usr/bin/env bash
case "$(basename "$1")" in
	lock-ok*) echo "  ok  the clip is made: 90 pictures"; exit 0 ;;
	lock-refuse*) echo "  FAILED  Import video: there is no picture in it that this editor reads"; exit 1 ;;
	ok*) echo "  ok  the clip is made: 90 pictures"; exit 0 ;;
	refuse*) echo "  FAILED  Import video: it is not a film"; exit 1 ;;
	crash*) echo "==1==ERROR: AddressSanitizer: heap-buffer-overflow"; exit 86 ;;
	ub*) echo "x.cpp:1:2: runtime error: signed integer overflow"; exit 87 ;;
	leak*) echo "==1==ERROR: LeakSanitizer: detected memory leaks"; echo "SUMMARY: AddressSanitizer: 8 byte(s) leaked"; exit 88 ;;
	hang*) sleep 30 ;;
	signal*) kill -SEGV $$ ;;
	*) echo "something else"; exit 5 ;;
esac
T
chmod +x "$t/tool"
echo "clip" > "$t/ok-control.mp4"
mk() { rm -rf "$t/f"; mkdir "$t/f"; for n in "$@"; do echo x > "$t/f/$n"; done; }
goRow=0
go() {   # <name> <pass | words> <folder files...>: FFH_TIMEOUT=2
	local name=$1 want=$2; shift 2
	mk "$@"; local rc=0 out
	goRow=$((goRow + 1))   # each row its own reports folder by count: a random name can come twice in one run, and the runner refuses a folder that is there already
	out=$(FFH_TOOL_IS_PLAIN=1 FFH_TIMEOUT=2 bash "$run" "$t/tool" "$t/f" "$t/rep-$goRow" "${CONTROL:-$t/ok-control.mp4}" 2>&1) || rc=$?
	if [ "$want" = pass ]; then [ "$rc" -eq 0 ] && ok "$name" || bad "$name (exit $rc): $out"
	else if [ "$rc" -ne 0 ] && printf '%s' "$out" | grep -qF -- "$want"; then ok "$name"; else bad "$name (exit $rc, wanted '$want'): $out"; fi; fi
}
go "imported and refused files pass (the positive control)" pass ok1.mp4 refuse1.mp4 refuse2.mp4
go "a lock file that is refused passes (the right verdict for it)" pass ok1.mp4 lock-refuse1.mp4 lock-refuse2.mp4
go "a lock file that is IMPORTED fails: the lock did not hold" "lock-ok1.mp4 ACCEPTED" ok1.mp4 lock-refuse1.mp4 lock-ok1.mp4
go "an ordinary file that is imported is not ACCEPTED (only lock-* files must be refused)" pass ok1.mp4 ok2.mp4
go "an ASan report fails" "crash1.mp4 CRASH" ok1.mp4 crash1.mp4
go "a UBSan report fails" "ub1.mp4 UB" ok1.mp4 ub1.mp4
go "a LeakSanitizer report fails" "leak1.mp4 LEAK" ok1.mp4 leak1.mp4
go "a file that runs past the kill fails" "hang1.mp4 HUNG" ok1.mp4 hang1.mp4
go "a signal fails" "signal1.mp4 CRASH" ok1.mp4 signal1.mp4
go "an exit nobody expects fails" "other1.mp4 OTHER" ok1.mp4 other1.mp4
go "an empty folder fails" "FAILED" 
echo x > "$t/refuse-control.mp4"
CONTROL="$t/refuse-control.mp4" go "a control that is refused fails the whole run" "FAILED" ok1.mp4
printf '#!/usr/bin/env bash\nexit 0\n' > "$t/plain-tool"; chmod +x "$t/plain-tool"
rc=0; out=$(bash "$run" "$t/plain-tool" "$t/f" "$t/rep-plain" "$t/ok-control.mp4" 2>&1) || rc=$?
[ "$rc" -eq 2 ] && printf '%s' "$out" | grep -q "not an AddressSanitizer build" && ok "a tool that is not a sanitizer build is refused" || bad "a plain tool was accepted (exit $rc): $out"
# a REAL sanitizer build of gcc is taken: its file holds the call __asan_init (the sanitizer is a shared library it names), not the words AddressSanitizer
printf 'int main(void) { return 0; }\n' > "$t/real.c"
if gcc -fsanitize=address,undefined -o "$t/real-asan-tool" "$t/real.c" 2> /dev/null; then
	mk ok1.mp4
	rc=0; out=$(bash "$run" "$t/real-asan-tool" "$t/f" "$t/rep-real" "$t/ok-control.mp4" 2>&1) || rc=$?
	[ "$rc" -eq 0 ] && ok "a real gcc sanitizer build is accepted as the tool" || bad "a real sanitizer build was refused (exit $rc): $out"
else
	echo "  (gcc here makes no sanitizer build: that row is not run)"
fi
mkdir "$t/there"; rc=0; out=$(FFH_TOOL_IS_PLAIN=1 bash "$run" "$t/tool" "$t/f" "$t/there" "$t/ok-control.mp4" 2>&1) || rc=$?
[ "$rc" -eq 2 ] && ok "a reports folder that is there is refused" || bad "an existing reports folder was accepted (exit $rc)"
if [ "$fails" -ne 0 ]; then echo "ffmpeg-hostile-run-test: $fails FAILED" >&2; exit 1; fi
echo "ffmpeg-hostile-run-test: all passed"
