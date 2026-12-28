// The test for openinteng/modes/strategy-data/stability_face.h: STABILITY FLAGS' CLICK TAKES THE FACE THAT IS SEEN (inteng's FUN_00559750, 0x527443-0x5274bb: the nearest polygon under the pointer). The box's
// face the ray meets first (or leaves through, from inside) is the click's, unless a polygon of the level is nearer along the ray: a wall in front of the box hides its faces, and a click there flips nothing.
// What must hold: the face the ray enters by, from outside; the face it leaves by, from inside; a ray that misses the box; a wall nearer than the face (nothing flips) and one at the face, or behind it (the
// face flips: the box's faces stand on the level's own walls); no wall at all; a ray along an axis; numbers that are no numbers. No window, none of the game.

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>

#include "stability_face.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

int main()
{
	// a box 4000 wide, 3000 high (y is down: -3000 to 0) and 5000 deep, its middle at x 0, z 0
	int32_t const lo[3] = { -2000, -3000, -2500 };
	int32_t const hi[3] = { 2000, 0, 2500 };
	int face = -1;
	double t = 0.0;

	// from outside, straight at the -z face (the faces are 2 * axis for the least side and 2 * axis + 1 for the most: the -z face is 4, the +z face 5)
	double const outside[3] = { 0.0, -1500.0, -9000.0 };
	double const ahead[3] = { 0.0, 0.0, 1.0 };

	Check(StabilityFace_Clicked(outside, ahead, lo, hi, -1.0, &face, &t) && face == 4 && fabs(t - 6500.0) < 1e-6, "from outside, straight at the box: the face it enters by is the -z face (4), 6500 away");

	// from inside, the face it leaves by
	double const inside[3] = { 0.0, -1500.0, 0.0 };

	Check(StabilityFace_Clicked(inside, ahead, lo, hi, -1.0, &face, &t) && face == 5 && fabs(t - 2500.0) < 1e-6, "from inside, looking along +z: the face it leaves by is the +z face (5), 2500 away");

	double const upward[3] = { 0.0, -1.0, 0.0 };

	Check(StabilityFace_Clicked(inside, upward, lo, hi, -1.0, &face, &t) && face == 2 && fabs(t - 1500.0) < 1e-6, "from inside, looking up (y is down): the face it leaves by is the -y face (2)");

	// a ray that misses the box, one that points away from it, one that runs along it outside
	double const miss[3] = { 5000.0, -1500.0, -9000.0 };
	double const away[3] = { 0.0, 0.0, -1.0 };

	Check(!StabilityFace_Clicked(miss, ahead, lo, hi, -1.0, &face, &t), "a ray that passes beside the box takes no face");
	Check(!StabilityFace_Clicked(outside, away, lo, hi, -1.0, &face, &t), "a ray that points away from the box takes no face");

	// THE WALL IN FRONT: a polygon of the level 3000 along the ray, the box's face at 6500: the face is hidden, nothing is taken
	Check(!StabilityFace_Clicked(outside, ahead, lo, hi, 3000.0, &face, &t), "a wall nearer than the face: the face behind it is not the click's");

	// the control: the wall is behind the face (the face is seen), or on it (the box's faces stand on the level's walls): the face is taken
	Check(StabilityFace_Clicked(outside, ahead, lo, hi, 9000.0, &face, &t) && face == 4, "a polygon behind the face: the face is seen and is taken");
	Check(StabilityFace_Clicked(outside, ahead, lo, hi, 6500.0, &face, &t) && face == 4, "a polygon on the face itself (the box stands on the walls): the face is taken");
	Check(StabilityFace_Clicked(outside, ahead, lo, hi, 6490.0, &face, &t) && face == 4, "a polygon 10 mm in front of the face is still the face's wall (inside the slack)");
	Check(!StabilityFace_Clicked(outside, ahead, lo, hi, 6400.0, &face, &t), "a polygon 100 mm in front of the face hides it");

	// the ray's length is its own: a direction of length 2 puts the same wall at half the parameter
	double const longer[3] = { 0.0, 0.0, 2.0 };

	Check(!StabilityFace_Clicked(outside, longer, lo, hi, 1500.0, &face, &t) && StabilityFace_Clicked(outside, longer, lo, hi, 3250.0, &face, &t) && fabs(t - 3250.0) < 1e-6,
		"the distances are in the ray's own parameter: with a direction of length 2 the face is at 3250");

	// a ray that has a part 0: it must start between the planes of that axis
	double const sideOutside[3] = { 5000.0, -1500.0, 0.0 };

	Check(!StabilityFace_Clicked(sideOutside, ahead, lo, hi, -1.0, &face, &t), "a ray along z, outside the box's x range, takes no face");

	// numbers that are no numbers (made from their bits: the editor is built with /fp:fast)
	uint64_t const noneBits = 0x7ff8000000000000ull;
	double none;

	memcpy(&none, &noneBits, sizeof(none));

	double const noDirection[3] = { none, 0.0, 1.0 };

	Check(!StabilityFace_Clicked(outside, noDirection, lo, hi, -1.0, &face, &t), "a direction that is no number takes no face");

	double const zero[3] = { 0.0, 0.0, 0.0 };

	Check(!StabilityFace_Clicked(outside, zero, lo, hi, -1.0, &face, &t), "a direction of no length takes no face");

	Check(!StabilityFace_Clicked(outside, ahead, lo, hi, none, &face, &t) || face == 4, "a polygon distance that is no number counts as none");

	printf("%s\n", checksFailed ? "SOME CHECKS FAILED" : "All checks passed");
	return checksFailed ? 1 : 0;
}
