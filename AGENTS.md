# AGENTS.md: notes for an AI working in this repository

These are notes, not rules. They describe how this repository is built and what keeps it working and safe. The person you are
helping, and any instructions you already work under, come first.

## What this is

- **Open Inteng** is a remake of inteng, Rebellion's level editor (2000) for Aliens versus Predator (1999). C++, 32-bit Windows (`Win32`),
  built with MSVC, drawing with Direct3D 9.
- **`avpx/`** is a git submodule: AvPx, the port of the game (github.com/Melanikus/AvP, branch `avpx_main`), pinned to one commit. The
  editor compiles the game's own level loader, chunk library and renderer from it, so it reads and writes levels exactly as the game does.
- **Rebellion's levels and data are not in this repository.** The editor reads them from the user's own copy of the game (the folder that
  holds `avp_rifs`).

## Build and test

- Every step, the prerequisites and the pinned versions: `docs/BUILD-GUIDE.md` (sections 2 and 3).
- In short: `git submodule update --init`, `avpx/tools/install-msvc-pin.ps1`, vcpkg at the commit in `avpx/vcpkg.json`, the MSBuild line
  in the guide, then `pwsh tools/run-unit-tests.ps1 -OutFolder <dir> -Libraries with` (and `without`).
- What each CI check proves: the table in `docs/BUILD-GUIDE.md`, section 4. The checks themselves: `.github/workflows/`.
- Using the editor: `docs/USER-GUIDE.md`.

## Pull requests

- **An issue first.** Search the issues, open and closed; if none tells of it, open one, and name it in the pull request.
- **Whoever merges must be able to judge what follows from it without reading the code.** `.github/pull_request_template.md` has the parts, in order: what it
  is, what is new on the screen, the open questions, the side by side pictures (how it should be, how it was, how it is now), what changes once it is merged and
  what it does not do, what was assumed, what was tested and where, what was not, and last the part for whoever reads the code.
- **The pictures are in the description itself.** When nothing can be seen, it says so and gives the numbers before and after.

## Design facts that keep it working

- **`avpx/` is never edited here.** A change the editor needs in the game's code is made in AvPx and proven there; then the pin moves
  (`tools/check-pin.sh` checks a pin).
- **Generated files:** `openinteng/engine/core/inteng_menus.cpp` comes from `docs/inteng/*.json` through `tools/make-inteng-menus.js` (two of its three
  JSON files, `inteng-menus.json` and `inteng-menus-built.json`, are pinned by SHA-256 in the tool; `menu-status.json` is read, not hashed). The edge in `openinteng/engine/edge/` comes from `tools/make-edge.js`. Change the source and run the tool, rather
  than editing the output.
- **One compiler.** Every project that ships imports `avpx/projects/windows/msvc-pin.props`, and the build refuses another MSVC until the pin is
  changed on purpose. The same compiler gives the same bytes, so a build can be checked against another machine's.
- **No compiled files in the repository** (`checks.yml` refuses `.lib`, `.dll`, `.exe`, `.obj` and the like). Libraries are built from
  pinned sources.
- **Layout:** `openinteng/` the editor (a file per part of inteng's modes, each opening with what inteng did): `engine/` (the shell in
  `core/`, the open level, files, the field tables in `model/`, the harness, the edge), `renderer/` (`d3d9/`, `opengl/`, and `shared/`
  for the seams both answer), `platform/` (`windows/`, `linux/`, and `shared/` for the window seam), and `modes/` (one folder per
  screen, `shared/` for what several use). Each folder's README says what it may use (a mode may not use another mode's folder) and
  counts where one still does. `projects/windows/` the Visual Studio projects, `projects/linux/` the Linux build's lists
  (`CMakeLists.txt`, at the top, builds it), `tests/` the unit tests and `drive_scenario` (drives the real editor hidden).

## Safety in the code

- **Every file from outside is hostile input:** levels (`.rif`), pictures, videos, `anim.json`. Each count, size, name and number is checked
  before use, and each refusal has a test that names its reason.
- **Text from a level** is meant to live in bounded buffers and never be used as a format string (`CODING-STANDARD.md`, rule 1;
  each text widget has a test with hostile text).
- **The editor writes only the file the user picked**, its one `.bak`, and the "Open with" copy in its own folder. A name from inside a level
  never becomes a path.
- **Pins and hashes:** every download the build takes is pinned by a hash, and the compiler by its exact version. When one is gone or no longer matches, see `docs/BUILD-GUIDE.md`, section 4: look for the same bytes first; a new
  version means reading its change log, diffing its source, re-running the tests and the round trip, and writing down what changed.

## Style

- Comments in plain language that a non-programmer can follow. Each file opens with a comment saying what it does.
- The coding standard: `CODING-STANDARD.md`, which builds on `avpx/CODING-STANDARD.md` at the pin.
