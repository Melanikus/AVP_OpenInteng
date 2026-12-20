# openinteng/modes/hierarchy/

inteng's Hierarchy mode: a model's hierarchy shown and played with the game's own code, its commands and their data side, a shape's texture animation (TEXTANIM) read and put back, and placed hierarchies with their strategies in Object Placement.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 52, `engine/level` 21, `engine/model` 18, `engine/files` 15, `modes/shared` 11, `engine/harness` 8, `modes/shared/fields` 8, `platform/windows` 6, `modes/shared/widgets` 4, `renderer/shared` 4, and 3 more folders (153 in all)
- other modes it includes: `modes/object-placement` 36, `modes/module-linking` 24, `modes/light-sourcing` 16, `modes/construction` 14, `modes/strategy-data` 12, `modes/adjacent-modules` 8, `modes/texture-map` 8, `modes/track-editing` 8, `modes/shape-mode` 6, `modes/waypoint` 6, and 4 more folders (148 in all)
- included by: `engine/core` 21, `engine/harness` 6, `modes/shared` 1 (28 in all)
- other modes that include it: `modes/texture-map` 12, `modes/strategy-data` 11, `modes/waypoint` 10, `modes/construction` 6, `modes/light-sourcing` 5, `modes/object-placement` 5, `modes/path` 5, `modes/track-editing` 5, `modes/point-editing` 1, `modes/shape-mode` 1 (61 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `anim_edit` (.cpp, .h): the TEXTANIM chunk of a shape, read from the open level and put back
- `hierarchy_view` (.cpp, .h): the Hierarchy mode's view, a model drawn and played with the GAME'S OWN code
- `hierarchy_player` (.cpp, .h): plays a model's hierarchy with the GAME'S OWN code, for Hierarchy mode's view
- `placed_hierarchy_strategy` (.cpp, .h): a PLACED HIERARCHY's strategy, written into the level's bytes
- `hierarchy_mode` (.cpp, .h): the Hierarchy mode's commands as the editor runs them: what each asks, what it checks, what it does to the open level
- `hierarchy_edit` (.cpp, .h): the data side of inteng's Hierarchy-mode commands that add, take away, rename or resize a chunk: Copy Hierarchy
- `hierarchy_screen` (.cpp): THE HIERARCHY SCREEN: its text lines and keys, entering it, its clicks, the model it shows and that model's sequences, and its forms
- `placed_hierarchy_screen` (.cpp): A PLACED HIERARCHY in Object Placement: the placed sounds, a placed hierarchy's selection, its frame, its edit, timing and sound windows
