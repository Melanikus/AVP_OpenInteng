# openinteng/engine/model/

Plain models of what a level file holds, read from bytes and put back into bytes, with no window, no game and no Windows, so each is tested alone: the field model (what each number means, where it is, what it may hold) and its tables, shapes and their sums, texture coordinates and texture animation, the shape slicer, a Smacker video's header read as hostile input, the message numbers, pictures (RIM, palettes), sounds' WAV checks, the undo ring.

## What it may use, and what uses it

May use engine/ and platform/. Never renderer/ or modes/: those use it.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/common` 5 (5 in all)
- included by: `modes/texture-map` 32, `modes/hierarchy` 18, `modes/shape-mode` 16, `engine/core` 15, `modes/object-placement` 12, `modes/shared/fields` 10, `modes/strategy-data` 10, `modes/construction` 8, `engine/files` 6, `modes/waypoint` 6, and 8 more folders (164 in all)
- against the rule above: nothing

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `texture_anim` (.cpp, .h): a shape's TEXTANIM chunk as numbers, put back into bytes, and the pure edits of the Texture Map mode's Anim menu on one polygon's record
- `topology_match` (.cpp, .h): the matching of two patches of polygons by how they are joined, for Texture Map's Copy Texturing > From Multiple and To Multiple
- `uv_project` (.cpp, .h): the Texture Map commands WRAP and TILE: new texture coordinates for the corners of the selected polygons
- `shape_model` (.cpp, .h): a shape's points, polygons, normals and extents, read from the bytes of its chunks and put back into bytes
- `field_model` (.h): The field model: what each number in a level file means, where it is, and what values it may take
- `uv_model` (.cpp, .h): a shape's texture coordinates and the names of its pictures, read from the bytes of the chunks and put back into bytes
- `shape_maths` (.cpp, .h): the numbers inteng works out about a shape: its radius, its extents, the point Recentre aims at, and moving a whole shape
- `bitmap_add` (.cpp, .h): a new picture named in a level's BMPNAMES list, in the level's bytes
- `smk_header` (.cpp, .h): a Smacker video's header read as HOSTILE input, before any decoder sees a byte, and what the editor says about a message FMV
- `rim_write` (.cpp, .h): a paletted picture written as a RIM, the game's own texture file, in the form every stock level texture has
- `shape_pieces` (.h): what crosses between Shape Mode's screen and the slicer that breaks a shape into pieces: the shape going in, the numbers that choose the cuts
- `shape_slicer` (.cpp, .h): breaks a shape into pieces with straight cuts, with no editor, game or Windows code, so it is tested alone

Also here: `texture_quad`, `texture_window`, `alt_locations`, `frame_sound_index`, `hierarchy_collections`, `hierarchy_name`, `message_numbers`, `sequence_speed`, `shape_merge`, `tracks_fields`, `wav_check`, `ai_fields`, `c_shape_text`, `game_pictures`, `image_fit`, `multinode`, `palette_quantize`, `picture_keep`, `sequence_names`, `shape_pieces_chunks`, `shape_soften`, `sound_dir_add`, `texture_area`, `texture_colour`, `tracks_readers`, `undo_ring`, `uv_nodes`, `acoustics_fields`, `chunk_families`, `chunk_fields`, `chunk_fields_acoustics`, `chunk_fields_ai`, `chunk_fields_tracks`, `chunk_rules`, `field_bytes`, `message_numbers_table`, `name_kinds`, `name_model`, `shape_hull`, `strategy_fields`, `strategy_rules`.
