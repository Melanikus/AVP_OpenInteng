# openinteng/modes/adjacent-modules/

inteng's Adjacent Modules screen: the current module's adjacent modules and their write-back into its ADJMDLEP chunk, the entry points between two modules worked out exactly as inteng does, and the generator of new adjacencies that Module Linking's exits run.

## What it may use, and what uses it

May use engine/, renderer/, platform/ and modes/shared/. Never another mode's folder: what two screens both need goes to modes/shared/.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/level` 4, `engine/files` 2, `modes/shared/fields` 1 (7 in all)
- other modes it includes: `modes/module-linking` 2, `modes/object-placement` 2 (4 in all)
- included by: `engine/core` 16, `engine/harness` 4 (20 in all)
- other modes that include it: `modes/waypoint` 9, `modes/hierarchy` 8, `modes/strategy-data` 8, `modes/texture-map` 8, `modes/construction` 4, `modes/light-sourcing` 4, `modes/object-placement` 4, `modes/path` 4, `modes/track-editing` 4 (53 in all)
- against the rule above: the other modes it includes, above. A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `adjacency_generate` (.cpp, .h): Module Linking's Mode > Exit + New Adjacencies and Exit + All Adjacencies: inteng's FUN_004c5a30 on the open level
- `adjacent_list` (.cpp, .h): the list the Adjacent Modules screen keeps of the CURRENT module's adjacent modules, and what Link > Add, Link > Delete and Base > Set Current do to it
- `adjacent_write` (.cpp, .h): Adjacent Modules' WRITE-BACK: the list of the current module's adjacent modules is put into the module's ADJMDLEP chunk
- `entry_recalc` (.cpp, .h): inteng's Recalculate Entry Points on the open level: every entry of every module's ADJMDLEP is worked out again with entry_points.h
- `entry_points` (.cpp, .h): where the entry point between two adjacent modules goes, EXACTLY as inteng's FUN_00402ae0 works it out
- `entry_answers` (.cpp, .h): ONE WINDOW FOR A WHOLE ENTRY-POINT PASS (issue #199): the entries that need an answer listed in one window, with Ask one by one, Keep all and Take out all
