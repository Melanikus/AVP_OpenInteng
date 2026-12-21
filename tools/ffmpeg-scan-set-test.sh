#!/usr/bin/env bash
# ffmpeg-scan-set-test.sh: tests tools/ffmpeg-scan-set.sh on a STAND-IN finished build (the shapes of FFmpeg's own: a src link in the build folder, .d files with relative and absolute names, ../ in a name, a system header).
# Written 2026-12-21 for AVP_OpenInteng. It runs no FFmpeg code and opens no network; it writes only in its own temporary folder.
#   bash tools/ffmpeg-scan-set-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
script=$here/ffmpeg-scan-set.sh
t=$(mktemp -d); trap 'rm -r -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }
expect() {   # <name> <pass | words> <args...>
	local name=$1 want=$2; shift 2
	local out rc=0
	out=$(bash "$script" "$@" 2>&1) || rc=$?
	if [ "$want" = pass ]; then [ "$rc" -eq 0 ] && ok "$name" || bad "$name (exit $rc): $out"
	else if [ "$rc" -ne 0 ] && printf '%s' "$out" | grep -qF -- "$want"; then ok "$name"; else bad "$name (exit $rc, wanted '$want'): $out"; fi; fi
	LAST=$out
}

# ---- a stand-in finished build: <w>/source/ffmpeg-9.1 (patched), <w>/ffmpeg.tar.xz (unpatched), <w>/result -> one, one/build with src -> the source, one/inst with the facts
mkbuild() {   # <work folder>
	local w=$1
	mkdir -p "$w/tar/ffmpeg-9.1/libavcodec/aac" "$w/tar/ffmpeg-9.1/libavutil" "$w/tar/ffmpeg-9.1/tests" "$w/tar/ffmpeg-9.1/doc"
	echo 'int unit_a;' > "$w/tar/ffmpeg-9.1/libavcodec/a.c"
	echo 'int unit_b;' > "$w/tar/ffmpeg-9.1/libavcodec/aac/b.c"
	echo '#define A 1' > "$w/tar/ffmpeg-9.1/libavcodec/a.h"
	echo '#define X 1' > "$w/tar/ffmpeg-9.1/libavutil/x.h"
	echo 'int never_compiled;' > "$w/tar/ffmpeg-9.1/libavcodec/never.c"
	echo 'doc' > "$w/tar/ffmpeg-9.1/doc/readme.txt"
	tar -C "$w/tar" -cJf "$w/ffmpeg.tar.xz" ffmpeg-9.1
	mkdir -p "$w/source" && cp -r "$w/tar/ffmpeg-9.1" "$w/source/"
	echo 'int unit_a; /* patched */' > "$w/source/ffmpeg-9.1/libavcodec/a.c"   # our patch changed this one
	mkdir -p "$w/one/build/libavcodec/aac" "$w/one/build/libavutil" "$w/one/inst"
	ln -s "$w/source/ffmpeg-9.1" "$w/one/build/src"
	ln -s one "$w/result"
	echo '#define CONFIG_X 1' > "$w/one/build/config.h"
	echo '/* avconfig */' > "$w/one/build/libavutil/avconfig.h"
	printf 'libavcodec/a.o: src/libavcodec/a.c config.h \\\n src/libavcodec/a.h src/libavutil/x.h \\\n /usr/include/stdio.h\n' > "$w/one/build/libavcodec/a.d"
	printf 'libavcodec/aac/b.o: src/libavcodec/aac/b.c src/libavcodec/aac/../a.h libavutil/avconfig.h ./config.h\n' > "$w/one/build/libavcodec/aac/b.d"
	{
		echo "version 9.1"; echo "tarball-sha256 $(sha256sum < "$w/ffmpeg.tar.xz" | cut -d' ' -f1)"
	} > "$w/one/inst/FFMPEG-FACTS.txt"
}

mkbuild "$t/w1"
expect "a finished build gives the scan set" pass "$t/w1" "$t/out1"
o=$t/out1
[ "$(cat "$o/code/source/libavcodec/a.c")" = 'int unit_a; /* patched */' ] && ok "the code scanner gets the PATCHED unit" || bad "code/source has not the patched unit"
[ -f "$o/code/source/libavcodec/aac/b.c" ] && [ -f "$o/code/source/libavcodec/a.h" ] && [ -f "$o/code/source/libavutil/x.h" ] && ok "every unit and every header the .d files name is there (a name with ../ too)" || bad "a compiled file is missing from code/source"
[ -f "$o/code/generated/config.h" ] && [ -f "$o/code/generated/libavutil/avconfig.h" ] && ok "the files configure wrote are in code/generated" || bad "code/generated lacks config.h or avconfig.h"
[ ! -e "$o/code/source/libavcodec/never.c" ] && ok "a source file the build never compiled is not in code/" || bad "an uncompiled file is in code/"
[ "$(cat "$o/sca/ffmpeg-9.1/libavcodec/a.c")" = 'int unit_a;' ] && [ -f "$o/sca/ffmpeg-9.1/libavcodec/never.c" ] && [ -f "$o/sca/ffmpeg-9.1/doc/readme.txt" ] && ok "sca/ is the UNPATCHED tarball with no file removed" || bad "sca/ is not the whole unpatched tarball"
grep -q "dependency files read (one for each compiled unit): 2" "$o/SCAN-SET.txt" && grep -q "^  /usr/include/stdio.h" "$o/SCAN-SET.txt" && ok "SCAN-SET.txt counts the units and names the system header it did not copy" || bad "SCAN-SET.txt is wrong: $(head -8 "$o/SCAN-SET.txt")"
want=$(sha256sum < "$t/w1/source/ffmpeg-9.1/libavcodec/a.c" | cut -d' ' -f1)
grep -q "^  $want  source/libavcodec/a.c\$" "$o/SCAN-SET.txt" && ok "SCAN-SET.txt lists the SHA-256 of each code file" || bad "no SHA-256 line for a.c"
expect "a second run on the same build gives the same list" pass "$t/w1" "$t/out1b"
[ "$(sed -n '/^code\/ files/,$p' "$o/SCAN-SET.txt")" = "$(sed -n '/^code\/ files/,$p' "$t/out1b/SCAN-SET.txt")" ] && ok "the two lists are the same" || bad "the two lists differ"

# ---- refusals
expect "an out folder that is there is refused" "is there already" "$t/w1" "$t/out1"
expect "a folder that is not a finished build is refused" "not a finished build" "$t/nothing" "$t/o2"
mkbuild "$t/w3"; echo x >> "$t/w3/ffmpeg.tar.xz"
expect "a tarball that is not the one the facts say is refused" "not the one FFMPEG-FACTS.txt says" "$t/w3" "$t/o3"
mkbuild "$t/w4"; rm "$t/w4/one/build/libavcodec/a.d" "$t/w4/one/build/libavcodec/aac/b.d"
expect "a build with no dependency files is refused" "no dependency files" "$t/w4" "$t/o4"
mkbuild "$t/w5"; printf 'libavcodec/a.o: src/libavcodec/a.c src/libavcodec/gone.h\n' > "$t/w5/one/build/libavcodec/a.d"
expect "a name the build cannot show is refused" "which is not there" "$t/w5" "$t/o5"
mkbuild "$t/w6"; printf 'libavcodec/a.o: src/libavcodec/a.c $(touch${IFS}evil)\n' > "$t/w6/one/build/libavcodec/a.d"
expect "a name with a shell word in it is refused" "is not plain" "$t/w6" "$t/o6"
[ ! -e "$t/evil" ] && [ ! -e evil ] && ok "nothing ran" || bad "a file named evil exists"
mkbuild "$t/w7"; ln -s /etc/hostname "$t/w7/source/ffmpeg-9.1/libavcodec/linked.h"; printf 'libavcodec/a.o: src/libavcodec/a.c src/libavcodec/linked.h\n' > "$t/w7/one/build/libavcodec/a.d"
expect "a header that is a link out of the tree is not copied as source" pass "$t/w7" "$t/o7"
[ ! -e "$t/o7/code/source/libavcodec/linked.h" ] && grep -q "^  /etc/hostname" "$t/o7/SCAN-SET.txt" && ok "the link's target is named as not ours, and not copied" || bad "a link was copied as source"
mkbuild "$t/w8"; printf 'x.o: libavutil\n' > "$t/w8/one/build/libavcodec/a.d"
expect "a dependency that is a folder (not a plain file) is refused" "not a plain file" "$t/w8" "$t/o8"

if [ "$fails" -ne 0 ]; then echo "ffmpeg-scan-set-test: $fails FAILED" >&2; exit 1; fi
echo "ffmpeg-scan-set-test: all passed"
