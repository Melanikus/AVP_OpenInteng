# openinteng/platform/shared/

The window seam: what the editor asks of its window, the same on every system (`editor_window.h`: the window, its messages, the keyboard and the mouse), its own names for the keys and the window's events (`editor_keys.h`), and its command line as wide text (`editor_command_line`). `platform/windows/editor_window_win32.cpp` answers it on Windows, `platform/linux/editor_window_x11.cpp` on Linux.

## What it may use, and what uses it

Uses nothing of the editor's but engine/common/ and platform/shared/ (the window seam every system answers): everything else may use it.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: none
- included by: `engine/core` 5, `modes/object-placement` 4, `platform/windows` 4, `engine/harness` 3, `platform/linux` 3, `modes/hierarchy` 2, `modes/sky-map` 2, `modes/texture-map` 2, `modes/waypoint` 2, `modes/construction` 1, and 4 more folders (32 in all)
- against the rule above: nothing

## Main files

Each in its own words (the first sentence of its header).

- `editor_keys` (.h): the editor's own names for the keys it reads and for the things its window is told
- `editor_window` (.h): the editor's window, its messages and the keyboard and mouse, the same on every system
- `editor_command_line` (.cpp, .h): the editor's command line as wide text, the same on every system
