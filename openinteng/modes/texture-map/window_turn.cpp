// window_turn.cpp: see window_turn.h. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "window_turn.h"

#include <math.h>
#include <string.h>

namespace host
{
	void WindowTurnNodes(std::vector<WindowNode> *nodes, int32_t degrees, bool aboutRectMiddle, WindowTurnRect const &rect)
	{
		if (!nodes || nodes->empty())
		{
			return;
		}

		// 0x556d09: each node's whole places made floats, summed, and the sum divided by the node count: the mean (the middle, +0xbc and +0xc0)
		float middleX = 0.0f, middleY = 0.0f;

		for (WindowNode const &node : *nodes)
		{
			middleX += (float)node.x;
			middleY += (float)node.y;
		}

		middleX /= (float)nodes->size();
		middleY /= (float)nodes->size();

		// 0x556d7a: with the second argument the middle is the rectangle's: (right + left) x 0.5 and (bottom + top) x 0.5
		if (aboutRectMiddle)
		{
			middleX = ((float)rect.right + (float)rect.left) * 0.5f;
			middleY = ((float)rect.bottom + (float)rect.top) * 0.5f;
		}

		// 0x556db8: the angle in radians, degrees x 3.1415927 x 0.0055555557 (one over 180), then the cosine and the sine as floats (FUN_00556a90, 0x556aa7)
		float const angle = (float)((double)degrees * 3.1415927 * 0.0055555557);
		float const cosine = (float)cos((double)angle);
		float const sine = (float)sin((double)angle);

		for (WindowNode &node : *nodes)
		{
			float const dx = (float)node.x - middleX;
			float const dy = (float)node.y - middleY;
			float const x = (dx * cosine + middleX) - dy * sine;
			float const y = dy * cosine + dx * sine + middleY;

			// 0x556b18: __ftol, truncating toward zero (model::WindowFtol: a number past the whole numbers holds at the end, a none is the lowest: never an undefined cast); then held inside the
			// rectangle: the smaller of it and right - 1, the larger of that and left, and the same for y
			int32_t placeX = model::WindowFtol((double)x);
			int32_t placeY = model::WindowFtol((double)y);

			placeX = placeX < rect.right - 1 ? placeX : rect.right - 1;
			placeX = placeX > rect.left ? placeX : rect.left;
			placeY = placeY < rect.bottom - 1 ? placeY : rect.bottom - 1;
			placeY = placeY > rect.top ? placeY : rect.top;
			node.x = placeX;
			node.y = placeY;
		}
	}

	void WindowTurnTexels(std::vector<WindowNode> *texels, int32_t degrees, bool aboutRectMiddle, model::TextureWindowState const &state)
	{
		if (!texels)
		{
			return;
		}

		// a scale that is not a number above 0 (a none or an infinite number are told by their bits: the compiler promises nothing about them) turns nothing: the nodes stay as they are
		uint64_t scaleBits = 0;

		memcpy(&scaleBits, &state.scaleF, sizeof(scaleBits));

		if ((scaleBits & 0x7ff0000000000000ull) == 0x7ff0000000000000ull || !(state.scaleF > 0.0))
		{
			return;
		}

		std::vector<WindowNode> places;

		for (WindowNode const &texel : *texels)
		{
			places.push_back({ model::WindowScreenX(state, (double)texel.x), model::WindowScreenY(state, (double)texel.y) });
		}

		WindowTurnRect const rect = { state.areaSL, state.areaST, state.areaSR, state.areaSB };

		WindowTurnNodes(&places, degrees, aboutRectMiddle, rect);

		for (size_t i = 0; i < places.size() && i < texels->size(); i++)
		{
			(*texels)[i] = { model::WindowTexelX(state, places[i].x), model::WindowTexelY(state, places[i].y) };
		}
	}
}
