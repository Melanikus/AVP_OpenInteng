#!/usr/bin/env bash
# ffmpeg-refusal-proof.sh: proves, on the REAL pinned tarball, that tools/build-ffmpeg.sh refuses a tarball with ONE BYTE changed. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#
#   bash tools/ffmpeg-refusal-proof.sh <the verified tarball> <a work folder that does not exist yet>
#
# The CI job and the release job run it right after the build, with the tarball the build fetched and checked (<build work folder>/ffmpeg.tar.xz). It makes a copy, changes ONE byte in the middle of the copy (the
# size stays the pinned size, so it is the SHA-256 check, and nothing else, that has to catch it), and runs the build script on the copy. It passes only when ALL of these hold:
#   the script ends with a nonzero exit; its message says the SHA-256 is not the pinned one; and NOTHING of the copy was unpacked (no source folder, no configure, no build folder).
# POSITIVE CONTROL: before it changes anything it checks that the tarball it was given IS the pinned one (size and SHA-256, read from tools/ffmpeg-pin.txt), so a refusal is never the refusal of a wrong
# file that would be refused whatever its bytes. FFMPEG_PIN_FILE names another pin file, for tools/build-ffmpeg-test.sh only.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
pinFile=${FFMPEG_PIN_FILE:-$here/ffmpeg-pin.txt}
fail() { echo "ffmpeg-refusal-proof: FAILED: $1" >&2; exit 1; }
[ $# -eq 2 ] || { echo "usage: bash tools/ffmpeg-refusal-proof.sh <the verified tarball> <a new work folder>" >&2; exit 2; }
tarball=$1; work=$2
[ -f "$tarball" ] && [ ! -L "$tarball" ] || fail "the tarball $tarball is not a plain file"
[ ! -e "$work" ] || fail "the work folder $work is there already (it must be new)"

pin() { sed -n "s/^$1 \([^ #]*\)[[:space:]]*\(#.*\)\{0,1\}\$/\1/p" "$pinFile" | head -n 1; }
size=$(pin size); sha=$(pin sha256)
[ "$(stat -c %s "$tarball")" = "$size" ] || fail "the tarball is not the pinned size ($size): the proof needs the real, verified tarball"
[ "$(sha256sum < "$tarball" | cut -d' ' -f1)" = "$sha" ] || fail "the tarball is not the pinned one: the proof needs the real, verified tarball (the positive control)"

mkdir -p -- "$work"
cp -- "$tarball" "$work/one-byte-changed.tar.xz"
# one byte in the middle, made different from what it was (xor with 1): the size stays the same
middle=$((size / 2))
old=$(dd if="$work/one-byte-changed.tar.xz" bs=1 skip="$middle" count=1 2>/dev/null | od -An -tu1 | tr -d ' ')
new=$(( old ^ 1 ))
printf "$(printf '\\%03o' "$new")" | dd of="$work/one-byte-changed.tar.xz" bs=1 seek="$middle" conv=notrunc 2>/dev/null
[ "$(stat -c %s "$work/one-byte-changed.tar.xz")" = "$size" ] || fail "the changed copy has another size"
cmp -s "$tarball" "$work/one-byte-changed.tar.xz" && fail "the copy was not changed"
[ "$(cmp -l "$tarball" "$work/one-byte-changed.tar.xz" | wc -l)" -eq 1 ] || fail "more than one byte differs"

rc=0
out=$(bash "$here/build-ffmpeg.sh" --tarball "$work/one-byte-changed.tar.xz" "$work/build" 2>&1) || rc=$?
[ "$rc" -ne 0 ] || fail "the build script ACCEPTED a tarball with one byte changed"
printf '%s' "$out" | grep -q "SHA-256 is" || fail "the build script refused, but not by the SHA-256 (it said: ${out:0:200})"
[ ! -e "$work/build/source" ] && [ ! -e "$work/build/one" ] || fail "something of the changed tarball was unpacked or built"
echo "ffmpeg-refusal-proof: the real tarball with one byte changed (byte $middle, $old -> $new) was refused, by the SHA-256, before anything was unpacked"
