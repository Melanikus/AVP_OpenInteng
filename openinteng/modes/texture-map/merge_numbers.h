// merge_numbers.h: the rule for the merge numbers of a shape (its SHPMRGDT: for each polygon, its partner's number, or -1 for none). Written 2026-12-26 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no game header.
//
// THE RULE: a partner number names a polygon of the shape, or none. The numbers are sound when there is one for each polygon, each is -1 or the number of a polygon of the shape,
// no polygon is its own partner, and the pairing goes both ways (the partner of a polygon's partner is the polygon). The game's loader judges the same four things and a
// few more that need the polygons' corners (chunk_shape.cpp merge_data_is_valid); the corner test is the loader's alone, not repeated here. Numbers that are not sound are
// not used: the shape is shown as unpaired.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

namespace host
{
	// Whether the numbers are sound for a shape of this many polygons
	bool MergeNumbersAreSound(std::vector<int32_t> const &numbers, size_t polygonCount);

	// The partner of this polygon: its number when it names a polygon of the shape, else -1 (no polygon asked about, none past the end, or a partner that names none)
	int32_t MergePartnerOf(std::vector<int32_t> const &numbers, int32_t polygon);
}
