// text_scale_one.cpp: the editor's text scale fixed at 1.0 (openinteng/engine/core/text_scale.h), for the viewer's panel test: the real text_scale.cpp reads the settings file with Windows calls the viewer does not have.
// The places the panel pass asks for are the same in the editor's pixels and the window's. Written 2026-12-19 by Vasquez for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
#include "text_scale.h"

namespace host
{
	int32_t TextScale_ToWindow(int32_t own)
	{
		return own;
	}

	int32_t TextScale_ToOwn(int32_t window)
	{
		return window;
	}

	void TextScale_BoxToWindow(int32_t x, int32_t y, int32_t width, int32_t height, int32_t *windowX, int32_t *windowY, int32_t *windowWidth, int32_t *windowHeight)
	{
		*windowX = x;
		*windowY = y;
		*windowWidth = width;
		*windowHeight = height;
	}
}
