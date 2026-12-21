#!/usr/bin/env bash
# check-system-ffmpeg-package.sh: PROVES THAT THE LINUX PACKAGE SHIPS NO FFMPEG, and that the one library of ours that loads the system's FFmpeg is what it should be. Written 2026-12-21 for AVP_OpenInteng.
# AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/check-system-ffmpeg-package.sh <package folder> <our library's file name> [--tar <the package's tar file>]
#
# The package (a folder of files, as the release's job makes it, and the tar made of it) holds the editor program and ONE library of ours that is given the user's FFmpeg at run time (dlopen). Each of these
# is read from what is IN the files, not from what a log says (Tao 3), and every one that fails is said (all of them, not the first):
#   1. NO FILE named like FFmpeg's (libav*, libsw*, libpostproc*, anything with ffmpeg in its name, in any case, a link too) is in the folder, and none in the tar's list;
#   2. the program asks for no library of FFmpeg's (readelf's NEEDED holds no libav*, libsw* or libpostproc*);
#   3. our library is a 64-bit shared object with NO run path (so no folder of the build machine is searched), asks for EXACTLY libavformat.so.60, libavcodec.so.60, libavutil.so.58, libswresample.so.4
#      and the C and C++ runtime (libc.so.6, the dynamic loader ld-linux-x86-64.so.2, which holds the thread-local storage call, libstdc++.so.6, libgcc_s.so.1), has no soname other than its own file name, and is not bigger than OI_VIDEO_SYSTEM_MOST_BYTES (default 2 MiB:
#      a library that holds a copy of FFmpeg would be far bigger);
#   4. our library EXPORTS exactly one symbol, oi_video_system_table (nm -D --defined-only): the loader asks for that one thing and nothing else leaks out.
# Gives back 0, or 1 saying why, or 2 when it is not used right. The test is tools/check-system-ffmpeg-package-test.sh.
set -u
folder=${1:-}; lib=${2:-}; tarfile=""
if [ "${3:-}" = "--tar" ]; then tarfile=${4:-}; [ -n "$tarfile" ] || { echo "usage: --tar needs a file" >&2; exit 2; }; elif [ -n "${3:-}" ]; then echo "usage: check-system-ffmpeg-package.sh <package folder> <our library's file name> [--tar <file>]" >&2; exit 2; fi
[ -n "$folder" ] && [ -n "$lib" ] || { echo "usage: check-system-ffmpeg-package.sh <package folder> <our library's file name> [--tar <file>]" >&2; exit 2; }
[[ "$lib" =~ ^[A-Za-z0-9._-]+$ ]] && [[ "$lib" != .* ]] || { echo "usage: the library's file name is a plain name" >&2; exit 2; }
[ -d "$folder" ] || { echo "usage: $folder is not a folder" >&2; exit 2; }
most=${OI_VIDEO_SYSTEM_MOST_BYTES:-2097152}
[[ "$most" =~ ^[0-9]{1,10}$ ]] || { echo "usage: OI_VIDEO_SYSTEM_MOST_BYTES is a number of bytes" >&2; exit 2; }
failed=0
bad() { echo "refused: $1" >&2; failed=$((failed + 1)); }
named='^(lib(av|sw|postproc)|.*ffmpeg)'

# 1. no file of FFmpeg's, in the folder and in the tar's list
found=$(find "$folder" \( -type f -o -type l \) -printf '%P\n' 2>/dev/null | while IFS= read -r p; do b=${p##*/}; shopt -s nocasematch; [[ "$b" =~ $named ]] && echo "$p"; done)
[ -z "$found" ] || bad "the package holds a file named like FFmpeg's: $(printf '%s' "$found" | tr '\n' ' ')"
if [ -n "$tarfile" ]; then
	[ -f "$tarfile" ] || bad "no tar file at $tarfile"
	if [ -f "$tarfile" ]; then
		listing=$(tar -tf "$tarfile" 2>/dev/null) || bad "tar cannot read $tarfile"
		infound=$(printf '%s\n' "$listing" | while IFS= read -r p; do b=${p##*/}; shopt -s nocasematch; [[ "$b" =~ $named ]] && echo "$p"; done)
		[ -z "$infound" ] || bad "the tar holds a file named like FFmpeg's: $(printf '%s' "$infound" | tr '\n' ' ')"
		[ "$(printf '%s\n' "$listing" | grep -c -E "(^|/)$lib\$")" -eq 1 ] || bad "the tar does not hold $lib exactly once"
	fi
fi

# 2. the program asks for nothing of FFmpeg's
program=$folder/open_inteng
if [ -f "$program" ] && [ ! -L "$program" ]; then
	pneeded=$(LC_ALL=C readelf -d -- "$program" 2>/dev/null | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p')
	[ -n "$pneeded" ] || bad "readelf finds no libraries asked for by the program (is it an ELF program?)"
	printf '%s\n' "$pneeded" | grep -q -i -E '^lib(av|sw|postproc)' && bad "the program asks for FFmpeg's library: $(printf '%s\n' "$pneeded" | grep -i -E '^lib(av|sw|postproc)' | tr '\n' ' ')"
else
	bad "the package has no program open_inteng (a plain file)"
fi

# 3 and 4. our library
path=$folder/$lib
if [ -f "$path" ] && [ ! -L "$path" ]; then
	header=$(LC_ALL=C readelf -h -- "$path" 2>/dev/null)
	if [ -z "$header" ]; then bad "$lib is not an ELF file readelf can read"
	else
		printf '%s\n' "$header" | grep -q 'Class: *ELF64' || bad "$lib is not 64-bit"
		printf '%s\n' "$header" | grep -q 'Type: *DYN' || bad "$lib is not a shared object"
		dynamic=$(LC_ALL=C readelf -d -- "$path" 2>/dev/null)
		runpath=$(printf '%s\n' "$dynamic" | sed -n 's/.*(\(RUNPATH\|RPATH\)).*\[\(.*\)\]/\2/p')
		[ -z "$runpath" ] || bad "$lib has a run path ('$runpath'): none is allowed"
		soname=$(printf '%s\n' "$dynamic" | sed -n 's/.*(SONAME).*\[\(.*\)\]/\1/p')
		[ -z "$soname" ] || [ "$soname" = "$lib" ] || bad "$lib has the soname '$soname': none, or its own name"
		needed=$(printf '%s\n' "$dynamic" | sed -n 's/.*(NEEDED).*\[\(.*\)\]/\1/p' | LC_ALL=C sort | tr '\n' ' ')
		want=$(printf '%s\n' libavformat.so.60 libavcodec.so.60 libavutil.so.58 libswresample.so.4 libc.so.6 ld-linux-x86-64.so.2 libstdc++.so.6 libgcc_s.so.1 | LC_ALL=C sort | tr '\n' ' ')
		[ "$needed" = "$want" ] || bad "$lib asks for: $needed and the list is exactly: $want"
		size=$(stat -c %s -- "$path")
		[ "$size" -le "$most" ] || bad "$lib is $size bytes, more than $most: a copy of FFmpeg may be inside it"
		exported=$(nm -D --defined-only -- "$path" 2>/dev/null | awk '{ print $NF }' | LC_ALL=C sort -u | tr '\n' ' ')
		[ "$exported" = "oi_video_system_table " ] || bad "$lib exports: ${exported:-nothing}and the list is exactly: oi_video_system_table"
	fi
else
	bad "the package has no $lib (a plain file)"
fi

if [ "$failed" -ne 0 ]; then echo "check-system-ffmpeg-package: $failed refused" >&2; exit 1; fi
echo "checked: the package holds no file of FFmpeg's$([ -n "$tarfile" ] && echo " (and the tar's list is the same)"); open_inteng asks for none; $lib asks for exactly the system's four and the C and C++ runtime, has no run path, and exports only oi_video_system_table"
exit 0
