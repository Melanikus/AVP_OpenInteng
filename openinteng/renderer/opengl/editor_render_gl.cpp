// editor_render_gl.cpp: editor_render.h, answered with OpenGL (the editor on Linux, or the Windows OpenGL program). Written 2026-12-19 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".

#include "editor_render.h"

#include "screen_save_gl.h"   // the game's own: the frame OpenGL has drawn, read back and saved as a PNG, a new file, never written through a link

bool host::EditorRender_SaveScreen(const char *path, std::string *why)
{
	std::string saidWhy;

	if (ScreenSaveGL_ToFile(path, &saidWhy))
	{
		return true;
	}

	if (why)
	{
		*why = saidWhy.empty() ? "picture not saved: OpenGL gave no picture (no window, or its context is not ready)" : "picture not saved: " + saidWhy;
	}

	return false;
}
