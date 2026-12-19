# openinteng/engine/edge/

"The edge": what the editor gives the game's files in place of the parts of the game it leaves out (the network, the online pages, the films' and the music's decoders, the test player's hooks). `edge_own.cpp` and `edge_media.cpp` are written by hand; `generated/` is written by `tools/make-edge.js` from the linker's own list (`docs/host-symbols.md` says how and why). `edge_stop` stops the editor, loudly, if anything ever reaches a part it leaves out.

## What it may use, and what uses it

May use engine/ and platform/, and the game (avpx/). Never renderer/ or modes/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/harness` 2 (2 in all)
- included by: `engine/edge/generated` 7 (7 in all)
- against the rule above: nothing

## Main files

Each in its own words (the first sentence of its header).

- `edge_stop` (.cpp, .h): the one way the editor's stopping stand-ins end, if the game ever reaches a part the editor leaves out
- `edge_media` (.cpp): the editor's stand-ins for the Bink decoder and pthreads
- `edge_own` (.cpp): the editor's own versions of the few functions the game keeps in its network files but calls in a game played alone
