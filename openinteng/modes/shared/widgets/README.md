# openinteng/modes/shared/widgets/

The UI kit: plain models of the menu bar, the panels' places in the window, the field panel and its boxes (text, number, choice), the scroll list, the focus ring, the checkbox and the button, and the events they are told. No window and no drawing here: the shell (`engine/core`) and the screens draw them.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and the other folders of modes/shared/. Never a mode's own folder: every mode may use this one.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/common` 1 (1 in all)
- included by: `engine/core` 16, `modes/shared/fields` 14, `modes/waypoint` 5, `modes/hierarchy` 4, `modes/object-placement` 4, `modes/shared` 4, `modes/strategy-data` 4, `modes/texture-map` 4, `engine/harness` 2, `modes/construction` 2, and 7 more folders (69 in all)
- against the rule above: nothing

## Main files

Each in its own words (the first sentence of its header).

- `menu_bar` (.cpp, .h): The menu bar's model: a row of menus along the top of the editor, each dropping down a list of items, by the keyboard and the mouse
- `panel_layout` (.cpp, .h): Where the editor's fixed panels go in its window: a toolbar along the top, the object list on the left, the field panel on the right
- `field_panel` (.cpp, .h): The field panel's model: the column of fields for one record, such as one light or one sound, each in the box its kind needs
- `field_descriptor` (.cpp, .h): What the field panel needs to know about each field it shows: its label, its help, what kind of box edits it, and that box's limits
- `choice_box` (.cpp, .h): The enum dropdown's model: a field that takes one of a fixed list of values, such as a light's type or a sound's kind
- `ui_event` (.h): One thing a person did, as the editor's widgets are told it
- `scroll_list` (.cpp, .h): The scroll list's model: which row is chosen, and which rows show, in a list such as the level's objects
- `text_field` (.cpp, .h): The short text field's model: a name or a short text a mapper edits, such as an object's name
- `focus_ring` (.cpp, .h): Which widget has keyboard focus, and the order Tab moves it in
- `number_box` (.cpp, .h): The number box's model: a number a mapper types, such as a light's range or a door's time to open
- `small_widgets` (.cpp, .h): The checkbox and the button: the two widgets with the least in them
