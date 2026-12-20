# openinteng/modes/track-editing/

inteng's Track Editing: a track's sections and sounds, the pages of its bars, Copy Track and Paste Track Absolute, and a track played with the game's own track code.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 27, `engine/level` 11, `modes/shared` 8, `engine/files` 7, `engine/harness` 4, `engine/model` 4, `modes/shared/fields` 4, `platform/windows` 3, `modes/shared/widgets` 2, `renderer/shared` 2, and 2 more folders (74 in all)
- other modes it includes: `modes/object-placement` 18, `modes/module-linking` 12, `modes/light-sourcing` 8, `modes/construction` 7, `modes/strategy-data` 6, `modes/hierarchy` 5, `modes/adjacent-modules` 4, `modes/texture-map` 4, `modes/shape-mode` 3, `modes/waypoint` 3, and 4 more folders (75 in all)
- included by: `engine/core` 16, `engine/harness` 4, `engine/level` 4, `engine/files` 1, `modes/shared` 1 (26 in all)
- other modes that include it: `modes/hierarchy` 8, `modes/strategy-data` 8, `modes/texture-map` 8, `modes/waypoint` 8, `modes/object-placement` 6, `modes/construction` 4, `modes/light-sourcing` 4, `modes/path` 4 (50 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `track_edit` (.cpp, .h): Copy Track and Paste Track Absolute
- `track_play_game` (.cpp, .h): a track played with the GAME's own track code
- `track_editor` (.cpp, .h): inteng's Track Editing screen as a state machine over the open level: Edit Track and the commands of its pages 2 to 5
- `track_pages` (.cpp, .h): which page of the code-built bars Track Editing shows, by the track's state
- `movable_track_end` (.cpp, .h): where movable.h's TRACK SECTION END adapter finds the track being edited
- `track_edit_screen` (.cpp): TRACK EDITING: a track's copy and paste, its play in the level, and Track Editing's edits, its lines in the world and its frame
- `track_sections` (.cpp, .h): a track's sections and sounds as numbers, and what inteng's Track Editing screen does to them
