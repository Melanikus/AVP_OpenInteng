// The test for host::TextureMultiFrameOf (openinteng/modes/texture-map/texture_multi_copy.cpp): the frame the Texture Map's P copy builds at a pair of reference polygons.
// Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT CHECKS: a pair of polygons that are places of the lists gives a frame (the first's normal, the direction between the two middles, their distance: the positive control);
// references that are not places of the lists (-1, one past the end, far past it, empty lists, a polygon with no corners) give no frame; the test of one patch's two references and of all
// four (each from 0 up to below its list's size, the two of a patch different). The test is built with the standard library's
// hardened checks, so a read past the end of a list ends the program and the test fails.

#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "texture_multi_copy.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// two unit squares in the plane z = 0, the second three units along x, both with the normal along z (inteng's unit is 65536 to one)
static host::TextureMultiGeometry TwoSquares()
{
	host::TextureMultiGeometry g;
	int32_t const one = 65536;

	for (int square = 0; square < 2; square++)
	{
		int32_t const x = square * 3 * one;

		g.corners.push_back({ { x, 0, 0 }, { x + one, 0, 0 }, { x + one, one, 0 }, { x, one, 0 } });
		g.normals.push_back({ 0, 0, one });
	}

	return g;
}

int main()
{
	setvbuf(stdout, nullptr, _IONBF, 0);   // each line shows at once: a row that ends the program must not take the earlier lines with it

	host::TextureMultiGeometry const g = TwoSquares();
	host::TextureMultiFrame frame;

	printf("the frame at a pair of reference polygons\n");
	Check(host::TextureMultiFrameOf(g, 0, 1, &frame), "polygons 0 and 1 of two give a frame");
	Check(frame.length == 3.0 * 65536.0, "its length is the distance between the two middles");
	Check(frame.axis[0][2] == 1.0, "its first axis is the first polygon's normal");

	printf("a reference that is not a place of the lists gives no frame\n");
	Check(!host::TextureMultiFrameOf(g, -1, 1, &frame), "the first is -1");
	Check(!host::TextureMultiFrameOf(g, 0, -1, &frame), "the second is -1");
	Check(!host::TextureMultiFrameOf(g, 2, 1, &frame), "the first is one past the end");
	Check(!host::TextureMultiFrameOf(g, 0, 2, &frame), "the second is one past the end");
	Check(!host::TextureMultiFrameOf(g, 1000000, 0, &frame), "the first is far past the end");
	Check(!host::TextureMultiFrameOf(host::TextureMultiGeometry(), 0, 1, &frame), "both lists are empty");

	Check(!host::TextureMultiFrameOf(g, INT32_MIN, 1, &frame), "the first is the most negative number");
	Check(!host::TextureMultiFrameOf(g, 0, INT32_MIN, &frame), "the second is the most negative number");
	Check(!host::TextureMultiFrameOf(g, INT32_MAX, 0, &frame), "the first is the largest number");
	Check(!host::TextureMultiFrameOf(g, 0, INT32_MAX, &frame), "the second is the largest number");

	host::TextureMultiGeometry noNormals = g;
	noNormals.normals.clear();
	Check(!host::TextureMultiFrameOf(noNormals, 0, 1, &frame), "the corners have no normals");

	host::TextureMultiGeometry noCorners = g;
	noCorners.corners[0].clear();
	Check(!host::TextureMultiFrameOf(noCorners, 0, 1, &frame), "a polygon with no corners");

	printf("one patch's two reference polygons\n");
	Check(host::TextureMultiPatchRefsAreSound(3, 0, 2), "0 and 2 of three are places");
	Check(!host::TextureMultiPatchRefsAreSound(3, -1, 2), "the first is -1");
	Check(!host::TextureMultiPatchRefsAreSound(3, 0, -1), "the second is -1");
	Check(!host::TextureMultiPatchRefsAreSound(3, 3, 0), "the first is one past the end");
	Check(!host::TextureMultiPatchRefsAreSound(3, 0, 3), "the second is one past the end");
	Check(!host::TextureMultiPatchRefsAreSound(3, 1, 1), "the two are one polygon");
	Check(!host::TextureMultiPatchRefsAreSound(0, 0, 0), "an empty list has no places");
	Check(!host::TextureMultiPatchRefsAreSound(3, INT32_MIN, 0), "the first is the most negative number");
	Check(!host::TextureMultiPatchRefsAreSound(3, 0, INT32_MIN), "the second is the most negative number");
	Check(!host::TextureMultiPatchRefsAreSound(3, INT32_MAX, 0), "the first is the largest number");
	Check(!host::TextureMultiPatchRefsAreSound(3, 0, INT32_MAX), "the second is the largest number");

	printf("all four references\n");
	int const sound[4] = { 0, 1, 2, 4 };
	int const none[4] = { -1, -1, -1, -1 };
	int const secondOnly[4] = { 0, 1, -1, -1 };
	int const pastTo[4] = { 0, 1, 2, 5 };
	int const sameFrom[4] = { 1, 1, 2, 4 };
	Check(host::TextureMultiRefsAreSound(2, 5, sound), "two places of each list: sound");
	Check(!host::TextureMultiRefsAreSound(2, 5, none), "four -1");
	Check(!host::TextureMultiRefsAreSound(2, 5, secondOnly), "the first patch's two are set, the second's are -1");
	Check(!host::TextureMultiRefsAreSound(2, 5, pastTo), "the last is one past the second list");
	Check(!host::TextureMultiRefsAreSound(2, 5, sameFrom), "the first patch's two are one polygon");
	Check(!host::TextureMultiRefsAreSound(2, 4, sound), "the second list is one short of the last");
	Check(!host::TextureMultiRefsAreSound(0, 0, sound), "both lists empty");

	for (int slot = 0; slot < 4; slot++)
	{
		int low[4] = { 0, 1, 2, 4 };
		int high[4] = { 0, 1, 2, 4 };

		low[slot] = INT32_MIN;
		high[slot] = INT32_MAX;
		Check(!host::TextureMultiRefsAreSound(2, 5, low), "reference " + std::to_string(slot) + " is the most negative number");
		Check(!host::TextureMultiRefsAreSound(2, 5, high), "reference " + std::to_string(slot) + " is the largest number");
	}

	printf("%s\n", checksFailed ? "SOME CHECKS FAILED" : "All checks passed");
	return checksFailed ? 1 : 0;
}
