// See window_ring.h. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "window_ring.h"

#include <utility>

namespace host
{
	namespace
	{
		size_t const kHeader = 9;   // the texture, the area's four numbers and the view's four

		// The state as a record's numbers, and back: [texture, area x4, view x4, nodes...]
		void Pack(WindowState const &state, int32_t *out)
		{
			out[0] = state.texture;

			for (int i = 0; i < 4; i++)
			{
				out[1 + i] = state.area[i];
				out[5 + i] = state.view[i];
			}

			for (size_t i = 0; i < state.nodes.size(); i++)
			{
				out[kHeader + i] = state.nodes[i];
			}
		}

		// Swaps the record's numbers with the state
		void SwapWith(WindowState *state, int32_t *record)
		{
			std::swap(state->texture, record[0]);

			for (int i = 0; i < 4; i++)
			{
				std::swap(state->area[i], record[1 + i]);
				std::swap(state->view[i], record[5 + i]);
			}

			for (size_t i = 0; i < state->nodes.size(); i++)
			{
				std::swap(state->nodes[i], record[kHeader + i]);
			}
		}
	}

	bool WindowRing::Start(size_t nodeCount)
	{
		// the stride is 9 + 2 n; a count far past the room (no record fits) gets a stride that is simply too big, taken without arithmetic that could wrap
		size_t const newStride = nodeCount > (size_t)kNumbers ? (size_t)kNumbers + 1 : kHeader + nodeCount * 2;

		if (newStride == stride)
		{
			return false;   // the same stride: the ring is as it was (FUN_0055ff60 tests it)
		}

		stride = newStride;
		room = ((size_t)kNumbers / stride) * stride;
		position = 0;
		oldest = 0;
		back = 0;
		numbers.assign(room, 0);
		return true;
	}

	bool WindowRing::Record(WindowState const &now)
	{
		if (room == 0 || now.nodes.size() + kHeader != stride)
		{
			return false;
		}

		back = 0;
		Pack(now, &numbers[position]);
		position = (position + stride) % room;

		if (position == oldest)
		{
			oldest = (oldest + stride) % room;   // the oldest record is lost
		}

		return true;
	}

	bool WindowRing::StepBack(WindowState *state)
	{
		if (!state || room == 0 || state->nodes.size() + kHeader != stride || position == oldest)
		{
			return false;
		}

		back++;
		position = position >= stride ? position - stride : room - stride;
		SwapWith(state, &numbers[position]);
		return true;
	}

	bool WindowRing::StepForward(WindowState *state)
	{
		if (!state || room == 0 || state->nodes.size() + kHeader != stride || back == 0)
		{
			return false;
		}

		back--;
		SwapWith(state, &numbers[position]);
		position = (position + stride) % room;
		return true;
	}

	size_t WindowRing::Held() const
	{
		if (room == 0)
		{
			return 0;
		}

		return ((position + room - oldest) % room) / stride;
	}
}
