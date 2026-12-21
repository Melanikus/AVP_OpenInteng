# Open Inteng on Linux (proof of concept)

The Linux build of the editor, 64-bit by default (32-bit with `-DOI_32BIT=ON`, see "32-bit or 64-bit"), with gcc. Written 2026-12-19. Windows keeps Visual Studio's build (`projects/windows/AVP_OpenInteng.vcxproj`); nothing here builds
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

## 32-bit or 64-bit

The build above is 64-bit. The Windows editor is a 32-bit program, and a 64-bit program holds every pointer in 8 bytes instead of 4, so the same level takes more of the game's
level memory here. That memory is 40 blocks of 1 MB (`mempool.cpp`), and the editor's status line says how many are taken ("Level memory: 8 of 40 blocks taken, 32.33 MB free").
Measured on 2026-12-19, the game run on its own with no window (a Hudson run), the 32-bit and the 64-bit program on the same level file:

- On the 32-bit program the numbers are exactly Windows': Colony takes 8 blocks (7.56 MB handed out), and the 32-bit editor's status line on Colony reads "8 of 40 blocks taken,
  32.33 MB free". The 64-bit program takes 9 blocks (8.46 MB), and its status line reads "9 of 40 blocks taken, 31.42 MB free". It is the pointer size and nothing else.
- Over all 270 level files tried (63 of the game's own, 207 of the community pack), the 64-bit program takes 7.9% to 14.8% more (the middle one 12.5%), and at most 3 more
  blocks. The biggest level is Refinery (a 15 MB file): 30 blocks on 32 bits, 32 on 64 bits. The biggest of the game's own is Vaults: 19 and 21. No level comes near 40 on either.
  The 20 multiplayer and co-op files of the game's own (office, nostromo, hadleyshope, meat_factory ...) were measured too, as a file linked in as a level: the largest is E3demoSP, 11 and 13.
- What the editor adds while it is used (objects, tracks and so on) takes memory on top of this, and takes more of it on 64 bits. That was not measured.

To build the 32-bit editor, in a build folder of its own, you need gcc multilib and the 32-bit development files (`sudo apt install g++-multilib libx11-dev:i386 libgl-dev:i386 libasound2-dev:i386`):

    cmake -S . -B ~/oi-build32 -G Ninja -DOI_32BIT=ON -DAVP_THIRD_PARTY_INCLUDE=<the same folder as above>
    ninja -C ~/oi-build32 open_inteng

## How it is put together

- `CMakeLists.txt` takes the game's CMake file as a sub-project (OpenAL Soft, the film decoders) and reads the game's lists of compile units for its Linux parts (the X11 window,
  the OpenGL renderer, the platform files). The settings are the game's, in 64 bits, and `-include openinteng/platform/linux/include/editor_compat.h` is given to every file.
- `projects/linux/oi_sources.cmake` is written by `node projects/linux/make-sources.js` from the Windows project. `projects/linux/windows_only.txt` names what only Windows builds (the project lists it, Linux
  leaves it out); `projects/linux/linux_extra.txt` names what only Linux builds (the project does not list it). Run the script again after either list, or the project, changes.
- `openinteng/platform/linux/include/` holds the Windows names the editor's code uses that the game's Linux `windows.h` does not give (`editor_compat.h`), and one-line headers for the Windows
  headers it includes (`commdlg.h`, `shellapi.h`, ...). It comes first in the include path, so its `d3_func.h` takes the place of the game's Direct3D one.
- `openinteng/platform/linux/stand-ins/*.cpp` are the Windows calls with a Linux body: `windows_calls.cpp` (clocks, full paths, copy, rename, folder listing in wide names, settings files, ...) and one
  file for each Windows-only feature of the editor. A stand-in that has no real body says once, in plain words, that the call "isn't on Linux yet" and fails. **A stand-in for a
  check that guards a file, a path or a link refuses; it never answers yes.**

## What is not done

The file pickers, the colour picker, starting a program, the Video mode (Media Foundation), picture import of a four-colour (CMYK) or 12-bit JPEG (a PNG, a BMP and a baseline or progressive JPEG are read by the editor's own decoders, stand-ins/image_import.cpp), the relay list's signature check (Windows' CNG) and
the Windows crash filter are not on Linux. The editor's file functions still go through the Windows calls (with their Linux bodies in `windows_calls.cpp`); the careful ones
(`put_in_place.h`, `new_file_save.cpp`) have not had their no-overwrite and no-link tests run on Linux yet.
