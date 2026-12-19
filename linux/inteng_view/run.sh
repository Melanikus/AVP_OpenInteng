#!/usr/bin/env bash
# run.sh <build dir> <level name> [frames] [picture.png]: runs inteng_view in a private folder of links to the shared data (never in the data folder: the game writes its own files where it starts).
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
cd "$RUN" || exit 2
exec timeout "${INTENG_SECONDS:-120}" "$B/inteng_view" "$@"
