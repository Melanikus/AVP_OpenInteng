# openinteng/modes/shared/

What several screens use: inteng's dialogs (`dialogs`, `dialog_box`: the message box, Yes / No, the text dialog; `list_picker`: the list chooser), the object list, the mouse gizmo and one way to move anything it moves (`gizmo`, `movable`), and the track lines of the three views. `fields/` holds the field panel; `widgets/` the UI kit's models.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and the other folders of modes/shared/. Never a mode's own folder: every mode may use this one.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 15, `modes/object-placement` 4, `modes/shared/widgets` 4, `engine/level` 3, `renderer/d3d9` 2, `engine/files` 1, `modes/light-sourcing` 1, `modes/track-editing` 1 (31 in all)
- included by: `engine/core` 26, `modes/object-placement` 20, `modes/waypoint` 19, `modes/sky-map` 14, `modes/texture-map` 11, `modes/strategy-data` 10, `modes/hierarchy` 8, `modes/track-editing` 7, `modes/construction` 6, `modes/light-sourcing` 6, and 7 more folders (151 in all)
- against the rule above: `modes/object-placement` 4, `modes/light-sourcing` 1, `modes/track-editing` 1 (6 in all). A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `dialogs` (.cpp, .h): THE ONE PLACE inteng's dialogs are made from: the message box, the Yes / No confirm, the text dialog, the list dialog and the form toolkit
- `dialog_box` (.cpp, .h): inteng's MESSAGE, CONFIRM and TEXT dialogs: what each shows, where its parts are, and what each way of leaving it answers
- `object_list` (.cpp, .h): the object list, in the list panel: one row for each object of the open level, which the mapper moves through with the keyboard or a click
- `list_picker` (.cpp, .h): inteng's LIST CHOOSER dialog: a window with a title, the choices as a GRID OF BUTTONS laid out in columns
- `track_view` (.cpp, .h): the lines of a track for the three views of inteng's track and point screens
- `gizmo` (.cpp, .h): the mouse gizmo's maths, with no window: three arrows that move an object along an axis and three rings that turn it about one
- `movable` (.cpp, .h): ONE way to read and write the place and turn of anything the mouse can move
- `gizmo_screen` (.cpp, .h): the mouse gizmo on Object Placement
- `movable_matrix` (.cpp, .h): a turn as movable.h gives it to and from a 3 x 3 of 16.16 numbers, row by row
- `movable_live` (.cpp, .h): what a gizmo drag is moving, and its pose NOW, so the drawing code draws the thing itself there while the drag goes on
- `list_order` (.h): the order inteng's list dialog shows its rows in
- `gizmo_sources` (.cpp): what the mouse gizmo moves on the screens whose current thing is not a placed object
