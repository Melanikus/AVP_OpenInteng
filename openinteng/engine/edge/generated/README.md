# openinteng/engine/edge/generated/

Written by `tools/make-edge.js` from the linker's own list: never edited by hand. `edge_*.cpp` are the network code's and the online pages' functions, each a stand-in that stops the editor if it is reached; `data_*.cpp` are the game's data from the files left out; `asleep_*.cpp` are the test player's hooks, written asleep (each answers as it does when no test runs). To make them again: `docs/host-symbols.md`, "At every pin move".

## What it may use, and what uses it

May use engine/ and platform/, and the game (avpx/). Never renderer/ or modes/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/edge` 7, `platform/linux/include` 2, `engine/files` 1 (10 in all)
- included by: none
- against the rule above: nothing

## Files

`asleep_hudson.cpp`, `asleep_hudson_lanes.cpp`, `asleep_hudson_play.cpp`, `asleep_hudson_saymarks.cpp`, `data_hudson.cpp`, `data_networking.cpp`, `data_pldnet.cpp`, `data_winmain.cpp`, `edge_networking.cpp`, `edge_online_page.cpp`, `edge_online_screens_page.cpp`, `edge_pldnet.cpp`, `edge_relay_auto.cpp`, `edge_relay_list.cpp`, `edge_server_yes_page.cpp`.
