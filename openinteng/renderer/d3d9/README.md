# openinteng/renderer/d3d9/

What the editor draws through Direct3D 9: the level view the game's own way (`level_view`), the panels' pass into their own swap chain, the device kept drawing through losses, resizes and a minimised window (`device_keeper`), the placement picker's pictures and live panes, AutoLink's pictures, and the picture Windows shows of the window (`screen_picture`).

## What it may use, and what uses it

May use engine/, platform/ and renderer/shared/. Never modes/: the screens use the renderer, not the other way round.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `engine/core` 6, `modes/module-linking` 3, `renderer/shared` 3, `modes/shape-mode` 2, `modes/shared/widgets` 2, `engine/level` 1, `modes/hierarchy` 1, `modes/shape-chooser` 1, `modes/shared` 1 (20 in all)
- included by: `engine/core` 21, `modes/texture-map` 12, `modes/waypoint` 10, `modes/hierarchy` 9, `modes/object-placement` 8, `modes/strategy-data` 8, `modes/sky-map` 6, `engine/harness` 5, `modes/construction` 5, `modes/light-sourcing` 5, and 10 more folders (114 in all)
- against the rule above: `modes/module-linking` 3, `modes/shape-mode` 2, `modes/shared/widgets` 2, `modes/hierarchy` 1, `modes/shape-chooser` 1, `modes/shared` 1 (10 in all). A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `level_view` (.cpp, .h): opening a level and drawing it, the game's own way
- `panel_pass` (.cpp, .h): the panels drawn once a frame, after the level, into their own swap chain, with the game's own menu text
- `screen_picture` (.cpp, .h): what Windows actually shows for the editor's window, saved as a picture
- `view_surface` (.cpp, .h): what the editor's loop asks the drawing surfaces before each frame
- `shape_thumb_render` (.cpp, .h): the placement picker's pictures drawn by Direct3D 9: a shape made ready by shape_thumb.h, its pictures' pixels as the host read them, drawn small
- `shape_pane_gpu` (.cpp, .h): THE PLACEMENT PICKER'S LIVE PANES, their GPU side: each listed shape put on the card once a sitting and drawn LIVE in its pane, turning
- `autolink_render` (.cpp, .h): AutoLink's pictures drawn by Direct3D 9
- `shape_pane_store` (.cpp, .h): THE LIVE PANES' STORE on the card: each listed shape's drawing, put on the card once a sitting, kept by a handle
- `device_keeper` (.cpp, .h): Keeping the editor's Direct3D device drawing: when it's lost, when its windows change size, and while it's minimised
- `draw_chain` (.h): AvPx's R_DrawScreenToChain, the call that draws a screen of the game's text into the panels' swap chain
- `draw_chain_stand_in` (.cpp): stands in for AvPx's R_DrawScreenToChain until the editor's avpx pin carries it
