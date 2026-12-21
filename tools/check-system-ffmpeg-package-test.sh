#!/usr/bin/env bash
# check-system-ffmpeg-package-test.sh: the test of tools/check-system-ffmpeg-package.sh. It makes small STAND-IN files with the runner's gcc: stub copies of the four FFmpeg libraries (so a stand-in of our library can
# really ask for them by their sonames), a stand-in program, and a stand-in of our library, a good package of them, and one package for each way it can go wrong. No FFmpeg is used. Written 2026-12-21 for AVP_OpenInteng.
#   bash tools/check-system-ffmpeg-package-test.sh        gives back 0 when every check held
set -u
HERE=$(cd "$(dirname "$0")" && pwd)
CHECK="$HERE/check-system-ffmpeg-package.sh"
failed=0
ok() { echo "  ok  $1"; }
bad() { echo "  FAILED  $1"; failed=$((failed + 1)); }
work=$(mktemp -d "${TMPDIR:-/tmp}/check-system-ffmpeg-package-test.XXXXXX") || exit 2
trap 'rm -r -- "$work"' EXIT
command -v gcc > /dev/null && command -v g++ > /dev/null || { bad "gcc and g++ are needed to make the stand-ins"; echo "SOME CHECKS FAILED ($failed)"; exit 1; }
LIB=liboi_video_system.so

# stubs of the four libraries, with the sonames FFmpeg 6.1 has
mkdir "$work/stubs"
for pair in avformat:60 avcodec:60 avutil:58 swresample:4; do
	n=${pair%%:*}; v=${pair##*:}
	printf 'int stub_%s(void) { return %s; }\n' "$n" "$v" > "$work/stubs/$n.c"
	gcc -shared -fPIC -o "$work/stubs/lib$n.so.$v" "$work/stubs/$n.c" -Wl,-soname,"lib$n.so.$v" || { bad "could not make a stub of lib$n"; exit 1; }
done
S="$work/stubs"
# our stand-in library: it asks for the four by their sonames (no-as-needed keeps them listed), exports one table and nothing else; the libraries g++ adds by itself
# after them are taken only when used (--as-needed at the end, as the distribution's gcc links the real library: so no libm, which it does not use)
cat > "$work/oi.cpp" <<'C'
extern "C" { int stub_avformat(void); int stub_avcodec(void); int stub_avutil(void); int stub_swresample(void); }
#include <stdio.h>
static thread_local int calls = 0;   // a thread-local number, as the real library has one: it makes the file ask for the dynamic loader (ld-linux-x86-64.so.2)
static int use() { puts("x"); return stub_avformat() + stub_avcodec() + stub_avutil() + stub_swresample() + ++calls; }
extern "C" __attribute__((visibility("default"))) const int oi_video_system_table[2] = { 1, 2 };
extern "C" __attribute__((visibility("default"))) int (*oi_second_symbol)(void) = &use;
C
# the good one has the table only (the second symbol is made hidden in the good build)
sed 's/^extern "C" __attribute__((visibility("default"))) int (\*oi_second_symbol)(void) = &use;/extern "C" int (*oi_second_symbol)(void) = \&use;/' "$work/oi.cpp" > "$work/oi-good.cpp"
mklib() { # mklib FILE SOURCE EXTRA...
	local out=$1 src=$2; shift 2
	g++ -shared -fPIC -fvisibility=hidden -o "$out" "$src" -L"$S" -Wl,--no-as-needed -l:libavformat.so.60 -l:libavcodec.so.60 -l:libavutil.so.58 -l:libswresample.so.4 -lgcc_s "$@" -Wl,--as-needed 2> "$work/gpp.err" || { bad "g++ could not make $out: $(head -n 2 "$work/gpp.err" | tr '\n' ' ')"; return 1; }
}
printf 'int main(void) { return 0; }\n' > "$work/prog.c"
mkprog() { gcc -o "$1" "$work/prog.c" "${@:2}" 2> "$work/gcc.err" || bad "gcc could not make $1: $(head -n 2 "$work/gcc.err")"; }
mkpkg() { # mkpkg NAME: a good package in $work/NAME
	mkdir "$work/$1" && cp "$work/good.so" "$work/$1/$LIB" && cp "$work/open_inteng" "$work/$1/open_inteng" && echo "licence" > "$work/$1/License.txt"
}
mklib "$work/good.so" "$work/oi-good.cpp" -Wl,--no-as-needed -lstdc++ || exit 1
mkprog "$work/open_inteng"
says() { # says WHAT EXPECTED_CODE WORDS ARGS...
	local what=$1 want=$2 words=$3; shift 3
	local said code
	said=$(bash "$CHECK" "$@" 2>&1); code=$?
	if [ "$code" -eq "$want" ] && { [ -z "$words" ] || printf '%s' "$said" | grep -qi -- "$words"; }; then ok "$what"
	else bad "$what: exit $code (wanted $want), said: $(printf '%s' "$said" | head -n 3 | tr '\n' ' ')"; fi
}

mkpkg good
tar -C "$work/good" -cf "$work/good.tar" .
says "the good package passes (the positive control)" 0 "" "$work/good" "$LIB"
says "the good package and its tar pass" 0 "and the tar" "$work/good" "$LIB" --tar "$work/good.tar"

mkpkg p1; cp "$S/libavcodec.so.60" "$work/p1/libavcodec.so.60"
says "a libav file in the package is refused" 1 "named like FFmpeg" "$work/p1" "$LIB"
mkpkg p2; ln -s /nonexistent "$work/p2/libswscale.so.7" 2> /dev/null && says "a link named like FFmpeg's is refused too" 1 "named like FFmpeg" "$work/p2" "$LIB" || ok "(no link can be made here: the link row is not run)"
mkpkg p3; echo x > "$work/p3/FFMPEG-COPYING.txt"
says "a file with ffmpeg in its name, in any case, is refused" 1 "named like FFmpeg" "$work/p3" "$LIB"
mkdir "$work/t4" && cp "$work/good.so" "$work/t4/$LIB" && cp "$S/libavutil.so.58" "$work/t4/libavutil.so.58" && tar -C "$work/t4" -cf "$work/t4.tar" .
says "a tar that holds a libav file is refused (the folder is good)" 1 "tar holds a file named like FFmpeg" "$work/good" "$LIB" --tar "$work/t4.tar"
tar -C "$work/good" -cf "$work/t5.tar" ./open_inteng ./License.txt
says "a tar without our library is refused" 1 "exactly once" "$work/good" "$LIB" --tar "$work/t5.tar"

mkpkg p6; mkprog "$work/p6/open_inteng" -Wl,--no-as-needed -L"$S" -l:libavcodec.so.60
says "a program that asks for libavcodec is refused" 1 "program asks for FFmpeg" "$work/p6" "$LIB"
mkpkg p7; rm "$work/p7/open_inteng"
says "a package with no program is refused" 1 "no program" "$work/p7" "$LIB"
mkpkg p8; rm "$work/p8/$LIB"
says "a package with no library is refused" 1 "has no $LIB" "$work/p8" "$LIB"

printf 'int stub_swscale(void) { return 7; }\n' > "$S/swscale.c"; gcc -shared -fPIC -o "$S/libswscale.so.7" "$S/swscale.c" -Wl,-soname,libswscale.so.7
mklib "$work/more.so" "$work/oi-good.cpp" -Wl,--no-as-needed -lstdc++ -l:libswscale.so.7 && { mkpkg p9; cp "$work/more.so" "$work/p9/$LIB"; says "a library that asks for libswscale as well is refused" 1 "asks for" "$work/p9" "$LIB"; }
mkpkg p10; g++ -shared -fPIC -fvisibility=hidden -o "$work/p10/$LIB" "$work/oi-good.cpp" -L"$S" -Wl,--no-as-needed -l:libavformat.so.60 -l:libavcodec.so.60 -l:libavutil.so.58 -lgcc_s -lstdc++ -Wl,--as-needed 2> /dev/null
says "a library that asks for fewer (no libswresample) is refused: the list is exact" 1 "asks for" "$work/p10" "$LIB"
mklib "$work/two.so" "$work/oi.cpp" -Wl,--no-as-needed -lstdc++ && { mkpkg p11; cp "$work/two.so" "$work/p11/$LIB"; says "a library that exports a second symbol is refused" 1 "exports" "$work/p11" "$LIB"; }
mklib "$work/rp.so" "$work/oi-good.cpp" -Wl,--no-as-needed -lstdc++ -Wl,-rpath,/home/runner/work/build && { mkpkg p12; cp "$work/rp.so" "$work/p12/$LIB"; says "a library with a run path is refused" 1 "run path" "$work/p12" "$LIB"; }
mklib "$work/so.so" "$work/oi-good.cpp" -Wl,--no-as-needed -lstdc++ -Wl,-soname,libother.so.1 && { mkpkg p13; cp "$work/so.so" "$work/p13/$LIB"; says "a library with another soname is refused" 1 "soname" "$work/p13" "$LIB"; }
mkpkg p14; head -c 4096 /dev/zero > "$work/p14/$LIB"
says "a file that is not an ELF library is refused" 1 "not an ELF" "$work/p14" "$LIB"
size=$(stat -c %s "$work/good.so")
said=$(OI_VIDEO_SYSTEM_MOST_BYTES=$((size - 1)) bash "$CHECK" "$work/good" "$LIB" 2>&1); code=$?
[ "$code" -eq 1 ] && printf '%s' "$said" | grep -q "more than" && ok "a library bigger than the bound is refused (a copy of FFmpeg would be)" || bad "the size bound did not refuse (exit $code): $said"
mkpkg p15; mkprog "$work/p15/open_inteng" -Wl,--no-as-needed -L"$S" -l:libavcodec.so.60; cp "$work/two.so" "$work/p15/$LIB"
said=$(bash "$CHECK" "$work/p15" "$LIB" 2>&1); code=$?
[ "$code" -eq 1 ] && printf '%s' "$said" | grep -q "program asks for FFmpeg" && printf '%s' "$said" | grep -q "exports" && ok "every refusal is said, not the first: two faults, both in the words" || bad "two faults were not both said (exit $code): $said"
says "no arguments: the usage, exit 2" 2 "usage"
says "a library name with a slash is not used: exit 2" 2 "usage" "$work/good" "../x"

if [ "$failed" -ne 0 ]; then echo "SOME CHECKS FAILED ($failed)"; exit 1; fi
echo "All checks passed"
exit 0
