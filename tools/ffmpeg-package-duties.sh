#!/usr/bin/env bash
# ffmpeg-package-duties.sh: what the Linux package owes for FFmpeg's LGPL, made and then checked. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/ffmpeg-package-duties.sh licence   <FFmpeg install folder> <package folder>   puts the licence text in licences/ and the notice in licences/README.txt
#   bash tools/ffmpeg-package-duties.sh readme    <FFmpeg install folder>                    prints the lines for the package's README.txt
#   bash tools/ffmpeg-package-duties.sh buildlines <FFmpeg install folder>                   prints the lines for the package's BUILD.txt
#   bash tools/ffmpeg-package-duties.sh check     <package folder> with|without              refuses (exit 1, in words) when a package that has the decoder lacks a duty, or one that has not mentions FFmpeg
#
# THE DUTIES (FFmpeg is LGPL 2.1 or later, built here without any GPL, version 3 or non-free part, and linked in as static libraries):
#   1. the licence text: licences/ffmpeg-COPYING.LGPLv2.1.txt, the text the pinned tarball carries (the GNU Lesser General Public License, version 2.1);
#   2. the notice: licences/README.txt says that FFmpeg <version> is linked into open_inteng, WHERE ITS EXACT SOURCE IS (the pinned address and the tarball's SHA-256), WHERE THE CONFIGURE LINE IS
#      (tools/ffmpeg-configure-switches.txt in this release's source, and its SHA-256), and how to put another FFmpeg build in (the libraries are static: rebuild open_inteng from this release's
#      source with -DOI_FFMPEG_DECODER=ON -DOI_FFMPEG_SOURCE=<your FFmpeg source> -DOI_FFMPEG_BUILD=<your build>, which is the relinking the licence asks to be possible);
#   3. BUILD.txt says the same facts in numbers: the version, the tarball's address, size and SHA-256, the switches file's SHA-256 and each of the four libraries' SHA-256.
# THE INPUT IS THE BUILD'S OWN, and is read as input from outside all the same: <install>/FFMPEG-FACTS.txt (written by tools/build-ffmpeg.sh) is held to plain shapes before any word of it is used.
# A package WITHOUT the decoder is unchanged: its check ("without") refuses any file under licences/ named for FFmpeg and any word FFmpeg in README.txt, BUILD.txt or licences/README.txt.
# The test is tools/ffmpeg-package-duties-test.sh.
set -eu
refuse() { echo "refused: $1" >&2; exit 1; }
cmd=${1:-}
licenceName=ffmpeg-COPYING.LGPLv2.1.txt

# fact <install folder> <key>: the one value of a line "<key> <value>" in FFMPEG-FACTS.txt, in a plain shape (checked per key), or a refusal
fact() {
	local file=$1/FFMPEG-FACTS.txt v shape
	[ -f "$file" ] && [ ! -L "$file" ] || refuse "no $file (tools/build-ffmpeg.sh makes it)"
	v=$(sed -n "s/^$2 \([^ ]*\)\$/\1/p" "$file")
	[ "$(printf '%s\n' "$v" | grep -c .)" -eq 1 ] || refuse "FFMPEG-FACTS.txt has no single '$2' line"
	case "$2" in
		version) shape='^[0-9]+\.[0-9]+(\.[0-9]+)?$' ;;
		url) shape='^https://ffmpeg\.org/releases/ffmpeg-[0-9.]+\.tar\.xz$' ;;
		tarball-size) shape='^[0-9]{1,9}$' ;;
		tarball-sha256|switches-sha256|patches-sha256|libs-sha256) shape='^[0-9a-f]{64}$' ;;
		patches) shape='^[1-9][0-9]{0,2}$' ;;
		*) refuse "no shape for $2" ;;
	esac
	[[ "$v" =~ $shape ]] || refuse "FFMPEG-FACTS.txt's '$2' is not in the shape a plain $2 has"
	printf '%s' "$v"
}

lgpl_ok() {   # <file>: the GNU LGPL version 2.1's own words in its first lines
	[ -f "$1" ] && [ ! -L "$1" ] && head -n 5 -- "$1" | grep -q 'GNU LESSER GENERAL PUBLIC LICENSE' && head -n 5 -- "$1" | grep -q 'Version 2.1, February 1999'
}

case "$cmd" in
	licence)
		inst=${2:-}; stage=${3:-}
		[ -d "$inst" ] && [ -d "$stage/licences" ] && [ -f "$stage/licences/README.txt" ] || refuse "usage: licence <install folder> <package folder holding licences/README.txt>"
		lgpl_ok "$inst/COPYING.LGPLv2.1" || refuse "$inst/COPYING.LGPLv2.1 is not the GNU Lesser General Public License, version 2.1"
		[ ! -e "$stage/licences/$licenceName" ] || refuse "licences/$licenceName is there already"
		version=$(fact "$inst" version); url=$(fact "$inst" url); tsha=$(fact "$inst" tarball-sha256); ssha=$(fact "$inst" switches-sha256); pcount=$(fact "$inst" patches); psha=$(fact "$inst" patches-sha256)
		install -m 0644 "$inst/COPYING.LGPLv2.1" "$stage/licences/$licenceName"
		{
			echo
			echo "ffmpeg: FFmpeg $version (the libraries libavformat, libavcodec, libavutil and libswresample), linked into open_inteng as static libraries, to read the videos Video mode imports (licences/$licenceName, the GNU Lesser General Public License, version 2.1; FFmpeg is built without any GPL, version 3 or non-free part). Its complete source: $url (SHA-256 $tsha). Its exact configure line: tools/ffmpeg-configure-switches.txt in the source of this release (SHA-256 $ssha; BUILD.txt says it again). Our changes to it: the patches in tools/ffmpeg-patches/ in the source of this release ($pcount patches, applied in number order, list SHA-256 $psha), applied to that source before it is built. The libraries are static: to put another build of FFmpeg in, rebuild open_inteng from this release's source (the commit in BUILD.txt, https://github.com/Melanikus/AVP_OpenInteng) with -DOI_FFMPEG_DECODER=ON -DOI_FFMPEG_SOURCE=<your FFmpeg source folder> -DOI_FFMPEG_BUILD=<the folder it was built in>."
		} >> "$stage/licences/README.txt"
		echo "made licences/$licenceName and the FFmpeg notice in licences/README.txt"
		;;
	readme)
		inst=${2:-}; [ -d "$inst" ] || refuse "usage: readme <install folder>"
		version=$(fact "$inst" version)   # (read first, on a line of its own: a refusal inside the text below would end only the sub-shell and leave the version empty)
		echo "FFmpeg $version (LGPL 2.1 or later) is linked into open_inteng, for the videos Video mode imports. licences/README.txt says where its exact source and our configure line are, and licences/$licenceName is its licence."
		;;
	buildlines)
		inst=${2:-}; [ -d "$inst" ] || refuse "usage: buildlines <install folder>"
		sums=$inst/SHA256SUMS-libs
		[ -f "$sums" ] && [ "$(wc -l < "$sums")" -eq 4 ] || refuse "no SHA256SUMS-libs of four libraries in $inst"
		# every fact is read first, each on a line of its own (a refusal inside the text of an echo would end only the sub-shell, and the line would be made with the word missing)
		version=$(fact "$inst" version); url=$(fact "$inst" url); size=$(fact "$inst" tarball-size); tsha=$(fact "$inst" tarball-sha256); ssha=$(fact "$inst" switches-sha256); pcount=$(fact "$inst" patches); psha=$(fact "$inst" patches-sha256); lsha=$(fact "$inst" libs-sha256)
		[ "$(sha256sum < "$sums" | cut -d' ' -f1)" = "$lsha" ] || refuse "SHA256SUMS-libs is not the file FFMPEG-FACTS.txt says (its libs-sha256)"
		echo "FFmpeg $version (LGPL 2.1 or later), four static libraries linked into open_inteng:"
		echo "  source: $url, $size bytes, SHA-256 $tsha"
		echo "  configure switches: tools/ffmpeg-configure-switches.txt, SHA-256 $ssha"
		echo "  patches: tools/ffmpeg-patches/, $pcount patches applied in number order, list SHA-256 $psha"
		echo "  the libraries' SHA-256:"
		sed 's/^\([0-9a-f]\{64\}\)  \(lib[a-z]*\.a\)$/    \1  \2/' "$sums"
		;;
	check)
		stage=${2:-}; mode=${3:-}
		[ -d "$stage" ] && { [ "$mode" = with ] || [ "$mode" = without ]; } || refuse "usage: check <package folder> with|without"
		files="$stage/README.txt $stage/BUILD.txt $stage/licences/README.txt"
		for f in $files; do [ -f "$f" ] || refuse "the package has no ${f#$stage/}"; done
		if [ "$mode" = without ]; then
			named=$(find "$stage" -type f -iname '*ffmpeg*' -print -quit)
			[ -z "$named" ] || refuse "a package without the decoder holds a file named for FFmpeg: ${named#$stage/}"
			# shellcheck disable=SC2086
			! grep -qi ffmpeg $files || refuse "a package without the decoder says FFmpeg in $(grep -li ffmpeg $files | sed "s|$stage/||" | tr '\n' ' ')"
			echo "checked: the package says nothing of FFmpeg, as it holds none"
			exit 0
		fi
		lgpl_ok "$stage/licences/$licenceName" || refuse "licences/$licenceName is missing or is not the GNU Lesser General Public License, version 2.1"
		version=$(sed -n 's/^FFmpeg \([0-9][0-9.]*\) (LGPL 2.1 or later), four static libraries linked into open_inteng:$/\1/p' "$stage/BUILD.txt")
		[[ "$version" =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?$ ]] || refuse "BUILD.txt has no line 'FFmpeg <version> (LGPL 2.1 or later), four static libraries linked into open_inteng:'"
		url="https://ffmpeg.org/releases/ffmpeg-$version.tar.xz"
		grep -q "^  source: $url, [0-9]\{1,9\} bytes, SHA-256 [0-9a-f]\{64\}\$" "$stage/BUILD.txt" || refuse "BUILD.txt does not say the tarball's address, size and SHA-256 of FFmpeg $version"
		grep -q "^  configure switches: tools/ffmpeg-configure-switches.txt, SHA-256 [0-9a-f]\{64\}\$" "$stage/BUILD.txt" || refuse "BUILD.txt does not say the configure switches file and its SHA-256"
		grep -q "^  patches: tools/ffmpeg-patches/, [1-9][0-9]* patches applied in number order, list SHA-256 [0-9a-f]\{64\}\$" "$stage/BUILD.txt" || refuse "BUILD.txt does not say our patches (tools/ffmpeg-patches/, their number and the SHA-256 of their list)"
		for lib in libavcodec.a libavformat.a libavutil.a libswresample.a; do
			grep -q "^    [0-9a-f]\{64\}  $lib\$" "$stage/BUILD.txt" || refuse "BUILD.txt does not say the SHA-256 of $lib"
		done
		note=$(grep -c "^ffmpeg: FFmpeg $version " "$stage/licences/README.txt" || true)
		[ "$note" -eq 1 ] || refuse "licences/README.txt has $note notices for FFmpeg $version, and must have one"
		line=$(grep "^ffmpeg: FFmpeg $version " "$stage/licences/README.txt")
		case "$line" in *"licences/$licenceName"*) ;; *) refuse "the notice does not name licences/$licenceName" ;; esac
		case "$line" in *"Its complete source: $url (SHA-256 "*) ;; *) refuse "the notice does not say where FFmpeg's complete source is (its address and SHA-256)" ;; esac
		case "$line" in *"tools/ffmpeg-configure-switches.txt"*"(SHA-256 "*) ;; *) refuse "the notice does not say where the configure line is (tools/ffmpeg-configure-switches.txt and its SHA-256)" ;; esac
		case "$line" in *"tools/ffmpeg-patches/"*"list SHA-256 "*) ;; *) refuse "the notice does not say where our patches are (tools/ffmpeg-patches/ and the SHA-256 of their list)" ;; esac
		case "$line" in *"-DOI_FFMPEG_DECODER=ON"*"-DOI_FFMPEG_SOURCE="*"-DOI_FFMPEG_BUILD="*) ;; *) refuse "the notice does not say how another FFmpeg build is put in (-DOI_FFMPEG_DECODER=ON, -DOI_FFMPEG_SOURCE=, -DOI_FFMPEG_BUILD=)" ;; esac
		# the notice and BUILD.txt say the same hashes
		for h in $(printf '%s' "$line" | grep -o 'SHA-256 [0-9a-f]\{64\}' | cut -d' ' -f2); do
			grep -q "SHA-256 $h\$" "$stage/BUILD.txt" || refuse "the notice names the SHA-256 $h, which BUILD.txt does not say"
		done
		grep -q 'FFmpeg' "$stage/README.txt" || refuse "README.txt does not say that FFmpeg is in the package"
		echo "checked: the package carries FFmpeg $version's licence, its notice (source and configure line) and its facts in BUILD.txt"
		;;
	*)
		echo "usage: ffmpeg-package-duties.sh licence|readme|buildlines|check ..." >&2; exit 2 ;;
esac
