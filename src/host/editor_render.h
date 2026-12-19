// editor_render.h: WHAT THE EDITOR ASKS OF WHAT DRAWS, in names that say neither Direct3D nor OpenGL. Written 2026-12-19 for AVP_OpenInteng (piece B of the beta.0 plan: the editor's own
// Direct3D lines behind a seam, then their OpenGL side). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. The editor draws its screen through the game's renderer (renderer.h), which is already a seam: the game's Direct3D 9 renderer and its OpenGL one answer the same calls. But 235 lines of
// the editor's own code reached past it, to Direct3D itself: to read the screen back, to draw a shape into a small picture, to make the view's surface. Each such reach is one function here.
// The editor's code calls only these; each build answers them from one file: editor_render_d3d.cpp on Windows with Direct3D 9, editor_render_gl.cpp with OpenGL (Linux, or the Windows
// OpenGL program). These live in the editor first; they can move into the game's renderer.h once they have been seen working.
#pragma once

#include <stdint.h>

#include <string>

namespace host
{
	// READ THE SCREEN BACK. The frame just drawn, saved as a picture at this path: a BMP when the name ends in ".bmp", a PNG for anything else (the OpenGL side saves a PNG whatever the name says: the
	// game's own writer, which has no BMP). True when it was saved; when not, *why says which step failed, for the log (the editor's own free address space is in the Direct3D words, as it was)
	bool EditorRender_SaveScreen(const char *path, std::string *why);
}
