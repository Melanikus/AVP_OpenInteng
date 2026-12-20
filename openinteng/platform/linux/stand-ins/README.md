# openinteng/platform/linux/stand-ins/

The Linux bodies of the editor's Windows-only files. Each takes the place, in the Linux build, of a file that `projects/linux/windows_only.txt` leaves out (a picture read through Windows Imaging, a video through Media Foundation, the first-launch setup, the process counters of the leak runs), or answers a header of another folder with Linux's own calls (`one_editor_linux`, `oom_guard_linux`, `nobody_watching_linux`, `read_plain_file`); `windows_calls.cpp` holds the Windows calls the editor makes that the game's Linux stand-in does not have. The Linux build takes every `.cpp` here.

## What it may use, and what uses it

May use every folder: each file takes the place, in the Linux build, of a file of another folder that is Windows' own (`projects/linux/windows_only.txt` names those), or answers another folder's header with Linux's own calls, so it uses what that file uses.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `platform/linux/include` 8, `engine/core` 3, `engine/harness` 3, `modes/shared` 3, `engine/files` 2, `modes/video` 2, `platform/windows` 2, `modes/texture-map` 1, `renderer/d3d9` 1 (25 in all)
- included by: none
- against the rule above: nothing

## Main files

Each in its own words (the first sentence of its header).

- `checked_size` (.h): sums and differences of sizes and places that say "no" where a plain + or - would wrap round; the file reads and writes here work their sizes out with it
- `first_launch_screen` (.cpp): the first-launch setup's own part: AVP_OpenInteng.ini read and written, and what the editor says when it finds no game
- `image_import` (.cpp): a user's picture read for a texture, which Windows decodes with its own imaging in openinteng/modes/texture-map/image_import.cpp
- `nobody_watching_linux` (.cpp): nobody_watching.h on Linux
- `one_editor_linux` (.cpp): one_editor.h on Linux
- `oom_guard_linux` (.cpp): oom_guard.h on Linux
- `process_counters` (.cpp): what this process holds, for the leak and handle runs
- `read_plain_file` (.cpp): VideoImport_ReadPlainFile, the editor's ONE reader for a file a user names or a level names, with Linux's own calls
- `video_import` (.cpp): Video mode's import, which reads a video through Windows' Media Foundation
- `windows_calls` (.cpp): the Windows calls the editor makes that the game's Linux stand-in does not have, with what they do on Linux
