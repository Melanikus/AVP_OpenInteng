// The test for openinteng/engine/model/shape_hull.cpp: the convex hull of a shape's points. Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Every expected number below is worked out by hand from the points made here, never from the code under test:
//  1. which side of a plane a point is on, exactly: at the game's farthest places, and for a point 1 unit off a plane whose sums run to
//     2^71 (where 64-bit doubles can lose the 1 among the big numbers); on the plane, 0;
//  2. a box's 8 corners with points inside, on its faces and repeated: 12 triangles over exactly the 8 corners, closed and wound alike, the
//     box's volume, every point given on or behind every face; the same points backwards, the same solid;
//  3. 300 points on a sphere of 1000 mm: closed and wound alike, every point on or behind every face, and V - E + F = 2;
//  4. refused, with words: no point, a point past the game's farthest place, all points in one plane, all on one line, more than
//     kMostHullPoints different points;
//  5. how far the hull stands out past a shape: a box 100 mm tall whose top dips at its middle by 0, 30 or 60 mm: 0, 30 and 60 (60, not
//     the 40 mm the dent's floor is from the box's bottom: the measure goes out the way the shape faces).

#include <math.h>
#include <stdio.h>

#include <map>
#include <string>
#include <utility>
#include <vector>

#include "shape_hull.h"

using namespace model;

static int checksFailed = 0;
static int checksRun = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;

	if (good)
	{
		printf("  ok  %s\n", what.c_str());
	}
	else
	{
		checksFailed++;
		printf("  FAILED  %s\n", what.c_str());
	}
}

// Every edge is used once each way: closed, and every face wound alike
static bool ClosedAndWoundAlike(PieceMesh const &mesh)
{
	std::map<std::pair<int32_t, int32_t>, int> edges;

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		for (int i = 0; i < polygon.cornerCount; i++)
		{
			edges[std::make_pair(polygon.corners[i].point, polygon.corners[(i + 1) % polygon.cornerCount].point)]++;
		}
	}

	for (auto const &edge : edges)
	{
		auto const back = edges.find(std::make_pair(edge.first.second, edge.first.first));

		if (edge.second != 1 || back == edges.end() || back->second != 1)
		{
			return false;
		}
	}

	return !edges.empty();
}

static double SixVolume(PieceMesh const &mesh)
{
	double six = 0;

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		PiecePoint const &a = mesh.points[polygon.corners[0].point];
		PiecePoint const &b = mesh.points[polygon.corners[1].point];
		PiecePoint const &c = mesh.points[polygon.corners[2].point];
		six += (double)a.x * ((double)b.y * c.z - (double)b.z * c.y) - (double)a.y * ((double)b.x * c.z - (double)b.z * c.x) +
			(double)a.z * ((double)b.x * c.y - (double)b.y * c.x);
	}

	return six;
}

// Every point given is on or behind every face (exactly)
static bool AllBehind(PieceMesh const &hull, std::vector<PiecePoint> const &points)
{
	for (PiecePoint const &point : points)
	{
		for (PiecePolygon const &face : hull.polygons)
		{
			if (ShapeHullSideOf(hull.points[face.corners[0].point], hull.points[face.corners[1].point], hull.points[face.corners[2].point], point) > 0)
			{
				return false;
			}
		}
	}

	return true;
}

static std::vector<PiecePoint> BoxCorners(int32_t x0, int32_t y0, int32_t z0, int32_t x1, int32_t y1, int32_t z1)
{
	return { { x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 }, { x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 } };
}

static void SideOfExactly()
{
	printf("1. which side of a plane, exactly\n");
	int32_t const far = kFarthestPiecePlace;

	// by hand: the plane z = -far through three far corners, its front (b - a) x (c - a) = (2 far, 0, 0) x (0, 2 far, 0) = +z
	PiecePoint const a = { -far, -far, -far }, b = { far, -far, -far }, c = { -far, far, -far };
	Check(ShapeHullSideOf(a, b, c, PiecePoint{ far, far, far }) == 1, "the far corner above the floor of the farthest places is in front");
	Check(ShapeHullSideOf(a, b, c, PiecePoint{ far, far, -far }) == 0, "a far corner on that floor is on it");
	Check(ShapeHullSideOf(a, c, b, PiecePoint{ far, far, far }) == -1, "the plane turned the other way: behind");

	// by hand, with the Fibonacci numbers F34 = 5702887, F35 = 9227465, F36 = 14930352 (F35 * F35 - F34 * F36 = 1, Cassini's identity):
	// u = b - a = (F35, F34, -7654321) and v = c - a = (F36, F35, 3456789) make a normal whose z is F35 * F35 - F34 * F36 = 1, so
	// p = a + u + v + (0, 0, k) is k off the plane (u and v are in it), along a sum of products near 2^71
	int32_t const f34 = 5702887, f35 = 9227465, f36 = 14930352;
	PiecePoint const a2 = { -12078908, -7465176, 2000000 };
	PiecePoint const b2 = { a2.x + f35, a2.y + f34, a2.z - 7654321 };
	PiecePoint const c2 = { a2.x + f36, a2.y + f35, a2.z + 3456789 };

	for (int k = -1; k <= 1; k++)
	{
		PiecePoint const p = { a2.x + f35 + f36, a2.y + f34 + f35, a2.z - 7654321 + 3456789 + k };
		int const side = ShapeHullSideOf(a2, b2, c2, p);
		Check(side == k, "a point " + std::to_string(k) + " off a plane whose sums run to 2^71: side " + std::to_string(side));

		// the same with 64-bit doubles, to show the case is a hard one (said, not checked: the build's rounding decides it)
		double const u[3] = { (double)b2.x - a2.x, (double)b2.y - a2.y, (double)b2.z - a2.z };
		double const v[3] = { (double)c2.x - a2.x, (double)c2.y - a2.y, (double)c2.z - a2.z };
		double const w[3] = { (double)p.x - a2.x, (double)p.y - a2.y, (double)p.z - a2.z };
		double const asDoubles = w[0] * (u[1] * v[2] - u[2] * v[1]) + w[1] * (u[2] * v[0] - u[0] * v[2]) + w[2] * (u[0] * v[1] - u[1] * v[0]);
		printf("      (with doubles the same sum is %.17g, where it is exactly %d)\n", asDoubles, k);
	}
}

static void BoxHull()
{
	printf("2. a box's corners, with points inside, on its faces and repeated\n");
	std::vector<PiecePoint> points = BoxCorners(-200, -100, -300, 200, 100, 300);
	points.push_back(PiecePoint{ 0, 0, 0 });       // inside
	points.push_back(PiecePoint{ 0, 100, 0 });     // in the middle of the top face
	points.push_back(PiecePoint{ 200, 0, 0 });     // in the middle of a side
	points.push_back(PiecePoint{ 0, -100, -300 }); // on an edge
	points.push_back(PiecePoint{ 200, 100, 300 }); // a corner again
	points.push_back(PiecePoint{ 13, -7, 99 });    // inside

	PieceMesh hull;
	std::string why;
	bool const made = ShapeHullOf(points, &hull, &why);
	Check(made, "the box's hull is made" + (made ? std::string() : ": " + why));
	Check(hull.polygons.size() == 12 && hull.points.size() == 8, "12 triangles over exactly the 8 corners (" + std::to_string(hull.polygons.size()) +
		" triangles, " + std::to_string(hull.points.size()) + " points)");
	Check(ClosedAndWoundAlike(hull), "closed, every face wound alike");

	// by hand: 400 * 200 * 600 = 48,000,000 cubic mm; six times that from the faces' sums, positive when they face out
	double const six = SixVolume(hull);
	Check(six == 6.0 * 48000000.0, "the box's volume, the faces facing out (six times it: " + std::to_string(six) + ")");
	Check(AllBehind(hull, points), "every point given is on or behind every face");


	// the same points in another order give the same solid (a point on a face or an edge that comes early stays a corner of flat triangles
	// beside each other, so the triangles may be more than 12)
	std::vector<PiecePoint> turned(points.rbegin(), points.rend());
	PieceMesh other;
	bool const again = ShapeHullOf(turned, &other, &why);
	Check(again && ClosedAndWoundAlike(other) && SixVolume(other) == six && AllBehind(other, points),
		"the points backwards: the same box (" + std::to_string(other.polygons.size()) + " triangles)");
}

static void SphereHull()
{
	printf("3. 300 points on a sphere of 1000 mm\n");
	std::vector<PiecePoint> points;

	// a spiral down the sphere, each point at whole millimetres
	for (int i = 0; i < 300; i++)
	{
		double const y = 1.0 - (i + 0.5) * 2.0 / 300.0;
		double const r = sqrt(1.0 - y * y);
		double const angle = i * 2.399963229728653;
		points.push_back(PiecePoint{ (int32_t)floor(1000 * r * cos(angle) + 0.5), (int32_t)floor(1000 * y + 0.5), (int32_t)floor(1000 * r * sin(angle) + 0.5) });
	}

	PieceMesh hull;
	std::string why;
	bool const made = ShapeHullOf(points, &hull, &why);
	Check(made, "the sphere's hull is made" + (made ? std::string() : ": " + why));
	Check(ClosedAndWoundAlike(hull), "closed, every face wound alike (" + std::to_string(hull.polygons.size()) + " triangles over " +
		std::to_string(hull.points.size()) + " points)");
	Check(AllBehind(hull, points), "every point given is on or behind every face");

	// by hand: a closed surface of triangles with no hole has V - E + F = 2, and every edge is in two triangles: E = 3F / 2
	long long const v = (long long)hull.points.size(), f = (long long)hull.polygons.size();
	Check(v - (3 * f) / 2 + f == 2, "V - E + F = 2");

	// by hand: a sphere's volume is 4/3 pi r^3, 4.19 billion cubic mm; 300 points on it hold a little less, more than 95% of it
	double const volume = SixVolume(hull) / 6;
	Check(volume > 0.95 * 4.18879e9 && volume < 4.18879e9, "a little less than the sphere's volume: " + std::to_string(volume));
}

static void Refused(std::vector<PiecePoint> const &points, std::string const &words, std::string const &what)
{
	PieceMesh hull;
	std::string why;
	bool const made = ShapeHullOf(points, &hull, &why);
	Check(!made && why.find(words) != std::string::npos && hull.polygons.empty(), what + ": " + why);
}

static void Refusals()
{
	printf("4. refused, with words\n");
	Refused({}, "no points", "no point");
	Refused({ { 0, 0, 0 }, { 100, 0, 0 }, { 0, 100, 0 }, { 0, 0, kFarthestPiecePlace + 1 } }, "farthest", "a point past the game's farthest place");
	Refused({ { 0, 0, 0 }, { 100, 0, 0 }, { 0, 100, 0 }, { 100, 100, 0 }, { 50, 70, 0 } }, "flat", "all points in one plane");
	Refused({ { 0, 0, 0 }, { 100, 100, 100 }, { 200, 200, 200 }, { -50, -50, -50 } }, "flat", "all points on one line");
	Refused({ { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 100, 0, 0 } }, "flat", "the same point three times and one more");

	std::vector<PiecePoint> many;

	for (int32_t i = 0; i <= kMostHullPoints; i++)
	{
		many.push_back(PiecePoint{ i % 64, (i / 64) % 64, i / 4096 + (i % 7) });
	}

	Refused(many, "more than", std::to_string(kMostHullPoints + 1) + " different points");
}

// A box from 0 0 0 to 400 100 400 whose top is four triangles down to a point dent mm below its middle (0: flat), each face anticlockwise
// seen from outside
static PieceMesh DentedBox(int32_t dent)
{
	PieceMesh box;
	box.points = BoxCorners(0, 0, 0, 400, 100, 400);
	box.points.push_back(PiecePoint{ 200, 100 - dent, 200 });
	int32_t const faces[9][4] = {
		{ 0, 3, 2, 1 }, { 4, 5, 6, 7 }, { 0, 1, 5, 4 }, { 0, 4, 7, 3 }, { 1, 2, 6, 5 },   // the bottom (z0, z1, y0, x0, x1), as a box's
		{ 3, 7, 8, -1 }, { 7, 6, 8, -1 }, { 6, 2, 8, -1 }, { 2, 3, 8, -1 },               // the top (y1: 3, 7, 6, 2) down to the dent
	};

	for (int f = 0; f < 9; f++)
	{
		PiecePolygon polygon;
		polygon.cornerCount = faces[f][3] < 0 ? 3 : 4;

		for (int k = 0; k < polygon.cornerCount; k++)
		{
			polygon.corners[k].point = faces[f][k];
		}

		box.polygons.push_back(polygon);
	}

	return box;
}

static void Gap()
{
	printf("5. how far the hull stands out past a shape\n");

	for (int32_t dent : { 0, 30, 60 })
	{
		PieceMesh const box = DentedBox(dent);
		PieceMesh hull;
		std::string why;
		bool const made = ShapeHullOf(box.points, &hull, &why);
		double const gap = made ? ShapeHullGap(hull, box) : -1;
		Check(made && ClosedAndWoundAlike(box) && fabs(gap - dent) < 1e-9, "a box 100 mm tall whose top dips " + std::to_string(dent) +
			" mm: its hull stands " + std::to_string(gap) + " mm out past it");
	}
}

int main()
{
	printf("shape_hull_test\n");
	SideOfExactly();
	BoxHull();
	SphereHull();
	Refusals();
	Gap();
	printf("%d checks, %d failed\n", checksRun, checksFailed);

	if (checksRun == 0)
	{
		printf("FAILED nothing was tested\n");
		return 1;
	}

	return checksFailed == 0 ? 0 : 1;
}
