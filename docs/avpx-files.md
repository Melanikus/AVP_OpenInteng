# The AvPx files the editor compiles

**The rule:** the editor compiles every source file the game's own project compiles (`avpx/projects/windows/AvP.vcxproj`,
Release|Win32, at the pin), exactly as the game compiles them (the project file's first comment), **except the files below, each with its
reason.** A file left out with no reason here is a mistake, and so is one left in that's listed here.

Nothing in `avpx/` is ever edited. What the files left out would have given the rest of the game is "the edge", in `openinteng/engine/edge/`, and
`docs/host-symbols.md` says what the editor gives in their place.

**At the pin b26bf244** the game's project compiles 328 files, and the editor 290 of them. It leaves out these 38. To count them again: the
`ClCompile` entries of `avpx/projects/windows/AvP.vcxproj`, against those under `avpx\` in `projects/windows/AVP_OpenInteng.vcxproj`, with the two
lists' paths made alike.

## The game's start (1)

| File (under `avpx/`) | Why it's left out |
|---|---|
| `avpx/game/main/winmain.cpp` | The game's own start: its window, its loop, its command line. The editor has its own start (`main` in `openinteng/engine/core/editor_main.cpp`). The pieces of the game's data it holds come word for word (`openinteng/engine/edge/generated/data_winmain.cpp`) |

## The player's game settings (1)

| File (under `avpx/`) | Why it's left out |
|---|---|
| `avpx/engine/files/ConfigFile.cpp` | It reads and writes the player's own game settings, `AliensVsPredator.cfg` in the game's save folder, and the editor must never write that file. Until 2026-11-14 it did: the game's `ReleaseDirect3D` saves the settings (`avpx/renderer/direct3d9/d3_func.cpp`, its `Config_Save()` call), and the editor's close wrote its few settings over the player's whole file. `openinteng/engine/edge/edge_own.cpp` keeps the game's settings in memory instead, by the game's own rules, and `tests/editor_start_test.cpp` checks that it names no file call |

## The game's folder (1)

| File (under `avpx/`) | Why it's left out |
|---|---|
| `avpx/engine/files/game_folder.cpp` | The game's choice of the folder it reads from: with its program in the game's `bin` folder, the folder above. The editor makes its own choice, for a program in the game's `Tools` folder or named by its settings, in `openinteng/engine/files/game_folder.cpp` (tested by `tests/host_game_folder_test.cpp`) |

## The network game and its layer (17)

The editor never plays online. Leaving these out also keeps ENet and the post-quantum libraries (mlkem, mldsa) out of the link, which
`tools/check-edge-link.js` proves on every build.

| File (under `avpx/`) | What it is in the game |
|---|---|
| `avpx/engine/network/pldnet.cpp` | The network game: messages, ghosts, scores |
| `avpx/engine/network/networking.cpp` | The network layer over ENet |
| `avpx/engine/network/net_close.cpp` | Closing a network game |
| `avpx/platform/windows/net_crypto_cng.cpp` | The network's Windows cryptography |
| `avpx/engine/network/net_handshake_a.cpp` | The joining handshake |
| `avpx/engine/network/net_host.cpp` | Hosting a game |
| `avpx/engine/network/net_pq_native.cpp` | The post-quantum libraries' wrapper |
| `avpx/platform/windows/net_server_key.cpp` | A server's key |
| `avpx/engine/network/pq_key_exchange.cpp` | The post-quantum key exchange |
| `avpx/engine/network/pq_signature_check.cpp` | The post-quantum signatures |
| `avpx/engine/network/relay_auto.cpp` | Choosing a relay |
| `avpx/engine/network/relay_list.cpp` | The relay list |
| `avpx/engine/network/relay_list_text.cpp` | The relay list's text |
| `avpx/engine/network/servers_cfg.cpp` | servers.cfg |
| `avpx/engine/network/servers_cfg_file.cpp` | servers.cfg, on disk |
| `avpx/engine/network/servers_trust.cpp` | Which servers are trusted |

## The online pages (3)

Menus for playing online, which the editor never shows.

| File (under `avpx/`) |
|---|
| `avpx/game/menus/online_page.cpp` |
| `avpx/game/menus/online_screens_page.cpp` |
| `avpx/game/menus/server_yes_page.cpp` |

## Hudson, the game's test player (15 of its 16 files)

Hudson plays the game by itself, for the game's tests: it moves, shoots, takes pictures, writes reports and moves the window. The editor
runs it asleep: each of its hooks that the rest of the game calls answers what it answers with Hudson off (`openinteng/engine/edge/generated/asleep_*.cpp`).

`avpx/testing/hudson/hudson_vision.cpp` **is** compiled: it's plain arithmetic on a picture that's handed to it, with no hook of Hudson's of its own,
so the game's own code is the most exact answer.

| File (under `avpx/`) |
|---|
| `avpx/testing/hudson/hudson.cpp` |
| `avpx/testing/hudson/hudson_grid.cpp` |
| `avpx/testing/hudson/hudson_grid_level.cpp` |
| `avpx/testing/hudson/hudson_lanes.cpp` |
| `avpx/testing/hudson/hudson_nav.cpp` |
| `avpx/testing/hudson/hudson_nav_feel.cpp` |
| `avpx/testing/hudson/hudson_nav_graph.cpp` |
| `avpx/testing/hudson/hudson_nav_plan.cpp` |
| `avpx/testing/hudson/hudson_nav_save.cpp` |
| `avpx/testing/hudson/hudson_plan.cpp` |
| `avpx/testing/hudson/hudson_play.cpp` |
| `avpx/testing/hudson/hudson_saymarks.cpp` |
| `avpx/testing/hudson/hudson_strategies.cpp` |
| `avpx/testing/hudson/hudson_video.cpp` |
| `avpx/testing/hudson/hudson_video_writer.cpp` |

## Not yet automated

Nothing compares the two lists by itself yet. At every pin move the comparison is made by hand, as above, and the only difference allowed
is the files on this page (`docs/host-symbols.md`, "At every pin move", step 6).
