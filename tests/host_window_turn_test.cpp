// The test for openinteng/modes/texture-map/window_turn.h, the turn of the texture window's nodes as inteng does it (TM-16: inteng's window turns the NODES about the middle of the area's
// rectangle, FUN_00556ce0(angle, 1); ours turned the selection by the polygon screen's turn, model::TurnA / TurnB, FUN_00570f40's cases 0x19 and 0x1b, which turns the other way). Written 2026-12-28 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no editor.
//
// WHAT THE WINDOW TURN GIVES is worked out apart from the code: the sine and cosine of the angle as floats, every product and sum as a float (and again with the steps kept in a double and only the
// result made a float; only the places where both ways agree are rows here: where the angle's sine or cosine is not exact, a place on a whole number can differ by one between the two).
// The rows hold the numbers inteng gives, whole, as read from the game's code (dump-full-4: FUN_00556ce0 and FUN_00556a90).

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "window_turn.h"

using namespace host;

static int checks = 0;
static int failed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failed += good ? 0 : 1;
}

static std::string Words(std::vector<WindowNode> const &nodes)
{
	std::string words;

	for (WindowNode const &node : nodes)
	{
		words += (words.empty() ? "" : " ") + std::string("(") + std::to_string(node.x) + "," + std::to_string(node.y) + ")";
	}

	return words;
}

static std::vector<WindowNode> Turned(std::vector<WindowNode> nodes, int32_t degrees, bool aboutRectMiddle, WindowTurnRect const &rect)
{
	WindowTurnNodes(&nodes, degrees, aboutRectMiddle, rect);
	return nodes;
}

static bool Same(std::vector<WindowNode> const &a, std::vector<WindowNode> const &b)
{
	if (a.size() != b.size())
	{
		return false;
	}

	for (size_t i = 0; i < a.size(); i++)
	{
		if (a[i].x != b[i].x || a[i].y != b[i].y)
		{
			return false;
		}
	}

	return true;
}

static void Expect(std::vector<WindowNode> const &got, std::vector<WindowNode> const &want, std::string const &what)
{
	Check(Same(got, want), what + ": " + Words(got) + (Same(got, want) ? "" : " (want " + Words(want) + ")"));
}

int main()
{
	WindowTurnRect const rect = { 0, 0, 256, 256 };
	std::vector<WindowNode> const quad = { { 10, 10 }, { 50, 10 }, { 50, 40 }, { 10, 40 } };
	std::vector<WindowNode> const edge = { { 0, 0 }, { 255, 0 }, { 255, 255 }, { 0, 255 } };
	std::vector<WindowNode> const mid = { { 100, 120 }, { 160, 120 }, { 160, 200 }, { 100, 200 } };

	puts("inteng's window turn, about the middle of the picture's rectangle (0, 0, 256, 256: the middle is 128, 128)");
	Expect(Turned(quad, 90, true, rect), { { 246, 10 }, { 246, 50 }, { 216, 50 }, { 216, 10 } }, "90: a node left of the middle goes above it, one above goes right: clockwise on the screen");
	Expect(Turned(quad, 180, true, rect), { { 245, 246 }, { 205, 246 }, { 205, 216 }, { 245, 216 } }, "180: one turn, each node across the middle (a whole number below where the sine is not exact: 245, not 246)");
	Expect(Turned(edge, 90, true, rect), { { 255, 0 }, { 255, 255 }, { 0, 255 }, { 1, 0 } }, "90 on the four corner places of the rectangle");
	Expect(Turned(mid, 90, true, rect), { { 136, 100 }, { 136, 160 }, { 56, 160 }, { 56, 100 } }, "90 on nodes near the middle");
	Expect(Turned(mid, 270, true, rect), { { 120, 156 }, { 120, 96 }, { 200, 96 }, { 200, 156 } }, "270: the other way, anticlockwise on the screen");

	puts("a node turned out of the rectangle is held in it (x from its left to its right less 1, y the same)");
	{
		WindowTurnRect const wide = { 0, 0, 100, 50 };
		std::vector<WindowNode> const one = { { 90, 25 }, { 10, 25 } };
		std::vector<WindowNode> const got = Turned(one, 90, true, wide);

		Check(got.size() == 2, "two nodes in, two out");
		Check(got.size() == 2 && got[0].y >= 0 && got[0].y <= 49 && got[1].y >= 0 && got[1].y <= 49, "every y is within 0 to 49 after the turn, in a rectangle 100 wide and 50 high: " + Words(got));
	}

	puts("about the middle of the nodes themselves (Node Centre)");
	Expect(Turned({ { 100, 100 }, { 120, 100 }, { 120, 140 }, { 100, 140 } }, 90, false, rect), { { 130, 110 }, { 130, 130 }, { 90, 130 }, { 90, 110 } },
		"90 about the mean of the four (110, 120): the nodes turn clockwise about their middle");

	// THE WINDOW'S WHOLE CHAIN on texel places: the window at the screen's place 40, 40 with the area 0, 0, 256, 256 all in view, at scale x1 and x2 (the area on the screen then 40, 40 to 40 + 256 x
	// scale). The numbers are worked out apart from the code (the same float and double ways agreeing; the rows left out are where they differ by one)
	for (int scale = 1; scale <= 2; scale++)
	{
		model::TextureWindowState state;

		state.areaL = 0; state.areaT = 0; state.areaR = 256; state.areaB = 256;
		state.viewL = 0; state.viewT = 0; state.viewR = 256; state.viewB = 256;
		state.winL = 40; state.winT = 40; state.winR = 40 + 256 * scale; state.winB = 40 + 256 * scale;
		state.areaSL = 40; state.areaST = 40; state.areaSR = 40 + 256 * scale; state.areaSB = 40 + 256 * scale;
		state.scaleN = scale;
		state.scaleF = (double)scale;

		std::string const at = std::string(" at scale x") + std::to_string(scale);
		std::vector<WindowNode> const nodes = { { 100, 100 }, { 120, 100 }, { 120, 140 }, { 100, 140 } };

		puts((std::string("Texture Centre (about the middle of the area on the screen), texel places") + at).c_str());

		auto turnedTexels = [&](std::vector<WindowNode> in, int32_t degrees, bool middle)
		{
			WindowTurnTexels(&in, degrees, middle, state);
			return in;
		};

		Expect(turnedTexels(quad, 90, true), { { 246, 10 }, { 246, 50 }, { 216, 50 }, { 216, 10 } }, std::string("90 turns the nodes clockwise about the area's middle") + at);
		Expect(turnedTexels(quad, 180, true), { { 246, 246 }, { 205, 246 }, { 205, 216 }, { 246, 216 } }, std::string("180") + at);

		if (scale == 1)
		{
			Expect(turnedTexels(quad, 270, true), { { 10, 246 }, { 10, 206 }, { 40, 206 }, { 40, 246 } }, std::string("270 turns them anticlockwise") + at);
		}

		puts((std::string("Node Centre (about the mean of the nodes), texel places") + at).c_str());
		Expect(turnedTexels(nodes, 90, false), { { 130, 110 }, { 130, 130 }, { 90, 130 }, { 90, 110 } }, std::string("90 turns the nodes clockwise about their own middle") + at);
		Expect(turnedTexels(nodes, 180, false), { { 120, 140 }, { 100, 140 }, { 100, 100 }, { 120, 100 } }, std::string("180") + at);
		Expect(turnedTexels(nodes, 270, false), { { 90, 130 }, { 90, 110 }, { 130, 110 }, { 130, 130 } }, std::string("270 turns them anticlockwise") + at);
	}

	puts("a hostile level's numbers: a node far past the whole numbers after the turn, and a none for the scale");
	{
		// the nodes of a level are whole numbers up to the ends of int32; 45 degrees about their middle takes a place to about 3e9, past int32: no undefined cast, and every place held in the rectangle
		std::vector<WindowNode> const far = { { INT32_MAX, INT32_MIN }, { INT32_MIN, INT32_MAX }, { INT32_MAX, INT32_MAX } };
		std::vector<WindowNode> const got = Turned(far, 45, false, rect);
		bool inside = got.size() == far.size();

		for (WindowNode const &node : got)
		{
			inside = inside && node.x >= rect.left && node.x <= rect.right - 1 && node.y >= rect.top && node.y <= rect.bottom - 1;
		}

		Check(inside, std::string("nodes at the ends of the whole numbers, turned 45: every place within 0 to 255: ") + Words(got));

		model::TextureWindowState state;
		double none = 0.0;
		uint64_t const noneBits = 0x7ff8000000000000ull;

		memcpy(&none, &noneBits, sizeof(none));
		state.areaSL = 0; state.areaST = 0; state.areaSR = 256; state.areaSB = 256;
		state.scaleF = none;

		std::vector<WindowNode> texels = { { 10, 10 }, { 50, 10 }, { 50, 40 }, { 10, 40 } };

		WindowTurnTexels(&texels, 90, true, state);
		Check(Same(texels, quad), std::string("a none for the scale: the nodes stay as they were: ") + Words(texels));

		state.scaleF = 0.0;
		WindowTurnTexels(&texels, 90, true, state);
		Check(Same(texels, quad), "a scale of 0: the nodes stay as they were");
	}

	printf("%d checks, %d failed\n", checks, failed);

	return failed == 0 ? 0 : 1;
}
