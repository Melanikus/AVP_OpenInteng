// avpx_rain_roofrule.h: WHERE AvPx's RAIN FALLS in a ticked module, the rule only (no game state), so the editor previews exactly what AvPx does (the owner, 2026-11-29,
// through Bishop: "AvPx works it out at load, and Open Inteng previews with the same rule"). Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng, as AvPx beta.3's
// own 3dc/avp/avpx_rain_roofs.cpp AvPxRoofs_Make has it (drake-roofs-proper b09b8674, its proper code; Vasquez's SHOULD on ccb5193d, which copied the proof's b98ddbc4),
// line for line, with its every-module cap (kRainRoofMostCellsAll, AvPxRoofs_MakeAll's): a COPY until AvPx's file is in the editor's avpx pin, and then this one goes
// and the editor calls AvPx's. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE RULE (AvPx's). The module's x, z is cut into square cells (kRainRoofCell, 1 m; bigger, twice as wide each time, past kRainRoofMostCells). At each cell's middle a
// line is dropped straight down from the module's top (its smallest y: y grows downwards) against the level's polygons, in the world's numbers, as the alien ways list
// them (each with how much it faces up). The FIRST polygon it meets is where a drop over that cell stops:
//   - facing up (the ground, a roof's top): the drop dies on it, and the cell is OPEN when at least kRainRoofLeastFall lies between the top and it;
//   - facing down (a ceiling, a roof's underside): the cell is under a roof: COVERED, no drop is born over it;
//   - nothing: the module's bottom; open.
// A wall (the alien ways' wall kind) stops nothing. Two faces at one height (a slab's top and bottom) are taken as the one facing up, whichever the list gives first.
// HOSTILE NUMBERS (Tao 3), as AvPx holds them: a polygon of fewer than 3 or more than 8 corners is passed over; a box past +-2^24 (kRainRoofFarthest), with no width,
// depth or height, or a cell of no size, makes no map; every sum is in 64 bits or doubles, and a stop is held inside the box.
#pragma once

#include <stdint.h>

#include <vector>

struct AlienWaysPolygon;   // avpx/3dc/avp/alien_ways_map.h

namespace host
{
	int32_t const kRainRoofCell = 1000;               // a cell's side, in world units: 1 m (AvPx's kAvPxRoofCell)
	long long const kRainRoofMostCells = 1 << 18;     // one module's cells; past this its cells grow (AvPx's kAvPxRoofMostCells)
	int32_t const kRainRoofLeastFall = 1000;          // an open cell's stop is at least this far below the top (AvPx's kAvPxRoofLeastFall)
	int32_t const kRainRoofFarthest = 1 << 24;        // the farthest a box's number may be from the world's middle (AvPx's kAvPxRoofFarthest)
	long long const kRainRoofMostCellsAll = 1 << 22;  // every module's cells together: past this, a module keeps the box rule (AvPx's kAvPxRoofMostCellsAll)

	// One module's roof map, as AvPx's AvPxRoofMap. cellsX == 0: none (no box)
	struct RainRoofMap
	{
		int32_t cell = kRainRoofCell;
		int32_t cellsX = 0, cellsZ = 0;
		std::vector<int32_t> stop;   // for each cell (z * cellsX + x): the y a drop over it dies at
		std::vector<bool> open;      // for each cell: whether a drop may be born over it
	};

	// The roof map of one box (x, y, z min, then x, y, z max; y growing downwards) from polygons in the world's numbers
	void RainRoofs_Make(std::vector<AlienWaysPolygon> const &polygons, int32_t const box[6], int32_t cell, RainRoofMap *out);
}
