# openinteng/modes/object-placement/

inteng's Object Placement: objects created, copied, deleted and moved, their types and headers, the five special objects (generators, bad guys, start positions, sounds, particle generators) and their windows, the placed sounds played with the game's own sound code, the Quick-create items, Move rel. to poly, the mouse turn on a surface; and AvPx's water surfaces, waterfalls and rain, with their gizmos and the picture grid.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 59, `engine/level` 36, `engine/files` 27, `modes/shared` 25, `engine/model` 12, `engine/harness` 4, `modes/shared/fields` 4, `modes/shared/widgets` 4, `platform/shared` 4, `platform/windows` 3, and 3 more folders (182 in all)
- other modes it includes: `modes/module-linking` 12, `modes/light-sourcing` 8, `modes/construction` 7, `modes/texture-map` 7, `modes/strategy-data` 6, `modes/track-editing` 6, `modes/hierarchy` 5, `modes/shape-chooser` 5, `modes/adjacent-modules` 4, `modes/shape-mode` 3, and 5 more folders (72 in all)
- included by: `engine/core` 82, `engine/harness` 16, `modes/shared` 4, `engine/level` 2, `engine/files` 1 (105 in all)
- other modes that include it: `modes/waypoint` 40, `modes/strategy-data` 39, `modes/hierarchy` 36, `modes/texture-map` 36, `modes/light-sourcing` 18, `modes/track-editing` 18, `modes/construction` 16, `modes/path` 16, `modes/module-linking` 6, `modes/adjacent-modules` 2, and 2 more folders (230 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `object_edit` (.cpp, .h): take an object out of the open level, or add a copy of one: the data side of inteng's &Delete and &Create
- `object_base` (.cpp, .h): inteng's Construction > Object > Set Base Module on the open level
- `object_make` (.cpp, .h): inteng's "make a placed object from a shape" as one function on the open level: the maker behind Object Placement's Quick-create items
- `move_rel_poly_edit` (.cpp, .h): Move rel. to poly done on the open level: the moving object's place and turn set from one polygon of another object's shape
- `object_type_edit` (.cpp, .h): inteng's Construction > Object > Change Object Type, Module and Placed, on the open level
- `placed_sounds_game` (.cpp, .h): Object Placement's SOUNDS played by the GAME's own sound code: the placed sounds as inteng plays them in its view, and the Sound Edit window's Play
- `special_mode` (.cpp, .h): Object Placement's commands for the five special objects: Create AVP generator, AVP Bad Guy, Player starting position, Sound and Particle Generator, and their Edit, Delete and Find
- `bad_guy_edit` (.cpp, .h): edobtype.dll's "Edit object properties" window for a BAD GUY as numbers: what its controls show for each type, and what OK makes of them
- `generator_settings` (.cpp, .h): edobtype.dll's "Generator Settings" window as numbers: what its controls show for a generator, and what OK makes of what is typed
- `move_rel_poly` (.cpp, .h): the sums of Move rel. to poly, exactly as inteng does them: plain numbers a test can drive
- `object_place_edit` (.cpp, .h): the object-placement items that read and change one object's header, through the edit store: finding an object by its name or ID, moving it
- `particle_edit` (.cpp, .h): inteng's own "Particle generator properties" window as numbers

Also here: `quick_create`, `shape_rescale_edit`, `simple_object_edit`, `sound_edit`, `special_objects_edit`, `placement_hierarchy_fly`, `placement_special_alt`, `avpx_rain`, `water_picture_grid`, `sound_import`, `water_look`, `water_look_game`, `avpx_rain_preview`, `surface_place`, `surface_turn`, `water_gizmo`, `water_options`, `waterfall_gizmo`, `avpx_rain_level`, `avpx_water`, `avpx_water_level`, `avpx_waterfall`, `avpx_waterfall_level`, `movable_placed_hierarchy`, `movable_placed_object`, `movable_special`, `special_alt_edit`, `special_windows`, `water_surface_gizmo`, `waterfall_sheet_gizmo`.
