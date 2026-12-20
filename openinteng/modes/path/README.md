# openinteng/modes/path/

inteng's Path mode: the working path and its effects on the level's data, its tints, its properties form, its commands and prompts.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 24, `engine/level` 10, `engine/files` 5, `modes/shared` 5, `engine/harness` 4, `modes/shared/fields` 4, `engine/model` 3, `platform/windows` 3, `modes/shared/widgets` 2, `renderer/shared` 2, and 2 more folders (64 in all)
- other modes it includes: `modes/object-placement` 16, `modes/module-linking` 12, `modes/light-sourcing` 7, `modes/construction` 6, `modes/strategy-data` 6, `modes/hierarchy` 5, `modes/adjacent-modules` 4, `modes/track-editing` 4, `modes/texture-map` 3, `modes/waypoint` 3, and 4 more folders (72 in all)
- included by: `engine/core` 4, `engine/harness` 1 (5 in all)
- other modes that include it: `modes/strategy-data` 3, `modes/hierarchy` 2, `modes/texture-map` 2, `modes/waypoint` 2, `modes/construction` 1, `modes/light-sourcing` 1, `modes/object-placement` 1, `modes/track-editing` 1 (13 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `path_mode` (.cpp, .h): inteng's Path mode data effects on the level, as plain functions
- `path_screen` (.cpp): PATH MODE: the working path, its tints, its properties form, its commands and prompts
