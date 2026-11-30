// avpx_rain_roofrule.h: WHERE AvPx's RAIN FALLS in a ticked module, the rule only (no game state), so the editor previews exactly what AvPx does (the owner, 2026-11-29,
// through Bishop: "AvPx works it out at load, and Open Inteng previews with the same rule"). Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng, as AvPx's own
// 3dc/avp/avpx_rain_roofs.cpp AvPxRoofs_Make (drake-roofmap b98ddbc4) has it, line for line: a COPY until AvPx's file is in the editor's avpx pin, and then this one goes
// and the editor calls AvPx's. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE RULE (AvPx's). The module's x, z is cut into square cells (kRainRoofCell, 1 m; bigger, twice as wide each time, past kRainRoofMostCells). At each cell's middle a
// line is dropped straight down from the module's top (its smallest y: y grows downwards) against the level's polygons, in the world's numbers, as the alien ways list
// them (each with how much it faces up). The FIRST polygon it meets is where a drop over that cell stops:
//   - facing up (the ground, a roof's top): the drop dies on it, and the cell is OPEN when at least kRainRoofLeastFall lies between the top and it;
//   - facing down (a ceiling, a roof's underside): the cell is under a roof: COVERED, no drop is born over it;
//   - nothing: the module's bottom; open.
// A wall (the alien ways' wall kind) stops nothing. Every sum is in 64 bits or doubles, and a stop is held inside the box.
#pragma once

#include <stdint.h>

#include <vector>

struct AlienWaysPolygon;   // avpx/3dc/avp/alien_ways_map.h

namespace host
{
	int32_t const kRainRoofCell = 1000;               // a cell's side, in world units: 1 m (AvPx's kAvPxRoofCell)
	long long const kRainRoofMostCells = 1 << 18;     // one module's cells; past this its cells grow (AvPx's kAvPxRoofMostCells)
	int32_t const kRainRoofLeastFall = 1000;          // an open cell's stop is at least this far below the top (AvPx's kAvPxRoofLeastFall)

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
