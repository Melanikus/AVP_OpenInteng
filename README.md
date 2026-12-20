# AVP_OpenInteng

AVP_OpenInteng: a remake of **inteng**, Rebellion's own level editor for **Aliens versus Predator**, now
open source. Like inteng, it works on a level once its geometry is built: place objects, NPCs and generators, give them their
behaviour, map textures onto the polygons, light the level, set its sounds and acoustics, lay out the AI's paths and waypoints, link
its modules, and set the level-wide settings. It works exactly like inteng, minus bugs and... you can move the camera with your mouse.

**It runs on a plain Steam AvP, no AvPx needed:** the editor brings its own shaders (since alpha.2).

**Aliens versus Predator was created by Rebellion, who own it.** The source code to Aliens vs Predator is copyright (c) 1999-2000
Rebellion, and this editor compiles part of it. It may not be used, in full or in part, for commercial purposes. A huge thank you to
Rebellion for the most awesome game. AVP_OpenInteng's own code is MIT (it belongs to everyone who loves this game); the game's code and
inteng's quoted words stay Rebellion's. See `License.txt`.

## Status

**Pre-release.** Its home is https://github.com/Melanikus/AVP_OpenInteng, a public repository. Every release, newest first, with what
it changed: https://github.com/Melanikus/AVP_OpenInteng/releases (the first was `v1.0.0-alpha.0`, 2026-11-18).

## Setting up

**Open Inteng is one folder. It needs no installer, no registry keys, and no avptools**: only its folder, inside your game's folder,
named `Tools`. (Old guides for Rebellion's tools set registry keys by hand. None of that is needed here.)

1. **Find your game's folder**, the one that holds `avp_rifs`:
   - Steam: `C:\Program Files (x86)\Steam\steamapps\common\Aliens versus Predator Classic`. In Steam: right-click the game, then
     **Manage** > **Browse local files**.
   - The original Fox install: `C:\Program Files (x86)\Fox\Aliens versus Predator` (`C:\Program Files\Fox\...` on 32-bit Windows).
2. **Make a folder named `Tools` there**, if there isn't one.
3. **Unzip Open Inteng into that `Tools` folder**, so the editor is at `<your game's folder>\Tools\AVP_OpenInteng.exe`.
4. **Open a level** with it: see "Opening a level file with the editor" in `docs/USER-GUIDE.md`.

The folders, when it's set up:

```
Aliens versus Predator Classic\      your game's folder: the one DataFolder= names, if you ever set it
    avp_rifs\                        the game's levels (.rif): the editor opens and saves these
        OpenedByEditor\              levels opened with "Open with" are copied here first (the editor's own)
    avp_huds\                        the game's HUD files and models
    FMVs\                            the game's message videos: Video mode saves yours here
    Tools\                           Open Inteng's folder
        AVP_OpenInteng.exe
        AVP_OpenInteng.ini
        graphics\AvPx\               our pictures, in the zip: the planets' and moons', and the sky's clouds (read only when the
                                     game's own graphics\AvPx has none)
        shape_rifs\                  object shapes for Quick-create (avptools' own folder works here), if you have them
```

**Where our pictures came from** (`graphics\AvPx\`). Planet and cloud pictures: made with Meshy AI (meshy.ai, its nano-banana-2
model) for AvPx, from words alone: no picture of Rebellion's, or of anyone else's, was sent to it.

**Somewhere else?** If the editor isn't in the game's `Tools` folder, tell it where the game is: open `AVP_OpenInteng.ini` and put
`DataFolder=<your game's folder>` under `[Editor]` (see "Its settings" in `docs/USER-GUIDE.md`). Without that, it stops and says so.

## How it's built

- **The game's own code, never a copy.** The editor compiles AvPx's own level loader, chunk library and renderer, from the `avpx/`
  submodule. That's the AvPx port of the game, pinned to one commit. So the editor reads a level exactly as the game does, and every
  fix to the game's reader reaches the editor when the pin moves.
  - Nothing inside `avpx/` is ever edited here.
  - A pin moves only to an AvPx commit that passed all of AvPx's checks.
- **Everything else is ours:** the editor's window and loop, its UI (our own, no outside UI library), its modes and its save path.
- **No precompiled code** is in this repository. The libraries it uses are built from pinned sources.
- **What it writes:** only the level file you save, one backup of it, and a copy of a level you open with "Open with", in its own
  folder. A level file from anyone is checked before it's trusted, and no name from inside a level ever becomes a path.

## How it's laid out

| folder | what it holds |
|---|---|
| `openinteng/engine/` | the editor without its screens: `core/` the shell (its start, its frame, menus, keys, camera, picking, the selection), `level/` the open level and its save, `files/` files in and out, `model/` plain models of what a level file holds, `harness/` the scenario harness and the proof runs, `edge/` what the editor gives the game in place of the parts it leaves out, `common/` one shared header |
| `openinteng/renderer/` | drawing: `d3d9/` Direct3D 9 (the Windows editor), `opengl/` OpenGL (the Linux editor), and `shared/`, the seams both answer and what any renderer uses |
| `openinteng/platform/` | the operating system: `windows/`, `linux/` (with `include/`, the Linux build's stand-ins for Windows' and Direct3D's headers, and `stand-ins/`, the Linux bodies of the Windows-only files), and `shared/`, the window seam every system answers |
| `openinteng/modes/` | the old editor's screens, one folder each (Object Placement, Module Linking, Waypoint, Texture Map, ...), and `shared/` for what several screens use (the level view, dialogs, the object list, the field panel, the widgets) |
| `projects/windows/` | the Visual Studio projects: the editor, the Smacker libraries and the video library; the build writes its output beside them, in `Win32/` |
| `projects/linux/` | the Linux build's lists and its README: `oi_sources.cmake` (the editor's compile units, written by `make-sources.js` from the Windows project), `windows_only.txt` and `linux_extra.txt`; `CMakeLists.txt`, at the top, is the build itself |
| `avpx/` | the game (AvPx), pinned: never edited here |
| `tests/` | the unit tests (each built from its `tests/<name>.args`) and `drive_scenario`, which drives the real editor hidden |
| `tools/` | plain JavaScript and PowerShell helpers, each saying what it does at its top; `inteng-view/`, the editor's level view as a small Linux program |
| `docs/` | the guides, and the old editor's menus as data (`docs/inteng/`) |

Every folder under `openinteng/` has a README: what it holds, what it may use and what uses it (counted from the code), and its main
files. A mode may use `engine/`, `renderer/`, `platform/` and `modes/shared/`, never another mode's folder.

## Where to read next

- `AGENTS.md`: notes for an AI working in this repository: how it builds, the design facts that keep it working, and safety.
- `docs/USER-GUIDE.md`: using the editor: its settings, opening a level with "Open with", your own videos and textures, animated objects
  from Blender (the track import), and the AvPx-only tools (water, waterfalls, rain, riders).
- `docs/BUILD-GUIDE.md`: how to build this years from now, as safely as we know how, when the tools and libraries we used have moved on,
  and what each check proves.
- `docs/avpx-files.md`: every AvPx source file the editor compiles, the ones it leaves out, and why.
- `docs/host-symbols.md`: what the game files the editor compiles expect from the rest of the game, and what the editor gives them.
- `docs/inteng/README.md`: the old editor's menus, kept as data, and how they are checked.
- `CODING-STANDARD.md`: the rules every change follows.
- `License.txt`: Rebellion's terms, the notices of the code that came after, and ours (MIT).
