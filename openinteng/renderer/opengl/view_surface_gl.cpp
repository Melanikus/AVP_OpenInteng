// See view_surface.h. Written 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render seam).
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE OPENGL SIDE (Linux; Windows builds view_surface_d3d.cpp). OpenGL has no lost device, no reset and no second swap chain to keep, so what is left of
// the keeper's work is the size: when the view's size is a new one, the game's own R_ChangeResolution (render_gl_screen.cpp) is asked for it. That sets
// the game's screen block, the aspect ratio, the projection and OpenGL's viewport, and its call of ChangeWindowsSize is the editor's no-op (the window is
// the editor's to size, never the game's). The panels have no chain of their own here: they are drawn in the game's own frame over the level (L-1), as
// editor_main.cpp does it with no chain, so ViewSurface_PanelsChain is always null and ViewSurface_PanelsSize always false.

#include "3dc.h"
#include "renderer.h"
#include "vdb.h"

#include "view_surface.h"

namespace
{
	int32_t const kMostSide = 16384;   // the layout's own most (kPanelMostSide), also OpenGL's most for a window here
	int32_t const kLeastSide = 64;     // the least the game's OpenGL screen takes (kRenderGLLeastSide, render_gl_screen.h)

	// The size the screen was last set to: asked of the game's screen block at the first call (the renderer made it, at the window's size, before the loop began)
	int32_t lastWidth = 0;
	int32_t lastHeight = 0;
	bool sizeKnown = false;

	int32_t Side(int value)
	{
		return value < 0 ? 0 : value;
	}
}

void ViewSurface_Start(HWND)
{
	// The editor's window is the one the game draws into: nothing is made here
}

bool ViewSurface_BeforeFrame(int viewWidth, int viewHeight, int windowWidth, int windowHeight)
{
	// Minimised (the parent 0 by 0): nothing is drawn or changed, as the keeper's rule is
	if (Side(windowWidth) == 0 && Side(windowHeight) == 0)
	{
		return false;
	}

	if (!sizeKnown)
	{
		lastWidth = (int32_t)ScreenDescriptorBlock.SDB_Width;
		lastHeight = (int32_t)ScreenDescriptorBlock.SDB_Height;
		sizeKnown = true;
	}

	int32_t const wantedWidth = Side(viewWidth) > kMostSide ? kMostSide : Side(viewWidth);
	int32_t const wantedHeight = Side(viewHeight) > kMostSide ? kMostSide : Side(viewHeight);

	// A view the game's screen can't be (under 64 across or down, when the layout gives the level no room) is not drawn this frame, and nothing is asked of the game
	if (wantedWidth < kLeastSide || wantedHeight < kLeastSide)
	{
		return false;
	}

	if (wantedWidth != lastWidth || wantedHeight != lastHeight)
	{
		if (!R_ChangeResolution((uint32_t)wantedWidth, (uint32_t)wantedHeight))
		{
			return false;   // the game's console says why; tried again at the next frame
		}

		lastWidth = wantedWidth;
		lastHeight = wantedHeight;
	}

	return true;
}

IDirect3DSwapChain9 *ViewSurface_PanelsChain()
{
	return nullptr;
}

bool ViewSurface_PanelsSize(int32_t *, int32_t *)
{
	return false;
}

bool ViewSurface_IsBroken()
{
	return false;
}
