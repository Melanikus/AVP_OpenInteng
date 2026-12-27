# openinteng/modes/construction/

inteng's Construction screen: its hub, Miscellaneous (Fix tears, Module Overlaps, Recalculate Normals and Extents, Find Small Modules), Delete Module's Data, Write Asc File and Write C File, and the modes it opens.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 29, `engine/level` 15, `engine/files` 13, `engine/model` 8, `modes/shared` 8, `engine/harness` 4, `modes/shared/fields` 4, `platform/windows` 3, `modes/shared/widgets` 2, `renderer/shared` 2, and 3 more folders (91 in all)
- other modes it includes: `modes/object-placement` 16, `modes/module-linking` 12, `modes/light-sourcing` 7, `modes/hierarchy` 6, `modes/strategy-data` 6, `modes/waypoint` 6, `modes/adjacent-modules` 4, `modes/track-editing` 4, `modes/point-editing` 3, `modes/shape-chooser` 3, and 4 more folders (75 in all)
- included by: `engine/core` 27, `engine/harness` 6 (33 in all)
- other modes that include it: `modes/hierarchy` 14, `modes/strategy-data` 12, `modes/texture-map` 12, `modes/waypoint` 12, `modes/object-placement` 7, `modes/track-editing` 7, `modes/light-sourcing` 6, `modes/path` 6 (76 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `asc_text` (.cpp, .h): the text of inteng's Write Asc File, line by line, from the numbers of asc_export.h and asc_level.h
- `fix_tears_all` (.cpp, .h): Construction > Miscellaneous > Fix tears between Objects: every pair of the level's non-placed objects welded by the single-pair weld of Fix tears
- `module_data_edit` (.cpp, .h): Delete Module's Data, the data side
- `module_overlaps` (.cpp, .h): Construction's Miscellaneous > Module Overlaps: the modules whose boxes overlap, drawn in the colour of how much
- `shape_recalc_edit` (.cpp, .h): Construction > Miscellaneous > Recalculate Normals and Extents, done over the open level through the edit store
- `small_modules` (.cpp, .h): inteng's Construction > Object > Find Small Modules: the search over the level's modules
- `write_c_file` (.cpp, .h): Construction > File > Write C File
- `hub_text` (.cpp, .h): the Construction hub's text lines under "View Distance"
- `asc_export` (.cpp, .h): the numbers inteng's Write Asc File puts in a .asc: for each object its vertices and faces, and the little marker box at the end
- `asc_level` (.cpp, .h): from a level to the numbers of inteng's Write Asc File: the walk over the objects and their shapes
- `construction_modes_screen` (.cpp): CONSTRUCTION'S MODES: Delete Module's Data and Merge Objects, the Shape Chooser, Adjacent Modules, the Entry Point Markers and their Fly

## Pages

- `openinteng/modes/construction/USING.md`: how a person uses Construction, key by key, with what the status line says and when a row refuses.
- `openinteng/modes/construction/STATE.md`: every variable the screen keeps, where it is set and let go of, and the hub's leave and start.
