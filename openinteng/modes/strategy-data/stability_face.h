// stability_face.h: WHICH FACE OF STABILITY FLAGS' BOX A CLICK TAKES. inteng's click takes the polygon that is nearest under the pointer (FUN_00559750, 0x527443-0x5274bb), so the face that is SEEN: a wall
// in front of the box hides the box's faces behind it, and a click there takes the wall, which is no face of the box and flips nothing. Here the box's face the ray meets first (the one it enters by from
// outside, the one it leaves by from inside) is the click's unless a polygon of the level is nearer along the ray than that face. The box's faces stand on the level's own walls (the box is the module's
// extents), so a polygon at the face, or a hair in front of it (kStabilityFaceSlack), is the face's own wall and the face is taken.
// Plain numbers, nothing of the editor: the test (tests/host_stability_face_test.cpp) runs it alone. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#pragma once

#include <math.h>
#include <stdint.h>

#include "real_numbers.h"   // IsRealNumber, by the bits: the editor is built with /fp:fast, where a number is never tested against itself

namespace host
{
	double const kStabilityFaceSlack = 20.0;   // (ours) mm: a polygon this near in front of a face is the face's own wall

	// The faces are numbered 2 * axis for the box's least side on that axis and 2 * axis + 1 for its most (x 0 and 1, y 2 and 3, z 4 and 5; y is down).
	// from and direction are the ray in the game's world units (direction of any length but 0); polygonT is the distance of the nearest polygon of the level along the same ray, in the same parameter
	// (the point is from + t * direction), or under 0 for none. *face and *t are the face and where the ray is at it. False for a ray that misses the box, points away from it, or is made of numbers
	// that are no numbers, and for a face that a polygon nearer than it hides.
	inline bool StabilityFace_Clicked(double const from[3], double const direction[3], int32_t const boxMin[3], int32_t const boxMax[3], double polygonT, int *face, double *t)
	{
		double tmin = -1.0e30, tmax = 1.0e30;
		int enterAxis = -1, exitAxis = -1;
		bool enterIsMin = true, exitIsMax = true;
		double lengthSquared = 0.0;

		for (int a = 0; a < 3; a++)
		{
			if (!IsRealNumber(from[a]) || !IsRealNumber(direction[a]))
			{
				return false;
			}

			lengthSquared += direction[a] * direction[a];
		}

		if (!(lengthSquared > 1.0e-12))
		{
			return false;
		}

		for (int a = 0; a < 3; a++)
		{
			double const d = direction[a], o = from[a], lo = (double)boxMin[a], hi = (double)boxMax[a];

			if (d == 0.0)
			{
				if (o < lo || o > hi)
				{
					return false;
				}

				continue;
			}

			double const t1 = (lo - o) / d, t2 = (hi - o) / d;
			double const nearT = t1 < t2 ? t1 : t2, farT = t1 < t2 ? t2 : t1;

			if (nearT > tmin)
			{
				tmin = nearT;
				enterAxis = a;
				enterIsMin = d > 0.0;
			}

			if (farT < tmax)
			{
				tmax = farT;
				exitAxis = a;
				exitIsMax = d > 0.0;
			}
		}

		if (tmin > tmax || tmax < 0.0 || exitAxis < 0)
		{
			return false;
		}

		bool const entering = tmin >= 0.0 && enterAxis >= 0;
		double const at = entering ? tmin : tmax;

		// a polygon nearer than the face by more than the slack hides it (a polygon that is no number, or under 0, is none)
		if (IsRealNumber(polygonT) && polygonT >= 0.0 && polygonT < at - kStabilityFaceSlack / sqrt(lengthSquared))
		{
			return false;
		}

		*face = entering ? 2 * enterAxis + (enterIsMin ? 0 : 1) : 2 * exitAxis + (exitIsMax ? 1 : 0);
		*t = at;
		return true;
	}
}
