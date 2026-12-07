// host_water_surface_gizmo_test.cpp: the water surface's handle sums (water_surface_gizmo.h), with no level and no window (the owner, 11-29, through Bishop: "Unit
// tests only for the handle maths and the reader on bad bytes"; the reader on bad bytes is Drake's tests/host_avpx_data_test.cpp, avpx_water.h's): the names, the
// points, the hit test, the mouse's line on the surface's plane, the edits (held, snapped, refused) and the lines. A camera at the world's middle looking along +z
// at a 1024 x 768 view (as host_waypoint_box_gizmo_test's); the expected pixels come from PickRay_Project, the game's own drawing. Written 2026-11-29 by Melanikus
// (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <limits>
#include <string>
#include <vector>

#include "avpx_water.h"
#include "water_surface_gizmo.h"
#include "waterfall_sheet_gizmo.h"   // the waterfall's pull, the same sum (Dietrich's test, Vasquez's note 2 on 33fbce2a)

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

static host::WaterSurface Surface(int32_t x0, int32_t z0, int32_t x1, int32_t z1, int32_t y)
{
	host::WaterSurface s;

	s.xMin = x0;
	s.zMin = z0;
	s.xMax = x1;
	s.zMax = z1;
	s.y = y;
	s.textureRepeat = 0;
	s.texture = "Envrnmts\\Area52\\medCEIL.RIM";   // Frost's golden file's
	return s;
}

static bool Same(host::WaterSurface const &a, host::WaterSurface const &b)
{
	return a.xMin == b.xMin && a.zMin == b.zMin && a.xMax == b.xMax && a.zMax == b.zMax && a.y == b.y && a.textureRepeat == b.textureRepeat && a.stockWater == b.stockWater && a.texture == b.texture;
}

static host::PickCamera Camera()
{
	host::PickCamera c = {};

	c.turn[0][0] = c.turn[1][1] = c.turn[2][2] = host::kPickOne;
	c.xScale = 1.0f;
	c.yScale = 1.3333333f;
	c.viewWidth = 1024;
	c.viewHeight = 768;
	return c;
}

static bool Pixel(host::PickCamera const &camera, double const p[3], double *px, double *py)
{
	int32_t const world[3] = { (int32_t)floor(p[0] + 0.5), (int32_t)floor(p[1] + 0.5), (int32_t)floor(p[2] + 0.5) };
	double ahead = 0.0;

	return host::PickRay_Project(camera, world, px, py, &ahead);
}

// Every line end inside the world's +-2^24 (kPickMostPlace), and none empty. A handle pulled toward the eye from far to one side and a few
// millimetres ahead went past what 32 bits hold, and the cast that made it a whole number was undefined; MSVC gives INT32_MIN, the far left
// (Vasquez's review of 33fbce2a, 2026-11-29). right, when asked: some line end lies at x 16,000,000 or more, the far handle's own side
static bool AllInWorld(std::vector<host::TrackLine> const &lines, bool *right = nullptr)
{
	bool held = !lines.empty();

	if (right)
	{
		*right = false;
	}

	for (host::TrackLine const &line : lines)
	{
		for (int i = 0; i < 3; i++)
		{
			held = held && line.from[i] >= -host::kPickMostPlace && line.from[i] <= host::kPickMostPlace && line.to[i] >= -host::kPickMostPlace &&
			       line.to[i] <= host::kPickMostPlace;
		}

		if (right)
		{
			*right = *right || line.from[0] >= 16000000 || line.to[0] >= 16000000;
		}
	}

	return held;
}

int main()
{
	printf("THE HANDLES\n");
	{
		host::WaterHandle const all[] = { host::WaterHandle::None, host::WaterHandle::MoveX, host::WaterHandle::MoveY, host::WaterHandle::MoveZ, host::WaterHandle::Ball,
			host::WaterHandle::MinX, host::WaterHandle::MaxX, host::WaterHandle::MinZ, host::WaterHandle::MaxZ, host::WaterHandle::CornerLowXLowZ,
			host::WaterHandle::CornerHighXLowZ, host::WaterHandle::CornerLowXHighZ, host::WaterHandle::CornerHighXHighZ };
		char const *const names[] = { "none", "move x", "move y", "move z", "centre ball", "min x", "max x", "min z", "max z", "corner lowx-lowz", "corner highx-lowz",
			"corner lowx-highz", "corner highx-highz" };
		bool named = true, twoWords = true;

		for (size_t h = 0; h < sizeof(all) / sizeof(all[0]); h++)
		{
			std::string const name = host::WaterGizmo_HandleName(all[h]);

			named = named && name == names[h];
			twoWords = twoWords && (h == 0 || std::count(name.begin(), name.end(), ' ') == 1);
		}

		Check(named && twoWords && strcmp(host::WaterGizmo_HandleName((host::WaterHandle)200), "none") == 0, "each handle's name, two words each (drag-gizmo's), none past the list");
		Check(host::WaterGizmo_EdgeOf(host::WaterHandle::MinX) == 0 && host::WaterGizmo_EdgeOf(host::WaterHandle::MaxZ) == 3 && host::WaterGizmo_EdgeOf(host::WaterHandle::Ball) == -1 &&
			host::WaterGizmo_CornerOf(host::WaterHandle::CornerLowXLowZ) == 0 && host::WaterGizmo_CornerOf(host::WaterHandle::CornerHighXHighZ) == 3 &&
			host::WaterGizmo_CornerOf(host::WaterHandle::MaxZ) == -1 && host::WaterGizmo_ArrowAxis(host::WaterHandle::MoveY) == 1 &&
			host::WaterGizmo_ArrowAxis(host::WaterHandle::CornerLowXLowZ) == -1, "edges 0..3, corners 0..3, arrows 0..2, -1 for the others");
	}

	host::PickCamera const camera = Camera();
	host::WaterSurface const pool = Surface(-2000, 6000, 2000, 10000, 1000);   // 4 m by 4 m, 6 to 10 m ahead, a metre below the eye

	printf("THE POINTS\n");
	{
		double m[3], e[3], c[3];

		host::WaterGizmo_Middle(pool, 1.0, m);
		host::WaterGizmo_EdgePoint(pool, 1.0, 1, e);
		host::WaterGizmo_CornerPoint(pool, 1.0, 2, c);
		Check(m[0] == 0.0 && m[1] == 1000.0 && m[2] == 8000.0, "the middle, at its height");
		Check(e[0] == 2000.0 && e[1] == 1000.0 && e[2] == 8000.0, "max x's middle");
		Check(c[0] == -2000.0 && c[1] == 1000.0 && c[2] == 10000.0, "corner 2: the lowest x, the highest z");
		host::WaterGizmo_Middle(pool, 2.0, m);
		Check(m[0] == 0.0 && m[1] == 2000.0 && m[2] == 16000.0, "at the level's scale 2, twice as far");
	}

	printf("THE HIT\n");
	{
		double middle[3];

		host::WaterGizmo_Middle(pool, 1.0, middle);

		int32_t const place[3] = { 0, 1000, 8000 };
		host::GizmoFrame frame;

		Check(host::Gizmo_Frame(camera, place, nullptr, false, &frame), "a frame at the middle");

		double corner[3], edge[3], cx = 0, cy = 0, ex = 0, ey = 0, mx = 0, my = 0;

		host::WaterGizmo_CornerPoint(pool, 1.0, 1, corner);
		host::WaterGizmo_EdgePoint(pool, 1.0, 0, edge);
		Check(Pixel(camera, corner, &cx, &cy) && Pixel(camera, edge, &ex, &ey) && Pixel(camera, middle, &mx, &my), "the handles are on the view");
		Check(host::WaterGizmo_Hit(camera, frame, pool, 1.0, cx + 3, cy - 3) == host::WaterHandle::CornerHighXLowZ, "a press by corner 1 takes it");
		Check(host::WaterGizmo_Hit(camera, frame, pool, 1.0, ex, ey + 4) == host::WaterHandle::MinX, "a press by min x's middle takes that edge");
		Check(host::WaterGizmo_Hit(camera, frame, pool, 1.0, mx, my) == host::WaterHandle::Ball, "a press on the middle takes the centre ball");
		Check(host::WaterGizmo_Hit(camera, frame, pool, 1.0, mx, my + host::kGizmoArrowPixels * 0.6) == host::WaterHandle::MoveY, "a press on the down arrow (y is down) moves its height");
		Check(host::WaterGizmo_Hit(camera, frame, pool, 1.0, 5, 5) == host::WaterHandle::None, "a press far off takes nothing");

		std::vector<host::TrackLine> gizmo, lines;

		host::Gizmo_Lines(camera, frame, false, host::GizmoHandle::None, &gizmo);
		host::WaterGizmo_Lines(camera, frame, pool, 1.0, host::WaterHandle::MaxZ, &lines);

		size_t hot = 0;

		for (size_t i = gizmo.size(); i < lines.size(); i++)
		{
			hot += lines[i].colour == host::kGizmoColourHot ? 1 : 0;
		}

		Check(!gizmo.empty() && lines.size() == gizmo.size() + 8 * 4 && hot == 4, "the gizmo's lines, then 8 handles of 4 lines each, the hot one yellow");

		lines.clear();
		host::WaterGizmo_Outline(camera, pool, 1.0, host::kWaterColour, &lines);
		Check(lines.size() == 8 && lines[0].from[1] == 1000 && lines[0].to[1] == 1000 && lines[0].colour == host::kWaterColour, "the outline: 4 sides at its height, and the cross");

		double px = 0, py = 0;

		Check(host::WaterGizmo_MiddlePixel(camera, pool, 1.0, &px, &py) && fabs(px - mx) < 1e-6 && fabs(py - my) < 1e-6, "the middle's pixel, where a click selects it");
	}

	printf("THE OUTLINE, FOR A CLICK\n");
	{
		// the owner: "selecting a large water volume is impossible, I can't even see the center": a click by any side selects it
		double edge[3], ex = 0, ey = 0, mx = 0, my = 0, middle[3];

		host::WaterGizmo_EdgePoint(pool, 1.0, 1, edge);   // max x's middle
		host::WaterGizmo_Middle(pool, 1.0, middle);
		Check(Pixel(camera, edge, &ex, &ey) && Pixel(camera, middle, &mx, &my), "a side and the middle are on the view");
		Check(host::WaterGizmo_OutlineDistance(camera, pool, 1.0, ex, ey + 3) < 3.5, "a click 3 pixels from a side is within 3.5 of the outline");
		Check(host::WaterGizmo_OutlineDistance(camera, pool, 1.0, mx, my) > host::kWaterPickPixels, "the middle is no part of the outline");

		// a surface far bigger than the view, its middle behind the camera: a side ahead still counts where it is seen
		host::WaterSurface const big = Surface(-100000, -100000, 100000, 3000, 1000);   // its max z side 3 m ahead, its middle 48.5 m behind
		double ox = 0, oy = 0, bx = 0, by = 0;

		Check(!host::WaterGizmo_MiddlePixel(camera, big, 1.0, &bx, &by), "the big surface's middle is not on the view (behind the camera)");
		Check(host::WaterGizmo_OutlinePixel(camera, big, 1.0, &ox, &oy) && ox >= 0 && oy >= 0 && ox < camera.viewWidth && oy < camera.viewHeight,
			"its outline has a pixel on the view (" + std::to_string(ox) + ", " + std::to_string(oy) + ")");
		Check(host::WaterGizmo_OutlineDistance(camera, big, 1.0, ox, oy) < 1.0, "and a click there is on its outline");
		Check(host::WaterGizmo_OutlineDistance(camera, big, 1.0, 5, 5) > host::kWaterPickPixels, "a click in the view's corner, far from every side, is not");

		// its gizmo stands where it is seen: not at its middle (behind the camera), but on its plane, inside it, ahead
		double anchor[3], ax = 0, ay = 0, pm[3];

		host::WaterGizmo_Middle(pool, 1.0, pm);
		Check(host::WaterGizmo_Anchor(camera, pool, 1.0, anchor) && anchor[0] == pm[0] && anchor[1] == pm[1] && anchor[2] == pm[2], "a surface seen whole: its gizmo at its middle");
		Check(host::WaterGizmo_Anchor(camera, big, 1.0, anchor) && anchor[1] == 1000.0 && anchor[2] > 0.0 && anchor[2] <= 3000.0 && Pixel(camera, anchor, &ax, &ay),
			"the big one: its gizmo on its plane, inside it, ahead of the camera (z " + std::to_string(anchor[2]) + ")");
	}

	printf("THE MOUSE ON THE PLANE\n");
	{
		double at[3], mx = 0, my = 0, middle[3];

		host::WaterGizmo_Middle(pool, 1.0, middle);
		Pixel(camera, middle, &mx, &my);
		// the line goes through the middle of the pixel it is given (pick_ray.h), which PickRay_Project draws at the whole numbers: the place it meets, drawn again, is on that
		// very pixel; near the surface's middle (at this grazing look half a pixel is about 130 mm of z)
		int32_t const x = (int32_t)floor(mx), y = (int32_t)floor(my);
		bool const met = host::WaterGizmo_OnPlane(camera, 1000.0, x, y, at);
		double bx = 0.0, by = 0.0;
		bool const drawn = met && Pixel(camera, at, &bx, &by);

		Check(met && at[1] == 1000.0 && drawn && fabs(bx - x) < 0.01 && fabs(by - y) < 0.01 && fabs(at[0]) < 40.0 && fabs(at[2] - 8000.0) < 260.0,
			"the line through the middle's pixel (" + std::to_string(x) + ", " + std::to_string(y) + ") meets the plane where that pixel's middle is drawn (met " +
			(met ? "at " + std::to_string(at[0]) + " " + std::to_string(at[1]) + " " + std::to_string(at[2]) + ", drawn at " + std::to_string(bx) + " " + std::to_string(by) :
			std::string("nowhere")) + ")");
		Check(!host::WaterGizmo_OnPlane(camera, 1000.0, 512, 384, at), "the line straight ahead is flat to the plane: no place");
		Check(!host::WaterGizmo_OnPlane(camera, 1000.0, 512, 10, at), "a line looking up meets the plane behind the camera: no place");
		Check(!host::WaterGizmo_OnPlane(camera, std::numeric_limits<double>::quiet_NaN(), 512, 700, at), "a height that is no number: no place");
	}

	printf("THE EDITS\n");
	{
		host::WaterSurface s;

		Check(host::WaterSurface_Moved(pool, 0, 500, false, &s) && Same(s, Surface(-1500, 6000, 2500, 10000, 1000)), "moved 500 along x: both sides");
		Check(host::WaterSurface_Moved(pool, 1, -250, false, &s) && Same(s, Surface(-2000, 6000, 2000, 10000, 750)), "moved -250 along y: its height");
		Check(host::WaterSurface_Moved(pool, 2, 149, true, &s) && Same(s, Surface(-2000, 6100, 2000, 10100, 1000)), "Shift: 149 along z snaps to 100");
		Check(host::WaterSurface_Moved(pool, 0, host::kWaterMostPlace, false, &s) && s.xMax == host::kWaterMostPlace && s.xMax - s.xMin == 4000,
			"moved past the world's limit: held there, its size kept");
		Check(host::WaterSurface_EdgeMoved(pool, 1, 3000, false, &s) && Same(s, Surface(-2000, 6000, 5000, 10000, 1000)), "max x moved out 3000: wider");
		Check(host::WaterSurface_EdgeMoved(pool, 1, -9000, false, &s) && s.xMax == s.xMin + host::kWaterSmallestSide, "max x pushed past min x: held 100 from it");
		Check(host::WaterSurface_EdgeMoved(pool, 2, 99999, false, &s) && s.zMin == s.zMax - host::kWaterSmallestSide, "min z pushed past max z: held 100 from it");
		Check(host::WaterSurface_EdgeMoved(pool, 0, -1234, true, &s) && s.xMin == -3200, "Shift: min x moved to -3234 snaps to -3200");
		Check(host::WaterSurface_EdgeMoved(pool, 3, 2 * host::kWaterMostPlace, false, &s) && s.zMax == host::kWaterMostPlace, "as big as a level reaches: max z held at the limit");
		Check(host::WaterSurface_CornerMoved(pool, 3, 1000, 2000, false, &s) && Same(s, Surface(-2000, 6000, 3000, 12000, 1000)), "corner 3 moved: its x and its z side");
		Check(host::WaterSurface_CornerMoved(pool, 0, -500, -500, false, &s) && Same(s, Surface(-2500, 5500, 2000, 10000, 1000)), "corner 0 moved: the low sides");

		host::WaterSurface const bad = Surface(10, 0, 10, 10, 0);   // x min not below x max: no surface (AvPx's rule, avpx_water.h)
		host::WaterSurface nameless = pool;
		host::WaterSurface untouched = pool;

		nameless.texture.clear();
		Check(!host::WaterSurface_Moved(bad, 0, 5, false, &untouched) && !host::WaterSurface_EdgeMoved(bad, 1, 5, false, &untouched) &&
			!host::WaterSurface_Moved(nameless, 2, 5, false, &untouched) && !host::WaterSurface_EdgeMoved(pool, 4, 5, false, &untouched) &&
			!host::WaterSurface_CornerMoved(pool, 7, 1, 1, false, &untouched) && !host::WaterSurface_Moved(pool, 3, 1, false, &untouched) && Same(untouched, pool),
			"no edit of a surface that is no surface (x min not below x max, no texture), nor of an edge, corner or axis past the list");

		host::WaterSurface const small = Surface(0, 0, 10, 10, 0);   // a surface AvPx takes, smaller than the mouse leaves one (made by another tool)

		Check(host::WaterSurface_EdgeMoved(small, 1, 5, false, &s) && s.xMax == host::kWaterSmallestSide && s.xMin == 0 && host::WaterSurface_Moved(small, 0, 50, false, &s) &&
			s.xMin == 50 && s.xMax == 60, "a 10 mm surface from another tool: a side moved grows it to the mouse's 100 mm; a move keeps its size");
		Check(host::WaterGizmo_FileStep(100.0, 2.0) == 50 && host::WaterGizmo_FileStep(-99.0, 1.0) == -99 && host::WaterGizmo_FileStep(10.0, 0.0) == 0 &&
			host::WaterGizmo_FileStep(std::numeric_limits<double>::quiet_NaN(), 1.0) == 0 && host::WaterGizmo_FileStep(1e300, 1.0) == host::kWaterMostPlace,
			"a drag's millimetres as the file's units: over the scale; 0 for no scale or no number; held at the most");
	}

	printf("WHERE A NEW SURFACE LOOKS DOWN FOR ITS FLOOR (Tao 1)\n");
	{
		// Create's middle, 4 m ahead of the view, made whole as the place a line straight down starts from (WaterGizmo_LookDownFrom). Added 2026-12-06 for
		// the AvP port. A view at the edge of what a whole number holds puts it 4 m past that, where making it whole is undefined: refused, nothing written
		double const inWorld[3] = { 1000.7, 0.0, -2500.2 };
		double const atTheEdge[3] = { (double)host::kPickMostPlace, 0.0, -(double)host::kPickMostPlace };
		double const pastTheEdgeX[3] = { 2147483647.0 + 4000.0, 0.0, 0.0 };
		double const pastTheEdgeZ[3] = { 0.0, 0.0, -2147483648.0 - 4000.0 };
		double const pastTheWorld[3] = { (double)host::kPickMostPlace + 1.0, 0.0, 0.0 };
		double const noNumber[3] = { std::numeric_limits<double>::quiet_NaN(), 0.0, 0.0 };
		double const endless[3] = { 0.0, 0.0, std::numeric_limits<double>::infinity() };
		int32_t at[3] = { 0, 0, 0 };

		Check(host::WaterGizmo_LookDownFrom(inWorld, -2000, at) && at[0] == 1000 && at[1] == -2000 && at[2] == -2500,
			"a middle in the world: its x and z made whole toward 0, at the view's height");
		Check(host::WaterGizmo_LookDownFrom(atTheEdge, 7, at) && at[0] == host::kPickMostPlace && at[1] == 7 && at[2] == -host::kPickMostPlace,
			"a middle at the edge of the world's own range: taken");

		double const *const refused[] = { pastTheEdgeX, pastTheEdgeZ, pastTheWorld, noNumber, endless };
		char const *const refusedWhy[] = { "4 m past the largest whole number, in x", "4 m past the smallest, in z", "a millimetre past the world's own range",
			"no number at all", "endless" };

		for (size_t i = 0; i < sizeof(refused) / sizeof(refused[0]); i++)
		{
			int32_t untouched[3] = { 11, 22, 33 };

			Check(!host::WaterGizmo_LookDownFrom(refused[i], -2000, untouched) && untouched[0] == 11 && untouched[1] == 22 && untouched[2] == 33,
				std::string("a middle ") + refusedWhy[i] + ": refused, and nothing written");
		}
	}

	printf("NEVER ON ANOTHER ONE: 100 UNDER, INSIDE THE LEVEL\n");
	{
		// Create's rule (WaterGizmo_UnderTheOthers), added 2026-12-06 for the AvP port when it became a sum of its own. A new surface 4 m square at y 0; the
		// others overlap it unless said; 100 apart. The level, when there is one, from y -5000 (its top: y is down) to 5000 (its bottom)
		host::WaterSurface const made = Surface(-2000, -2000, 2000, 2000, 0);
		int32_t y = 0, under = 0;

		Check(host::WaterGizmo_UnderTheOthers(made, {}, 100, true, -5000, 5000, &y, &under) == host::WaterUnder::Made && y == 0 && under == -1,
			"no other surface: made where it is");
		Check(host::WaterGizmo_UnderTheOthers(made, { Surface(-1000, -1000, 1000, 1000, 30) }, 100, true, -5000, 5000, &y, &under) == host::WaterUnder::Made &&
			y == 130 && under == 0, "one it overlaps, 30 under it: it goes 100 under that one");
		Check(host::WaterGizmo_UnderTheOthers(made, { Surface(-1000, -1000, 1000, 1000, 100) }, 100, true, -5000, 5000, &y, &under) == host::WaterUnder::Made &&
			y == 0 && under == -1, "one it overlaps, a whole 100 under it: left where it is");
		Check(host::WaterGizmo_UnderTheOthers(made, { Surface(2000, -1000, 3000, 1000, 0) }, 100, true, -5000, 5000, &y, &under) == host::WaterUnder::Made &&
			y == 0 && under == -1, "one beside it, only touching its side, at its height: left where it is");
		Check(host::WaterGizmo_UnderTheOthers(made, { Surface(-1000, -1000, 1000, 1000, 150), Surface(-1000, -1000, 1000, 1000, 50) }, 100, true, -5000, 5000, &y,
			&under) == host::WaterUnder::Made && y == 250 && under == 0, "two, 150 then 50 under it: under the 50 one first (to 150), then under the 150 one, 100 under that");
		Check(host::WaterGizmo_UnderTheOthers(Surface(-2000, -2000, 2000, 2000, host::kWaterMostPlace - 50), { Surface(-1000, -1000, 1000, 1000, host::kWaterMostPlace -
			40) }, 100, false, 0, 0, &y, &under) == host::WaterUnder::PastTheFarthest && y == host::kWaterMostPlace - 50 && under == 0,
			"100 under one at the farthest place AvPx holds: refused, its height left");
		Check(host::WaterGizmo_UnderTheOthers(Surface(-2000, -2000, 2000, 2000, 4950), { Surface(-1000, -1000, 1000, 1000, 4960) }, 100, true, -5000, 5000, &y,
			&under) == host::WaterUnder::OutsideTheLevel && y == 5060 && under == 0, "100 under one at the level's bottom goes below the whole level: refused");
		Check(host::WaterGizmo_UnderTheOthers(Surface(-2000, -2000, 2000, 2000, 4950), { Surface(-1000, -1000, 1000, 1000, 4960) }, 100, false, -5000, 5000, &y,
			&under) == host::WaterUnder::Made && y == 5060 && under == 0, "the same with no level to hold it to: made");
		Check(host::WaterGizmo_UnderTheOthers(Surface(-2000, -2000, 2000, 2000, 5000), {}, 100, true, -5000, 5000, &y, &under) == host::WaterUnder::Made && y == 5000,
			"at the level's very bottom: inside it, made");
		Check(host::WaterGizmo_UnderTheOthers(Surface(-2000, -2000, 2000, 2000, 5001), {}, 100, true, -5000, 5000, &y, &under) ==
			host::WaterUnder::OutsideTheLevel, "a millimetre below the whole level, with no other: refused");
		Check(host::WaterGizmo_UnderTheOthers(Surface(-2000, -2000, 2000, 2000, -5001), {}, 100, true, -5000, 5000, &y, &under) ==
			host::WaterUnder::OutsideTheLevel, "a millimetre above the whole level: refused");
	}

	printf("THE PULL HOLDS (Tao 1)\n");
	{
		// Dietrich's red test (his d382d7e4, never handed), held to the world's +-2^24 as the card asks. A handle the level puts 16 km to the side
		// and only 2 mm ahead is pulled to 600 mm ahead: 16,000,000 x 300 is past what an int32 holds. A level is hostile (Tao 3): every line stays
		// within +-2^24, on its own side
		int32_t const place[3] = { 0, 0, 3000 };
		host::GizmoFrame frame;
		bool right = false;

		Check(host::Gizmo_Frame(camera, place, nullptr, false, &frame), "a frame ahead");

		// the water: its corner at x 16,000,000, z 2 (2 mm ahead of the eye)
		host::WaterSurface const wide = Surface(15000000, 2, 16000000, 4000, 0);
		std::vector<host::TrackLine> water;

		host::WaterGizmo_Lines(camera, frame, wide, 1.0, host::WaterHandle::None, &water);
		Check(AllInWorld(water, &right) && right, "a water corner 16 km to the side and 2 mm ahead: every line within +-2^24, the far marker still on the right");

		// the waterfall: its lip's end at x 16,000,000, 2 mm ahead
		host::Waterfall fall;
		std::vector<host::TrackLine> sheet;

		fall.along = 0;
		fall.lipFrom = 15000000;
		fall.lipTo = 16000000;
		fall.lipAt = 2;
		fall.topY = -1000;
		fall.bottomY = 1000;
		host::Fall_Lines(camera, frame, fall, host::FallHandle::None, &sheet);
		Check(AllInWorld(sheet, &right) && right, "a waterfall's lip end 16 km to the side and 2 mm ahead: every line within +-2^24, the far marker still on the right");
	}

	// THE CENTRE BALL OVER THE LEVEL (the owner, 2026-12-01: "the middle diamond drag should snap to the polygon's height+0.5m when dragged over geometry"; added by
	// Melanikus (Vasquez)): WaterGizmo_SnapHeight, the height a dragged surface takes from what the mouse is over. y grows downwards; the camera stands at y -2000 over
	// a floor at y 1000 (3 m below it), 4 m to the side of the hit; normals are 65536 long, as the game gives them. 1 m above the floor, a crouched marine's eye (view.cpp: his
	// crouched top less 200; 0.5 m before 12-01, 1.2 m for a few minutes on 12-05): the surface goes to y 0
	printf("The centre ball over the level:\n");
	{
		double const above[3] = { 0.0, -2000.0, 0.0 }, below[3] = { 0.0, 4000.0, 0.0 };
		int32_t const hit[3] = { 4000, 1000, 0 };
		int32_t const up[3] = { 0, -65536, 0 }, down[3] = { 0, 65536, 0 }, wall[3] = { 65536, 0, 0 }, none[3] = { 0, 0, 0 };
		int32_t const slope30[3] = { 0, -56756, 32768 }, slope44[3] = { 0, -47143, 45525 }, slope46[3] = { 0, -45525, 47143 };
		int32_t y = 12345;
		bool held = true;

		Check(host::kWaterSnapAbove == 1000, "the snap is 1 m above the floor, a crouched marine's eye");
		Check(host::WaterGizmo_SnapHeight(true, hit, up, above, false, 0, 0, &y, &held) && y == 0 && !held,
			"a module's floor straight up at y 1000: the surface goes to 0, 1 m above it (" + std::to_string(y) + ")");
		y = 12345;
		Check(host::WaterGizmo_SnapHeight(true, hit, down, above, false, 0, 0, &y, &held) && y == 0,
			"the same floor with its normal given the other way round (the game's line of sight gives either): turned toward the camera, still a floor");
		y = 12345;
		Check(host::WaterGizmo_SnapHeight(true, hit, slope30, above, false, 0, 0, &y, &held) && y == 0, "a slope of 30 degrees: a floor, the point under the mouse + 1 m");
		y = 12345;
		Check(host::WaterGizmo_SnapHeight(true, hit, slope44, above, false, 0, 0, &y, &held) && y == 0, "a slope of 44 degrees: still a floor (within 45, Waypoint mode's rule)");
		y = 12345;
		Check(!host::WaterGizmo_SnapHeight(true, hit, slope46, above, false, 0, 0, &y, &held) && y == 12345, "a slope of 46 degrees: no floor, the height left as it was");
		Check(!host::WaterGizmo_SnapHeight(true, hit, wall, above, false, 0, 0, &y, &held) && y == 12345, "a wall: no floor (its point slides up and down it with the mouse)");
		Check(!host::WaterGizmo_SnapHeight(true, hit, down, below, false, 0, 0, &y, &held) && !host::WaterGizmo_SnapHeight(true, hit, up, below, false, 0, 0, &y, &held) &&
			y == 12345, "a ceiling seen from below, its normal given either way round: turned toward the camera it points down, no floor");
		Check(!host::WaterGizmo_SnapHeight(false, hit, up, above, false, 0, 0, &y, &held) && y == 12345, "an object's floor (not the level's geometry): nothing");
		Check(!host::WaterGizmo_SnapHeight(true, hit, none, above, false, 0, 0, &y, &held) && !host::WaterGizmo_SnapHeight(true, nullptr, up, above, false, 0, 0, &y, &held) &&
			!host::WaterGizmo_SnapHeight(true, hit, up, above, false, 0, 0, nullptr, &held) && y == 12345, "a normal of no length, or nothing given: nothing");

		Check(host::WaterGizmo_SnapHeight(true, hit, up, above, true, 800, 20000, &y, &held) && y == 800 && held,
			"the level's top at 800, under 1 m above the floor: held at the top, and said (" + std::to_string(y) + ")");
		Check(host::WaterGizmo_SnapHeight(true, hit, up, above, true, -20000, -300, &y, &held) && y == -300 && held,
			"a level box whose bottom (-300) is above the floor's 1 m (0): held at that bottom");
		Check(host::WaterGizmo_SnapHeight(true, hit, up, above, true, -20000, 20000, &y, &held) && y == 0 && !held, "inside the level's box: not held");

		int32_t const deep[3] = { 0, host::kWaterMostPlace, 0 };

		Check(host::WaterGizmo_SnapHeight(true, deep, up, above, false, 0, 0, &y, &held) && y == host::kWaterMostPlace - 1000,
			"a floor at the farthest a number may be: 1 m above it, within kWaterMostPlace");
	}

	// THE WATERFALL'S CENTRE BALL OVER THE LEVEL (the owner, 2026-12-01: "the middle waterfall diamond should work like the water but instead of fixed 1m from
	// floor it should take the bottom diamond/lenght of the waterfall"; added by Melanikus (Vasquez)): Fall_SnapToFloor. The same floor at y 1000 and camera as
	// above; a fall 4 m high, its lip at -5000 and its foot at -1000 (y down): over the floor its foot goes to 1000 and its lip to -3000, 4 m above it
	printf("The waterfall's centre ball over the level:\n");
	{
		double const above[3] = { 0.0, -2000.0, 0.0 }, below[3] = { 0.0, 4000.0, 0.0 };
		int32_t const hit[3] = { 4000, 1000, 0 };
		int32_t const up[3] = { 0, -65536, 0 }, down[3] = { 0, 65536, 0 }, wall[3] = { 65536, 0, 0 }, none[3] = { 0, 0, 0 };
		int32_t const slope44[3] = { 0, -47143, 45525 }, slope46[3] = { 0, -45525, 47143 };
		int32_t top = 12345, bottom = 12345;
		bool held = true;

		Check(host::Fall_SnapToFloor(true, hit, up, above, false, 0, 0, -5000, -1000, &top, &bottom, &held) && bottom == 1000 && top == -3000 && !held,
			"a module's floor at y 1000: the foot on it, the lip 4 m above (" + std::to_string(top) + " .. " + std::to_string(bottom) + ")");
		top = bottom = 12345;
		Check(host::Fall_SnapToFloor(true, hit, down, above, false, 0, 0, -5000, -1000, &top, &bottom, &held) && bottom == 1000 && top == -3000,
			"its normal given the other way round: turned toward the camera, still a floor");
		top = bottom = 12345;
		Check(host::Fall_SnapToFloor(true, hit, slope44, above, false, 0, 0, -5000, -1000, &top, &bottom, &held) && bottom == 1000, "a slope of 44 degrees: a floor");
		top = bottom = 12345;
		Check(!host::Fall_SnapToFloor(true, hit, slope46, above, false, 0, 0, -5000, -1000, &top, &bottom, &held) && top == 12345 && bottom == 12345,
			"a slope of 46 degrees: no floor, the heights left as they were");
		Check(!host::Fall_SnapToFloor(true, hit, wall, above, false, 0, 0, -5000, -1000, &top, &bottom, &held) && top == 12345, "a wall: no floor");
		Check(!host::Fall_SnapToFloor(true, hit, up, below, false, 0, 0, -5000, -1000, &top, &bottom, &held) && top == 12345, "a ceiling seen from below: no floor");
		Check(!host::Fall_SnapToFloor(false, hit, up, above, false, 0, 0, -5000, -1000, &top, &bottom, &held) && top == 12345, "an object's floor: nothing");
		Check(!host::Fall_SnapToFloor(true, hit, none, above, false, 0, 0, -5000, -1000, &top, &bottom, &held) &&
			!host::Fall_SnapToFloor(true, nullptr, up, above, false, 0, 0, -5000, -1000, &top, &bottom, &held) &&
			!host::Fall_SnapToFloor(true, hit, up, above, false, 0, 0, -5000, -1000, nullptr, &bottom, &held) && top == 12345, "no normal, or nothing given: nothing");
		Check(host::Fall_SnapToFloor(true, hit, up, above, true, -20000, 20000, -5000, -1000, &top, &bottom, &held) && bottom == 1000 && top == -3000 && !held,
			"inside the level's box: not held");
		Check(host::Fall_SnapToFloor(true, hit, up, above, true, -20000, 600, -5000, -1000, &top, &bottom, &held) && bottom == 600 && top == -3400 && held,
			"the level's bottom at 600, above the floor: the foot held there, the length kept (" + std::to_string(top) + " .. " + std::to_string(bottom) + ")");
		Check(host::Fall_SnapToFloor(true, hit, up, above, true, -2000, 20000, -5000, -1000, &top, &bottom, &held) && top == -2000 && bottom == 2000 && held,
			"the level's top at -2000, under the lip's -3000: the lip held at the top, the foot 4 m under it (" + std::to_string(top) + " .. " +
			std::to_string(bottom) + ")");
		Check(host::Fall_SnapToFloor(true, hit, up, above, true, -1000, 1000, -5000, -1000, &top, &bottom, &held) && top == -1000 && bottom == 1000 && held,
			"a level only 2 m high, the fall 4 m: as much of it inside as the box holds, from its top (" + std::to_string(top) + " .. " + std::to_string(bottom) + ")");
		top = bottom = 12345;
		Check(!host::Fall_SnapToFloor(true, hit, up, above, true, 1000, 1000, -5000, -1000, &top, &bottom, &held) && top == 12345 && bottom == 12345,
			"a level's box with no height (its top and bottom both at 1000): nothing, the heights left as they were (Dietrich's NIT 1: it made a fall 0 high)");
		top = bottom = 12345;
		Check(!host::Fall_SnapToFloor(true, hit, up, above, true, 1000, -1000, -5000, -1000, &top, &bottom, &held) && top == 12345 && bottom == 12345,
			"a level's box upside down (its top under its bottom): nothing");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
