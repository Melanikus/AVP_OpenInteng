# openinteng/modes/video/

Video mode (AvPx's, not inteng's): a user's own video, dropped on the window or browsed, checked before anything opens it, read through Windows' Media Foundation, cut, its level and volume set, and encoded into an AvP message film by the Smacker encoder (`video_import`, `video_make` and `smk_encoder` are built as a library of their own, `projects/windows/videomake_static.vcxproj`); and the FMV preview of the data folder's films.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 8, `engine/model` 5, `modes/shared` 3, `platform/windows` 3, `platform/linux/include` 2, `modes/shared/widgets` 1, `renderer/d3d9` 1 (23 in all)
- other modes it includes: `modes/texture-map` 2, `modes/object-placement` 1 (3 in all)
- included by: `engine/core` 6, `engine/files` 5, `platform/linux/stand-ins` 2 (13 in all)
- other modes that include it: `modes/texture-map` 3, `modes/object-placement` 2, `modes/strategy-data` 2 (7 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `video_import` (.cpp, .h): IMPORT VIDEO: a user's own MP4 / AVI / WMV made into what an AvP message FMV holds
- `video_drop` (.cpp, .h): A VIDEO FILE HANDED TO THE EDITOR, by a drag and drop onto its window in Video mode or by Load > Browse..., checked before anything opens it
- `video_mode_screen` (.cpp, .h): Video mode's screen
- `fmv_preview` (.cpp, .h): the FMV preview: an FMV of the data folder played in the editor, over the window that asked for it, through the Smacker decoder (libsmackerdec)
- `fmv_files` (.cpp, .h): the user's FMVs as the game finds them, for the editor to list and check
- `video_mode` (.cpp, .h): Video mode's engine: the loaded video, its cut, its fit, its volume, and the save
- `fmv_sound_stream` (.cpp, .h): an FMV preview's SOUND, STREAMED
- `smacker_dll` (.cpp, .h): the Smacker decoder (libsmackerdec) as the FMV preview calls it: a table of the library's functions
- `smk_encoder` (.cpp, .h): a user's video made into an AvP message video through the Smacker encoder, libsmackerenc, and written out, for the editor's Video mode
- `video_make` (.cpp, .h): WHAT IS DONE TO A READ VIDEO before it is encoded, for the editor's Video mode, in its own library
- `video_mode_layout` (.cpp, .h): WHERE THE VIDEO SCREEN PUTS THINGS, as plain numbers with no drawing, so a test can check every place
