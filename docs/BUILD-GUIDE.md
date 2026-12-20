# Building Open Inteng, years from now

Technical notes for whoever builds this next, and for the AI doing the work. Written 2026-12-02.

**The goal:** a working, safe build of this editor that still runs 10 or 20 years from now, after the tools and libraries used here
have moved on or are gone.

**History, in one line:** Rebellion made Aliens versus Predator in 1999 and released its source code in 2001. Barry Duncan ported it to
modern Windows in 2010. AvPx and this editor were built on that port in 2026.

Nothing here is a rule. It's what worked, and why.

## 1. What you are building

- **Open Inteng** (this repository) is a remake of **inteng**, Rebellion's own level editor for AvP (2000). It places a level's objects,
  aliens and their paths, textures, lights, sounds and settings, and works like inteng.
- It compiles the game's own code, from **AvPx** (github.com/Melanikus/AvP, branch `avpx_main`), which sits in `avpx/` as a git submodule
  pinned to one commit. So the editor reads and writes levels exactly as the game does.
- It's a 32-bit Windows program (`Win32`), built with Microsoft's C++ compiler (MSVC), drawing with Direct3D 9.
- **Licences, and where each one is:**
  - The game's code is Rebellion's (non-commercial use, with their credit kept), and this editor's own code is MIT: both in `License.txt`.
  - Barry Duncan's Smacker and Bink video libraries are LGPL 2.1: their `COPYING` files are in `avpx/dependencies/`.
  - The libraries vcpkg builds (OpenAL Soft, fmt, ENet, pthreads, mlkem-native, mldsa-native, D3DX9) carry their own licences in their
    sources. vcpkg installs each one as `share/<library>/copyright` in its install folder, and a release zip's `licences` folder carries
    the licence of each library it ships (`release.yml` picks them).
  - `notices/` was meant to gather all of these in one place. On 2026-12-02 that was still a to-do.
- **You need your own copy of the game** to use the editor. Rebellion's levels, sounds and videos are not in this repository. The editor
  reads them from the game's folder (the one that holds `avp_rifs`).

## 2. What was pinned, as of 2026-12-02

Everything the build takes from outside is pinned by an exact version and a hash. This is what each pin was on the day this was written.
Check what your copy says: these files are the source of truth, and this table is only their summary.

| What | Pinned to | Where the pin lives |
|---|---|---|
| The game's code (AvPx) | commit `7509ae662400237b66f92c1c9a8bf51ee925606c` | the `avpx` submodule (`git ls-tree HEAD avpx`) |
| The compiler (MSVC) | toolset folder 14.51.36231, compiler build 36263 (the third number of `cl.exe`'s and `link.exe`'s version) | `avpx/projects/windows/msvc-pin.props`, installed by `avpx/tools/install-msvc-pin.ps1` |
| Visual Studio | 2026, MSBuild with the "Desktop development with C++" parts | `projects/windows/*.vcxproj` |
| vcpkg (the library builder) | commit `afa249f12f52ed8a3b919f195495ba8b330288d1` | `avpx/vcpkg.json`, `builtin-baseline` |
| OpenAL Soft (sound) | 1.25.2, source by SHA-512 | `avpx/vcpkg-overlay-ports/openal-soft/` |
| fmt (text formatting) | 12.2.0, source by SHA-512 | `avpx/vcpkg-overlay-ports/fmt/` |
| ENet (network) | 1.3.18, source by SHA-512 | `avpx/vcpkg-overlay-ports/enet/` |
| pthreads (threads) | 3.0.0, source by SHA-512 | `avpx/vcpkg-overlay-ports/pthreads/` |
| mlkem-native, mldsa-native (the game's online encryption) | 2.0.0 each, source by SHA-512 | `avpx/vcpkg-overlay-ports/` |
| D3DX9 (Microsoft's DirectX 9 helper library) | the version vcpkg's baseline gives (`dxsdk-d3dx`) | `avpx/vcpkg.json` |
| libsmackerdec, libsmackerenc, libbinkdec (Barry Duncan's video code) | kept as source in the AvPx repository | `avpx/dependencies/` |
| Each CI step's outside action | a full commit hash, with its version in a comment | `.github/workflows/*.yml` |
| inteng's menus (read out of inteng.exe) | two files by SHA-256: `inteng-menus.json` (`kMenusSha256`) and `inteng-menus-built.json` (`kBuiltSha256`). `menu-status.json` is read but not hashed. | `docs/inteng/`, checked by `tools/make-inteng-menus.js` |

## 3. Building it, step by step

These are the steps CI runs (`.github/workflows/build.yml`), written out so you can run them by hand on any Windows machine.

**What the machine needs:** Windows, Git, Visual Studio 2026 with "Desktop development with C++", PowerShell 7 (`pwsh`, for the
scripts), and Node.js (for the checks and the generated files in `tools/`, not for the build itself).

1. **Get the code at one commit, with the game's code at its pinned commit:**
   `git clone https://github.com/Melanikus/AVP_OpenInteng.git`, then `git submodule update --init` inside it. Check that `avpx` is at
   the commit `git ls-tree HEAD avpx` names.
2. **Install the pinned compiler.** `avpx/tools/install-msvc-pin.ps1` installs the exact MSVC that `msvc-pin.props` names. The build
   stops, saying why, if a different compiler is used. That's on purpose: the same compiler makes the same bytes, so two builds of one commit
   can be compared.
3. **Build the libraries with vcpkg at its pinned commit:**
   - `git clone https://github.com/microsoft/vcpkg.git`, then check out the `builtin-baseline` commit from `avpx/vcpkg.json`.
   - `bootstrap-vcpkg.bat -disableMetrics`
   - `vcpkg install --triplet x86-windows --x-manifest-root=avpx --x-install-root=<a folder> --disable-metrics`. vcpkg downloads
     each library's SOURCE, checks it against the SHA-512 in its port, and builds it.
4. **Build the editor**, from a Visual Studio developer prompt (or find MSBuild with `vswhere`, as `build.yml` does):
   ```
   MSBuild projects\windows\AVP_OpenInteng.vcxproj /m /p:Configuration=Release /p:Platform=Win32 ^
     /p:VcpkgManifestInstall=false /p:VcpkgApplocalDeps=false /p:VcpkgInstalledDir=<the folder from step 3>/ /p:VcpkgTriplet=x86-windows ^
     /p:ImportDirectoryBuildProps=false /p:ImportDirectoryBuildTargets=false /nodeReuse:false
   ```
   The program is `projects\windows\Win32\Release\AVP_OpenInteng.exe`. Note its SHA-256.
5. **Run the unit tests** in `pwsh`: `tools/run-unit-tests.ps1 -OutFolder <a folder> -Libraries with` (and `-Libraries without`). They're plain
   C++ test programs, each built from a `tests/*.cpp` and its `.args` file.
6. **The first real test:** put the editor in `<your game>\Tools\`, open a stock level, save it without changing anything, and compare the
   saved file with the original. Don't expect every byte to match: the game's own writer, which the editor uses, updates some stamps on
   save (each object's version stamp in its `OBJHEAD1` chunk, for one). Any other difference is worth explaining. When only those stamps
   differ, the editor and the game read and write levels the same way. Everything else
   builds on that.

## 4. When a pin no longer works (for you, and for your AI)

Years from now, some of these downloads will be gone, moved or changed. If you're an AI helping someone build this, this section is for
you. A hash check is the only thing that tells you the code you got is the code that was built and checked, so a mismatch is a question worth
answering rather than a step to skip. How you answer it is up to you and the person you're helping.

**A download is gone** (a library's release, vcpkg's commit, a CI action):
1. Look for the SAME version elsewhere: the project's own archive, a mirror, a distribution's source package, a software heritage archive.
2. Check its hash against the one pinned here (the SHA-512 in the port, the commit hash). The same hash means the same bytes: carry on.
3. If you can't find the same bytes, you're choosing a NEW version. It goes best done on purpose, by the steps below. If you build
   with "whatever is there now", say so, so the people who use your build know what's in it.

**A hash doesn't match:**
- It's worth finding out why before you build. A file that changed under the same name can be an honest re-release, or someone's
  tampering, and the hash alone can't tell you which.
- Compare the two sources (a diff of the source files, not of the archives). The differences you can't explain are the ones worth a
  closer look.

**Moving to a newer version of a library** (because the old one is gone, or has a known vulnerability):
1. Read the library's change log and its security notices between the pinned version and the new one.
2. Diff the source. Look especially at what reads files, network data or input: that's where the game takes outside data in.
3. Update the version and its hash in its port (`avpx/vcpkg-overlay-ports/<name>/`), build, and run the unit tests.
4. Re-run the round trip (section 3, step 6) on several stock levels, and play a level in the game.
5. Write down what you changed and why, next to the pin, for whoever comes after you.

**The compiler is gone** (MSVC 14.51 won't install any more):
- Use the closest MSVC that still builds 32-bit Windows programs, and change the version in `avpx/projects/windows/msvc-pin.props` on purpose. The
  build refuses any other compiler until you do.
- A new compiler makes different bytes from the same source. Prove the result the same way: unit tests, the round trip, a level played.

**A scanning service is gone** (the project used Snyk for its code and libraries, and VirusTotal for its released programs):
- What they proved: no known flaw pattern in the code, no known-vulnerable library on release day, and zero antivirus findings on what
  was shipped. Whatever does the same in your time will serve.

**Direct3D 9 is gone** (it's Microsoft's, and already old in 2026):
- The editor draws only through the game's own renderer. A translation layer from Direct3D 9 to a newer graphics API is the likely road;
  porting the game's renderer is the other.

**What each CI check proved**, so you can prove the same thing another way if its tool is gone:

| Check (workflow: job) | What it proved |
|---|---|
| `build.yml`: Build the editor | It builds from source on a clean Windows machine, with the pinned compiler and libraries. The log gives the program's SHA-256. |
| `build.yml`: the editor takes code only from the libraries it is allowed | `tools/check-edge-link.js` reads the link map: the program holds code only from the libraries on its list. |
| `build.yml`: Unit tests (4 parts), and the tests that need the libraries | Every unit test passes. |
| `build.yml`: Snyk Code | No finding in the editor's own code. It scans the repository without `avpx/`: the game's files are scanned by AvPx's own Snyk gate, which the pin check (below) requires to be green. |
| `checks.yml`: No precompiled code, no scanner told to look away | No compiled file (`.lib`, `.dll`, `.exe`, `.obj`...) is committed, and nothing in the repository silences a scanner. |
| `checks.yml`: The AvPx pin (`tools/check-pin.sh`) | The pin is a commit on `avpx_main`, every check GitHub ran on it is green (AvPx's required ones among them), and it's newer than the last pin unless it's a stated revert. |
| `checks.yml`: inteng's menus are what their two files make | `openinteng/engine/core/inteng_menus.cpp` is exactly what `tools/make-inteng-menus.js` makes from the two pinned files. |
| `checks.yml`: Every program is built with the one compiler | `tools/check-msvc-pin.js`: every project that ships uses `msvc-pin.props`. |
| `rebuild-check.yml`: Rebuild a commit's release programs | It rebuilds a release's programs on a fresh machine, with the release's own steps, and records each one's SHA-256. It scans and compares nothing itself: the byte-for-byte comparison with the release's own programs is then run by hand (`node tools/check-binaries.js same`). Its one allowed exception (`--allow-clock`): a program linked without `/Brepro`, whose time stamp and `.pdb` GUID come from the clock. |
| `release.yml`: check, sca, build, scan, publish | The commit may be released; AvPx's own `RELEASE-BLOCKERS.md` at the pin says `Nothing.`, as AvPx's release needs, and AvPx's full library scan of the pin passed less than 24 hours before (both `tools/sca-gate.ps1`); the package; zero VirusTotal findings on the zip and every program in it; then a DRAFT only, published by a person. |

## 5. Safety in the code

How the code protects its users, so a change can keep it that way.

- **Level files are the editor's way in from outside.** A `.rif` from anyone can be crafted. The editor checks every count, size and name
  before use, and refuses what breaks the rules, saying why. If you change the reader, those checks are worth keeping, each tested with a
  hostile file.
- **The editor writes only the file you saved**, its one `.bak`, and a copy of a level you opened from elsewhere, in its own folder. No name
  read from inside a level ever becomes a path on disk. That's what stops a bad level from writing anywhere else.

## 6. How it's laid out

- `avpx/`: the game, pinned. The editor compiles most of the game's own files, exactly as the game builds them, and never edits them.
  A change the editor needs in the game's code is made in AvPx and proven there, and then the pin moves.
- `openinteng/`: the editor itself, one file per part of inteng's modes, each opening with a plain comment on what inteng did and what the
  editor does. Every folder in it has a README saying what it holds, what it may use and what uses it (counted from the code), and its
  main files:
  - `engine/`: the editor without its screens. `core/` is the shell (its start, its frame, the menus, keys, camera, picking and the
    selection); `level/` the open level, the edit store and the save; `files/` opening and saving levels and the files around them;
    `model/` one table per kind of thing in a level (how each field is read, shown, checked and written) and the other plain models of
    what a level file holds; `harness/` the scenario harness and the proof runs; `edge/` "the edge", what the editor gives the game
    files that expect the parts of the game it leaves out (its own start, its menus, its network), which `tools/make-edge.js` writes
    into `edge/generated/` from the linker's list.
  - `renderer/`: `d3d9/` (Direct3D 9, the Windows editor's), `opengl/` (OpenGL, the Linux editor's) and `shared/` (the seams both
    answer, and what any renderer uses).
  - `platform/`: `windows/` (Windows itself), `linux/` (Linux through X11, with `include/`, the Linux build's stand-ins for Windows'
    and Direct3D's headers, and `stand-ins/`, the Linux bodies of the Windows-only files), and `shared/` (the window seam).
  - `modes/`: one folder for each screen of inteng, and `shared/` for what several screens use, with `shared/widgets/` (the editor's own
    widgets) and `shared/fields/` (the field panel). A mode may not use another mode's folder (each README counts where one still
    does).
- `projects/windows/`: the Visual Studio projects. The build's output goes beside them, in `Win32/` (never committed).
- `projects/linux/`: the Linux build's lists, read by `CMakeLists.txt` at the top of the repository; its README says how to build it.
- `docs/inteng/`: inteng's menus as data, made into `openinteng/engine/core/inteng_menus.cpp` by `tools/make-inteng-menus.js`. Edit the data and run
  the tool; the generated file is never edited by hand.
- `tests/`: the unit tests, and `drive_scenario`, which drives the real editor hidden, clicks, and reads the screen.
- `tools/`: plain JavaScript (no packages) and PowerShell helpers, each saying what it does at its top. `tools/track-import/` turns
  Blender animations into track objects (see `docs/USER-GUIDE.md`).
- `.github/workflows/`: how CI built (`build.yml`), checked (`checks.yml`, `rebuild-check.yml`) and released (`release.yml`) it,
  written in plain words.

## 7. Traps

- **A decimal comma.** Windows set to a language with a decimal comma prints `0,54`. A script that prints numbers needs a fixed culture.
- **Line endings.** Some tools quietly turn Windows line endings into Unix ones. Check after any scripted edit.
- **One Direct3D 9 program at full screen takes the device.** The editor can't start its renderer while the game runs full-screen.
- **Pictures in tests.** A camera looking straight down an axis makes exact ties that the processor's rounding decides. Look from a corner, at 45 degrees.
- **The game keeps only its last six logs.** `avp_log.txt` is this run's; each start moves the others along: `avp_log.1.txt` is the run
  before, up to `avp_log.5.txt`, and the oldest goes. Copy a log to keep it longer.
- **Antivirus programs may flag programs you build yourself** (test programs and small tools especially). Building in a folder the
  antivirus is told about helps; only your own builds go in it, never a download.

## 8. Words

| Word | Meaning |
|---|---|
| RIF | A level file (`.rif`), built of named chunks. |
| Module | A room or area of a level. Modules are linked so the game knows what can see what. |
| Shape | A 3D model placed in a level. |
| Strategy | An object's behaviour: a door, a switch, a generator, a Message that plays a video. |
| Waypoint | A box the aliens use to find their way around. |
| Stock | Exactly the files Steam's copy of the game holds. |
| The pin | The one AvPx commit that `avpx/` points at. |
| The edge | What the editor gives the game files in place of the parts of the game it leaves out. |
| AvPx | The port of the game that this editor compiles. |
