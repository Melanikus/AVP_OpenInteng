# openinteng/platform/linux/

Linux itself, through X11: the window seam's Linux side (`editor_window_x11`, answering `platform/shared/editor_window.h`), the size of the screen, asked before the window opens (`editor_screen_x11`), and the names of the game's window the editor gives on Linux in place of the game's own window pump (`editor_game_window_x11`). Only the Linux build takes these files (`projects/linux/linux_extra.txt`). `include/` holds the Linux build's stand-ins for Windows' and Direct3D's headers; `stand-ins/` the Linux bodies of the editor's Windows-only files.

## What it may use, and what uses it

Uses nothing of the editor's but engine/common/ and platform/shared/ (the window seam every system answers): everything else may use it.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `platform/shared` 3 (3 in all)
- included by: none
- against the rule above: nothing

## Main files

Each in its own words (the first sentence of its header).

- `editor_game_window_x11` (.cpp): the game's window names, for the editor on Linux
- `editor_screen_x11` (.cpp, .h): the size of the X11 screen, asked before the editor's window is opened
- `editor_window_x11` (.cpp): editor_window.h on Linux, with X11
