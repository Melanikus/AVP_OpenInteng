// See screen_picture.h. Written 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render seam). AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// THE OPENGL SIDE (Linux; Windows builds screen_picture_d3d.cpp). Windows keeps its own screen composer, so what is shown can differ from what Direct3D drew,
// and the Direct3D side asks the composer (PrintWindow). OpenGL has one window and the picture drawn is the picture shown, so this reads the window's frame
// the way a film's frame is read (platform_gl_readback.h) and measures and saves that: the view's brightness, the panels' patch, and the PNG. A frame that comes
// back blank or showing something else fails the self-check here as it does there (the panels' patch is not their colour).

#include "screen_picture.h"

#include "platform_gl.h"            // PlatformGL_IsReady, PlatformGL_Size
#include "platform_gl_readback.h"   // PlatformGL_ReadFrame: the frame OpenGL has drawn, blue green red and one unused byte a pixel, the top row first
#include "plain_write.h"            // PlainWrite_WriteWholeFile: a new file, never written through a link
#include "png_write.h"              // PngWrite_Encode: a picture made into a PNG file's bytes, with no library

#include <string>
#include <vector>

bool ScreenPicture_Save(HWND, const char *path, const ui::Box &view, const ui::Box &patch, uint32_t panelsColour, ScreenPictureReport *report)
{
	report->saved = false;
	report->panelsSeen = false;
	report->viewMean = 0.0;
	report->viewLitShare = 0.0;

	int width = 0;
	int height = 0;

	// The sizes are held as the Direct3D side holds them (the layout's most), and to what a PNG of ours may be
	if (!path || !PlatformGL_IsReady() || !PlatformGL_Size(&width, &height) || width < 1 || height < 1 || width > ui::kPanelMostSide || height > ui::kPanelMostSide ||
		width > (int)kPngWriteMostSide || height > (int)kPngWriteMostSide)
	{
		return false;
	}

	// 32 bits a pixel, 0xXXRRGGBB (what ScreenPicture_Measure reads), rows packed
	std::vector<uint32_t> frame;

	try
	{
		frame.resize((size_t)width * (size_t)height);
	}
	catch (...)
	{
		return false;
	}

	if (!PlatformGL_ReadFrame(width, height, reinterpret_cast<uint8_t *>(&frame[0])))
	{
		return false;
	}

	ScreenPicture_Measure(&frame[0], width, height, width, view, patch, panelsColour, report);

	std::vector<uint8_t> png;
	const char *encodeWhy = 0;
	std::string writeWhy;

	report->saved = PngWrite_Encode(reinterpret_cast<const uint8_t *>(&frame[0]), (uint32_t)width, (uint32_t)height, (size_t)width * 4, &png, &encodeWhy) &&
		PlainWrite_WriteWholeFile(path, &png[0], png.size(), &writeWhy);
	return report->saved && report->panelsSeen;
}
