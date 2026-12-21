#!/usr/bin/env bash
# ffmpeg-scan-set.sh: makes the two folders the scanners read for FFmpeg, from what tools/build-ffmpeg.sh just built. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/ffmpeg-scan-set.sh <the build's work folder> <a new folder for the scan set>
#
# WHY TWO FOLDERS (the plan of 2026-12-20, section 6): the code scanner (SAST) reads what the build COMPILES, and the composition scanner (SCA, unmanaged) reads the WHOLE release, because it scores matched files
# over the release's files and a trimmed tree falls below the floor that is known to pass. Nothing is left out without being named, and nothing here is edited.
#   <out>/code/source/<path>     every file of FFmpeg's source the build compiled or read: each .c unit and each header, named by the compiler's own dependency files (-MMD, one .d for each unit), as PATCHED
#                                (byte for byte the files the libraries were built from; our patches are in them)
#   <out>/code/generated/<path>  every file the build's own configure wrote that was compiled or read (config.h, config_components.h, the lists): the code that is the build's, not the tarball's
#   <out>/sca/                   the tarball's own files, UNPATCHED, none removed (the tarball that tools/build-ffmpeg.sh checked against the pin: its SHA-256 is read again here and must be the one FFMPEG-FACTS.txt says)
#   <out>/SCAN-SET.txt           the counts, then "<sha256>  <path>" for every file of code/ (a re-run on the same build gives the same list), and what was not copied (system headers, named)
# Refuses, in words: a work folder that is not a finished build, a dependency file whose names are not plain, a name that leaves the two folders, a link, a file that is not plain, an out folder that is there.
set -euo pipefail
refuse() { echo "refused: $1" >&2; exit 1; }
[ $# -eq 2 ] || { echo "usage: bash tools/ffmpeg-scan-set.sh <work folder> <new scan-set folder>" >&2; exit 2; }
work=$1; out=$2
case "$work" in /*) ;; *) work=$PWD/$work ;; esac   # (the script changes folder below, so both are made absolute first)
case "$out" in /*) ;; *) out=$PWD/$out ;; esac
[ -d "$work/result/build" ] && [ -d "$work/result/inst" ] || refuse "$work is not a finished build (no result/build and result/inst)"
build=$(cd "$work/result/build" && pwd -P)
cd "$build"   # the names in the dependency files are relative to this folder
facts=$work/result/inst/FFMPEG-FACTS.txt
[ -f "$facts" ] && [ ! -L "$facts" ] || refuse "no FFMPEG-FACTS.txt in the build"
version=$(sed -n 's/^version \([0-9][0-9.]*\)$/\1/p' "$facts"); tsha=$(sed -n 's/^tarball-sha256 \([0-9a-f]\{64\}\)$/\1/p' "$facts")
[[ "$version" =~ ^[0-9]+\.[0-9]+(\.[0-9]+)?$ ]] && [[ "$tsha" =~ ^[0-9a-f]{64}$ ]] || refuse "FFMPEG-FACTS.txt has no plain version and tarball-sha256"
[ -d "$work/source/ffmpeg-$version" ] && [ ! -L "$work/source/ffmpeg-$version" ] || refuse "no source folder ffmpeg-$version in $work/source"
src=$(cd "$work/source/ffmpeg-$version" && pwd -P)
tarball=$work/ffmpeg.tar.xz
[ -f "$tarball" ] && [ ! -L "$tarball" ] || refuse "no tarball $tarball (the build keeps the one it checked)"
[ "$(sha256sum < "$tarball" | cut -d' ' -f1)" = "$tsha" ] || refuse "the tarball is not the one FFMPEG-FACTS.txt says (its SHA-256)"
[ ! -e "$out" ] || refuse "the scan-set folder $out is there already (it must be new)"
mkdir -p -- "$out/code/source" "$out/code/generated" "$out/sca"
out=$(cd "$out" && pwd -P)

units=0; copied=0
sys=$(mktemp); trap 'rm -f -- "$sys"' EXIT

copy_one() {   # <kind: source|generated> <path under that root> : copy it once, as it is, refusing a link or a file that is not plain
	local kind=$1 rel=$2 from to
	[[ "$rel" =~ ^[A-Za-z0-9._+/-]+$ ]] && [[ "$rel" != /* && "$rel" != *..* && "$rel" != ./* ]] || refuse "a file name in the dependency files is not plain or leaves the folder: $rel"
	if [ "$kind" = source ]; then from=$src/$rel; else from=$build/$rel; fi
	to=$out/code/$kind/$rel
	[ -e "$to" ] && return 0
	[ -f "$from" ] && [ ! -L "$from" ] || refuse "the build read $rel, and it is not a plain file in the ${kind} folder"
	mkdir -p -- "$(dirname "$to")"
	cp -- "$from" "$to"
	copied=$((copied + 1))
}

while IFS= read -r depfile; do
	[ ! -L "$depfile" ] || refuse "a dependency file is a link: ${depfile#$build/}"
	units=$((units + 1))
	# the dependency file is "target.o: dep dep \" lines: joined, the target dropped
	deps=$(sed -e ':a' -e '/\\$/N; s/\\\n//; ta' "$depfile" | sed -e 's/^[^:]*://')
	for dep in $deps; do
		[[ "$dep" =~ ^[A-Za-z0-9._+/-]+$ ]] || refuse "a name in the dependency file ${depfile#$build/} is not plain: ${dep:0:60}"
		# the path as it really is (the compiler writes src/..., ../ and ./ as it was given them; src is a link to the source folder)
		real=$(realpath -e -- "$dep" 2>/dev/null) || refuse "the dependency file ${depfile#$build/} names $dep, which is not there"
		case "$real" in
			"$src"/*) copy_one source "${real#$src/}" ;;
			"$build"/*) copy_one generated "${real#$build/}" ;;
			*) printf '%s\n' "$real" >> "$sys" ;;
		esac
	done
done < <(find "$build" -name '*.d' -type f ! -path "$build/src/*" | LC_ALL=C sort)
[ "$units" -gt 0 ] || refuse "the build has no dependency files (*.d): was it built with -MMD?"

# the composition scanner's folder: the tarball as it is
xz -t -- "$tarball" 2>/dev/null || refuse "the tarball is not a good xz file"
tar -xJf "$tarball" -C "$out/sca" --no-same-owner --no-same-permissions
[ "$(ls -A -- "$out/sca" | wc -l)" -eq 1 ] && [ -d "$out/sca/ffmpeg-$version" ] || refuse "the tarball did not unpack to its one folder ffmpeg-$version"
scaFiles=$(find "$out/sca" -type f | wc -l)

{
	echo "FFmpeg $version, tarball SHA-256 $tsha"
	echo "dependency files read (one for each compiled unit): $units"
	echo "files of source copied to code/source: $(find "$out/code/source" -type f | wc -l)"
	echo "files the build wrote copied to code/generated: $(find "$out/code/generated" -type f | wc -l)"
	echo "files in sca/ (the tarball, none removed): $scaFiles"
	echo "system headers named by the compiler and NOT copied (not ours): $(LC_ALL=C sort -u "$sys" | wc -l)"
	echo
	echo "code/ files and their SHA-256:"
	( cd "$out/code" && find . -type f | LC_ALL=C sort | while IFS= read -r f; do printf '  %s  %s\n' "$(sha256sum < "$f" | cut -d' ' -f1)" "${f#./}"; done )
	echo
	echo "system headers not copied:"
	LC_ALL=C sort -u "$sys" | sed 's/^/  /'
} > "$out/SCAN-SET.txt"
echo "scan set made in $out: $units units; $(find "$out/code" -type f | wc -l) files for the code scanner, $scaFiles for the composition scanner"
