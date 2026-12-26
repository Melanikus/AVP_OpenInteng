// texture_multi_copy.cpp: see texture_multi_copy.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "texture_multi_copy.h"

#include <math.h>

namespace host
{
	static model::Fix3 TextureMultiCentre(std::vector<model::Fix3> const &corners)
	{
		int64_t x = 0, y = 0, z = 0;
	
		for (model::Fix3 const &c : corners)
		{
			x += c.x;
			y += c.y;
			z += c.z;
		}
	
		int64_t const n = (int64_t)corners.size();
	
		return model::Fix3{ (int32_t)(x / n), (int32_t)(y / n), (int32_t)(z / n) };
	}

	bool TextureMultiPatchRefsAreSound(size_t listSize, int first, int second)
	{
		return first >= 0 && second >= 0 && (size_t)first < listSize && (size_t)second < listSize && first != second;
	}

	bool TextureMultiRefsAreSound(size_t fromSize, size_t toSize, int const refs[4])
	{
		return TextureMultiPatchRefsAreSound(fromSize, refs[0], refs[1]) && TextureMultiPatchRefsAreSound(toSize, refs[2], refs[3]);
	}

	bool TextureMultiFrameOf(TextureMultiGeometry const &g, int first, int second, TextureMultiFrame *frame)
	{
		// both places must be in both of g's lists, and each polygon must have corners (the middle divides by their count)
		if (first < 0 || second < 0 || (size_t)first >= g.corners.size() || (size_t)second >= g.corners.size() || (size_t)first >= g.normals.size() || (size_t)second >= g.normals.size() || g.corners[(size_t)first].empty() || g.corners[(size_t)second].empty())
		{
			return false;
		}

		model::Fix3 const c1 = TextureMultiCentre(g.corners[(size_t)first]), c2 = TextureMultiCentre(g.corners[(size_t)second]);
		model::Fix3 direction = { c2.x - c1.x, c2.y - c1.y, c2.z - c1.z };
		double const length = sqrt((double)direction.x * direction.x + (double)direction.y * direction.y + (double)direction.z * direction.z);
		model::Fix3 normal = g.normals[(size_t)first];
	
		frame->centre = c1;
		frame->length = length;
	
		if (!(length > 0.0) || !model::FixedNormalise(&direction) || !model::FixedNormalise(&normal))
		{
			return false;
		}
	
		model::Fix3 across = model::FixedCross(direction, normal);
	
		if (!model::FixedNormalise(&across))
		{
			return false;
		}
	
		model::Fix3 along = model::FixedCross(normal, across);
	
		if (!model::FixedNormalise(&along))
		{
			return false;
		}
	
		model::Fix3 const rows[3] = { normal, across, along };
	
		for (int r = 0; r < 3; r++)
		{
			frame->axis[r][0] = rows[r].x / 65536.0;
			frame->axis[r][1] = rows[r].y / 65536.0;
			frame->axis[r][2] = rows[r].z / 65536.0;
		}
	
		return true;
	}
}
