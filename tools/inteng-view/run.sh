#!/usr/bin/env bash
# run.sh <build dir> <level name> [frames] [picture.png] [WIDTHxHEIGHT]: runs inteng_view in a private folder of links to the shared data (never in the data folder: the game writes its own files where it starts).
# The data is /home/avpx/avp-steam-data; the shaders are the game's (avpx/avpx/shaders, hlsl/ and glsl/ in it), linked as shaders/. Written 2026-12-19 by Vasquez for AVP_OpenInteng.
set -u
B=${1:?build dir}; shift
DATA=${INTENG_DATA:-/home/avpx/avp-steam-data}
RUN="$HOME/avp-run-view"
HERE=$(cd "$(dirname "$0")" && pwd)
SHADERS="$HERE/../../avpx/avpx/shaders"
[ -d "$SHADERS" ] || { echo "run.sh: no shaders folder at $SHADERS" >&2; exit 2; }
mkdir -p "$RUN" || exit 2
for entry in "$DATA"/*; do
	name=$(basename "$entry")
	case "$name" in shaders|CONFIG.CFG|ConsoleLog.txt|avp_log*.txt) continue ;; esac
	[ -e "$RUN/$name" ] || [ -L "$RUN/$name" ] || ln -s "$entry" "$RUN/$name"
done
ln -sfn "$SHADERS" "$RUN/shaders"

# INTENG_COPY_RIF=<a .rif file>: a COPY of it is made in this private folder, named Copy-<its name>.rif, and that is the level to open (the original is only read, never
# written). The folder avp_rifs becomes one of our own, holding a link to everything the data's has.
if [ -n "${INTENG_COPY_RIF:-}" ]; then
	[ -f "$INTENG_COPY_RIF" ] || { echo "run.sh: no file $INTENG_COPY_RIF" >&2; exit 2; }
	[ -L "$RUN/avp_rifs" ] && rm "$RUN/avp_rifs"
	mkdir -p "$RUN/avp_rifs" || exit 2
	for entry in "$DATA"/avp_rifs/*; do
		name=$(basename "$entry")
		[ -e "$RUN/avp_rifs/$name" ] || [ -L "$RUN/avp_rifs/$name" ] || ln -s "$entry" "$RUN/avp_rifs/$name"
	done
	copy="Copy-$(basename "${INTENG_COPY_RIF%.*}")"
	cp -f "$INTENG_COPY_RIF" "$RUN/avp_rifs/$copy.rif" || exit 2
	echo "run.sh: a copy of $INTENG_COPY_RIF is the level \"$copy\"" >&2
fi
cd "$RUN" || exit 2
echo "run.sh: pid $$ runs under timeout -k 5 ${INTENG_SECONDS:-60}" >&2   # exec keeps the pid: it is the timeout's, which kills the program
exec timeout -k 5 "${INTENG_SECONDS:-60}" "$B/inteng_view" "$@"   # the hard kill is outside the program: TERM at the time, KILL 5 s later
