# openinteng/modes/point-editing/

inteng's Point Editing: Select As > Vertex and Create poly (`poly_edit`), and the vertex selection click (`vertex_pick`).

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/model` 5, `engine/core` 1, `engine/files` 1, `engine/level` 1 (8 in all)
- other modes it includes: `modes/object-placement` 2, `modes/hierarchy` 1 (3 in all)
- included by: `engine/core` 8, `engine/harness` 2 (10 in all)
- other modes that include it: `modes/texture-map` 5, `modes/hierarchy` 4, `modes/strategy-data` 4, `modes/waypoint` 4, `modes/construction` 3, `modes/light-sourcing` 2, `modes/object-placement` 2, `modes/path` 2, `modes/track-editing` 2 (28 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `poly_edit` (.cpp, .h): Texture Map's POLY EDIT group, first piece: Select As > Vertex and Create poly
- `vertex_pick` (.cpp, .h): Hierarchy's VERTEX SELECTION click, as inteng's FUN_00485290 does it, in plain sums a test can drive
