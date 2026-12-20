# openinteng/modes/shared/fields/

The field panel: the record it shows for what is selected, made from the field model (`field_descriptor_from_model`, `field_adapters`), one record for a chunk, a list item or a strategy, and the edit a mapper makes in it put back into the bytes it came from (`record_edit`, `field_edit`).

## What it may use, and what uses it

May use engine/, renderer/, platform/ and the other folders of modes/shared/. Never a mode's own folder: every mode may use this one.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `modes/shared/widgets` 14, `engine/model` 10, `engine/level` 5, `engine/common` 3, `engine/core` 2, `modes/light-sourcing` 1, `modes/strategy-data` 1 (36 in all)
- included by: `engine/core` 16, `modes/strategy-data` 10, `modes/hierarchy` 8, `modes/texture-map` 8, `modes/waypoint` 8, `engine/harness` 4, `modes/construction` 4, `modes/light-sourcing` 4, `modes/object-placement` 4, `modes/path` 4, and 3 more folders (78 in all)
- against the rule above: `modes/light-sourcing` 1, `modes/strategy-data` 1 (2 in all). A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `field_descriptor_from_model` (.cpp, .h): the rules that turn a field of the field model and a value already read from a level into a descriptor and a value of the field panel's record
- `field_adapters` (.cpp, .h): the record the field panel shows for what's selected: the ONE place every inspect row's adapter plugs in
- `field_panel_host` (.cpp, .h): the field panel in the editor's window: it shows the fields of whatever is selected, with the old editor's labels and limits
- `record_edit` (.cpp, .h): makes a record the field panel shows EDITABLE, and turns a field the mapper kept in the panel into an edit of the bytes it came from
- `field_edit` (.cpp, .h): a value changed in the field panel, checked by the field model and put into the bytes of the chunk it belongs to
- `field_record` (.h): the record the field panel host shows, with everything it points to
- `chunk_record` (.cpp, .h): turns one chunk of a level into the field panel host's record, read-only
- `list_chunk_record` (.cpp, .h): turns ONE ITEM of a chunk that holds a list into the field panel host's record, read-only
- `record_join` (.cpp, .h): one record made of two: the fields of a second record added after the first's
- `strategy_record` (.cpp, .h): turns one strategy into the field panel host's record, read-only
