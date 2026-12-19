# openinteng/modes/shape-mode/

Shape Mode: one shape shown alone and the pieces its slicer breaks it into, its window and its help; and the shape edits around it: Merge Objects, Replace shape, an outside shape updated from its own rif file, the order shapes are looked for in, and the pure parts of the picker's live panes.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/model` 16, `engine/files` 10, `engine/level` 9, `engine/core` 6, `modes/shared` 5, `renderer/d3d9` 3, `renderer/shared` 1 (50 in all)
- other modes it includes: `modes/hierarchy` 1, `modes/texture-map` 1 (2 in all)
- included by: `engine/core` 16, `engine/harness` 2, `renderer/d3d9` 2, `engine/files` 1 (21 in all)
- other modes that include it: `modes/hierarchy` 6, `modes/strategy-data` 4, `modes/texture-map` 4, `modes/waypoint` 4, `modes/construction` 3, `modes/object-placement` 3, `modes/shape-chooser` 3, `modes/track-editing` 3, `modes/light-sourcing` 2, `modes/path` 2, and 1 more folders (35 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `shape_merge_edit` (.cpp, .h): Merge Objects, the part the shape model can't do: the level's bytes
- `shape_replace_edit` (.cpp, .h): Replace shape on the open level: a placed object is given another of the level's shapes
- `shape_search` (.cpp, .h): THE LOOKUP ORDER, where the editor finds a shape's file <name>.rif that the level doesn't hold yet
- `shape_update` (.cpp, .h): inteng's UPDATE OF AN OUTSIDE SHAPE FROM ITS OWN RIF FILE, as plain functions on bytes
- `shape_file_parts` (.cpp, .h): ONE SHAPE AS A SHAPE FILE, for the placement picker's tiles, pure: no file, no Windows, no chunk library
- `shape_mode` (.cpp, .h): SHAPE MODE, THE SCREEN THAT SHOWS ONE SHAPE ALONE AND THE PIECES IT BREAKS INTO
- `shape_mode_help` (.cpp, .h): SHAPE MODE'S HELP: what each item of the Shape menu does, and whether it changes the level
- `shape_mode_window` (.cpp, .h): SHAPE MODE'S SLICER WINDOW
- `shape_pane_pack` (.cpp, .h): THE LIVE PANES' STORE, ITS PURE PART: a shape's triangles, as the picker made them ready, packed into the corners and indices the card draws
- `shape_pane_plan` (.cpp, .h): THE LIVE PANES' FRAME, worked out before anything is drawn
- `shape_mode_origin` (.cpp, .h): WHICH SCREEN SHAPE MODE WAS ENTERED FROM, in a file of its own
- `shape_mode_read` (.cpp, .h): WHAT SHAPE MODE READS FROM A LEVEL FOR ONE PLACED OBJECT

Also here: `shape_mode_help_window`, `shape_pieces_write`.
