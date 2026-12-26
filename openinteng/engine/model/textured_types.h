// textured_types.h: WHICH POLYGON TYPES ARE TEXTURED, in one place. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// A polygon's type is the first number of its 36 bytes in SHPPOLYS. The game calls eight of them textured (avpx chunk_type.cpp, is_textured): only
// for these does it read a picture number and a list of texture coordinates from the polygon's colour word. The numbers are the game's own
// (shape.h's ShapeItems): I_2dTexturedPolygon 5, I_Gouraud2dTexturedPolygon 6, I_3dTexturedPolygon 7, I_ZB_2dTexturedPolygon 21,
// I_ZB_Gouraud2dTexturedPolygon 22, I_ZB_3dTexturedPolygon 23, I_Gouraud3dTexturedPolygon 24, I_ZB_Gouraud3dTexturedPolygon 25.
//
// A header with no file of its own to build, so code that only walks bytes (picture_zero.cpp) can ask without taking the whole texture model.
#pragma once

#include <stdint.h>

namespace model
{
	inline bool TexturedType(int32_t engineType)
	{
		return (engineType >= 5 && engineType <= 7) || (engineType >= 21 && engineType <= 25);
	}
}
