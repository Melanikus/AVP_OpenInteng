# openinteng/modes/module-linking/

inteng's Module Linking: a module's links (its VMDARRAY items) loaded, edited and written back, AutoLink (its rules, its run on a worker thread, what the screen shows meanwhile, its ".mlf" files read as hostile input), Add Reverse Links, Select With Centres, the polygon counts (Base > Show Poly Counts' list, `poly_counts`, and the count Show All paints by, `module_poly_count`), and Link with AVP (inteng's live link with a running debug build of the game).

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/level` 13, `engine/files` 7, `engine/core` 4, `modes/shared` 1, `platform/linux/include` 1, `renderer/d3d9` 1, `renderer/shared` 1 (28 in all)
- other modes it includes: `modes/object-placement` 6 (6 in all)
- included by: `engine/core` 51, `engine/harness` 12, `renderer/shared` 5, `engine/level` 1, `renderer/d3d9` 1, `renderer/opengl` 1 (71 in all)
- other modes that include it: `modes/hierarchy` 24, `modes/strategy-data` 24, `modes/texture-map` 24, `modes/waypoint` 24, `modes/light-sourcing` 13, `modes/construction` 12, `modes/object-placement` 12, `modes/path` 12, `modes/track-editing` 12, `modes/adjacent-modules` 2 (159 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `autolink_scene` (.cpp, .h): the level's modules as AutoLink and the adjacency generator want them: each module with a shape the model reads, its place and its extents
- `module_links` (.cpp, .h): a module's links as inteng keeps them while Module Linking edits them, loaded from the module's VMDARRAY items and written back as items
- `autolink_edit` (.cpp, .h): Module Linking's AutoLink > Module, Environment, Module and Environment on the open level
- `autolink_mlf` (.cpp, .h): AutoLink's "Load from file": the module views a ".mlf" file next to the level names, as a HOSTILE INPUT
- `autolink_runner` (.cpp, .h): AutoLink > Module / Environment run on a WORKER THREAD while the view goes on
- `autolink_show` (.cpp, .h): what the screen shows while AutoLink runs
- `autolink_show_draw` (.cpp, .h): AutoLink's display while a run is on
- `module_links_clean` (.cpp, .h): Module Linking's start takes every link that names no module out of the level's links
- `module_poly_count` (.cpp, .h): inteng's "how many polygons does this module draw, with every module it sees", which Module Linking's Show All paints by
- `pick_centre` (.cpp, .h): Module Linking's "Select With Centres": which module a click takes when the flag is on, as plain sums a test can drive
- `poly_counts` (.cpp, .h): Module Linking's polygon counts, as plain functions over the open level
- `reverse_links` (.cpp, .h): Module Linking's AutoLink > Add Reverse Links on the open level, EXACTLY as inteng's FUN_004c86b0 and FUN_004c60a0 do it

Also here: `autolink_portal`, `module_link_avp`, `autolink_views`, `autolink_rules`, `autolink_pass`, `autolink_records`, `autolink_run`, `module_link_avp_editor`.
