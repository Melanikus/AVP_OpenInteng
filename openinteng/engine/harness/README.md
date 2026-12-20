# openinteng/engine/harness/

The scenario harness and the proof runs: a screenshot's name, its context and the shot read back, whether anyone is at the screen, the harness's select step, what the process holds (for the leak runs), and the proof runs (`editor_proofs.cpp`, `stock_proof_main.cpp`), which drive every screen: `editor_proofs.cpp` holds 73 of this folder's 74 includes of a mode's header.

## What it may use, and what uses it

May use every folder: it starts and serves every screen, so it is where the editor names the modes. The other folders of engine/ never name renderer/ or modes/. engine/core and engine/harness are the two folders of engine/ that may name the modes.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 28, `modes/object-placement` 16, `modes/module-linking` 12, `engine/level` 10, `modes/light-sourcing` 7, `modes/shared` 7, `engine/files` 6, `modes/construction` 6, `modes/hierarchy` 6, `modes/strategy-data` 6, and 17 more folders (144 in all)
- included by: `engine/core` 20, `modes/hierarchy` 8, `modes/texture-map` 8, `modes/waypoint` 8, `modes/strategy-data` 7, `modes/construction` 4, `modes/light-sourcing` 4, `modes/object-placement` 4, `modes/path` 4, `modes/track-editing` 4, and 4 more folders (78 in all)
- against the rule above: nothing

## Main files

Each in its own words (the first sentence of its header).

- `nobody_watching` (.cpp, .h): whether anyone is at the screen while the editor runs
- `harness_select` (.cpp, .h): the harness's third question, for checkpoint 1's hidden run: select an object list row's object as a click on that row does
- `screenshot_name` (.cpp, .h): the name of a screenshot picture and where it goes
- `shot_context` (.cpp, .h): what a screenshot of the editor says about itself
- `process_counters` (.cpp, .h): WHAT THIS PROCESS HOLDS, for the leak and handle runs of the careful tests
- `key_orbit` (.cpp, .h): -keys' orbit step: the camera DRIVEN round a subject with the editor's own movement keys, one shot at each stop
- `key_script` (.cpp, .h): -keys, a picture run's keys and clicks given on the command line
- `shot_read` (.cpp, .h): a screenshot of the editor read back, so the editor can open where the shot was and a scenario can start there
- `editor_proofs` (.cpp): THE PROOF RUNS: -allkindsproof, -strategyproof, -trackproof, -modelproof, -sclickproof, -exitproof and -movementproof, each a step a frame
- `stock_proof_main` (.cpp): the F4 stock proof
