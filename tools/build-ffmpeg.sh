#!/usr/bin/env bash
# build-ffmpeg.sh: builds FFmpeg's four libraries for the Linux editor's Video mode from the PINNED tarball, and nothing else. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/build-ffmpeg.sh [--tarball <file>] [--twice | --configure-only] <work folder>
#
# THE ONE PLACE this is done: the pull request's Linux job and the release's Linux job both run this script, so a player's build and CI's are the same steps (the plan of 2026-12-20, kept with the project's documents).
# WHAT IT DOES, IN THIS ORDER, each step refusing in words and stopping everything after it:
#   1. reads tools/ffmpeg-pin.txt (version, address, size, SHA-256) and tools/ffmpeg-configure-switches.txt, and refuses a switch the plan forbids (--enable-gpl, --enable-version3, --enable-nonfree: LGPL only;
#      --enable-shared: static only; --enable-lib...: no outside library) or a switch that is not a plain word;
#   2. refuses a work folder that is there and not empty (it unpacks into an empty folder, never over something);
#   3. fetches the tarball from the pinned address over https only (or takes --tarball <file>, for the tests and for a tarball fetched and signature-checked by hand), at most the pinned size;
#   4. REFUSES UNLESS the file's size and SHA-256 are the pinned ones, BEFORE anything of it is opened: one changed byte stops here;
#   5. reads the tarball's list before extracting: only files and folders, plain names, nothing outside its one top folder ffmpeg-<version>, at most 20,000 entries and 400 MB; then extracts it with no user, group or mode taken from it;
#   5b. OUR PATCHES (added 2026-12-21): every patch in tools/ffmpeg-patches/ (0001-name.patch, 0002-..., numbered without a gap or a repeat, plain files, nothing else; a folder fallback/ is left out) is applied to the
#      unpacked source in number order, each with: patch -p1 --forward --fuzz=0 --no-backup-if-mismatch -r - (no fuzz: a patch that does not fit exactly stops everything), AFTER a look at the patch's own file names (a name outside
#      the source folder, an absolute name, ".." or a git rename/binary line is refused before patch reads it). The unpacked tarball is the only thing changed. A folder with no patch, or none, is refused: the build is the scanned one.
#   6. configures OUT OF THE SOURCE TREE (the source folder is never written), with the pinned switches, a prefix inside the work folder, and one switch of this script's own: -ffile-prefix-map, so that no folder of
#      this machine is in the libraries and the same tarball gives the same bytes on any machine;
#   7. builds (make, make install) with a fixed SOURCE_DATE_EPOCH and the C locale, and refuses unless exactly libavcodec.a, libavformat.a, libavutil.a and libswresample.a, and their headers, are in <work>/inst;
#   8. writes <work>/inst/SHA256SUMS-libs (the four libraries' hashes: what BUILD.txt and the same-bytes check read), copies the LGPL 2.1 text the tarball carries (COPYING.LGPLv2.1: refuses when it has none) to
#      <work>/inst/COPYING.LGPLv2.1, and writes <work>/inst/FFMPEG-FACTS.txt (version, address, size and SHA-256 of the tarball, the SHA-256 of the switches file, the SHA-256 of SHA256SUMS-libs): what the Linux package
#      says where FFmpeg's exact source and our configure line are (tools/ffmpeg-package-duties.sh reads these three files and nothing else of the build).
# --configure-only STOPS AFTER CONFIGURE (added 2026-12-21, the plan's "read the component list before the first make"): steps 1 to 6 run (the pin, the checks, the unpacking, configure out of the tree, in <work>/one/build) and then it ENDS: nothing is built
#   (no make, not even make -n), nothing is installed, no library exists. It copies what configure wrote to read into <work>/components/ (config.h, config_components.h, ffbuild/config.mak, the four lists configure makes: codec_list.c, parser_list.c,
#   demuxer_list.c, protocol_list.c, and bsf_list.c) and prints the enabled decoders, demuxers, parsers, protocols and bitstream filters by name with their counts. The compile list is read afterwards, by a person, from
#   <work>/one/build with make -n (it prints the compile commands and runs none; read the Makefile's own includes first) or from the Makefiles' object lists. It cannot be given with --twice. The same script
#   without the flag later runs the whole build in a NEW empty work folder (a work folder is never reused).
# --twice builds a second time, at the same path (the first build is moved to <work>/first), from the same verified tarball and refuses unless the four libraries are the same bytes: a build that cannot be repeated cannot be audited.
# THE TESTS: tools/build-ffmpeg-test.sh runs every refusal above with a stand-in tarball (a configure that only writes down what it was given), never FFmpeg's own configure and never the network.
# FFMPEG_PIN_FILE, FFMPEG_SWITCHES_FILE and FFMPEG_PATCHES_DIR name other files in place of the three above: for that test only; no workflow sets them.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
pinFile=${FFMPEG_PIN_FILE:-$here/ffmpeg-pin.txt}
switchesFile=${FFMPEG_SWITCHES_FILE:-$here/ffmpeg-configure-switches.txt}
patchesDir=${FFMPEG_PATCHES_DIR:-$here/ffmpeg-patches}
export LC_ALL=C SOURCE_DATE_EPOCH=1700000000
refuse() { echo "refused: $1" >&2; exit 1; }

tarball=""; twice=0; configureOnly=0; work=""
while [ $# -gt 0 ]; do
	case "$1" in
		--tarball) tarball=${2:-}; [ -n "$tarball" ] || refuse "--tarball needs a file"; shift 2 ;;
		--twice) twice=1; shift ;;
		--configure-only) configureOnly=1; shift ;;
		-*) refuse "unknown word $1" ;;
		*) [ -z "$work" ] || refuse "two work folders were given"; work=$1; shift ;;
	esac
done
[ -n "$work" ] || { echo "usage: build-ffmpeg.sh [--tarball <file>] [--twice | --configure-only] <work folder>" >&2; exit 2; }
[ "$twice" -eq 0 ] || [ "$configureOnly" -eq 0 ] || refuse "--twice and --configure-only cannot be given together: nothing is built after configure"

# ---- 1. the pin and the switches
[ -f "$pinFile" ] || refuse "no pin file $pinFile"
pin() { local v; v=$(sed -n "s/^$1 \([^ #]*\)[[:space:]]*\(#.*\)\{0,1\}\$/\1/p" "$pinFile" | head -n 2); [ "$(printf '%s\n' "$v" | grep -c .)" -eq 1 ] || refuse "the pin file has no single '$1' line"; printf '%s' "$v"; }
version=$(pin version); url=$(pin url); size=$(pin size); sha=$(pin sha256)
[[ "$version" =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?$ ]] || refuse "the pinned version is not a version number"
[ "$url" = "https://ffmpeg.org/releases/ffmpeg-$version.tar.xz" ] || refuse "the pinned address is not https://ffmpeg.org/releases/ffmpeg-$version.tar.xz"
[[ "$size" =~ ^[0-9]{1,9}$ ]] || refuse "the pinned size is not a number"
[[ "$sha" =~ ^[0-9a-f]{64}$ ]] || refuse "the pinned SHA-256 is not 64 lower-case hex letters"

[ -f "$switchesFile" ] || refuse "no switches file $switchesFile"
switches=()
cflags=(); ldflags=()
while IFS= read -r line; do
	word=$(printf '%s' "$line" | sed 's/[[:space:]]*#.*$//; s/^[[:space:]]*//; s/[[:space:]]*$//')
	[ -n "$word" ] || continue
	[[ "$word" =~ ^--[A-Za-z0-9][A-Za-z0-9=,_.+/:-]*$ ]] || refuse "a configure switch is not a plain word: $word"
	case "$word" in
		--enable-gpl*|--enable-version3*|--enable-nonfree*) refuse "$word: FFmpeg is built LGPL only" ;;
		--enable-shared*) refuse "$word: the libraries are static" ;;
		--enable-lib*|--enable-openssl*|--enable-gnutls*|--enable-mbedtls*|--enable-hardcoded-tables*) refuse "$word: no outside library is linked" ;;
		--prefix=*|--cc=*|--cxx=*|--host-cc=*|--cross-prefix=*|--sysroot=*|--arch=*|--target-os=*) refuse "$word: the script sets this itself or the build never sets it" ;;
		--extra-cflags=*) cflags+=("${word#--extra-cflags=}") ;;
		--extra-ldflags=*) ldflags+=("${word#--extra-ldflags=}") ;;
		*) switches+=("$word") ;;
	esac
done < "$switchesFile"
[ "${#switches[@]}" -gt 0 ] || refuse "the switches file holds no switch"

# ---- 2. the work folder: new or empty
if [ -e "$work" ]; then
	[ -d "$work" ] && [ -z "$(ls -A -- "$work")" ] || refuse "the work folder $work is there and is not empty"
fi
mkdir -p -- "$work"
work=$(cd "$work" && pwd -P)

# ---- 3 and 4. the tarball, checked before it is opened
if [ -n "$tarball" ]; then
	[ -f "$tarball" ] && [ ! -L "$tarball" ] || refuse "the tarball $tarball is not a plain file"
	cp -- "$tarball" "$work/ffmpeg.tar.xz"
else
	curl --silent --show-error --fail --proto '=https' --tlsv1.2 --max-redirs 0 --max-filesize "$size" --output "$work/ffmpeg.tar.xz" -- "$url" || refuse "the tarball could not be fetched from $url"
fi
got=$(stat -c %s "$work/ffmpeg.tar.xz")
[ "$got" = "$size" ] || refuse "the tarball is $got bytes and the pin says $size"
gotSha=$(sha256sum < "$work/ffmpeg.tar.xz" | cut -d' ' -f1)
[ "$gotSha" = "$sha" ] || refuse "the tarball's SHA-256 is $gotSha and the pin says $sha: nothing is unpacked"
echo "checked: the tarball is the pinned one (ffmpeg-$version, $size bytes, SHA-256 $sha)"

# ---- 5. its list, then the extraction
list=$(mktemp); trap 'rm -f -- "$list"' EXIT
xz -t -- "$work/ffmpeg.tar.xz" 2>/dev/null || refuse "the tarball is not a good xz file"
tar -tvJf "$work/ffmpeg.tar.xz" > "$list" 2>/dev/null || refuse "tar cannot read the tarball"
entries=0; bytes=0
while IFS= read -r line; do
	[[ "$line" =~ ^([-dlhbcps])([rwxsStT-]{9})\ +[^\ ]+\ +([0-9]+)\ +[0-9-]+\ +[0-9:]+\ (.*)$ ]] || refuse "a line of the tarball's list is not one the check reads: ${line:0:80}"
	kind=${BASH_REMATCH[1]}; fileBytes=${BASH_REMATCH[3]}; name=${BASH_REMATCH[4]}
	case "$kind" in -|d) ;; *) refuse "the tarball holds something that is not a file or a folder ($kind): $name" ;; esac
	[[ "$name" =~ ^[A-Za-z0-9._+/-]+$ ]] || refuse "a name in the tarball has a letter outside A-Z a-z 0-9 . _ + - /"
	[[ "$name" != /* && "$name" != *..* ]] || refuse "a name in the tarball is absolute or has two dots: $name"
	[ "${name%%/*}" = "ffmpeg-$version" ] || refuse "a name is not under ffmpeg-$version: $name"
	entries=$((entries + 1)); bytes=$((bytes + fileBytes))
	[ "$entries" -le 20000 ] || refuse "the tarball holds more than 20,000 entries"
	[ "$bytes" -le 400000000 ] || refuse "the tarball holds more than 400 MB"
done < "$list"
[ "$entries" -gt 0 ] || refuse "the tarball holds nothing"
mkdir -p -- "$work/source"
tar -xJf "$work/ffmpeg.tar.xz" -C "$work/source" --no-same-owner --no-same-permissions
src="$work/source/ffmpeg-$version"
[ -x "$src/configure" ] || refuse "the tarball has no ffmpeg-$version/configure"
[ "$(ls -A -- "$work/source" | wc -l)" -eq 1 ] || refuse "the tarball made more than its one top folder"
echo "unpacked: $entries entries, $bytes bytes"

# ---- 5b. our patches, in number order, no fuzz
[ -d "$patchesDir" ] && [ ! -L "$patchesDir" ] || refuse "no patches folder $patchesDir"
patchFiles=()
while IFS= read -r name; do
	[ "$name" != fallback ] || continue   # the patches kept for a case the series names itself: never applied here
	[[ "$name" =~ ^[0-9]{4}-[A-Za-z0-9._+-]+\.patch$ ]] || refuse "'$name' in the patches folder is not named NNNN-name.patch"
	[ -f "$patchesDir/$name" ] && [ ! -L "$patchesDir/$name" ] || refuse "the patch $name is not a plain file"
	patchFiles+=("$name")
done < <(ls -A -- "$patchesDir" | LC_ALL=C sort)
[ "${#patchFiles[@]}" -gt 0 ] || refuse "the patches folder $patchesDir holds no patch"
number=0
for name in "${patchFiles[@]}"; do
	number=$((number + 1)); want=$(printf '%04d' "$number")
	[ "${name:0:4}" = "$want" ] || refuse "the patches must be numbered $want, then the next, with no gap and no repeat: after $((number - 1)) patches comes $name"
done
for name in "${patchFiles[@]}"; do
	if grep -q -E '^(diff --git |rename (from|to) |copy (from|to) |GIT binary patch|Binary files )' "$patchesDir/$name"; then refuse "the patch $name is not a plain unified patch (a git rename, copy or binary line)"; fi
	while IFS= read -r file; do
		[ "$file" = /dev/null ] && continue
		[[ "$file" =~ ^[ab]/[A-Za-z0-9._+/-]+$ ]] && [[ "$file" != *..* ]] || refuse "the patch $name names a file outside the source folder, or not as a/<path> or b/<path>: $file"
	done < <(sed -n -E 's/^(---|\+\+\+)[[:space:]]+([^[:space:]]+).*$/\2/p' "$patchesDir/$name")
done
patchList=$(cd "$patchesDir" && sha256sum -- "${patchFiles[@]}")
for name in "${patchFiles[@]}"; do
	( cd "$src" && patch -p1 --forward --fuzz=0 --no-backup-if-mismatch -r - < "$patchesDir/$name" > "$work/patch-$name.log" 2>&1 ) || { tail -n 12 "$work/patch-$name.log" >&2; refuse "the patch $name does not apply to the pinned source (no fuzz allowed); nothing was configured"; }
done
patchCount=${#patchFiles[@]}
patchesSha=$(printf '%s\n' "$patchList" | sha256sum | cut -d' ' -f1)
echo "patched: $patchCount patches applied in order, no fuzz (list SHA-256 $patchesSha)"

# ---- 6 to 8. configure out of the tree, build, install, read back
extraC="${cflags[*]:-} -ffile-prefix-map=$work=. "    # (the last is this script's own)
extraL="${ldflags[*]:-}"

configure_into() {
	local dir=$1
	mkdir -p -- "$dir/build"
	( cd "$dir/build" && "$src/configure" --prefix="$dir/inst" "${switches[@]}" --extra-cflags="$extraC" --extra-ldflags="$extraL" > configure.log 2>&1 ) || { tail -n 20 "$dir/build/configure.log" >&2; refuse "configure failed (the log is $dir/build/configure.log)"; }
}

build_into() {
	local dir=$1
	configure_into "$dir"
	( cd "$dir/build" && make -j"$(nproc)" > make.log 2>&1 && make install > install.log 2>&1 ) || { tail -n 20 "$dir/build/make.log" >&2; refuse "the build failed (the logs are in $dir/build)"; }
	local libs; libs=$(cd "$dir/inst/lib" 2>/dev/null && ls -1 -- *.a 2>/dev/null | LC_ALL=C sort | tr '\n' ' ')
	[ "$libs" = "libavcodec.a libavformat.a libavutil.a libswresample.a " ] || refuse "the build made these libraries: '$libs', and it should make libavcodec.a libavformat.a libavutil.a libswresample.a"
	[ -f "$dir/inst/include/libavutil/avutil.h" ] || refuse "the build has no libavutil/avutil.h in its include folder"
	( cd "$dir/inst/lib" && sha256sum libavcodec.a libavformat.a libavutil.a libswresample.a > "$dir/inst/SHA256SUMS-libs" )
	# the licence the tarball carries, and the facts the package says (LGPL: where the exact source and the configure line are)
	[ -f "$src/COPYING.LGPLv2.1" ] && [ ! -L "$src/COPYING.LGPLv2.1" ] || refuse "the tarball has no COPYING.LGPLv2.1 (the licence text the package must carry)"
	cp -- "$src/COPYING.LGPLv2.1" "$dir/inst/COPYING.LGPLv2.1"
	{
		echo "version $version"
		echo "url $url"
		echo "tarball-size $size"
		echo "tarball-sha256 $sha"
		echo "switches-sha256 $(sha256sum < "$switchesFile" | cut -d' ' -f1)"
		echo "patches $patchCount"
		echo "patches-sha256 $patchesSha"
		echo "libs-sha256 $(sha256sum < "$dir/inst/SHA256SUMS-libs" | cut -d' ' -f1)"
	} > "$dir/inst/FFMPEG-FACTS.txt"
	echo "built in $dir/inst:"; sed 's/^/  /' "$dir/inst/SHA256SUMS-libs"
}

# --configure-only: what configure made, copied out to read and listed by name; nothing is built or installed
read_components() {
	local dir=$1 b="$1/build" out="$work/components" f
	mkdir -p -- "$out"
	for f in config.h config_components.h ffbuild/config.mak libavutil/avconfig.h libavcodec/codec_list.c libavcodec/parser_list.c libavcodec/bsf_list.c libavformat/demuxer_list.c libavformat/muxer_list.c libavformat/protocol_list.c; do
		# each copied with its path kept under components/ (libavcodec/codec_list.c stays libavcodec/codec_list.c), so a reader of the headers finds them where the build has them
		if [ -f "$b/$f" ] && [ ! -L "$b/$f" ]; then mkdir -p -- "$out/$(dirname "$f")" && cp -- "$b/$f" "$out/$f"; else echo "note: configure wrote no $f"; fi
	done
	echo "configure only: nothing was built or installed. What configure wrote to read is in $out"
	local kind
	for kind in DECODER DEMUXER PARSER PROTOCOL BSF HWACCEL ENCODER MUXER; do
		local names=""
		[ -f "$b/config_components.h" ] && names=$(grep -E "^#define CONFIG_[A-Z0-9_]+_$kind 1\$" "$b/config_components.h" | sed -E "s/^#define CONFIG_(.*)_$kind 1\$/\1/" | LC_ALL=C sort | tr "\n" " " || true)
		echo "enabled $kind ($(printf "%s" "$names" | wc -w)): $names"
	done
	echo "the compile list is read from $b with: make -n  (prints the compile commands, runs none; read the Makefile's includes first), or from the Makefiles' object lists; the four libraries to be built are libavutil, libavcodec, libavformat and libswresample"
}

if [ "$configureOnly" -eq 1 ]; then
	configure_into "$work/one"
	read_components "$work/one"
	exit 0
fi

if [ "$twice" -eq 1 ]; then
	# THE SECOND BUILD IS MADE AT THE SAME PATH AS THE FIRST (the first one is moved to $work/first): FFmpeg writes its own configure line, with the install folder in it, into libavutil (FFMPEG_CONFIGURATION, libavutil/version.c),
	# so two folders with two names are two different libraries. The same path is the same line; what the check compares is then the compiler's, the linker's and the archiver's own repeatability.
	build_into "$work/one"
	mv -- "$work/one" "$work/first"
	build_into "$work/one"
	cmp -s "$work/first/inst/SHA256SUMS-libs" "$work/one/inst/SHA256SUMS-libs" || { diff "$work/first/inst/SHA256SUMS-libs" "$work/one/inst/SHA256SUMS-libs" >&2 || true; refuse "two builds of the same tarball gave different libraries: a build that cannot be repeated cannot be audited"; }
	echo "checked: two builds gave the same four libraries, byte for byte"
	ln -s one "$work/result"
else
	build_into "$work/one"
	ln -s one "$work/result"
fi
echo "FFmpeg is built in $work/result/build (and installed in $work/result/inst): pass it to the editor's CMake as -DOI_FFMPEG_DECODER=ON -DOI_FFMPEG_SOURCE=$src -DOI_FFMPEG_BUILD=$work/result/build"
