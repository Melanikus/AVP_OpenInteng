// window_turn.h: the turn of the texture window's nodes about a middle, as inteng does it (FUN_00556ce0 and FUN_00556a90). Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code". Pure: no editor state; tests/host_window_turn_test.cpp runs it.
//
// The window's rows Rotate Nodes 90, 180, 270 about the Node Centre (0x16, 0x17, 0x18) and about the Texture Centre (0x19, 0x1a, 0x1b) turn the window's NODES, in the window's own screen
// places, not the selected polygons by the polygon screen's turn. The middle is the mean of the nodes (Node Centre) or the middle of the rectangle the picture shows in (Texture Centre);
// the nodes are turned by sine and cosine about it, an angle more than 0 taking a node on the right of the middle to below it (clockwise on the screen), made whole numbers by truncating
// toward zero, and held inside the rectangle: x from its left to its right less 1, y from its top to its bottom less 1. 180 is one turn.
#pragma once

#include <stdint.h>

#include <vector>

#include "texture_window.h"

namespace host
{
	// A node's place on the screen (state +0xac)
	struct WindowNode
	{
		int32_t x;
		int32_t y;
	};

	// The rectangle the nodes are held in and the Texture Centre's middle is of: state +0x18 (left), +0x1c (top), +0x20 (right), +0x24 (bottom), screen places
	struct WindowTurnRect
	{
		int32_t left;
		int32_t top;
		int32_t right;
		int32_t bottom;
	};

	// FUN_00556ce0(degrees, aboutRectMiddle) with FUN_00556a90: every node turned by `degrees` about the mean of the nodes, or (aboutRectMiddle) about the middle of `rect`; each result truncated
	// toward zero and held in `rect`. The maths is done as the game's float code does it (a float for each place, the sine and cosine as floats); the game's x87 keeps more bits between
	// steps, so a place that falls on a whole number can differ by one in the cases where the sine or cosine of the angle is not exact
	void WindowTurnNodes(std::vector<WindowNode> *nodes, int32_t degrees, bool aboutRectMiddle, WindowTurnRect const &rect);

	// The window's whole chain on the nodes' TEXEL places (what the window keeps for the polygons): each made a screen place (FUN_005567b0: trunc((texel - view left) x scale) + the window's left),
	// turned by WindowTurnNodes with the rectangle the area has on the screen (state +0x18 .. +0x24, areaSL .. areaSB), and made a texel place again (FUN_00556710: trunc((place - the window's left)
	// / scale) + view left)
	void WindowTurnTexels(std::vector<WindowNode> *texels, int32_t degrees, bool aboutRectMiddle, model::TextureWindowState const &state);
}
