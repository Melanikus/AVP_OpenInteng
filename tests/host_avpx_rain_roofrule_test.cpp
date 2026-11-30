// host_avpx_rain_roofrule_test: the editor's copy of AvPx's rain rule (src/host/avpx_rain_roofrule.h RainRoofs_Make) gives what AvPx beta.3's own rule gives
// (avpx 3dc/avp/avpx_rain_roofs.cpp, drake-roofs-proper b09b8674, whose tests/avpx_rain_roofs_test has these same worlds), so the preview stays AvPx's (Vasquez's
// SHOULD on ccb5193d, which copied the proof's rule). Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
//
// Every world is one module's box, 4 x 4 m and 5 m tall (x 0..4000, y -5000..0, z 0..4000; y grows downwards, so -5000 is its top), cut into 1 m cells; a cell's
// place is z * 4 + x.

#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "alien_ways_map.h"
#include "avpx_rain_roofrule.h"

using namespace host;

static int checksMade = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksMade++;

	if (!good)
	{
		checksFailed++;
	}
}

float const kFacesUp = 1.0f, kFacesDown = -1.0f;
int32_t const kBox[6] = { 0, -5000, 0, 4000, 0, 4000 };

static AlienWaysPolygon Flat(int x0, int z0, int x1, int z1, int y, float up)
{
	AlienWaysPolygon p;

	memset(&p, 0, sizeof(p));
	p.corners = 4;
	p.x[0] = x0; p.z[0] = z0;
	p.x[1] = x1; p.z[1] = z0;
	p.x[2] = x1; p.z[2] = z1;
	p.x[3] = x0; p.z[3] = z1;
	p.y[0] = p.y[1] = p.y[2] = p.y[3] = y;
	p.up = up;
	return p;
}

// Whether every cell whose x is below xSplit is (open, stop) = (leftOpen, leftStop), and every other one (rightOpen, rightStop)
static bool Halves(RainRoofMap const &map, int xSplit, bool leftOpen, int leftStop, bool rightOpen, int rightStop)
{
	if (map.cellsX != 4 || map.cellsZ != 4 || map.stop.size() != 16 || map.open.size() != 16)
	{
		return false;
	}

	for (int k = 0; k < 16; k++)
	{
		bool const left = k % 4 < xSplit;

		if (map.open[(size_t)k] != (left ? leftOpen : rightOpen) || map.stop[(size_t)k] != (left ? leftStop : rightStop))
		{
			return false;
		}
	}

	return true;
}

static RainRoofMap Made(std::vector<AlienWaysPolygon> const &polygons, int32_t const box[6] = kBox)
{
	RainRoofMap map;

	RainRoofs_Make(polygons, box, kRainRoofCell, &map);
	return map;
}

int main()
{
	AlienWaysPolygon const ground = Flat(-1000, -1000, 5000, 5000, -100, kFacesUp);

	// the controls, as AvPx's test has them
	Check(Halves(Made({ ground }), 4, true, -100, true, -100), "open ground under the whole module: every cell open, landing at y -100");
	Check(Halves(Made({ ground, Flat(0, 0, 2000, 4000, -3000, kFacesDown) }), 2, false, -3000, true, -100), "a ceiling over x 0..2000: those cells covered, the rest open");
	Check(Halves(Made({ ground, Flat(0, 0, 2000, 4000, -3000, kFacesUp) }), 2, true, -3000, true, -100), "a roof's top over x 0..2000: rain lands on it");
	Check(Halves(Made({ Flat(-1000, -1000, 5000, 5000, -4500, kFacesUp) }), 4, false, -4500, false, -4500), "under 1 m to fall: no cell open");

	// AvPx beta.3's rule, where the proof's copy differed
	RainRoofMap const ceilingFirst = Made({ ground, Flat(0, 0, 4000, 4000, -3000, kFacesDown), Flat(0, 0, 4000, 4000, -3000, kFacesUp) });
	RainRoofMap const floorFirst = Made({ ground, Flat(0, 0, 4000, 4000, -3000, kFacesUp), Flat(0, 0, 4000, 4000, -3000, kFacesDown) });

	Check(Halves(ceilingFirst, 4, true, -3000, true, -3000), "A SLAB'S TWO FACES at one height, the ceiling listed first: the drop lands on its top (AvPx beta.3)");
	Check(floorFirst.stop == ceilingFirst.stop && floorFirst.open == ceilingFirst.open, "the same slab listed the other way: the same map");

	int32_t const past[6] = { 0, -5000, 0, (1 << 24) + 1, 0, 4000 };
	int32_t const below[6] = { -(1 << 24) - 1, -5000, 0, 4000, 0, 4000 };

	Check(Made({}, past).cellsX == 0 && Made({}, below).cellsX == 0, "a box past +-2^24 (kRainRoofFarthest, AvPx's bound): no map");

	AlienWaysPolygon nine = Flat(0, 0, 4000, 4000, -3000, kFacesDown), two = Flat(0, 0, 4000, 4000, -3000, kFacesDown);

	nine.corners = 9;
	two.corners = 2;
	Check(Halves(Made({ ground, nine, two }), 4, true, -100, true, -100), "a ceiling of 9 corners, and one of 2, are passed over (nothing past its 8 corners read)");

	int32_t const huge[6] = { 0, -5000, 0, 1 << 24, 0, 1 << 24 };
	RainRoofMap const big = Made({}, huge);

	Check((long long)big.cellsX * big.cellsZ <= kRainRoofMostCells && big.cell == 64000, "a module 16.8 km across: cells of 64 m, at most kRainRoofMostCells (AvPx's test gives 69169 cells of 64000)");
	Check(kRainRoofMostCellsAll == (1 << 22) && kRainRoofFarthest == (1 << 24) && kRainRoofLeastFall == 1000 && kRainRoofCell == 1000, "the constants are AvPx's");

	printf("%d checks, %d failed\n", checksMade, checksFailed);
	return checksFailed ? 1 : 0;
}
