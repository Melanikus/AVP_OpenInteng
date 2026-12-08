# The AvPx files the editor compiles

**The rule:** the editor compiles every source file the game's own project compiles (`avpx/win32/VS2026/AvP.vcxproj`,
Release|Win32, at the pin), exactly as the game compiles them (the project file's first comment), **except the files below, each with its
reason.** A file left out with no reason here is a mistake, and so is one left in that's listed here.

Nothing in `avpx/` is ever edited. What the files left out would have given the rest of the game is "the edge", in `src/host/`, and
`docs/host-symbols.md` says what the editor gives in their place.

**At the pin b26bf244** the game's project compiles 328 files, and the editor 290 of them. It leaves out these 38. To count them again: the
`ClCompile` entries of `avpx/win32/VS2026/AvP.vcxproj`, against those under `avpx\` in `win32/VS2026/AVP_OpenInteng.vcxproj`, with the two
lists' paths made alike.

## The game's start (1)

| File (under `avpx/`) | Why it's left out |
|---|---|
| `3dc/avp/win95/winmain.cpp` | The game's own start: its window, its loop, its command line. The editor has its own start (`main` in `src/host/editor_main.cpp`). The pieces of the game's data it holds come word for word (`src/host/edge/data_winmain.cpp`) |

## The player's game settings (1)

| File (under `avpx/`) | Why it's left out |
|---|---|
| `3dc/ConfigFile.cpp` | It reads and writes the player's own game settings, `AliensVsPredator.cfg` in the game's save folder, and the editor must never write that file. Until 2026-11-14 it did: the game's `ReleaseDirect3D` saves the settings (`win32/d3_func.cpp`, its `Config_Save()` call), and the editor's close wrote its few settings over the player's whole file. `src/host/edge_own.cpp` keeps the game's settings in memory instead, by the game's own rules, and `tests/editor_start_test.cpp` checks that it names no file call |

## The game's folder (1)

| File (under `avpx/`) | Why it's left out |
|---|---|
| `3dc/win95/game_folder.cpp` | The game's choice of the folder it reads from: with its program in the game's `bin` folder, the folder above. The editor makes its own choice, for a program in the game's `Tools` folder or named by its settings, in `src/host/game_folder.cpp` (tested by `tests/host_game_folder_test.cpp`) |

## The network game and its layer (17)

The editor never plays online. Leaving these out also keeps ENet and the post-quantum libraries (mlkem, mldsa) out of the link, which
`tools/check-edge-link.js` proves on every build.

| File (under `avpx/`) | What it is in the game |
|---|---|
| `3dc/avp/win95/pldnet.cpp` | The network game: messages, ghosts, scores |
| `3dc/networking.cpp` | The network layer over ENet |
| `3dc/net_close.cpp` | Closing a network game |
| `3dc/net_crypto_cng.cpp` | The network's Windows cryptography |
| `3dc/net_handshake_a.cpp` | The joining handshake |
| `3dc/net_host.cpp` | Hosting a game |
| `3dc/net_identity_store.cpp` | The player's network identity, on disk |
| `3dc/net_pq_native.cpp` | The post-quantum libraries' wrapper |
| `3dc/net_server_key.cpp` | A server's key |
| `3dc/pq_key_exchange.cpp` | The post-quantum key exchange |
| `3dc/pq_signature_check.cpp` | The post-quantum signatures |
| `3dc/relay_auto.cpp` | Choosing a relay |
| `3dc/relay_list.cpp` | The relay list |
| `3dc/relay_list_text.cpp` | The relay list's text |
| `3dc/servers_cfg.cpp` | servers.cfg |
| `3dc/servers_cfg_file.cpp` | servers.cfg, on disk |
| `3dc/servers_trust.cpp` | Which servers are trusted |

## The online pages (3)

Menus for playing online, which the editor never shows.

| File (under `avpx/`) |
|---|
| `3dc/avp/win95/frontend/online_page.cpp` |
| `3dc/avp/win95/frontend/online_screens_page.cpp` |
| `3dc/avp/win95/frontend/server_yes_page.cpp` |

## Hudson, the game's test player (15 of its 16 files)

Hudson plays the game by itself, for the game's tests: it moves, shoots, takes pictures, writes reports and moves the window. The editor
runs it asleep: each of its hooks that the rest of the game calls answers what it answers with Hudson off (`src/host/edge/asleep_*.cpp`).

`3dc/avp/hudson_vision.cpp` **is** compiled: it's plain arithmetic on a picture that's handed to it, with no hook of Hudson's of its own,
so the game's own code is the most exact answer.

| File (under `avpx/`) |
|---|
| `3dc/avp/hudson.cpp` |
| `3dc/avp/hudson_grid.cpp` |
| `3dc/avp/hudson_grid_level.cpp` |
| `3dc/avp/hudson_lanes.cpp` |
| `3dc/avp/hudson_nav.cpp` |
| `3dc/avp/hudson_nav_feel.cpp` |
| `3dc/avp/hudson_nav_graph.cpp` |
| `3dc/avp/hudson_nav_plan.cpp` |
| `3dc/avp/hudson_nav_save.cpp` |
| `3dc/avp/hudson_plan.cpp` |
| `3dc/avp/hudson_play.cpp` |
| `3dc/avp/hudson_saymarks.cpp` |
| `3dc/avp/hudson_strategies.cpp` |
| `3dc/avp/hudson_video.cpp` |
| `3dc/avp/hudson_video_writer.cpp` |

## Not yet automated

Nothing compares the two lists by itself yet. At every pin move the comparison is made by hand, as above, and the only difference allowed
is the files on this page (`docs/host-symbols.md`, "At every pin move", step 6).
