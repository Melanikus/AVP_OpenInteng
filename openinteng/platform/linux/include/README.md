# openinteng/platform/linux/include/

Headers only the Linux build finds: the CMake list (`CMakeLists.txt`, at the top of the repository) puts this folder first among its include folders and forces `editor_compat.h` into every file. Each stands in for a header of Windows or of Direct3D that an editor file asks for: `d3_func.h` for the game's Direct3D one, `commdlg.h` and `shellapi.h` with what the editor uses of them, `editor_compat.h` with the Windows names the game's Linux stand-in `windows.h` does not give; the rest hold nothing yet, and each says why. The counts below are the Linux build's: the Windows build never finds these files.

## What it may use, and what uses it

Uses nothing of the editor's but engine/common/ and platform/shared/ (the window seam every system answers): everything else may use it.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: none
- included by: `platform/linux/stand-ins` 8, `engine/core` 5, `modes/texture-map` 3, `engine/edge/generated` 2, `modes/hierarchy` 2, `modes/strategy-data` 2, `modes/video` 2, `modes/waypoint` 2, `engine/harness` 1, `modes/construction` 1, and 8 more folders (36 in all)
- against the rule above: nothing

## Main files

The ones other folders include most, each in its own words (the first sentence of its header); then the rest, by name.

- `d3_func` (.h): d3_func.h for the Linux editor: the game's own d3_func.h is Direct3D 9's header and holds nothing on Linux
- `editor_compat` (.h): the Windows names the editor's own code uses that the game's Linux stand-in windows.h does not give
- `commdlg` (.h): commdlg.h on Linux: Windows' file pickers
- `shellapi` (.h): shellapi.h on Linux: starting a program or opening a folder from the editor
- `d3d9` (.h): d3d9.h on Linux: the editor file that asks for it is a Windows-only feature or waits for the renderer seam; nothing here yet
- `d3dx9` (.h): d3dx9.h on Linux: the editor file that asks for it is a Windows-only feature or waits for the renderer seam; nothing here yet
- `dxgi1_4` (.h): dxgi1_4.h on Linux: the editor file that asks for it is a Windows-only feature or waits for the renderer seam; nothing here yet
- `guiddef` (.h): guiddef.h on Linux: the editor file that asks for it is a Windows-only feature or waits for the renderer seam; nothing here yet
- `mfapi` (.h): mfapi.h on Linux: the editor file that asks for it is a Windows-only feature or waits for the renderer seam; nothing here yet
- `mfidl` (.h): mfidl.h on Linux: the editor file that asks for it is a Windows-only feature or waits for the renderer seam; nothing here yet
- `mfreadwrite` (.h): mfreadwrite.h on Linux: the editor file that asks for it is a Windows-only feature or waits for the renderer seam; nothing here yet
- `shobjidl` (.h): shobjidl.h on Linux: the editor file that asks for it is a Windows-only feature or waits for the renderer seam; nothing here yet

Also here: `softpub`, `wincodec`, `wincrypt`, `windowsx`, `wintrust`.
