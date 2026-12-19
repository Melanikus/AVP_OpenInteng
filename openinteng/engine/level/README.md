# openinteng/engine/level/

The open level, as the game loaded it and as the next save writes it: its objects and one key for each (`level_objects`, `object_key`), its settings chunks, the edit store every edit goes through (`level_store`), the save, a shape read and put back (`shape_edit`), an object's strategy found (`strategy_lookup`), which file object a game module is (`module_site`), and AvPx's own block in a level (`avpx_data`) with the records only AvPx reads (switches, parents, the cage, riders).

## What it may use, and what uses it

May use engine/ and platform/. Never renderer/ or modes/: those use it.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/files` 12, `engine/core` 4, `engine/model` 4, `modes/track-editing` 4, `modes/shared/fields` 3, `modes/strategy-data` 3, `modes/object-placement` 2, `modes/shared` 2, `engine/harness` 1, `modes/light-sourcing` 1, and 3 more folders (39 in all)
- included by: `engine/core` 52, `modes/object-placement` 36, `modes/strategy-data` 30, `modes/texture-map` 27, `modes/waypoint` 24, `modes/hierarchy` 21, `modes/construction` 15, `modes/light-sourcing` 15, `modes/module-linking` 13, `modes/sky-map` 13, and 11 more folders (307 in all)
- against the rule above: `modes/track-editing` 4, `modes/shared/fields` 3, `modes/strategy-data` 3, `modes/object-placement` 2, `modes/shared` 2, `modes/light-sourcing` 1, `modes/module-linking` 1, `modes/sky-map` 1, `renderer/d3d9` 1 (18 in all). A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `level_objects` (.cpp, .h): the open level's objects, as the game loaded them, for the object list
- `shape_edit` (.cpp, .h): the host side of the shape model: reading an object's shape from the open level, and putting a changed shape's numbers back through the edit store
- `level_chunks` (.cpp, .h): finding a level's own settings chunks in the level that's open
- `strategy_lookup` (.cpp, .h): from what's selected in the editor to that object's strategy, the AVPSTRAT chunk inside it, in the level that's open
- `level_store` (.h): the editor's open level as the edit path's PayloadStore
- `polygon_items` (.cpp, .h): which of the game's ITEMS a polygon of the level FILE is, and the other way round
- `level_save` (.cpp, .h): Save writes the level OVER the file it was opened from, keeping the one before as "<file>.bak"
- `alt_locations_edit` (.cpp, .h): an object's alternate locations in the OPEN level: read them into the editor's state and write them back, as inteng's load and save do
- `avpx_data` (.cpp, .h): AVPX'S OWN BLOCK IN A LEVEL, AVPXDATA: the records only AvPx reads, kept and changed by kind
- `module_site` (.cpp, .h): which object of the level file a module of the game is, by the module's name and its place
- `level_image` (.h): the walking of a level's bytes that the edits which rebuild an object's chunks share: the level as the next save writes it, its top chunks
- `object_key` (.cpp, .h): ONE KEY FOR EACH OBJECT OF THE OPEN LEVEL, and one way back from a key to its object

Also here: `avpx_switch`, `avpx_parents`, `avpx_cage`, `avpx_only_notice`, `avpx_pieces_mark`, `level_own_name`, `level_reopen`, `object_number`, `avpx_riders`, `level_settings`, `object_header`, `avpx_data_level`, `avpx_parent_kind`, `avpx_parent_sums`, `avpx_riders_level`, `polygon_items_read`.
