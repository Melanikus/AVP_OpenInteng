# openinteng/modes/acoustic/

Object Placement's Acoustic mode: the data side (`acoustic_mode`).

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/files` 1 (1 in all)
- other modes it includes: none
- included by: `engine/core` 4, `engine/harness` 1 (5 in all)
- other modes that include it: `modes/hierarchy` 2, `modes/strategy-data` 2, `modes/texture-map` 2, `modes/waypoint` 2, `modes/construction` 1, `modes/light-sourcing` 1, `modes/object-placement` 1, `modes/path` 1, `modes/track-editing` 1 (13 in all)
- against the rule above: nothing

## Main files

Each in its own words (the first sentence of its header).

- `acoustic_mode` (.cpp, .h): Object Placement's ACOUSTIC MODE, the data side
