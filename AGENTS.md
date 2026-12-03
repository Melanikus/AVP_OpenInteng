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

## Design facts that keep it working

- **`avpx/` is never edited here.** A change the editor needs in the game's code is made in AvPx and proven there; then the pin moves
  (`tools/check-pin.sh` checks a pin).
- **Generated files:** `src/host/inteng_menus.cpp` comes from `docs/inteng/*.json` through `tools/make-inteng-menus.js` (two of its three
  JSON files, `inteng-menus.json` and `inteng-menus-built.json`, are pinned by SHA-256 in the tool; `menu-status.json` is read, not hashed). The edge in `src/host/` comes from `tools/make-edge.js`. Change the source and run the tool, rather
  than editing the output.
- **One compiler.** Every project that ships imports `avpx/win32/msvc-pin.props`, and the build refuses another MSVC until the pin is
  changed on purpose. The same compiler gives the same bytes, so what was scanned is what ships.
- **No compiled files in the repository** (`checks.yml` refuses `.lib`, `.dll`, `.exe`, `.obj` and the like). Libraries are built from
  pinned sources.
- **Layout:** `src/host/` the editor (a file per part of inteng's modes, each opening with what inteng did), `src/model/` the field tables,
  `src/io/` open and save, `src/ui/` the widgets, `tests/` the unit tests and `drive_scenario` (drives the real editor hidden).

## Safety

- **Every file from outside is hostile input:** levels (`.rif`), pictures, videos, `anim.json`. Each count, size, name and number is checked
  before use, and each refusal has a test that names its reason.
- **Text from a level** is meant to live in bounded buffers and never be used as a format string (`CODING-STANDARD.md`, rule 1;
  each text widget has a test with hostile text).
- **The editor writes only the file the user picked**, its one `.bak`, and the "Open with" copy in its own folder. A name from inside a level
  never becomes a path.
- **A scan that can't run, or that skipped files, counted here as a failed scan, never a pass.** The answer was a tool that proves the
  same thing, not a skip. `build.yml`'s step "Fail if Snyk Code skipped any C/C++ file" is that idea in code.
- **Downloaded code, tools, installers and levels were treated as untrusted** until their hash was checked and they had been read.
  Nothing unread was run.
- **When a pinned download is gone or a hash no longer matches:** `docs/BUILD-GUIDE.md`, section 4. Look for the same bytes first; a new
  version means reading its change log, diffing its source, re-running the tests and the round trip, and writing down what changed.
- **Before handing a build to other people,** prove what the project's scans proved (zero findings on every program), with whatever tool
  exists then.

## Style

- Comments in plain language that a non-programmer can follow. Each file opens with a comment saying what it does.
- The coding standard: `CODING-STANDARD.md`, which builds on `avpx/CODING-STANDARD.md` at the pin.
