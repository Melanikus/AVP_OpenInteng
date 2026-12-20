# openinteng/engine/files/

Files in and out: opening a level (`level_file`) and saving it as a copy (`save_copy`, `put_in_place`, `new_file_save`), Windows' "Open with" and opening at a place, a screenshot's context inside its PNG, a shape imported from its own file or extracted, RIM pictures saved, the game's folder found, Export Map, Fast Files, and the scan of the shapes at the first start.

## What it may use, and what uses it

May use engine/ and platform/. Never renderer/ or modes/: those use it.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 14, `engine/level` 6, `engine/model` 6, `modes/shared` 6, `modes/video` 5, `engine/harness` 1, `modes/object-placement` 1, `modes/shape-mode` 1, `modes/track-editing` 1, `renderer/d3d9` 1, and 1 more folders (43 in all)
- included by: `engine/core` 37, `modes/object-placement` 27, `modes/texture-map` 19, `modes/waypoint` 17, `modes/hierarchy` 15, `modes/construction` 13, `engine/level` 12, `modes/strategy-data` 12, `modes/shape-mode` 10, `modes/light-sourcing` 9, and 14 more folders (220 in all)
- against the rule above: `modes/shared` 6, `modes/video` 5, `modes/object-placement` 1, `modes/shape-mode` 1, `modes/track-editing` 1, `renderer/d3d9` 1, `renderer/shared` 1 (16 in all). A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `level_file` (.cpp, .h): opening a level to edit, and saving it back
- `save_copy` (.cpp, .h): where the editor's Save puts the level: a COPY in the folder for copies, never the file that was opened and never anything in the game's folder
- `open_with` (.cpp, .h): opening a level file given to the editor, as "AVP_OpenInteng.exe <file.rif>", which is what Windows' "Open with" does
- `png_meta` (.cpp, .h): a screenshot's context carried INSIDE its PNG file
- `shape_import` (.cpp, .h): inteng's "load a shape that the level doesn't hold yet, from the shape folder", as plain functions
- `put_in_place` (.h): A NEW FILE PUT IN PLACE OF AN OLD ONE, with nothing deleted that could be the only copy
- `open_at` (.cpp, .h): the editor opened at a place: `AVP_OpenInteng.exe <level> -at <x> <y> <z> <turn> <look> [<screen>]`
- `rim_save` (.cpp, .h): an imported texture saved as a new RIM file of the mapper's own, beside the game
- `game_folder` (.cpp, .h): THE GAME'S FOLDER ABOVE THE EDITOR'S, so a first start works out of the box
- `predator_tiles` (.cpp, .h): THE PREDATOR'S PICK-UPS AS TILES OF THE PLACEMENT PICKER
- `sha256_hex` (.h): the SHA-256 of some bytes, as 64 lowercase hex digits, made with the game's own SHA-256
- `shape_identity` (.cpp, .h): WHAT A SHAPE IS, known by its SHA-256

Also here: `shapes_start_screen`, `export_map`, `fast_files_ui`, `inteng_options_file`, `loose_pictures`, `new_file_save`, `pred_models`, `shape_extract`, `shape_resized`, `export_films`, `export_map_name`, `fast_files`, `shape_extract_files`, `shape_identity_data`, `shapes_disclaimer_ui`, `shapes_scanned`, `shapes_start`, `shapes_trigger`.
