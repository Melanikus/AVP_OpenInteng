// texture_multi_copy.h: the parts of the Texture Map's Copy Texturing > From Multiple / To Multiple that need no open level: the polygons' places in the world as the P copy
// reads them, and the frame the P copy builds at a pair of reference polygons (FUN_005789c0). They live here, apart from texture_map_screen.cpp, so a unit test can run them alone.
// Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "uv_project.h"

namespace host
{
	struct TextureMultiGeometry
	{
		std::vector<std::vector<model::Fix3>> corners;   // each polygon's corners in inteng's unit, in the order of the pass
		std::vector<model::Fix3> normals;
	};

	// FUN_005789c0: the frame at a reference pair: the normal of the first, the direction between the two middles (cross products), and the distance between the middles
	struct TextureMultiFrame
	{
		double axis[3][3];   // normal, across, along (unit vectors)
		double length;
		model::Fix3 centre;
	};

	// The frame at the reference pair (first, second): places in g's lists. False, with nothing read, when either is not a place of the lists (from 0 up to below the size of its list, in both of g's lists) or its polygon has no corners.
	bool TextureMultiFrameOf(TextureMultiGeometry const &g, int first, int second, TextureMultiFrame *frame);

	// The two reference polygons of ONE patch are places of its list of listSize polygons (each from 0 up to below listSize) and two different ones.
	bool TextureMultiPatchRefsAreSound(size_t listSize, int first, int second);

	// All four references (from 1, from 2, to 1, to 2) are places of their lists: the first two of the first list (fromSize polygons), the last two of the second (toSize).
	bool TextureMultiRefsAreSound(size_t fromSize, size_t toSize, int const refs[4]);
}
