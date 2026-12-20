# What the game's files expect, and what the editor gives them

AvPx's files were written for the game, so they call into the rest of it. The editor compiles most of the game's files, but not all
(`docs/avpx-files.md` lists the ones it leaves out, and why). For each thing the files it compiles expect from the files it doesn't,
this page says what the editor gives them.

**The three answers:**
1. **Another AvPx file:** the editor compiles it, so the real thing comes with it.
2. **The editor's own version, in `openinteng/`:** with a plain comment saying what the game does at that point, and what the editor
   does instead. A piece of the game's data counts here too: it's the game's own definition, copied word for word with its first value.
3. **A stand-in, for game behaviour the editor never reaches:**
   - It stops the editor with a clear message if it's ever called, so a wrong assumption shows at once.
   - It may never change what the reader accepts or refuses.

**Never:** `#define` tricks around AvPx's code, or a copy of an AvPx file with a line changed. If AvPx's code has to change, the change
is made in AvPx itself, and proven there to leave the game behaving the same.

## The edge, at the pin b26bf244

With the 38 files left out, the linker names **290** things the rest of the game expects from them. Together they're "the edge",
in `openinteng/engine/edge/`. `tools/make-edge.js` writes all of it but two files, `edge_own.cpp` and `edge_media.cpp`, from the linker's own list, and
writes nothing unless every one of the 290 gets exactly one answer. To count them again, take steps 1 and 2 of "At every pin move"
below: make-edge.js's last line gives each part's count.

| Part | How many | Answer | Where |
|---|---|---|---|
| The network code's and the online pages' functions | 148 | 3 | `openinteng/engine/edge/generated/edge_*.cpp` (generated) |
| Functions the game keeps in its network files but calls in a game played alone, two of Hudson's hooks, and the game's settings | 26 | 2 | `openinteng/engine/edge/edge_own.cpp` (by hand) |
| The game's data, from the files left out | 27 | 2 | `openinteng/engine/edge/generated/data_*.cpp` (generated) |
| Hudson's hooks | 72 | 2 | `openinteng/engine/edge/generated/asleep_*.cpp` (generated) |
| The Bink film decoder, and pthreads | 17 | 2 or 3 | `openinteng/engine/edge/edge_media.cpp` (by hand) |

- **The network code's and the online pages' functions:** each stops the editor with its own name if it's ever reached (`EdgeStop`, `openinteng/engine/edge/edge_stop.cpp`).
  The editor never plays online.
- **The editor's own versions** (`edge_own.cpp` says what the game does at each, and what the editor does instead):
  - the player's image in a mirror: the editor has no player's body, so it makes no copy and draws none;
  - 13 functions whose first statement gives their whole answer when there's no network game ("is this a network game?": no),
    each with that statement's line;
  - the two that note a level's events for the network game, which only the network game reads, so they note nothing;
  - `Hudson_StaysOutOfTheWay`: yes when nobody is at the screen (`openinteng/engine/harness/nobody_watching.h`), so the game's window sizing never
    takes the keyboard then;
  - `Hudson_StopIfTheGameWantsToAsk`, which the game calls just before it shows a message box: when nobody is at the screen, it
    sends the game's question to the error output, and `openinteng/engine/harness/nobody_watching.cpp` then refuses to make the box at all;
  - the seven settings calls of `ConfigFile.cpp`, which the editor leaves out so it never writes the player's `AliensVsPredator.cfg`
    (`docs/avpx-files.md`): the settings are kept in memory, by the game's own rules.

  make-edge.js leaves these names out of its stand-ins, and checks that each one is still a name the game calls.
- **The game's data:** the game's own definitions, word for word, first values included, so the editor starts from the state the game
  starts from.
- **Hudson's hooks:** Hudson is the game's test player, and the editor runs it asleep. Each hook answers what its real definition
  answers with Hudson off, as it always is in the editor. The real line is copied above each one, and `tests/edge_asleep_test.cpp`
  checks every answer, written by hand.
- **The Bink film decoder and pthreads:** the editor compiles the game's film and music players, because the rest of the game calls them,
  but it never plays a film or a piece of music through them, so it doesn't link the libraries they use to decode. The opens and closes
  answer what the real library answers for a file that won't open, so the game's own players stop on their "can't open" path (answer
  2). Every other call can only come after an open worked, so it stops the editor (answer 3). The file says why for each, and
  make-edge.js checks it name for name. (The level music plays Bink files through the same player, so it needs no library of its own.)
- **What the editor links:** Windows' own libraries and the C and C++ runtimes, and libraries built from source in this repository:
  OpenAL for sound effects, the Smacker decoder for the film preview, the Smacker encoder for the films the editor makes, and the
  editor's own video converter. `tools/check-edge-link.js` holds the list, each with what it's for. It reads the linker's map file, and
  fails if any other library gave the program code, and always for ENet, mlkem, mldsa or Windows' sockets.

## At every pin move

1. Build `projects/windows/AVP_OpenInteng.vcxproj` with `/p:NoEdge=true`, which leaves the whole edge out, and keep the log inside the
   tree, in `projects/windows/Win32/` (build output, never committed).
2. From the tree's root, `node tools/make-edge.js <that log> avpx openinteng/engine/edge/generated`. It refuses, naming each one, any name it can't answer,
   and any Hudson hook whose "off" answer it can't read. Both tools take only paths inside the tree (`tools/tree-path.js`).
3. `git diff openinteng/engine/edge/generated`, and review every change: a changed answer is a change in the game.
4. Build again without NoEdge. It must link.
5. `node tools/check-edge-link.js <the .map> <the .exe>`, and build and run `tests/edge_asleep_test` (from its `.args` file), with
   `tests/edge_asleep_test.cpp` brought up to date by hand for any hook that changed.
6. Compare the editor's list of AvPx files with the game's: the only difference allowed is the files `docs/avpx-files.md` lists.
