# openinteng/platform/windows/

Windows itself: the window's messages turned into the UI kit's events (`window_events`), whether a key is held (`key_reader`), one editor at a time in a program folder (`one_editor`), a DLL loaded only when it is the file the editor expects, by its SHA-256 (`dll_load`, `dll_pins`), the out-of-memory guard, and whose code parses a video (`media_parsers`).

## What it may use, and what uses it

Uses nothing of the editor's but engine/common/: everything else may use it.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/files` 2, `modes/shared/widgets` 1 (3 in all)
- included by: `engine/core` 13, `modes/texture-map` 7, `modes/hierarchy` 6, `modes/strategy-data` 6, `modes/waypoint` 6, `engine/harness` 3, `modes/construction` 3, `modes/light-sourcing` 3, `modes/object-placement` 3, `modes/path` 3, and 2 more folders (59 in all)
- against the rule above: `engine/files` 2, `modes/shared/widgets` 1 (3 in all). A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `key_reader` (.cpp, .h): whether a key is held now, for the editor's own key reads
- `one_editor` (.cpp, .h): one editor at a time in each program folder
- `window_events` (.cpp, .h): the editor's window messages, turned into the UI kit's events
- `media_parsers` (.cpp, .h): WHOSE CODE PARSES A VIDEO
- `dll_load` (.cpp, .h): loading a DLL the editor ships only when it is the file the editor expects: from the editor's own folder, by its full path, its SHA-256 checked first
- `dll_pins` (.h): the SHA-256 of each LGPL DLL the editor loads, as the build was given them
- `oom_guard` (.cpp, .h): THE OUT-OF-MEMORY GUARD at the editor's ways in
