#!/usr/bin/env bash
# ffmpeg-package-duties-test.sh: proves tools/ffmpeg-package-duties.sh: a package WITH the decoder passes only with every duty in it, each duty's absence fails it, and a package WITHOUT the decoder is unchanged (and
# fails when FFmpeg is mentioned in it). Written 2026-12-20 for AVP_OpenInteng. It runs nothing of FFmpeg and writes only in its own temporary folder.
#   bash tools/ffmpeg-package-duties-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
duties=$here/ffmpeg-package-duties.sh
t=$(mktemp -d); trap 'rm -rf -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }
# expect <name> <pass|WORDS> <command...>: the command passes, or fails with the words in its message
expect() {
	local name=$1 want=$2; shift 2
	local out rc=0
	out=$("$@" 2>&1) || rc=$?
	if [ "$want" = pass ]; then [ "$rc" -eq 0 ] && ok "$name" || bad "$name (exit $rc): $out"
	else if [ "$rc" -ne 0 ] && printf '%s' "$out" | grep -qF -- "$want"; then ok "$name"; else bad "$name (exit $rc, wanted the words '$want'): $out"; fi; fi
}
H1=1111111111111111111111111111111111111111111111111111111111111111
H2=2222222222222222222222222222222222222222222222222222222222222222
H3=3333333333333333333333333333333333333333333333333333333333333333
# ---- a stand-in FFmpeg install folder (what tools/build-ffmpeg.sh leaves)
inst=$t/inst; mkdir -p "$inst"
printf 'GNU LESSER GENERAL PUBLIC LICENSE\n                       Version 2.1, February 1999\n(stand-in text)\n' > "$inst/COPYING.LGPLv2.1"
for l in libavcodec libavformat libavutil libswresample; do echo "$l" > "$t/$l.a"; done
( cd "$t" && sha256sum libavcodec.a libavformat.a libavutil.a libswresample.a > "$inst/SHA256SUMS-libs" )
facts() {   # <file>
	cat > "$1" <<F
version 9.1
url https://ffmpeg.org/releases/ffmpeg-9.1.tar.xz
tarball-size 12557532
tarball-sha256 $H1
switches-sha256 $H2
patches 18
patches-sha256 $H3
libs-sha256 $(sha256sum < "$inst/SHA256SUMS-libs" | cut -d' ' -f1)
F
}
facts "$inst/FFMPEG-FACTS.txt"
# ---- a stand-in package folder as the release job has it before the duties: README.txt, BUILD.txt and licences/README.txt the Windows package wrote
mkpkg() {   # <folder>
	mkdir -p "$1/licences"
	echo "AVP_OpenInteng for Linux. Put this folder's files in the Tools folder." > "$1/README.txt"
	printf 'AVP_OpenInteng 1.0.0 for Linux.\nBuilt from commit abc.\n' > "$1/BUILD.txt"
	printf 'AVP_OpenInteng.exe: the editor.\nopenal32.dll: OpenAL Soft (LGPL).\n' > "$1/licences/README.txt"
}
withdecoder() {   # <folder>: the duties made as the release job makes them
	mkpkg "$1"
	bash "$duties" licence "$inst" "$1" > /dev/null
	bash "$duties" readme "$inst" >> "$1/README.txt"
	bash "$duties" buildlines "$inst" >> "$1/BUILD.txt"
}

# 1. a package WITHOUT the decoder: unchanged, and passes its own check
mkpkg "$t/none"
expect "without: a package with no FFmpeg passes" pass bash "$duties" check "$t/none" without
cp -r "$t/none" "$t/none2"; echo "uses ffmpeg" >> "$t/none2/README.txt"
expect "without: FFmpeg named in README.txt fails" "says FFmpeg" bash "$duties" check "$t/none2" without
cp -r "$t/none" "$t/none3"; echo x > "$t/none3/licences/ffmpeg-COPYING.LGPLv2.1.txt"
expect "without: a file named for FFmpeg fails" "named for FFmpeg" bash "$duties" check "$t/none3" without
expect "with: a package that has none of it fails the 'with' check" "is missing or is not the GNU Lesser" bash "$duties" check "$t/none" with

# 2. a package WITH the decoder, made as the release makes it: passes
withdecoder "$t/good"
expect "with: the whole package passes" pass bash "$duties" check "$t/good" with
grep -q "tools/ffmpeg-patches/ in the source of this release (18 patches, applied in number order, list SHA-256 $H3)" "$t/good/licences/README.txt" && grep -q "^  patches: tools/ffmpeg-patches/, 18 patches applied in number order, list SHA-256 $H3\$" "$t/good/BUILD.txt" && ok "the notice and BUILD.txt say our patches, their number and the SHA-256 of their list" || bad "the notice or BUILD.txt lacks our patches"
expect "with: the same package fails the 'without' check" "FFmpeg" bash "$duties" check "$t/good" without
grep -q "ffmpeg: FFmpeg 9.1 " "$t/good/licences/README.txt" && grep -q "Its complete source: https://ffmpeg.org/releases/ffmpeg-9.1.tar.xz (SHA-256 $H1)" "$t/good/licences/README.txt" && grep -q "tools/ffmpeg-configure-switches.txt in the source of this release (SHA-256 $H2" "$t/good/licences/README.txt" && ok "the notice names the exact source and the configure line" || bad "the notice lacks the source or the configure line"
[ "$(head -c 33 "$t/good/licences/ffmpeg-COPYING.LGPLv2.1.txt")" = "GNU LESSER GENERAL PUBLIC LICENSE" ] && ok "the licence text is in licences/" || bad "no licence text"

# 3. each duty taken out of a package that has the decoder: it fails, in words
broken() {   # <name> <words wanted> <command run in the copy: $d is the copy>
	local name=$1 words=$2 d="$t/b-$RANDOM"; shift 2
	cp -r "$t/good" "$d"
	( cd "$d" && eval "$1" )
	expect "with: $name fails" "$words" bash "$duties" check "$d" with
}
broken "no licence text" "licences/ffmpeg-COPYING.LGPLv2.1.txt is missing" 'rm licences/ffmpeg-COPYING.LGPLv2.1.txt'
broken "another licence text" "is missing or is not the GNU Lesser" 'echo "MIT License" > licences/ffmpeg-COPYING.LGPLv2.1.txt'
broken "no notice in licences/README.txt" "has 0 notices" 'grep -v "^ffmpeg: FFmpeg" licences/README.txt > r && mv r licences/README.txt'
broken "the notice without the source" "where FFmpeg's complete source is" 'sed -i "s/Its complete source: /Its source: /" licences/README.txt'
broken "the notice without the configure line" "where the configure line is" 'sed -i "s|tools/ffmpeg-configure-switches.txt|the switches|" licences/README.txt'
broken "the notice without how to put another build in" "how another FFmpeg build is put in" 'sed -i "s/-DOI_FFMPEG_DECODER=ON/-D..=ON/" licences/README.txt'
broken "the notice without where our patches are" "where our patches are" 'sed -i "s|tools/ffmpeg-patches/|the patches|" licences/README.txt'
broken "the notice twice" "2 notices" 'grep "^ffmpeg: FFmpeg" licences/README.txt > n && cat n >> licences/README.txt && rm n'
broken "BUILD.txt without the version line" "no line 'FFmpeg <version>" 'grep -v "^FFmpeg 9.1" BUILD.txt > b && mv b BUILD.txt'
broken "BUILD.txt without the source line" "tarball's address, size and SHA-256" 'grep -v "^  source: " BUILD.txt > b && mv b BUILD.txt'
broken "BUILD.txt without the patches line" "BUILD.txt does not say our patches" 'grep -v "^  patches: " BUILD.txt > b && mv b BUILD.txt'
broken "BUILD.txt without the switches' hash" "configure switches file and its SHA-256" 'grep -v "^  configure switches" BUILD.txt > b && mv b BUILD.txt'
for lib in libavcodec.a libavformat.a libavutil.a libswresample.a; do
	broken "BUILD.txt without $lib's hash" "SHA-256 of $lib" "grep -v '  $lib\$' BUILD.txt > b && mv b BUILD.txt"
done
broken "a hash of the notice that BUILD.txt does not say" "which BUILD.txt does not say" 'sed -i "s/^  source: \(.*\)SHA-256 [0-9a-f]\{64\}$/  source: \1SHA-256 3333333333333333333333333333333333333333333333333333333333333333/" BUILD.txt'
broken "README.txt without a word of FFmpeg" "README.txt does not say that FFmpeg" 'echo "AVP_OpenInteng for Linux." > README.txt'
broken "no BUILD.txt" "no BUILD.txt" 'rm BUILD.txt'

# 4. the build's facts are input: a hostile or odd file is refused before any word of it is used
mkfacts() {   # <name> <sed expression on the good file>
	local d="$t/f-$RANDOM"; mkdir -p "$d"; cp "$inst/SHA256SUMS-libs" "$inst/COPYING.LGPLv2.1" "$d/"
	sed "$2" "$inst/FFMPEG-FACTS.txt" > "$d/FFMPEG-FACTS.txt"
	expect "facts: $1 refused" "FFMPEG-FACTS.txt" bash "$duties" buildlines "$d"
}
mkfacts "a version with a shell word" 's/^version 9.1/version 9.1;rm/'
mkfacts "an address that is not ffmpeg.org over https" 's,https://ffmpeg.org,http://example.org,'
mkfacts "a short hash" 's/^tarball-sha256 \(.\{10\}\).*/tarball-sha256 \1/'
mkfacts "no size line" '/^tarball-size/d'
mkfacts "no patches line" '/^patches /d'
mkfacts "a patch count of 0" 's/^patches 18/patches 0/'
mkfacts "a short patches hash" 's/^patches-sha256 \(.\{10\}\).*/patches-sha256 \1/'
cp -r "$inst" "$t/inst2"; sed -i '1s/^[0-9a-f]\{8\}/deadbeef/' "$t/inst2/SHA256SUMS-libs"
expect "buildlines: a library list that is not the facts' libs-sha256 refused" "is not the file FFMPEG-FACTS.txt says" bash "$duties" buildlines "$t/inst2"
cp -r "$inst" "$t/inst3"; echo "MIT" > "$t/inst3/COPYING.LGPLv2.1"; mkpkg "$t/p3"
expect "licence: a COPYING that is not the LGPL 2.1 refused" "is not the GNU Lesser" bash "$duties" licence "$t/inst3" "$t/p3"

if [ "$fails" -ne 0 ]; then echo "ffmpeg-package-duties-test: $fails FAILED" >&2; exit 1; fi
echo "ffmpeg-package-duties-test: all passed"
