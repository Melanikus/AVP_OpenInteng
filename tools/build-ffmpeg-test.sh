#!/usr/bin/env bash
# build-ffmpeg-test.sh: proves every refusal of tools/build-ffmpeg.sh with a STAND-IN tarball. Written 2026-12-20 for AVP_OpenInteng.
# It never runs FFmpeg's own configure, never opens the network and never writes outside its own temporary folder.
# The stand-in "ffmpeg-9.1" has a configure that only writes down the switches it was given (and the folder it ran in) and a Makefile that makes the four empty-ish libraries
# and one header, so the script's steps (check, list, extract, out-of-tree configure, build, read back, twice) all run for real.
#   bash tools/build-ffmpeg-test.sh
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
script=$here/build-ffmpeg.sh
t=$(mktemp -d); trap 'rm -rf -- "$t"' EXIT
fails=0
ok() { echo "ok:   $1"; }
bad() { echo "FAIL: $1" >&2; fails=$((fails + 1)); }
# run <name> <expected: pass|refuse WORDS> <args...>: runs the script, expects a zero exit or a nonzero exit whose message holds the words
run() {
	local name=$1 want=$2 words=$3; shift 3
	local out rc=0
	out=$(FFMPEG_PIN_FILE=$t/pin.txt FFMPEG_SWITCHES_FILE=${SW:-$t/switches.txt} bash "$script" "$@" 2>&1) || rc=$?
	if [ "$want" = pass ]; then
		[ "$rc" -eq 0 ] && ok "$name" || { bad "$name (exit $rc): $out"; }
	else
		if [ "$rc" -ne 0 ] && printf '%s' "$out" | grep -q -- "$words"; then ok "$name"; else bad "$name (exit $rc, wanted the words '$words'): $out"; fi
	fi
	LAST=$out
}

# ---- the stand-in source
mk_source() {   # <top folder name> <into folder>
	local top=$1 into=$2
	mkdir -p "$into/$top"
	cat > "$into/$top/configure" <<'CFG'
#!/bin/sh
# stand-in: writes down what it was given and where it ran, then makes a Makefile
printf '%s\n' "$@" > configure.args
pwd > configure.pwd
printf '%s\n' '#define CONFIG_H264_DECODER 1' '#define CONFIG_HEVC_DECODER 0' '#define CONFIG_MOV_DEMUXER 1' > config_components.h
src=$(cd "$(dirname "$0")" && pwd)
prefix=""
for a in "$@"; do case "$a" in --prefix=*) prefix=${a#--prefix=};; esac; done
cat > Makefile <<MK
all:
	@echo built
install:
	mkdir -p $prefix/lib $prefix/include/libavutil
	for l in libavcodec libavformat libavutil libswresample; do if [ -n "\$\$STUB_TIME" ]; then date +%s%N > $prefix/lib/\$\$l.a; else echo "\$\$l" > $prefix/lib/\$\$l.a; fi; done
	echo "/* header */" > $prefix/include/libavutil/avutil.h
MK
CFG
	chmod +x "$into/$top/configure"
	echo "source of the stand-in" > "$into/$top/README"
	printf 'GNU LESSER GENERAL PUBLIC LICENSE\n                       Version 2.1, February 1999\n(stand-in text)\n' > "$into/$top/COPYING.LGPLv2.1"
}
sha_of() { sha256sum < "$1" | cut -d' ' -f1; }
mk_pin() {      # <tarball>
	cat > "$t/pin.txt" <<PIN
version 9.1
url https://ffmpeg.org/releases/ffmpeg-9.1.tar.xz
size $(stat -c %s "$1")
sha256 $(sha_of "$1")
PIN
}
cat > "$t/switches.txt" <<'SW'
--toolchain=hardened   # a reason
--extra-cflags=-fPIE
--extra-ldflags=-Wl,-z,noexecstack
--disable-everything
--enable-demuxer=mov,matroska
SW

mkdir -p "$t/good-src"; mk_source ffmpeg-9.1 "$t/good-src"
tar -C "$t/good-src" -cJf "$t/good.tar.xz" ffmpeg-9.1
mk_pin "$t/good.tar.xz"

# 1. the good case: it passes, configure runs OUT OF THE TREE with exactly our switches, the source folder stays unwritten
run "good tarball builds" pass "" --tarball "$t/good.tar.xz" "$t/w1"
if [ -f "$t/w1/one/build/configure.args" ]; then
	args=$(cat "$t/w1/one/build/configure.args")
	for w in "--toolchain=hardened" "--disable-everything" "--enable-demuxer=mov,matroska" "--prefix=$t/w1/one/inst"; do
		printf '%s\n' "$args" | grep -qxF -- "$w" && ok "configure got $w" || bad "configure did not get $w"
	done
	printf '%s\n' "$args" | grep -q -- '--extra-cflags=-fPIE .*-ffile-prefix-map=' && ok "configure got -fPIE and the file-prefix-map" || bad "extra-cflags lack -fPIE or the file-prefix-map: $args"
	printf '%s\n' "$args" | grep -qxF -- '--extra-ldflags=-Wl,-z,noexecstack' && ok "configure got the noexecstack link flag" || bad "extra-ldflags wrong"
	[ "$(cat "$t/w1/one/build/configure.pwd")" = "$t/w1/one/build" ] && ok "configure ran in the build folder, not the source" || bad "configure ran in the wrong folder"
	[ ! -e "$t/w1/source/ffmpeg-9.1/configure.args" ] && [ ! -e "$t/w1/source/ffmpeg-9.1/Makefile" ] && ok "the source folder was not written" || bad "the source folder was written"
else bad "no configure.args after the good build"; fi
[ -f "$t/w1/result/inst/SHA256SUMS-libs" ] && [ "$(wc -l < "$t/w1/result/inst/SHA256SUMS-libs")" -eq 4 ] && ok "SHA256SUMS-libs lists four libraries" || bad "SHA256SUMS-libs missing or not four lines"
# the licence and the facts the package's duties read
[ "$(cat "$t/w1/result/inst/COPYING.LGPLv2.1")" = "$(cat "$t/good-src/ffmpeg-9.1/COPYING.LGPLv2.1")" ] && ok "the tarball's LGPL text was copied to inst/COPYING.LGPLv2.1" || bad "inst/COPYING.LGPLv2.1 is missing or changed"
facts=$t/w1/result/inst/FFMPEG-FACTS.txt
if [ -f "$facts" ]; then
	grep -qx "version 9.1" "$facts" && grep -qx "url https://ffmpeg.org/releases/ffmpeg-9.1.tar.xz" "$facts" && grep -qx "tarball-size $(stat -c %s "$t/good.tar.xz")" "$facts" && grep -qx "tarball-sha256 $(sha_of "$t/good.tar.xz")" "$facts" && ok "FFMPEG-FACTS.txt has the version, address, size and SHA-256 of the pinned tarball" || bad "FFMPEG-FACTS.txt lacks the pinned tarball's facts: $(cat "$facts")"
	grep -qx "switches-sha256 $(sha_of "$t/switches.txt")" "$facts" && ok "FFMPEG-FACTS.txt has the switches file's SHA-256" || bad "FFMPEG-FACTS.txt has no right switches-sha256"
	grep -qx "libs-sha256 $(sha_of "$t/w1/result/inst/SHA256SUMS-libs")" "$facts" && ok "FFMPEG-FACTS.txt has the libraries' list SHA-256" || bad "FFMPEG-FACTS.txt has no right libs-sha256"
else bad "no FFMPEG-FACTS.txt after the good build"; fi

# 2. a changed byte is refused BEFORE unpacking (the work folder holds the tarball and nothing else)
cp "$t/good.tar.xz" "$t/flip.tar.xz"; printf '\x00' | dd of="$t/flip.tar.xz" bs=1 seek=100 conv=notrunc 2>/dev/null
run "one changed byte refused" refuse "SHA-256" --tarball "$t/flip.tar.xz" "$t/w2"
[ ! -e "$t/w2/source" ] && ok "nothing was unpacked after the refusal" || bad "the refused tarball was unpacked"

# 3. wrong size
cp "$t/good.tar.xz" "$t/long.tar.xz"; printf 'x' >> "$t/long.tar.xz"
run "wrong size refused" refuse "bytes and the pin says" --tarball "$t/long.tar.xz" "$t/w3"

# 4. work folder not empty
mkdir -p "$t/w4"; echo x > "$t/w4/leftover"
run "non-empty work folder refused" refuse "not empty" --tarball "$t/good.tar.xz" "$t/w4"
[ "$(cat "$t/w4/leftover")" = x ] && ok "the leftover file was not touched" || bad "the leftover file changed"

# 5. hostile tarballs WITH A MATCHING HASH (the pin is set to their hash): names, links, devices
hostile() {   # <label> <words> <tar options and members...>: made in a scratch folder
	local label=$1 words=$2; shift 2
	local d="$t/h-$label"; mkdir -p "$d/src"; mk_source ffmpeg-9.1 "$d/src"
	( cd "$d/src" && "$@" ) 
	mk_pin "$d/h.tar.xz"
	run "hostile: $label refused" refuse "$words" --tarball "$d/h.tar.xz" "$d/w"
	# every refusal is before unpacking except the one that needs the unpacked folder (no configure in it)
	if [ "$label" = nocfg ]; then return 0; fi
	[ ! -e "$d/w/source" ] && ok "hostile $label: nothing was unpacked" || bad "hostile $label: it was unpacked"
}
hostile dotdot "two dots" tar -cJf ../h.tar.xz --transform 's,^ffmpeg-9.1/README,ffmpeg-9.1/../evil,' ffmpeg-9.1
hostile absolute "not under ffmpeg-9.1\|absolute" tar -cJf ../h.tar.xz -P --transform 's,^ffmpeg-9.1/README,/tmp/evil,' ffmpeg-9.1
hostile otherTop "not under ffmpeg-9.1" tar -cJf ../h.tar.xz --transform 's,^ffmpeg-9.1/README,other/README,' ffmpeg-9.1
hostile symlink "not a file or a folder (l)" bash -c 'ln -s /etc/passwd ffmpeg-9.1/link && tar -cJf ../h.tar.xz ffmpeg-9.1'
hostile hardlink "not a file or a folder (h)" bash -c 'ln ffmpeg-9.1/README ffmpeg-9.1/README2 && tar -cJf ../h.tar.xz ffmpeg-9.1'
hostile oddname "outside A-Z" bash -c 'echo x > "ffmpeg-9.1/we ird;name" && tar -cJf ../h.tar.xz ffmpeg-9.1'
hostile nocfg "no ffmpeg-9.1/configure" bash -c 'rm ffmpeg-9.1/configure && tar -cJf ../h.tar.xz ffmpeg-9.1'
# a tarball with no LGPL text: the build is refused (the package could not carry the licence)
d="$t/h-nolicence"; mkdir -p "$d/src"; mk_source ffmpeg-9.1 "$d/src"; rm "$d/src/ffmpeg-9.1/COPYING.LGPLv2.1"; ( cd "$d/src" && tar -cJf ../h.tar.xz ffmpeg-9.1 ); mk_pin "$d/h.tar.xz"
run "a tarball with no COPYING.LGPLv2.1 refused" refuse "no COPYING.LGPLv2.1" --tarball "$d/h.tar.xz" "$d/w"
mk_pin "$t/good.tar.xz"
# not an xz file at all, hash matching
echo "plain text, not xz" > "$t/plain.tar.xz"; mk_pin "$t/plain.tar.xz"
run "not an xz file refused" refuse "not a good xz" --tarball "$t/plain.tar.xz" "$t/w5"
mk_pin "$t/good.tar.xz"

# 6. the switches file: forbidden and odd words
for sw in "--enable-gpl" "--enable-version3" "--enable-nonfree" "--enable-shared" "--enable-libx264" "--enable-openssl" "--prefix=/usr" "--cc=evil" "--disable-x;rm" '--enable-demuxer=$(id)'; do
	printf '%s\n' "--disable-everything" "$sw" > "$t/sw-bad.txt"
	SW="$t/sw-bad.txt" run "switch $sw refused" refuse "refused:" --tarball "$t/good.tar.xz" "$t/wsw-$RANDOM"
done
: > "$t/sw-empty.txt"; echo "# only a comment" >> "$t/sw-empty.txt"
SW="$t/sw-empty.txt" run "empty switches file refused" refuse "holds no switch" --tarball "$t/good.tar.xz" "$t/wsw-empty"

# 7. the pin file: a pin whose address is not ffmpeg.org over https, a short hash, a missing line
sed 's,https://ffmpeg.org,http://example.org,' "$t/pin.txt" > "$t/pin-bad.txt"; cp "$t/pin.txt" "$t/pin-good.txt"; cp "$t/pin-bad.txt" "$t/pin.txt"
run "an address that is not https://ffmpeg.org refused" refuse "pinned address" --tarball "$t/good.tar.xz" "$t/wp1"
sed 's/^sha256 \(.\{10\}\).*/sha256 \1/' "$t/pin-good.txt" > "$t/pin.txt"
run "a short hash refused" refuse "64 lower-case" --tarball "$t/good.tar.xz" "$t/wp2"
grep -v '^size' "$t/pin-good.txt" > "$t/pin.txt"
run "a pin with no size refused" refuse "no single 'size'" --tarball "$t/good.tar.xz" "$t/wp3"
cp "$t/pin-good.txt" "$t/pin.txt"

# 8. same bytes twice: the stand-in is steady so --twice passes; a stand-in that writes the time into the libraries must FAIL it
run "--twice passes on steady libraries" pass "" --twice --tarball "$t/good.tar.xz" "$t/w8"
STUB_TIME=1 run "--twice refuses libraries that differ" refuse "different libraries" --twice --tarball "$t/good.tar.xz" "$t/w9"

# 8b. --configure-only (added 2026-12-21): ends after configure, builds and installs nothing, hands out what configure wrote and lists the enabled components by name
run "--configure-only passes" pass "" --configure-only --tarball "$t/good.tar.xz" "$t/w13"
co=$LAST
[ -f "$t/w13/one/build/configure.args" ] && ok "--configure-only: configure ran, out of the tree" || bad "--configure-only: configure did not run"
[ ! -e "$t/w13/one/inst" ] && [ ! -e "$t/w13/one/build/make.log" ] && [ ! -e "$t/w13/result" ] && ok "--configure-only: nothing was built or installed" || bad "--configure-only: something was built or installed"
[ -f "$t/w13/components/config_components.h" ] && ok "--configure-only: what configure wrote is copied out to read" || bad "--configure-only: no components folder"
printf '%s' "$co" | grep -q "enabled DECODER (1): H264 " && printf '%s' "$co" | grep -q "enabled DEMUXER (1): MOV " && ok "--configure-only: the enabled decoders and demuxers are listed by name, the one set to 0 is not" || bad "--configure-only: the component list is wrong: $co"
run "--twice with --configure-only is refused" refuse "cannot be given together" --twice --configure-only --tarball "$t/good.tar.xz" "$t/w14"

# 9. words on the command line
run "an unknown word is refused" refuse "unknown word" --bogus "$t/w10"
run "two work folders are refused" refuse "two work folders" --tarball "$t/good.tar.xz" "$t/w11" "$t/w12"

if [ "$fails" -ne 0 ]; then echo "build-ffmpeg-test: $fails FAILED" >&2; exit 1; fi
echo "build-ffmpeg-test: all passed"
