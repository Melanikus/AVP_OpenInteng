// find_rules.h: THE TWO RULES OF TEXTURE MAP'S FIND (Misc > Find: Untextured polys, Find: the current texture, Find: Invalid PSX UV coords, each with its "and select" form).
// Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no game header.
//
// WHAT inteng DOES (read in its three Find functions, FUN_00561970 0x561ad1, FUN_00561e00 0x561ff2, FUN_00562770 0x56293e, and the shape tests before them):
//   1. A POLYGON GOES ON THE FOUND LIST ONCE FOR A MERGED PAIR: the compare is "its partner is none, or its partner's number is lower than its own", so of a pair the
//      SECOND (the higher number) is listed and the first is not. G steps through the list: one stop for each quad, not two. The "and select" forms select every polygon that
//      passes, both of a pair: the select sits outside that compare.
//   2. A SHAPE THAT IS IMPORTED (it has a SHPEXTFL chunk) IS LOOKED INTO ONLY BY THE CURRENT TEXTURE'S FIND, and only while Show Imported Shapes is on. The Untextured and
//      Invalid PSX UV finds (and the step that brings every polygon onto its picture before the second) always pass such a shape over.
#pragma once

#include <stdint.h>

#include <vector>

namespace host
{
	// The three Finds, as Texture Map numbers them
	int32_t const kFindUntextured = 0;
	int32_t const kFindCurrentTexture = 1;
	int32_t const kFindInvalidUv = 2;

	// Whether a polygon that passes a Find is put on the found list: it has no partner, or its partner's number is lower than its own. merge is the shape's merge numbers (the
	// partner of each polygon, -1 none; empty for a shape with no pairing). A number that names no polygon of the shape is no partner.
	// (MergePartnerOf turns a partner number past the shape's polygons into -1, so such a polygon IS listed, where inteng's compare - partner is -1 or lower than the polygon - would not list it: the safer reading of broken numbers.)
	bool FindListsPolygon(std::vector<int32_t> const &merge, int32_t polygon);

	// Whether a Find (one of the three numbers above) looks into a shape: always when the shape has no SHPEXTFL chunk; with one, only the current texture's Find, and only with
	// Show Imported Shapes on. A number that is none of the three never looks into an imported shape.
	bool FindLooksIntoShape(int32_t kind, bool shapeHasExternalFile, bool showImported);
}
