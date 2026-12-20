# openinteng/modes/light-sourcing/

inteng's Light Sourcing: a light picked by a click, its keys and fields, which lights are on and whether the doors are closed, Save Intensities through inteng's lighting calculation and its shadow test, Edge > Soft, and Object Placement's lighting.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 26, `engine/level` 15, `engine/files` 9, `modes/shared` 8, `engine/model` 5, `engine/harness` 4, `modes/shared/fields` 4, `platform/windows` 3, `modes/shared/widgets` 2, `renderer/shared` 2, and 3 more folders (81 in all)
- other modes it includes: `modes/object-placement` 18, `modes/module-linking` 13, `modes/strategy-data` 7, `modes/construction` 6, `modes/hierarchy` 5, `modes/adjacent-modules` 4, `modes/track-editing` 4, `modes/texture-map` 3, `modes/waypoint` 3, `modes/point-editing` 2, and 4 more folders (70 in all)
- included by: `engine/core` 30, `engine/harness` 7, `engine/level` 1, `modes/shared` 1, `modes/shared/fields` 1 (40 in all)
- other modes that include it: `modes/hierarchy` 16, `modes/strategy-data` 14, `modes/texture-map` 14, `modes/waypoint` 14, `modes/object-placement` 8, `modes/track-editing` 8, `modes/construction` 7, `modes/path` 7 (88 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `light_edit` (.cpp, .h): inteng's Light Sourcing keys as functions on the open level, with no screen: drop a light, copy and paste one, remove one
- `light_keys` (.cpp, .h): Light Sourcing's KEYS as functions on the open level, as inteng's frame reads them: the selected light's attributes, I, U, O, Shift + and Shift -
- `light_intensities_edit` (.cpp, .h): Light Sourcing's Save Intensities for Game and for Tools
- `light_paste` (.cpp, .h): Light Sourcing's V with a PLACED light copied: a new placed object is made at the camera, as inteng's FUN_004ac080 -> FUN_004abb00 makes it
- `light_pick` (.cpp, .h): which light a click on the level's view means, as plain sums a test can drive
- `light_state` (.cpp, .h): Light Sourcing's own state, the part inteng keeps in memory and never writes to a light's chunk: which lights are ON, and whether the doors are CLOSED
- `shape_soften_edit` (.cpp, .h): Light Sourcing's Edge > Soft on the open level: the selected object's shape gets its vertex normals made again from a typed angle
- `placement_lighting` (.cpp, .h): Object Placement's LIGHTING
- `light_maths` (.cpp, .h): inteng's lighting calculation as functions: what one light gives one vertex, and the values a vertex's colour is saved as
- `light_scene` (.cpp, .h): the open level's lights and shapes as inteng's lighting calculation wants them, and the calculation for a whole level
- `light_screen` (.cpp): LIGHT SOURCING: the light picked by a click, its fields, its keys, Enter and Leave
- `light_shadows` (.cpp, .h): inteng's shadow test for the lighting calculation: is the straight line from a vertex to a light's place free of every polygon of the level's shapes

Also here: `movable_light`.
