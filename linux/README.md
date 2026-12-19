# Open Inteng on Linux (proof of concept)

The Linux build of the editor, 64-bit, with gcc. Written 2026-12-19. Windows keeps Visual Studio's build (`win32/VS2026/AVP_OpenInteng.vcxproj`); nothing here builds
the Windows editor, and nothing here is tested beyond compiling, linking and one look at a level (see "What is not done").

## Build (Ubuntu 24.04, in WSL or on a machine)

You need gcc 13, cmake 3.20 or newer, ninja, and the development files of X11, OpenGL and ALSA:

    sudo apt install g++ cmake ninja-build libx11-dev libgl-dev libasound2-dev

The game's third-party headers (OpenAL's, ENet's, fmt's, and the two post-quantum signature libraries') are the libraries' own source, built and scanned by us. Until that
build exists here, point CMake at a folder that holds them:

    cmake -S . -B ~/oi-build -G Ninja -DAVP_THIRD_PARTY_INCLUDE=<folder with AL/, enet/, fmt/, mldsa-native/, mlkem-native/>
    ninja -C ~/oi-build open_inteng

The first build also builds OpenAL Soft from the game's pinned source (the game's own `avpx/cmake/openal_soft.cmake`; it looks for the pinned archives in vcpkg's downloads
folder and checks their SHA-512). `-k 0` makes ninja go on after an error, so the whole list of them is there.

## How it is put together

- `CMakeLists.txt` takes the game's CMake file as a sub-project (OpenAL Soft, the film decoders) and reads the game's lists of compile units for its Linux parts (the X11 window,
  the OpenGL renderer, the platform files). The settings are the game's, in 64 bits, and `-include linux/include/editor_compat.h` is given to every file.
- `linux/oi_sources.cmake` is written by `node linux/make-sources.js` from the Windows project. `linux/windows_only.txt` names what only Windows builds (the project lists it, Linux
  leaves it out); `linux/linux_extra.txt` names what only Linux builds (the project does not list it). Run the script again after either list, or the project, changes.
- `linux/include/` holds the Windows names the editor's code uses that the game's Linux `windows.h` does not give (`editor_compat.h`), and one-line headers for the Windows
  headers it includes (`commdlg.h`, `shellapi.h`, ...). It comes first in the include path, so its `d3_func.h` takes the place of the game's Direct3D one.
- `linux/stand_ins/*.cpp` are the Windows calls with a Linux body: `windows_calls.cpp` (clocks, full paths, copy, rename, folder listing in wide names, settings files, ...) and one
  file for each Windows-only feature of the editor. A stand-in that has no real body says once, in plain words, that the call "isn't on Linux yet" and fails. **A stand-in for a
  check that guards a file, a path or a link refuses; it never answers yes.**

## What is not done

The file pickers, the colour picker, starting a program, the Video mode (Media Foundation), picture import (Windows Imaging), the relay list's signature check (Windows' CNG) and
the Windows crash filter are not on Linux. The editor's file functions still go through the Windows calls (with their Linux bodies in `windows_calls.cpp`); the careful ones
(`put_in_place.h`, `new_file_save.cpp`) have not had their no-overwrite and no-link tests run on Linux yet.
