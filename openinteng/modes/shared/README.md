# openinteng/modes/shared/

What several screens use: the level view (`level_view`: a level opened and drawn the game's own way, through the renderer's seams), inteng's dialogs (`dialogs`, `dialog_box`: the message box, Yes / No, the text dialog; `list_picker`: the list chooser), the editor's own file picker, for the systems whose file dialog is not Windows' (`file_picker`), the object list, the mouse gizmo and one way to move anything it moves (`gizmo`, `movable`), and the track lines of the three views. `fields/` holds the field panel; `widgets/` the UI kit's models.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and the other folders of modes/shared/. Never a mode's own folder: every mode may use this one.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 17, `engine/level` 4, `modes/object-placement` 4, `modes/shared/widgets` 4, `engine/files` 1, `modes/hierarchy` 1, `modes/light-sourcing` 1, `modes/track-editing` 1, `platform/linux/include` 1, `platform/shared` 1, and 2 more folders (37 in all)
- included by: `engine/core` 34, `modes/object-placement` 25, `modes/waypoint` 22, `modes/sky-map` 18, `modes/texture-map` 15, `modes/strategy-data` 12, `modes/hierarchy` 11, `modes/construction` 8, `modes/light-sourcing` 8, `modes/track-editing` 8, and 9 more folders (196 in all)
- against the rule above: `modes/object-placement` 4, `modes/hierarchy` 1, `modes/light-sourcing` 1, `modes/track-editing` 1 (7 in all). A later move settles these.

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `level_view` (.cpp, .h): opening a level and drawing it, the game's own way
- `dialogs` (.cpp, .h): THE ONE PLACE inteng's dialogs are made from: the message box, the Yes / No confirm, the text dialog, the list dialog and the form toolkit
- `dialog_box` (.cpp, .h): inteng's MESSAGE, CONFIRM and TEXT dialogs: what each shows, where its parts are, and what each way of leaving it answers
- `object_list` (.cpp, .h): the object list, in the list panel: one row for each object of the open level, which the mapper moves through with the keyboard or a click
- `list_picker` (.cpp, .h): inteng's LIST CHOOSER dialog: a window with a title, the choices as a GRID OF BUTTONS laid out in columns
- `track_view` (.cpp, .h): the lines of a track for the three views of inteng's track and point screens
- `gizmo` (.cpp, .h): the mouse gizmo's maths, with no window: three arrows that move an object along an axis and three rings that turn it about one
- `movable` (.cpp, .h): ONE way to read and write the place and turn of anything the mouse can move
- `file_picker` (.cpp, .h): THE EDITOR'S OWN FILE PICKER, for the systems whose file dialog is not Windows': a list of the names in a folder, drawn by the editor's own dialogs
- `gizmo_screen` (.cpp, .h): the mouse gizmo on Object Placement
- `movable_matrix` (.cpp, .h): a turn as movable.h gives it to and from a 3 x 3 of 16.16 numbers, row by row
- `movable_live` (.cpp, .h): what a gizmo drag is moving, and its pose NOW, so the drawing code draws the thing itself there while the drag goes on

Also here: `list_order`, `gizmo_sources`.
