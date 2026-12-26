# openinteng/modes/strategy-data/

inteng's Strategy Data: an object's strategy found and edited, in inteng's own views and as forms of our own, enemies' and generators' strategies, virtual objects, the repair pass and Delete Multiple's obsolete switches.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 52, `engine/level` 30, `engine/files` 12, `modes/shared` 12, `engine/model` 10, `modes/shared/fields` 10, `engine/harness` 7, `platform/windows` 6, `modes/shared/widgets` 4, `renderer/shared` 4, and 3 more folders (152 in all)
- other modes it includes: `modes/object-placement` 39, `modes/module-linking` 24, `modes/light-sourcing` 14, `modes/construction` 12, `modes/hierarchy` 11, `modes/adjacent-modules` 8, `modes/track-editing` 8, `modes/waypoint` 7, `modes/texture-map` 6, `modes/point-editing` 4, and 6 more folders (147 in all)
- included by: `engine/core` 24, `engine/harness` 6, `engine/level` 3, `modes/shared/fields` 1 (34 in all)
- other modes that include it: `modes/hierarchy` 12, `modes/texture-map` 12, `modes/waypoint` 12, `modes/light-sourcing` 7, `modes/construction` 6, `modes/object-placement` 6, `modes/path` 6, `modes/track-editing` 6 (67 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `strategy_edit` (.cpp, .h): from an object's ID to its strategy's bytes in the store, and an edit of one field of them
- `strategy_views` (.cpp, .h): Strategy Data's Edit Strategy views, one per strategy kind, as inteng draws them
- `generator_strategy` (.cpp, .h): an ENEMY's or a GENERATOR's strategy, written into the level's bytes
- `strategy_mode` (.cpp, .h): inteng's Strategy mode commands that change the level's data, one function each, keyed by the command number of the menu record that runs them
- `strategy_look` (.cpp, .h): how Strategy Data's level is drawn, white lines or textured, and who decides it: white only when Mode > Strategy Data: No Textures entered the screen, the textures otherwise
- `strategy_repair` (.cpp, .h): Strategy Data's REPAIR PASS and DELETE MULTIPLE's "Obsolete Switches", both read from inteng.exe
- `virtual_object` (.cpp, .h): Strategy mode's Create Virtual Object, as plain functions
- `movable_virtual_object` (.cpp): movable.h's adapter for a Strategy VIRTUAL OBJECT: its place read with VirtualObject_List and written with the new VirtualObject_SetPlace
- `strategy_data_screen` (.cpp): STRATEGY DATA'S SELECTION and the screens' picks and tints: the icon and list clicks, select by texture, the hidden modules, the placement pick
- `strategy_forms` (.cpp, .h): EDIT STRATEGY AS A FORM of our own drop-downs, number boxes and buttons
- `strategy_forms_modules` (.cpp): The modules' forms: 51 Lift, 50 Door, 57 Airlock, 59 Switch Door, 54 Platform Lift, 75 Fan, 64 Lighting Effects
- `strategy_forms_objects` (.cpp): The objects' forms: 62 Placed Object, 77 Volume of Death, 78 Self Destruct, 73 Message, 70 Mission Objective
- `strategy_forms_paths` (.cpp, .h): the things the paths' form rows ask of the editor, kept apart so the rows build and test without the editor's window and level

Also here: `strategy_forms_paths_editor`, `strategy_forms_switches`, `strategy_screen`.
