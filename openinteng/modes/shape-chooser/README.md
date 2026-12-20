# openinteng/modes/shape-chooser/

inteng's Shape Chooser (every shape the level holds from an outside file), and the placement picker that takes its place for Object Placement > Create > With shape: tiles of shapes, each with its picture.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/files` 8, `renderer/shared` 5, `engine/core` 3, `engine/level` 1, `modes/shared` 1, `platform/linux/include` 1, `platform/shared` 1 (20 in all)
- other modes it includes: `modes/shape-mode` 3, `modes/texture-map` 1 (4 in all)
- included by: `engine/core` 5, `engine/harness` 1, `renderer/d3d9` 1 (7 in all)
- other modes that include it: `modes/object-placement` 5, `modes/construction` 3, `modes/texture-map` 3, `modes/hierarchy` 2, `modes/strategy-data` 2, `modes/waypoint` 2, `modes/light-sourcing` 1, `modes/path` 1, `modes/sky-map` 1, `modes/track-editing` 1 (21 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `shape_chooser` (.cpp, .h): the list the Shape Chooser screen offers: every shape the level holds from an outside file, with its name, number and counts
- `shape_picker_screen` (.cpp, .h): THE PLACEMENT PICKER on the screen: opened by Object Placement > Create > With shape > Choose, in place of inteng's one-at-a-time Shape Chooser
- `shape_picker` (.cpp, .h): THE PLACEMENT PICKER, its pure part: which tiles it shows, where each one is on the screen, what a key, a click or the wheel does
- `shape_picker_pictures` (.cpp): a placement picker tile's PICTURE read and decoded
