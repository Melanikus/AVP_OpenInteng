# openinteng/modes/texture-map/

inteng's Texture Map: one polygon's picture, texture coordinates and flags read and changed, the texture window, the mode's keys and colours, Rename Texture and Replace Texture, and a picture imported as a texture of the level (a RIM).

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 59, `engine/model` 32, `engine/level` 27, `engine/files` 19, `modes/shared` 15, `engine/harness` 8, `modes/shared/fields` 8, `platform/windows` 7, `modes/shared/widgets` 4, `renderer/d3d9` 4, and 3 more folders (192 in all)
- other modes it includes: `modes/object-placement` 36, `modes/module-linking` 24, `modes/light-sourcing` 14, `modes/construction` 12, `modes/hierarchy` 12, `modes/strategy-data` 12, `modes/adjacent-modules` 8, `modes/track-editing` 8, `modes/waypoint` 6, `modes/point-editing` 5, and 5 more folders (151 in all)
- included by: `engine/core` 16, `engine/harness` 3, `platform/linux/stand-ins` 1 (20 in all)
- other modes that include it: `modes/hierarchy` 8, `modes/object-placement` 7, `modes/strategy-data` 6, `modes/waypoint` 6, `modes/track-editing` 4, `modes/construction` 3, `modes/light-sourcing` 3, `modes/path` 3, `modes/video` 2, `modes/shape-chooser` 1, and 1 more folders (44 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `texture_window_paint` (.cpp, .h): what the Texture Map's TEXTURE WINDOW screen draws on the game's frame: the picture, the outline of the polygon's coordinates over it
- `uv_edit` (.cpp, .h): the host side of the Texture Map mode's data: reading one polygon's picture, texture coordinates and flag word from the open level
- `texture_keys` (.cpp, .h): which keys the Texture Map mode takes for itself
- `texture_shared` (.cpp, .h): the Texture Map's SHARED calls, for every part of the mode that edits polygons
- `bitmap_edit_screen` (.cpp, .h): TEXTURE MAP'S "RENAME TEXTURE..." AND "REPLACE TEXTURE...", the commands: what they ask and say
- `texture_add` (.cpp, .h): ONE OF THE GAME'S OWN PICTURES ADDED TO THE OPEN LEVEL'S LIST, the way Texture Map's import adds one, with no file made
- `texture_import_screen` (.cpp, .h): THE RIM IMPORT PAGE
- `image_import` (.cpp, .h): A USER'S PICTURE READ FOR A TEXTURE
- `bitmap_edit` (.cpp, .h): Texture Map's Rename Texture... and Replace Texture...: the files and the level's bytes
- `texture_colour_pick` (.cpp): the Texture Map's colours: Select Colour and Apply Colour
- `texture_colour_table` (.h): INTENG'S 256 COLOURS, the ones Texture Map's Select Colour shows as a 16 x 16 grid
- `texture_import` (.cpp, .h): a picture made a texture of the open level, from the user's file to the level's list

Also here: `texture_import_form`, `texture_loop_waits`, `texture_map_screen`, `texture_nodes`, `texture_submodes`.
