// panel_rows.h: ONE ROW PUT ON A PANEL'S LIST OF LINES, NEVER PAST ITS END (Frost's NIT 2 on acce9e99, Bishop's order 12-01: "A missing guard is zero
// chances", Tao 1). The flag page's rows (editor_panels.cpp: the flag viewed, "Flags for <name> :", a row for each flag, the rain and its wind) go into the
// panel's fixed array of lines (kPanelPassMostExtras); the page asked for room for 10 once, and its 10th row, the wind's, filled that room exactly, so the next
// row anyone adds would have been written past the array. Now each row asks for its own room: a row with none is left out and counted, so the page can say so.
// Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#pragma once

#include <stddef.h>

namespace host
{
	// Puts one at lines[*count] and counts it when *count is below most (the array's own size); else puts nothing, adds one to *leftOut and gives back false
	template <typename Line>
	bool PanelRows_Put(Line *lines, size_t *count, size_t most, Line const &one, size_t *leftOut)
	{
		if (*count >= most)
		{
			(*leftOut)++;   // no room: left out, and counted, so the page can say so
			return false;
		}

		lines[(*count)++] = one;
		return true;
	}
}
