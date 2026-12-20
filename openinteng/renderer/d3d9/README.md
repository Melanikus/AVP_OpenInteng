# openinteng/renderer/d3d9/

What the editor draws through Direct3D 9, the Windows editor's renderer: the Direct3D side of each seam of `renderer/shared/` (`editor_render_d3d`, `view_surface_d3d`, `screen_picture_d3d`, `shape_thumb_render_d3d`, `shape_pane_gpu_d3d`, `shape_pane_store_d3d`, `autolink_render_d3d`), the panels' pass into their own swap chain (`panel_pass`, `draw_chain`), and the device kept drawing through losses, resizes and a minimised window (`device_keeper`). Three files here are in the Linux build's list too (`projects/linux/oi_sources.cmake`): `device_keeper.cpp`, `panel_pass.cpp`, and `draw_chain_stand_in.cpp`, which only the Linux build takes now (the Windows build has the real R_DrawScreenToChain from the game); the Linux viewer (`tools/inteng-view/`) builds the last two.

## What it may use, and what uses it

May use engine/, platform/ and renderer/shared/. Never modes/: the screens use the renderer, not the other way round.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `renderer/shared` 12, `engine/core` 4, `modes/shape-mode` 2, `modes/module-linking` 1, `modes/shape-chooser` 1, `modes/shared/widgets` 1, `platform/linux/include` 1 (22 in all)
- included by: `engine/core` 5, `modes/texture-map` 4, `modes/waypoint` 3, `modes/hierarchy` 2, `modes/strategy-data` 2, `engine/files` 1, `engine/harness` 1, `modes/construction` 1, `modes/light-sourcing` 1, `modes/module-linking` 1, and 7 more folders (28 in all)
- against the rule above: `modes/shape-mode` 2, `modes/module-linking` 1, `modes/shape-chooser` 1, `modes/shared/widgets` 1 (5 in all). A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `panel_pass` (.cpp, .h): the panels drawn once a frame, after the level, into their own swap chain, with the game's own menu text
- `autolink_render_d3d` (.cpp): autolink_render.h on Direct3D 9
- `device_keeper` (.cpp, .h): Keeping the editor's Direct3D device drawing: when it's lost, when its windows change size, and while it's minimised
- `draw_chain` (.h): AvPx's R_DrawScreenToChain, the call that draws a screen of the game's text into the panels' swap chain
- `draw_chain_stand_in` (.cpp): R_DrawScreenToChain for the Linux build: it draws nothing and answers false, as the real one does when it can't draw
- `editor_render_d3d` (.cpp): editor_render.h, answered with Direct3D 9
- `screen_picture_d3d` (.cpp): screen_picture.h on Direct3D 9
- `shape_pane_gpu_d3d` (.cpp): THE LIVE PANES' DRAW PATH
- `shape_pane_store_d3d` (.cpp): THE LIVE PANES' STORE, ITS D3D PART
- `shape_thumb_render_d3d` (.cpp): shape_thumb_render.h on Direct3D 9: the placement picker's pictures
- `view_surface_d3d` (.cpp): view_surface.h on Direct3D 9
