// autolink_render_common.h: what AutoLink's picture renderers share, on the processor, whichever card draws (autolink_render_d3d.cpp, autolink_render_gl.cpp). Written
// 2026-12-19 by Vasquez for AVP_OpenInteng (the beta.0 plan, piece B: the editor's drawing behind the render seam); the code is autolink_render.cpp's, moved here unchanged.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The scene's polygons as triangles with each record's ID for a colour (AutoLinkHeld::Build: what AutoLinkRenderer::Load did), and the picture's camera and lens
// (AutoLink_PictureMatrices: the matrices Picture worked out), as Direct3D 9 takes them: row vectors, a point times the camera, then the lens, depth 0 to 1. OpenGL's side
// turns the depth to its own -1 to 1 in its shader.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "autolink_portal.h"
#include "autolink_views.h"

namespace host
{
	// One corner as a renderer is given it: the place relative to the scene's origin, and the record's ID as the colour 0xFF000000 | (number + 1) (blue in the first byte)
	struct AutoLinkCorner
	{
		float x, y, z;
		uint32_t colour;
	};

	static_assert(sizeof(AutoLinkCorner) == 16, "a corner is 16 bytes on every card");

	// The scene's triangles, held for filling a card's buffer again, and the numbers a picture's camera is worked out from
	struct AutoLinkHeld
	{
		std::vector<AutoLinkCorner> corners;   // the triangles, three corners each
		std::vector<size_t> firstOf;           // record n's triangles: [firstOf[n], firstOf[n + 1])
		double origin[3] = { 0, 0, 0 };        // the corners are held relative to it, so a float keeps a unit's precision

		// The records' polygons made triangles: record n drawn in n + 1 (FUN_004c6380), each polygon a fan of its corners, a bad point number leaving its polygon out (counted
		// in *leftOut when it is given). False, with *why, for more than kAutoLinkMostRecords records or more than 4 million triangles; nothing is held then.
		bool Build(std::vector<PortalModule> const &records, size_t *leftOut, std::string *why);

		void Clear();
	};

	// The picture's camera (AP-1..AP-6) and lens for this view, record n drawn when shown[n] (the far plane is the farthest corner drawn): both 4 x 4, m[row][column],
	// as Direct3D 9 takes them
	void AutoLink_PictureMatrices(AutoLinkView const &view, AutoLinkHeld const &held, std::vector<uint8_t> const &shown, float camera[4][4], float lens[4][4]);
}
