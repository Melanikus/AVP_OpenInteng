# openinteng/renderer/opengl/

What the editor draws through OpenGL, the Linux editor's renderer: the OpenGL side of each seam of `renderer/shared/` (`editor_render_gl`, `view_surface_gl`, `screen_picture_gl`, `shape_thumb_render_gl`, `shape_pane_gpu_gl`, `autolink_render_gl`), and what those files share: the OpenGL functions they call, found by name through the game's window (`editor_gl`). Only the Linux build takes these files (`projects/linux/linux_extra.txt`); the level itself is drawn by the game's OpenGL renderer (`avpx/avpx/renderer/opengl/`).

## What it may use, and what uses it

May use engine/, platform/ and renderer/shared/. Never modes/: the screens use the renderer, not the other way round.

Today, counted from the code (a file here that includes a header of another folder of `openinteng/`, once for each pair of files):

- it includes: `renderer/shared` 7, `engine/core` 1, `modes/module-linking` 1 (9 in all)
- included by: none
- against the rule above: `modes/module-linking` 1 (1 in all). A later move settles these.

## Main files

Each in its own words (the first sentence of its header).

- `autolink_render_gl` (.cpp): autolink_render.h on OpenGL
- `editor_gl` (.cpp, .h): what the editor's OpenGL drawing files share: the OpenGL functions they call, found by name through the game's window
- `editor_render_gl` (.cpp): editor_render.h, answered with OpenGL
- `screen_picture_gl` (.cpp): screen_picture.h on OpenGL
- `shape_pane_gpu_gl` (.cpp): shape_pane_gpu.h on OpenGL
- `shape_thumb_render_gl` (.cpp): shape_thumb_render.h on OpenGL: the placement picker's pictures
- `view_surface_gl` (.cpp): view_surface.h on OpenGL
