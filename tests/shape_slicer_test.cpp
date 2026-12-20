// The test for openinteng/engine/model/shape_slicer.cpp: a shape broken into pieces by straight cuts (auto-frag). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Every expected number below is worked out by hand from the shapes made here, never from the code under test:
//  1. a box cut once across its middle: two closed halves, each with 8 points and its cut closed, whose places are the halves' middles, and whose
//     points about those places give back the box's own points;
//  2. the same with the box's faces wound the other way: the caps follow the shape's own way;
//  3. a slanted cut: every point the cut makes is in both halves, at the same whole millimetres, so the halves meet with no gap; two edges that
//     cross the plane within a millimetre of each other give one point, and the cut is still closed (found on stock shapes: the sliver of face
//     between two such points had no area, was dropped, and the cut's loop stopped);
//  4. one flat textured quad (an open shell, a pane of glass): cut in two one-polygon pieces, with no cap, the new corners' texture places in
//     proportion, and the shell said to be open;
//  5. a box with no lid (an open shell): cut, no cap;
//  6. the whole slicer: the same settings twice give the same bytes; another seed gives other pieces; the pieces are closed (edge for edge with
//     joinCaps off; with it on, a cap's edge may run past a side face's corner), inside the box,
//     exactly as many as asked for, and their volumes add up to the box's; a shape of 9 separate cubes asked for 3 pieces gives 3 pieces, cut
//     through (not its separate cubes taken as the pieces);
//  7. what is refused, each with words and no pieces: a count of pieces outside 2 to 100, an offCentre outside 0 to 90, a negative thinnest,
//     an empty shape, a polygon of 2 or 5 corners, a corner that isn't a point, a point past the game's farthest place, a texture place that
//     isn't a number, more points than a shape may have, and a thinnest no cut can keep;
//  8. PieceMeshFromShape: the editor's shape and its lists as one mesh (the picture and each corner's place), a 5-corner polygon refused;
//  9. a piece whose middle is within 16 mm of the shape's origin along every axis is placed 16 mm out along y: never a place that comes out
//     0 0 0 at a level's scale, which the game takes as "no place";
// 10. a cap's picture: the one the cut ran over most, laid flat in the cut's own plane at the scale of the faces beside it, so every edge of
//     a cap spans as many texels a millimetre as they do, across the box and on a slant; a plain box's caps stay plain; the whole slicer gives
//     every texture place as a whole number of texels, as the game cuts them;
// 11. a bent 4-cornered polygon (a saddle) and a dented one (a dart) are made two triangles before any cut: the saddle's pieces cover the same
//     area as its two triangles; the dart is split from its inward corner, both triangles wound as it is; 1 mm off the plane stays whole, 2 mm
//     is split;
// 12. a cut face's caps joined: a slab of 10 by 10 quads cut at x = 505 has a cut face of 20 triangles as cut and one quad joined, at its 4
//     real corners, still closed (its edges run past the side faces' corners), the same volume and texture places; a 512-cornered prism cut
//     across keeps every cap edge within 1.5 mm of the side faces; pieces with more polygons than stock's are said in words, never refused;
// 13. the solid is the hull: an open box (no lid) cut as it is has no cut closed; with its hull as the solid, every piece is closed, the
//     volumes add up to the box's, the hull's faces over the hole make the whole lid (800 by 400 mm), and the lid and the cut faces take the
//     box's picture; a box whose top dips 2, 3, 50 or 51 mm (100 mm tall): not said, said with the number, said, refused; a flat pane refused.
// 14. the bound on one slice's work (kMostSlicerWork): a ball of 4,000 triangles (the most a shape may have) cut with its hull as the solid
//     gives 8 pieces within the game's limits (its skin, the hull's faces over its dips with it, holds more polygons than one piece may; every
//     cut of it was passed over before, and the words said "not thick"); a slab of 43 by 43 quads (3,870 polygons) at 100 pieces with its hull
//     as the solid is refused in words, with no pieces, its work past the bound; the same slab at 8 pieces, the same style, is made within it
//     (the control: the refusal is the bound's); a slab of 10 by 10 quads at 8 pieces takes under a hundredth of it.
// 15. an open shape's cuts closed (capOpenShapes): a hut 50 mm thick, open at its floor, cut across has its walls' and roof's band capped
//     (145,000 mm2 a side, facing out of each part) and nothing across its room; off, no cap as before; a room of walls with no thickness facing
//     in has nothing to fill and is said open; a crate with no bottom is closed straight across its floor; the hut cut level (a band with a
//     hole) and two panes through each other (17) are left open and said; the whole slicer caps only where the hut has material, the same bytes
//     twice, every cut left open said; a closed box gives the same bytes with the choice on as off.
// 16. walls that meet inside each other (capOpenShapes): a roof slab 80 mm thick whose side wall's inner face runs on up through the slab (three
//     faces on one edge, as bunky0's walls are made) is cut across: the roof's band, whose one edge faces into the wall, is filled because the
//     wall's cut across that edge is solid all round (153,600 mm2 a side, nothing across the room); with no outer face to the side wall, the
//     wall's cut is not solid, so the roof's band is left open and said (walls meeting inside each other).
// 17. an open shape's cut whose outline crosses itself (capOpenShapes): two slabs whose faces cross at a slant (as bunky0's parts pass through
//     each other) cut across are split at the 2 crossings and capped where either has material (178,200 mm2 a side: both slabs, less their
//     overlap), not where they part, with the crossings as corners of both parts' caps (the seams); with one slab's top along the other's
//     underside (two edges on one line) the cut is left open and said crossed, as before. In 15, two panes through each other are split where
//     they cross and still not capped (no face round it has the material all round), with no seam counted.

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <vector>

#include "shape_slicer.h"

using namespace model;

static int checksFailed = 0;
static int checksRun = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksRun++;

	if (!good)
	{
		checksFailed++;
	}
}

// ----- shapes made by hand -----

static PiecePolygon MadeQuad(int32_t a, int32_t b, int32_t c, int32_t d)
{
	PiecePolygon polygon;
	polygon.cornerCount = 4;
	int32_t const corners[4] = { a, b, c, d };

	for (int i = 0; i < 4; i++)
	{
		polygon.corners[i].point = corners[i];
	}

	polygon.engineType = 0;
	polygon.colour = 0x1234;
	return polygon;
}

// A box from (x0, y0, z0) to (x1, y1, z1), its 6 faces wound so that, seen from outside, the corners go anticlockwise (or the other way).
static PieceMesh MadeBox(int32_t x0, int32_t y0, int32_t z0, int32_t x1, int32_t y1, int32_t z1, bool otherWay)
{
	PieceMesh box;
	box.points = {
		{ x0, y0, z0 }, { x1, y0, z0 }, { x1, y1, z0 }, { x0, y1, z0 },
		{ x0, y0, z1 }, { x1, y0, z1 }, { x1, y1, z1 }, { x0, y1, z1 },
	};
	// each face anticlockwise seen from outside (its normal by the right hand points out)
	int32_t const faces[6][4] = {
		{ 0, 3, 2, 1 },   // z0, facing -z
		{ 4, 5, 6, 7 },   // z1, facing +z
		{ 0, 1, 5, 4 },   // y0, facing -y
		{ 3, 7, 6, 2 },   // y1, facing +y
		{ 0, 4, 7, 3 },   // x0, facing -x
		{ 1, 2, 6, 5 },   // x1, facing +x
	};

	for (int f = 0; f < 6; f++)
	{
		if (otherWay)
		{
			box.polygons.push_back(MadeQuad(faces[f][3], faces[f][2], faces[f][1], faces[f][0]));
		}
		else
		{
			box.polygons.push_back(MadeQuad(faces[f][0], faces[f][1], faces[f][2], faces[f][3]));
		}
	}

	return box;
}

// ----- what is measured on a mesh -----

// Every edge is used once each way: the mesh is closed, and all its faces are wound the same way.
static bool ClosedAndWoundAlike(PieceMesh const &mesh)
{
	std::map<std::pair<int32_t, int32_t>, int> edges;

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		for (int i = 0; i < polygon.cornerCount; i++)
		{
			int32_t const a = polygon.corners[i].point;
			int32_t const b = polygon.corners[(i + 1) % polygon.cornerCount].point;
			edges[std::make_pair(a, b)]++;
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

// Closed even where an edge runs past a corner of the face beside it (a T-junction, as joined caps leave): every edge of every polygon is
// covered from end to end by edges that run the other way beside it, each within 1.5 mm of it all along the part it covers: no gap is wider
static bool Sealed(PieceMesh const &mesh)
{
	struct Segment
	{
		double from[3];
		double to[3];
	};
	std::vector<Segment> edges;

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		for (int k = 0; k < polygon.cornerCount; k++)
		{
			PiecePoint const &p = mesh.points[polygon.corners[k].point];
			PiecePoint const &q = mesh.points[polygon.corners[(k + 1) % polygon.cornerCount].point];
			edges.push_back(Segment{ { (double)p.x, (double)p.y, (double)p.z }, { (double)q.x, (double)q.y, (double)q.z } });
		}
	}

	// how far a point is from the nearest point of a segment
	auto const away = [](double const *point, Segment const &segment) {
		double const d[3] = { segment.to[0] - segment.from[0], segment.to[1] - segment.from[1], segment.to[2] - segment.from[2] };
		double const w[3] = { point[0] - segment.from[0], point[1] - segment.from[1], point[2] - segment.from[2] };
		double const dd = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
		double const t = dd > 0 ? std::min(1.0, std::max(0.0, (w[0] * d[0] + w[1] * d[1] + w[2] * d[2]) / dd)) : 0;
		double const e[3] = { w[0] - t * d[0], w[1] - t * d[1], w[2] - t * d[2] };
		return sqrt(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
	};

	for (Segment const &edge : edges)
	{
		double const d[3] = { edge.to[0] - edge.from[0], edge.to[1] - edge.from[1], edge.to[2] - edge.from[2] };
		double const length = sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);

		if (length == 0)
		{
			return false;
		}

		std::vector<std::pair<double, double>> spans;

		for (Segment const &other : edges)
		{
			// where the other's ends are along this edge; it runs the other way when its end comes before its start
			double const from = ((other.from[0] - edge.from[0]) * d[0] + (other.from[1] - edge.from[1]) * d[1] + (other.from[2] - edge.from[2]) * d[2]) / length;
			double const to = ((other.to[0] - edge.from[0]) * d[0] + (other.to[1] - edge.from[1]) * d[1] + (other.to[2] - edge.from[2]) * d[2]) / length;
			double const low = std::max(0.0, to), high = std::min(length, from);

			if (!(to < from) || high <= low)
			{
				continue;
			}

			// the part of this edge beside it: within 1.5 mm of it at both ends, so all along (the distance from a straight line's points to a
			// segment rises and falls only once)
			double const atLow[3] = { edge.from[0] + d[0] * low / length, edge.from[1] + d[1] * low / length, edge.from[2] + d[2] * low / length };
			double const atHigh[3] = { edge.from[0] + d[0] * high / length, edge.from[1] + d[1] * high / length, edge.from[2] + d[2] * high / length };

			if (away(atLow, other) <= 1.5 && away(atHigh, other) <= 1.5)
			{
				spans.push_back(std::make_pair(low, high));
			}
		}

		std::sort(spans.begin(), spans.end());
		double reached = 0;

		for (auto const &span : spans)
		{
			if (span.first > reached + 0.5)
			{
				break;
			}

			reached = std::max(reached, span.second);
		}

		if (reached < length - 0.5)
		{
			return false;
		}
	}

	return !edges.empty();
}

// Six times the volume the faces enclose (positive when wound anticlockwise seen from outside), with each point moved by place
static double SixVolume(PieceMesh const &mesh, PiecePoint place)
{
	double six = 0;

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		for (int i = 1; i + 1 < polygon.cornerCount; i++)
		{
			PiecePoint const &a = mesh.points[polygon.corners[0].point];
			PiecePoint const &b = mesh.points[polygon.corners[i].point];
			PiecePoint const &c = mesh.points[polygon.corners[i + 1].point];
			double const ax = a.x + place.x, ay = a.y + place.y, az = a.z + place.z;
			double const bx = b.x + place.x, by = b.y + place.y, bz = b.z + place.z;
			double const cx = c.x + place.x, cy = c.y + place.y, cz = c.z + place.z;
			six += ax * (by * cz - bz * cy) - ay * (bx * cz - bz * cx) + az * (bx * cy - by * cx);
		}
	}

	return six;
}

static std::set<std::tuple<int32_t, int32_t, int32_t>> PointsInParent(ShapePiece const &piece)
{
	std::set<std::tuple<int32_t, int32_t, int32_t>> points;

	for (PiecePoint const &point : piece.mesh.points)
	{
		points.insert(std::make_tuple(point.x + piece.place.x, point.y + piece.place.y, point.z + piece.place.z));
	}

	return points;
}

static bool GoodPolygons(PieceMesh const &mesh)
{
	for (PiecePolygon const &polygon : mesh.polygons)
	{
		if (polygon.cornerCount < 3 || polygon.cornerCount > 4)
		{
			return false;
		}

		for (int i = 0; i < polygon.cornerCount; i++)
		{
			int32_t const point = polygon.corners[i].point;

			if (point < 0 || point >= (int32_t)mesh.points.size() || point == polygon.corners[(i + 1) % polygon.cornerCount].point)
			{
				return false;
			}
		}
	}

	return true;
}

static bool SameSliceBytes(SliceResult const &a, SliceResult const &b)
{
	if (a.refused != b.refused || a.openShell != b.openShell || a.pieces.size() != b.pieces.size() || a.cutLines.size() != b.cutLines.size())
	{
		return false;
	}

	for (size_t i = 0; i < a.cutLines.size(); i++)
	{
		if (memcmp(&a.cutLines[i], &b.cutLines[i], sizeof(CutLine)) != 0)
		{
			return false;
		}
	}

	for (size_t p = 0; p < a.pieces.size(); p++)
	{
		ShapePiece const &x = a.pieces[p];
		ShapePiece const &y = b.pieces[p];

		if (memcmp(&x.place, &y.place, sizeof(PiecePoint)) != 0 || x.count != y.count || x.mesh.points.size() != y.mesh.points.size() ||
			x.mesh.polygons.size() != y.mesh.polygons.size())
		{
			return false;
		}

		if (!x.mesh.points.empty() && memcmp(&x.mesh.points[0], &y.mesh.points[0], x.mesh.points.size() * sizeof(PiecePoint)) != 0)
		{
			return false;
		}

		for (size_t i = 0; i < x.mesh.polygons.size(); i++)
		{
			PiecePolygon const &s = x.mesh.polygons[i];
			PiecePolygon const &t = y.mesh.polygons[i];

			if (s.cornerCount != t.cornerCount || s.engineType != t.engineType || s.flags != t.flags || s.picture != t.picture || s.colour != t.colour ||
				s.fromCut != t.fromCut || memcmp(s.corners, t.corners, sizeof(s.corners)) != 0)
			{
				return false;
			}
		}
	}

	return true;
}

// ----- the checks -----

static void BoxCutOnce(bool otherWay)
{
	char const *const way = otherWay ? " (faces wound the other way)" : "";
	PieceMesh const box = MadeBox(900, -50, -25, 1100, 50, 25, otherWay);
	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	// x = 1000: n = (1, 0, 0), d = 1000
	bool const cut = CutMesh(box, SlicePlane{ 1, 0, 0, 1000 }, true, &front, &back, &lines, &why);

	Check(cut && why.empty(), std::string("a box cut across its middle is cut") + way + (why.empty() ? "" : ": " + why));
	Check(front.points.size() == 8 && back.points.size() == 8, std::string("each half has the box's 4 end points and the cut's 4") + way);
	Check(ClosedAndWoundAlike(front) && ClosedAndWoundAlike(back), std::string("each half is closed, every face wound alike, the cut closed by a cap") + way);
	Check(GoodPolygons(front) && GoodPolygons(back), std::string("every polygon has 3 or 4 corners, each a point of its own half") + way);

	int caps = 0;

	for (PiecePolygon const &polygon : front.polygons)
	{
		caps += polygon.fromCut ? 1 : 0;
	}

	Check(caps >= 1, std::string("the front half's cap is said to be one") + way);

	double const whole = SixVolume(box, PiecePoint{ 0, 0, 0 });
	Check(fabs(whole) == 6.0 * 200 * 100 * 50, "the box's own volume is 200 x 100 x 50 (the measure is right)");
	Check(SixVolume(front, PiecePoint{ 0, 0, 0 }) == whole / 2 && SixVolume(back, PiecePoint{ 0, 0, 0 }) == whole / 2,
		std::string("each half holds half the box, wound as the box is") + way);
	Check(lines.size() == 4, std::string("the cut drew 4 lines across the box's 4 sides") + way);

	ShapePiece const frontPiece = PieceAboutItsCentre(front);
	ShapePiece const backPiece = PieceAboutItsCentre(back);
	Check(frontPiece.place.x == 1050 && frontPiece.place.y == 0 && frontPiece.place.z == 0, std::string("the front half's place is its middle, 1050, 0, 0") + way);
	Check(backPiece.place.x == 950 && backPiece.place.y == 0 && backPiece.place.z == 0, std::string("the back half's place is its middle, 950, 0, 0") + way);

	bool about = true;

	for (PiecePoint const &point : frontPiece.mesh.points)
	{
		about = about && (point.x == -50 || point.x == 50) && (point.y == -50 || point.y == 50) && (point.z == -25 || point.z == 25);
	}

	Check(about, std::string("the front half's points are about its middle: x +-50, y +-50, z +-25") + way);

	std::set<std::tuple<int32_t, int32_t, int32_t>> all = PointsInParent(frontPiece);
	std::set<std::tuple<int32_t, int32_t, int32_t>> const backPoints = PointsInParent(backPiece);
	all.insert(backPoints.begin(), backPoints.end());
	Check(all.size() == 12, std::string("the halves at their places give the box's 8 points and the cut's 4, nothing else") + way);
}

static void SlantedCutMeets()
{
	PieceMesh const box = MadeBox(-300, -200, -100, 300, 200, 100, false);
	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	// a plane at a slant whose crossings fall between whole millimetres: 3x + 7y + 11z = 101
	bool const cut = CutMesh(box, SlicePlane{ 3, 7, 11, 101 }, true, &front, &back, &lines, &why);
	Check(cut, "a slanted cut is cut" + (why.empty() ? std::string() : ": " + why));

	std::set<std::tuple<int32_t, int32_t, int32_t>> boxPoints;

	for (PiecePoint const &point : box.points)
	{
		boxPoints.insert(std::make_tuple(point.x, point.y, point.z));
	}

	std::set<std::tuple<int32_t, int32_t, int32_t>> frontMade, backMade;

	for (PiecePoint const &point : front.points)
	{
		if (!boxPoints.count(std::make_tuple(point.x, point.y, point.z)))
		{
			frontMade.insert(std::make_tuple(point.x, point.y, point.z));
		}
	}

	for (PiecePoint const &point : back.points)
	{
		if (!boxPoints.count(std::make_tuple(point.x, point.y, point.z)))
		{
			backMade.insert(std::make_tuple(point.x, point.y, point.z));
		}
	}

	Check(!frontMade.empty() && frontMade == backMade, "every point the cut made is in both halves at the same whole millimetres (" +
		std::to_string(frontMade.size()) + " of them): the halves meet");
	Check(ClosedAndWoundAlike(front) && ClosedAndWoundAlike(back), "both slanted halves are closed and wound alike");

	bool within = true;

	for (auto const &made : frontMade)
	{
		long long const s = 3LL * std::get<0>(made) + 7LL * std::get<1>(made) + 11LL * std::get<2>(made) - 101;
		// a point rounded to whole millimetres is within half a millimetre on each axis: |s| <= (3 + 7 + 11) / 2
		within = within && s >= -10 && s <= 10;
	}

	Check(within, "each point the cut made is on the plane, to within the rounding to whole millimetres");
	double const whole = SixVolume(box, PiecePoint{ 0, 0, 0 });
	double const parts = SixVolume(front, PiecePoint{ 0, 0, 0 }) + SixVolume(back, PiecePoint{ 0, 0, 0 });
	Check(fabs(parts - whole) <= whole * 0.001, "the slanted halves hold the box's volume, to within the rounding");
}

// 3b. A pyramid: its tip at (0, 0, 0), its base at x = 100 with corners (100, 0, 0), (100, 1, 0), (100, 100, 50) and (100, 0, 100). The plane
// x = 10 crosses the edges to the first two at (10, 0, 0) and (10, 0.1, 0): both are the whole millimetres (10, 0, 0), one point. The cut
// across is still a triangle of 50 square millimetres, closed on both sides. (Before, the two points were kept apart, the sliver of face
// between them had no area and was dropped, the loop stopped at one of them, and neither side was closed.)
static void TwoCrossingsOnePlace()
{
	PieceMesh pyramid;
	pyramid.points = { { 0, 0, 0 }, { 100, 1, 0 }, { 100, 0, 0 }, { 100, 0, 100 }, { 100, 100, 50 } };
	pyramid.polygons.push_back(MadeQuad(2, 1, 4, 3));
	int32_t const sides[4][3] = { { 0, 1, 2 }, { 0, 4, 1 }, { 0, 3, 4 }, { 0, 2, 3 } };

	for (auto const &side : sides)
	{
		PiecePolygon polygon = MadeQuad(side[0], side[1], side[2], 0);
		polygon.cornerCount = 3;
		polygon.corners[3] = PieceCorner();
		pyramid.polygons.push_back(polygon);
	}

	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	bool const cut = CutMesh(pyramid, SlicePlane{ 1, 0, 0, 10 }, true, &front, &back, &lines, &why);
	int caps = 0;

	for (PieceMesh const *half : { &front, &back })
	{
		for (PiecePolygon const &polygon : half->polygons)
		{
			caps += polygon.fromCut ? 1 : 0;
		}
	}

	Check(ClosedAndWoundAlike(pyramid), "the pyramid itself is closed");
	Check(cut && ClosedAndWoundAlike(front) && ClosedAndWoundAlike(back) && caps >= 2, "cut where two crossings are one point, both halves are closed by caps (" +
		std::to_string(caps) + " caps)" + (why.empty() ? "" : ": " + why));
	Check(front.points.size() == 7 && back.points.size() == 4, "the far half holds the 4 base corners and 3 points the cut made, the tip half the tip and the same 3 (" +
		std::to_string(front.points.size()) + " and " + std::to_string(back.points.size()) + ")");
}

static void PaneCutInTwo()
{
	PieceMesh pane;
	pane.points = { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 100, 0 }, { 0, 100, 0 } };
	PiecePolygon glass = MadeQuad(0, 1, 2, 3);
	glass.picture = 3;
	glass.colour = 0;
	glass.engineType = 6;
	float const uv[4][2] = { { 0, 0 }, { 200, 0 }, { 200, 100 }, { 0, 100 } };

	for (int i = 0; i < 4; i++)
	{
		glass.corners[i].u = uv[i][0];
		glass.corners[i].v = uv[i][1];
	}

	pane.polygons.push_back(glass);

	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	bool const cut = CutMesh(pane, SlicePlane{ 1, 0, 0, 30 }, true, &front, &back, &lines, &why);
	Check(cut, "a pane of glass is cut" + (why.empty() ? std::string() : ": " + why));
	Check(front.polygons.size() == 1 && back.polygons.size() == 1, "each part of the pane is one polygon (glass to the game), with no cap");
	Check(lines.size() == 1, "the cut drew one line across the pane");

	bool places = back.polygons.size() == 1 && front.polygons.size() == 1;

	for (PieceMesh const *part : { &front, &back })
	{
		for (int i = 0; places && i < part->polygons[0].cornerCount; i++)
		{
			PieceCorner const &corner = part->polygons[0].corners[i];
			PiecePoint const &point = part->points[corner.point];
			// u was 2 texels a millimetre along x, v 1 along y
			places = places && corner.u == 2.0f * point.x && corner.v == 1.0f * point.y;
		}

		places = places && part->polygons[0].picture == 3 && part->polygons[0].engineType == 6 && !part->polygons[0].fromCut;
	}

	Check(places, "every corner's texture place is in proportion (the new corners at x = 30 have u = 60), and the picture and type are kept");

	SliceSettings settings;
	settings.pieces = 2;
	settings.thinnest = 1;
	SliceResult const result = SliceShape(pane, settings);
	Check(result.refused.empty() && result.openShell, "the slicer says a lone pane is an open shell" + (result.refused.empty() ? std::string() : ": " + result.refused));

	bool onePolygon = result.pieces.size() >= 2;

	for (ShapePiece const &piece : result.pieces)
	{
		onePolygon = onePolygon && piece.mesh.polygons.size() == 1;
	}

	Check(onePolygon, "and breaks it into shards of one polygon each");
}

static void OpenBoxNoCap()
{
	PieceMesh box = MadeBox(0, 0, 0, 100, 100, 100, false);
	box.polygons.erase(box.polygons.begin() + 1);   // no lid
	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	bool const cut = CutMesh(box, SlicePlane{ 1, 0, 0, 50 }, true, &front, &back, &lines, &why);
	bool capped = false;

	for (PieceMesh const *part : { &front, &back })
	{
		for (PiecePolygon const &polygon : part->polygons)
		{
			capped = capped || polygon.fromCut;
		}
	}

	Check(cut && !capped, "a box with no lid is cut, and no cap is made across its open cut");
	Check(front.polygons.size() == 4 && back.polygons.size() == 4, "each half of the open box keeps its 4 split faces and no more");
}

static void WholeSlicer()
{
	PieceMesh const box = MadeBox(-400, -300, -200, 400, 300, 200, false);
	SliceSettings settings;
	settings.seed = 7;
	settings.pieces = 6;
	SliceResult const first = SliceShape(box, settings);
	SliceResult const again = SliceShape(box, settings);
	Check(first.refused.empty(), "six pieces of a box are made" + (first.refused.empty() ? std::string() : ": " + first.refused));
	Check(SameSliceBytes(first, again), "the same box, settings and seed give the same pieces, byte for byte");
	Check(!first.openShell, "a closed box is not said to be open");
	Check(first.pieces.size() == 6, "exactly the 6 pieces asked for (" + std::to_string(first.pieces.size()) + ")");
	Check(!first.cutLines.empty(), "the cuts' lines are given for the screen");

	bool closed = true;
	bool inside = true;
	bool polygons = true;
	double volume = 0;

	for (ShapePiece const &piece : first.pieces)
	{
		closed = closed && Sealed(piece.mesh);
		polygons = polygons && GoodPolygons(piece.mesh) && piece.count == 1;
		volume += SixVolume(piece.mesh, piece.place);

		for (PiecePoint const &point : piece.mesh.points)
		{
			inside = inside && point.x + piece.place.x >= -400 && point.x + piece.place.x <= 400 && point.y + piece.place.y >= -300 &&
				point.y + piece.place.y <= 300 && point.z + piece.place.z >= -200 && point.z + piece.place.z <= 200;
		}
	}

	double const whole = SixVolume(box, PiecePoint{ 0, 0, 0 });
	Check(closed, "every piece is closed (a joined cap's edge may run past a side face's corner), its cuts capped, its faces wound alike");
	Check(polygons, "every piece's polygons have 3 or 4 corners, each a point of the piece, and each piece is thrown once");
	Check(inside, "every piece at its place is inside the box");
	Check(fabs(volume - whole) <= whole * 0.001, "the pieces' volumes add up to the box's, to within the rounding");

	SliceSettings asCutSettings = settings;
	asCutSettings.joinCaps = false;
	SliceResult const asCut = SliceShape(box, asCutSettings);
	bool edgeForEdge = asCut.refused.empty() && asCut.pieces.size() == 6;

	for (ShapePiece const &piece : asCut.pieces)
	{
		edgeForEdge = edgeForEdge && ClosedAndWoundAlike(piece.mesh);
	}

	Check(edgeForEdge, "with joinCaps off, every piece is closed edge for edge (each edge met once the other way round)");
	Check(first.capPolygons <= first.capPolygonsAsCut && first.capPolygonsAsCut == asCut.capPolygons,
		"joined, no more caps than as cut, from the same cuts (" + std::to_string(asCut.capPolygons) + " -> " + std::to_string(first.capPolygons) + ")");

	if (!first.pieces.empty())
	{
		// the measure's own control: the piece's biggest polygon taken out leaves a hole far wider than 1.5 mm
		PieceMesh holed = first.pieces[0].mesh;
		size_t biggest = 0;
		double most = -1;

		for (size_t i = 0; i < holed.polygons.size(); i++)
		{
			PiecePolygon const &polygon = holed.polygons[i];
			double normal[3] = { 0, 0, 0 };

			for (int k = 0; k < polygon.cornerCount; k++)
			{
				PiecePoint const &p = holed.points[polygon.corners[k].point];
				PiecePoint const &q = holed.points[polygon.corners[(k + 1) % polygon.cornerCount].point];
				normal[0] += ((double)p.y - q.y) * ((double)p.z + q.z);
				normal[1] += ((double)p.z - q.z) * ((double)p.x + q.x);
				normal[2] += ((double)p.x - q.x) * ((double)p.y + q.y);
			}

			double const area = sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);

			if (area > most)
			{
				most = area;
				biggest = i;
			}
		}

		holed.polygons.erase(holed.polygons.begin() + (long)biggest);
		Check(!Sealed(holed), "a piece with its biggest polygon taken out is not said to be closed (the measure's own control)");
	}

	settings.seed = 8;
	SliceResult const other = SliceShape(box, settings);
	Check(other.refused.empty() && !SameSliceBytes(first, other), "another seed gives other pieces");

	settings.seed = 7;
	settings.closeCuts = false;
	SliceResult const open = SliceShape(box, settings);
	bool capped = false;

	for (ShapePiece const &piece : open.pieces)
	{
		for (PiecePolygon const &polygon : piece.mesh.polygons)
		{
			capped = capped || polygon.fromCut;
		}
	}

	Check(open.refused.empty() && !capped, "with closeCuts off, no cap is made");

	// 9 separate cubes of 100 mm, 200 mm apart in a 3 by 3 square: the slicer used to take each cube as a piece and make no cut at all
	PieceMesh cubes;
	double cubesVolume = 0;

	for (int32_t row = 0; row < 3; row++)
	{
		for (int32_t column = 0; column < 3; column++)
		{
			PieceMesh const cube = MadeBox(row * 200, 0, column * 200, row * 200 + 100, 100, column * 200 + 100, false);
			int32_t const first = (int32_t)cubes.points.size();
			cubes.points.insert(cubes.points.end(), cube.points.begin(), cube.points.end());
			cubesVolume += SixVolume(cube, PiecePoint{ 0, 0, 0 });

			for (PiecePolygon polygon : cube.polygons)
			{
				for (int k = 0; k < polygon.cornerCount; k++)
				{
					polygon.corners[k].point += first;
				}

				cubes.polygons.push_back(polygon);
			}
		}
	}

	SliceSettings three;
	three.seed = 7;
	three.pieces = 3;
	SliceResult const cut = SliceShape(cubes, three);
	double cutVolume = 0;

	for (ShapePiece const &piece : cut.pieces)
	{
		cutVolume += SixVolume(piece.mesh, piece.place);
	}

	Check(cut.refused.empty() && cut.pieces.size() == 3, "9 separate cubes asked for 3 pieces give 3 pieces (" + std::to_string(cut.pieces.size()) + ")" +
		(cut.refused.empty() ? std::string() : ": " + cut.refused));
	Check(!cut.cutLines.empty(), "made by cuts: the cuts' lines are given");
	Check(fabs(cutVolume - cubesVolume) <= cubesVolume * 0.001, "and the 3 pieces' volumes add up to the 9 cubes'");
}

static void Refused(PieceMesh const &mesh, SliceSettings const &settings, std::string const &what)
{
	SliceResult const result = SliceShape(mesh, settings);
	Check(!result.refused.empty() && result.pieces.empty() && result.cutLines.empty(), what + " is refused, with words and nothing else (" + result.refused + ")");
}

static void Refusals()
{
	PieceMesh const box = MadeBox(0, 0, 0, 100, 100, 100, false);
	SliceSettings settings;

	settings.pieces = 1;
	Refused(box, settings, "1 piece");
	settings.pieces = kMostPieces + 1;
	Refused(box, settings, "101 pieces");
	settings = SliceSettings();
	settings.offCentre = 91;
	Refused(box, settings, "an offCentre of 91");
	settings.offCentre = -1;
	Refused(box, settings, "an offCentre of -1");
	settings = SliceSettings();
	settings.thinnest = -1;
	Refused(box, settings, "a negative thinnest");
	settings = SliceSettings();
	Refused(PieceMesh(), settings, "an empty shape");

	PieceMesh two = box;
	two.polygons[0].cornerCount = 2;
	Refused(two, settings, "a polygon of 2 corners");
	PieceMesh five = box;
	five.polygons[0].cornerCount = 5;
	Refused(five, settings, "a polygon of 5 corners");
	PieceMesh missing = box;
	missing.polygons[0].corners[2].point = 8;
	Refused(missing, settings, "a corner that isn't one of the points");
	PieceMesh below = box;
	below.polygons[0].corners[2].point = -1;
	Refused(below, settings, "a corner numbered -1");
	PieceMesh far = box;
	far.points[6].x = kFarthestPiecePlace + 1;
	Refused(far, settings, "a point past the game's farthest place");
	PieceMesh nan = box;
	nan.polygons[0].corners[0].u = NAN;
	Refused(nan, settings, "a texture place that isn't a number");
	PieceMesh many = box;
	many.points.resize(kMostPiecePoints + 1, PiecePoint{ 0, 0, 0 });
	Refused(many, settings, "more points than one shape may have");

	settings.thinnest = 1000;
	Refused(box, settings, "a thinnest no cut of a 100 mm box can keep");
}

static void FromTheEditorsShape()
{
	ShapeModel shape = {};
	shape.points = { { 0, 0, 0 }, { 10, 0, 0 }, { 10, 10, 0 }, { 0, 10, 0 } };
	ShapePolygon quad = {};
	quad.engineType = 6;   // a textured type
	quad.flags = 0x20;
	quad.colour = MakePolygonColour(2, 1);
	quad.cornerCount = 4;
	int32_t const corners[5] = { 0, 1, 2, 3, -1 };
	memcpy(quad.corners, corners, sizeof(corners));
	shape.polygons.push_back(quad);
	ShapePolygon plain = quad;
	plain.engineType = 0;
	plain.colour = 0x00ff00;
	plain.cornerCount = 3;
	shape.polygons.push_back(plain);

	std::vector<UvList> lists(2);
	lists[0].cornerCount = 0;
	lists[1].cornerCount = 4;
	float const uv[4][2] = { { 1, 2 }, { 3, 4 }, { 5, 6 }, { 7, 8 } };

	for (int i = 0; i < 4; i++)
	{
		lists[1].corners[i].u = uv[i][0];
		lists[1].corners[i].v = uv[i][1];
	}

	PieceMesh mesh;
	std::string why;
	bool const made = PieceMeshFromShape(shape, lists, &mesh, &why);
	Check(made && mesh.points.size() == 4 && mesh.polygons.size() == 2, "the editor's shape is taken as one mesh" + (why.empty() ? std::string() : ": " + why));

	if (made && mesh.polygons.size() == 2)
	{
		PiecePolygon const &a = mesh.polygons[0];
		bool places = a.cornerCount == 4 && a.picture == 2 && a.engineType == 6 && a.flags == 0x20;

		for (int i = 0; i < 4; i++)
		{
			places = places && a.corners[i].point == i && a.corners[i].u == uv[i][0] && a.corners[i].v == uv[i][1];
		}

		Check(places, "the textured quad keeps its picture (2), type, flags and each corner's place from its list");
		PiecePolygon const &b = mesh.polygons[1];
		Check(b.cornerCount == 3 && b.picture == -1 && b.colour == 0x00ff00, "the plain triangle keeps its colour word and has no picture");
	}

	ShapeModel five = shape;
	five.polygons[0].cornerCount = 5;
	five.polygons[0].corners[4] = 0;
	bool const fiveTaken = PieceMeshFromShape(five, lists, &mesh, &why);
	Check(!fiveTaken && !why.empty() && mesh.polygons.empty(), "a 5-corner polygon is refused, with words, and no mesh (" + why + ")");
}

// 9. A part whose middle is within 16 mm of the shape's origin along every axis is placed 16 mm from it along y, its points moved the other
// way to match: the game cuts a place times the level's scale toward 0 and throws a piece whose place comes out 0 0 0 from a random place
// (bh_debris.cpp MakeFragments), and at the least scale, 1/16, only 16 or more stays (kPlaceSafeAtEveryScale). A part farther out keeps its
// middle.
static bool SameBoxMovedBy(PieceMesh const &part, ShapePiece const &piece, int32_t dy)
{
	bool same = piece.mesh.points.size() == part.points.size();

	for (size_t i = 0; same && i < part.points.size(); i++)
	{
		same = piece.mesh.points[i].x + piece.place.x == part.points[i].x && piece.mesh.points[i].y + piece.place.y == part.points[i].y &&
			piece.mesh.points[i].z + piece.place.z == part.points[i].z && piece.mesh.points[i].y == part.points[i].y - dy;
	}

	return same;
}

static void PlaceNeverAllZeros()
{
	printf("9. a piece's place never comes out 0 0 0 at a level's scale\n");

	PieceMesh const centred = MadeBox(-10, -20, -30, 10, 20, 30, false);
	ShapePiece const piece = PieceAboutItsCentre(centred);
	Check(piece.place.x == 0 && piece.place.y == 16 && piece.place.z == 0 && SameBoxMovedBy(centred, piece, 16),
		"a box about the origin is placed at (0, 16, 0), its points moved by -16 in y: the same box in the same place");

	PieceMesh const near = MadeBox(0, 0, 0, 10, 20, 30, false);
	ShapePiece const nearPiece = PieceAboutItsCentre(near);
	Check(nearPiece.place.x == 5 && nearPiece.place.y == 16 && nearPiece.place.z == 15 && SameBoxMovedBy(near, nearPiece, 16),
		"a box from (0, 0, 0) to (10, 20, 30), middle (5, 10, 15), is placed at (5, 16, 15): at the scale 0.8 its middle would come out 4 8 12, at 1/16 0 0 0");

	PieceMesh const above = MadeBox(0, -20, 0, 10, 10, 30, false);
	ShapePiece const abovePiece = PieceAboutItsCentre(above);
	Check(abovePiece.place.x == 5 && abovePiece.place.y == -16 && abovePiece.place.z == 15 && SameBoxMovedBy(above, abovePiece, -16),
		"a box whose middle is 5 mm above (y -5) is placed 16 mm above, at (5, -16, 15)");

	PieceMesh const far = MadeBox(0, 0, 0, 10, 40, 30, false);
	ShapePiece const farPiece = PieceAboutItsCentre(far);
	Check(farPiece.place.x == 5 && farPiece.place.y == 20 && farPiece.place.z == 15 && SameBoxMovedBy(far, farPiece, 20),
		"a box from (0, 0, 0) to (10, 40, 30) keeps its middle (5, 20, 15)");
}

// 10. A box whose faces at z0 and z1 hold picture 5 (type 7) at 2 texels a millimetre, and its other 4 faces picture 9 (type 6) at 4. Cut
// across x, the cut runs 200 mm over picture 5 and 100 mm over picture 9: each cap takes picture 5 and type 7, and every edge of a cap
// spans 2 texels a millimetre, as the faces beside it do. On a slant (x + y + z = 1000) every cap's edge spans its picture's texels a
// millimetre too: the picture is laid in the cut's own plane, never stretched. Allowed off: one millimetre's worth of texels, as the cut's
// new points are whole millimetres, up to half a millimetre off the plane.
static PieceMesh TexturedBox()
{
	PieceMesh box = MadeBox(900, -50, -25, 1100, 50, 25, false);
	int const facing[6] = { 2, 2, 1, 1, 0, 0 };   // the axis each face faces along (MadeBox's order: z0, z1, y0, y1, x0, x1)

	for (size_t f = 0; f < box.polygons.size(); f++)
	{
		PiecePolygon &face = box.polygons[f];
		bool const five = facing[f] == 2;
		double const density = five ? 2 : 4;
		face.picture = five ? 5 : 9;
		face.engineType = five ? 7 : 6;
		face.colour = 0;

		for (int k = 0; k < face.cornerCount; k++)
		{
			PiecePoint const &point = box.points[face.corners[k].point];
			int32_t const at[3] = { point.x, point.y, point.z };
			face.corners[k].u = (float)(at[(facing[f] + 1) % 3] * density);
			face.corners[k].v = (float)(at[(facing[f] + 2) % 3] * density);
		}
	}

	return box;
}

// Whether every cap of the half has the picture and type, starts at texel 0, and spans its picture's texels a millimetre along every edge
static bool CapsLaidRight(PieceMesh const &half, int32_t picture, int32_t engineType, double density, int *caps)
{
	bool good = true;
	double lowU = 1e9, lowV = 1e9;
	*caps = 0;

	for (PiecePolygon const &cap : half.polygons)
	{
		if (!cap.fromCut)
		{
			continue;
		}

		(*caps)++;
		good = good && cap.picture == picture && cap.engineType == engineType && cap.cornerCount == 3;

		for (int k = 0; k < cap.cornerCount; k++)
		{
			PieceCorner const &a = cap.corners[k];
			PieceCorner const &b = cap.corners[(k + 1) % cap.cornerCount];
			PiecePoint const &pa = half.points[a.point];
			PiecePoint const &pb = half.points[b.point];
			double const dx = (double)pb.x - pa.x, dy = (double)pb.y - pa.y, dz = (double)pb.z - pa.z;
			double const length = sqrt(dx * dx + dy * dy + dz * dz);
			double const texels = sqrt(((double)b.u - a.u) * ((double)b.u - a.u) + ((double)b.v - a.v) * ((double)b.v - a.v));
			good = good && fabs(texels - density * length) <= density * 1.0 + 0.001;
			lowU = std::min(lowU, (double)a.u);
			lowV = std::min(lowV, (double)a.v);
		}
	}

	return good && *caps > 0 && fabs(lowU) < 0.001 && fabs(lowV) < 0.001;
}

static void TexturedCaps()
{
	printf("10. a cap's picture, laid in the cut's plane\n");

	PieceMesh const box = TexturedBox();
	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	bool const cut = CutMesh(box, SlicePlane{ 1, 0, 0, 1000 }, true, &front, &back, &lines, &why);
	int frontCaps = 0, backCaps = 0;
	bool const frontGood = cut && CapsLaidRight(front, 5, 7, 2.0, &frontCaps);
	bool const backGood = cut && CapsLaidRight(back, 5, 7, 2.0, &backCaps);
	Check(frontGood && backGood, "cut across: each half's caps (" + std::to_string(frontCaps) + " and " + std::to_string(backCaps) +
		") take picture 5 and type 7, the cut's most, start at texel 0, and span 2 texels a millimetre along every edge" + (why.empty() ? "" : ": " + why));

	bool const slanted = CutMesh(box, SlicePlane{ 1, 1, 1, 1000 }, true, &front, &back, &lines, &why);
	int32_t picture = -1;

	for (PiecePolygon const &polygon : front.polygons)
	{
		picture = polygon.fromCut ? polygon.picture : picture;
	}

	bool const slantGood = slanted && (picture == 5 || picture == 9) && CapsLaidRight(front, picture, picture == 5 ? 7 : 6, picture == 5 ? 2.0 : 4.0, &frontCaps) &&
		CapsLaidRight(back, picture, picture == 5 ? 7 : 6, picture == 5 ? 2.0 : 4.0, &backCaps);
	Check(slantGood, "cut on a slant: picture " + std::to_string(picture) + " on every cap, at its own texels a millimetre along every edge, not stretched" +
		(why.empty() ? "" : ": " + why));

	PieceMesh const plain = MadeBox(900, -50, -25, 1100, 50, 25, false);
	bool const plainCut = CutMesh(plain, SlicePlane{ 1, 0, 0, 1000 }, true, &front, &back, &lines, &why);
	bool plainCaps = plainCut;
	int counted = 0;

	for (PiecePolygon const &cap : front.polygons)
	{
		if (cap.fromCut)
		{
			counted++;
			plainCaps = plainCaps && cap.picture == -1 && cap.colour == 0x1234 && cap.corners[0].u == 0 && cap.corners[0].v == 0;
		}
	}

	Check(plainCaps && counted > 0, "a plain box's caps keep its colour and have no picture");

	SliceSettings eight;
	SliceResult const sliced = SliceShape(box, eight);
	bool whole = sliced.refused.empty() && sliced.pieces.size() == 8;
	int fractions = 0;

	for (ShapePiece const &piece : sliced.pieces)
	{
		for (PiecePolygon const &polygon : piece.mesh.polygons)
		{
			for (int k = 0; k < polygon.cornerCount; k++)
			{
				fractions += (polygon.corners[k].u != floorf(polygon.corners[k].u) || polygon.corners[k].v != floorf(polygon.corners[k].v)) ? 1 : 0;
			}
		}
	}

	Check(whole && fractions == 0, "the textured box sliced into the default 8 pieces: every texture place a whole number of texels (" + std::to_string(fractions) +
		" not)" + (sliced.refused.empty() ? "" : ": " + sliced.refused));
}

// 11. The area a mesh's polygons cover, each as a fan from its first corner: the sum of the triangles' areas, and the sum of their z turns
static void AreasOf(PieceMesh const &mesh, double *area, double *zTurn, bool *allPositiveZ)
{
	for (PiecePolygon const &polygon : mesh.polygons)
	{
		PiecePoint const &o = mesh.points[polygon.corners[0].point];

		for (int k = 1; k + 1 < polygon.cornerCount; k++)
		{
			PiecePoint const &b = mesh.points[polygon.corners[k].point];
			PiecePoint const &c = mesh.points[polygon.corners[k + 1].point];
			double const u[3] = { (double)b.x - o.x, (double)b.y - o.y, (double)b.z - o.z };
			double const v[3] = { (double)c.x - o.x, (double)c.y - o.y, (double)c.z - o.z };
			double const n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
			*area += sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) / 2;
			*zTurn += n[2] / 2;
			*allPositiveZ = *allPositiveZ && n[2] > 0;
		}
	}
}

static void BentAndDentedQuads()
{
	printf("11. bent and dented 4-cornered polygons, made two triangles before a cut\n");

	// a saddle: its 4th corner 100 mm off the plane of its first three; as two triangles (0, 1, 2) and (0, 2, 3) it covers 2 x 8660.25 mm2
	PieceMesh saddle;
	saddle.points = { { 0, 0, 0 }, { 100, 0, 100 }, { 100, 100, 0 }, { 0, 100, 100 } };
	saddle.polygons.push_back(MadeQuad(0, 1, 2, 3));
	SliceSettings two;
	two.pieces = 2;
	two.thinnest = 1;
	SliceResult const cutSaddle = SliceShape(saddle, two);
	double saddleArea = 0, ignoredTurn = 0;
	bool ignoredWay = true;

	for (ShapePiece const &piece : cutSaddle.pieces)
	{
		AreasOf(piece.mesh, &saddleArea, &ignoredTurn, &ignoredWay);
	}

	double const saddleWhole = 2 * 8660.254;
	Check(cutSaddle.refused.empty() && cutSaddle.pieces.size() == 2 && fabs(saddleArea - saddleWhole) <= saddleWhole * 0.01,
		"a saddle cut in 2: its pieces cover its two triangles' area, " + std::to_string((int)saddleWhole) + " mm2 (" + std::to_string((int)saddleArea) + ")" +
		(cutSaddle.refused.empty() ? "" : ": " + cutSaddle.refused));

	// a dart, flat at z = 0, wound so its turn about z is positive: its 4th corner (30, 50) is turned inward, so it is split from there into
	// (3, 0, 1) and (3, 1, 2), each wound as the dart; the plain fan from its first corner would give (0, 2, 3), wound the other way
	PieceMesh dart;
	dart.points = { { 0, 0, 0 }, { 100, 50, 0 }, { 0, 100, 0 }, { 30, 50, 0 } };
	dart.polygons.push_back(MadeQuad(0, 1, 2, 3));
	PieceMesh const split = SlicerFlatAndConvex(dart);
	double dartArea = 0, dartTurn = 0;
	bool dartWay = true;
	AreasOf(split, &dartArea, &dartTurn, &dartWay);
	bool const fromInward = split.polygons.size() == 2 && split.polygons[0].cornerCount == 3 && split.polygons[0].corners[0].point == 3 &&
		split.polygons[0].corners[1].point == 0 && split.polygons[0].corners[2].point == 1 && split.polygons[1].corners[0].point == 3 &&
		split.polygons[1].corners[1].point == 1 && split.polygons[1].corners[2].point == 2;
	Check(fromInward && dartWay && fabs(dartArea - 3500) < 0.001, "a dart is split from its inward corner: (3, 0, 1) and (3, 1, 2), 3500 mm2, both wound as the dart");

	// a flat square, and one with a corner bent 1 mm up (not more than a millimetre): both stay one polygon
	PieceMesh square;
	square.points = { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 100, 0 }, { 0, 100, 1 } };
	square.polygons.push_back(MadeQuad(0, 1, 2, 3));
	bool const slightKept = SlicerFlatAndConvex(square).polygons.size() == 1;
	square.points[3].z = 2;
	bool const bentSplit = SlicerFlatAndConvex(square).polygons.size() == 2;
	Check(slightKept && bentSplit, "a square with a corner 1 mm off its plane stays one polygon; 2 mm off, it is made two triangles");
}

// ----- 12. a cut face's caps made into as few polygons as their outline needs -----

static PiecePolygon MadeTriangle(int32_t a, int32_t b, int32_t c)
{
	PiecePolygon polygon = MadeQuad(a, b, c, c);
	polygon.cornerCount = 3;
	polygon.corners[3] = PieceCorner();
	return polygon;
}

// Picture 3 on every face, 2 texels a millimetre along the two axes its face doesn't face along (the axis its first and third corners share)
static void Textured(PieceMesh *mesh)
{
	for (PiecePolygon &face : mesh->polygons)
	{
		PiecePoint const &p0 = mesh->points[face.corners[0].point];
		PiecePoint const &p2 = mesh->points[face.corners[2].point];
		int const facing = p0.y == p2.y ? 1 : (p0.z == p2.z ? 2 : 0);
		face.picture = 3;
		face.engineType = 6;
		face.colour = 0;

		for (int k = 0; k < face.cornerCount; k++)
		{
			PiecePoint const &point = mesh->points[face.corners[k].point];
			int32_t const at[3] = { point.x, point.y, point.z };
			face.corners[k].u = (float)(at[(facing + 1) % 3] * 2);
			face.corners[k].v = (float)(at[(facing + 2) % 3] * 2);
		}
	}
}

// A slab from 0 0 0 to 1000 100 1000 mm whose top and bottom are each 10 by 10 quads of 100 mm and whose 4 sides are 10 quads each, all
// sharing their points, each face anticlockwise seen from outside
static PieceMesh GridSlab()
{
	PieceMesh slab;
	auto const at = [](int32_t i, int32_t j, int32_t level) { return (level * 11 + i) * 11 + j; };

	for (int32_t level = 0; level < 2; level++)
	{
		for (int32_t i = 0; i <= 10; i++)
		{
			for (int32_t j = 0; j <= 10; j++)
			{
				slab.points.push_back(PiecePoint{ i * 100, level * 100, j * 100 });
			}
		}
	}

	for (int32_t i = 0; i < 10; i++)
	{
		for (int32_t j = 0; j < 10; j++)
		{
			slab.polygons.push_back(MadeQuad(at(i, j, 1), at(i, j + 1, 1), at(i + 1, j + 1, 1), at(i + 1, j, 1)));   // top, facing +y
			slab.polygons.push_back(MadeQuad(at(i, j, 0), at(i + 1, j, 0), at(i + 1, j + 1, 0), at(i, j + 1, 0)));   // bottom, facing -y
		}

		slab.polygons.push_back(MadeQuad(at(i, 0, 0), at(i, 0, 1), at(i + 1, 0, 1), at(i + 1, 0, 0)));       // z 0, facing -z
		slab.polygons.push_back(MadeQuad(at(i, 10, 0), at(i + 1, 10, 0), at(i + 1, 10, 1), at(i, 10, 1)));   // z 1000, facing +z
		slab.polygons.push_back(MadeQuad(at(0, i, 0), at(0, i + 1, 0), at(0, i + 1, 1), at(0, i, 1)));       // x 0, facing -x
		slab.polygons.push_back(MadeQuad(at(10, i, 0), at(10, i, 1), at(10, i + 1, 1), at(10, i + 1, 0)));   // x 1000, facing +x
	}

	Textured(&slab);
	return slab;
}

// A prism 100 mm tall (y 0 to 100) whose outline is 512 corners on a circle of 1000 mm about the y axis, at whole millimetres: a side quad for
// each, and a fan of triangles from the middle for its top and its bottom
static PieceMesh FinePrism()
{
	PieceMesh prism;
	int32_t const sides = 512;

	for (int32_t level = 0; level < 2; level++)
	{
		for (int32_t k = 0; k < sides; k++)
		{
			double const angle = 6.283185307179586 * k / sides;
			prism.points.push_back(PiecePoint{ (int32_t)floor(1000 * cos(angle) + 0.5), level * 100, (int32_t)floor(1000 * sin(angle) + 0.5) });
		}
	}

	prism.points.push_back(PiecePoint{ 0, 0, 0 });
	prism.points.push_back(PiecePoint{ 0, 100, 0 });

	for (int32_t k = 0; k < sides; k++)
	{
		int32_t const next = (k + 1) % sides;
		prism.polygons.push_back(MadeQuad(k, sides + k, sides + next, next));          // the side, facing out
		prism.polygons.push_back(MadeTriangle(2 * sides + 1, sides + next, sides + k));   // the top, facing +y
		prism.polygons.push_back(MadeTriangle(2 * sides, k, next));                       // the bottom, facing -y
	}

	return prism;
}

static int CapsIn(PieceMesh const &mesh)
{
	int caps = 0;

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		caps += polygon.fromCut ? 1 : 0;
	}

	return caps;
}

// Every cap corner's texture place, by its place in space; false when one place has two
static bool CapPlaces(PieceMesh const &mesh, std::map<std::tuple<int32_t, int32_t, int32_t>, std::pair<float, float>> *places)
{
	bool one = true;

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		for (int k = 0; polygon.fromCut && k < polygon.cornerCount; k++)
		{
			PiecePoint const &point = mesh.points[polygon.corners[k].point];
			std::pair<float, float> const uv(polygon.corners[k].u, polygon.corners[k].v);
			auto const known = places->emplace(std::make_tuple(point.x, point.y, point.z), uv);
			one = one && known.first->second == uv;
		}
	}

	return one;
}

// Each side of the cut with its caps numbered as SliceShape numbers the first cut's
static void NumberedAsTheFirstCut(PieceMesh *front, PieceMesh *back)
{
	for (PieceMesh *side : { front, back })
	{
		for (PiecePolygon &polygon : side->polygons)
		{
			polygon.capOfCut = polygon.fromCut ? 1 : -1;
		}
	}
}

static void JoinedCaps()
{
	printf("12. a cut face's caps made into as few polygons as their outline needs\n");
	PieceMesh const slab = GridSlab();
	Check(ClosedAndWoundAlike(slab) && slab.polygons.size() == 240, "the grid slab is closed and wound alike, 240 polygons");

	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	bool const cut = CutMesh(slab, SlicePlane{ 1, 0, 0, 505 }, true, &front, &back, &lines, &why);
	Check(cut, "the slab is cut at x = 505" + (cut ? std::string() : ": " + why));
	NumberedAsTheFirstCut(&front, &back);

	for (PieceMesh const *side : { &front, &back })
	{
		PieceMesh const joined = SlicerJoinedCaps(*side, 1);
		int const asCut = CapsIn(*side);
		int const now = CapsIn(joined);
		printf("  a side of the slab: %d caps as cut, %d joined; %zu polygons in all as cut, %zu joined\n", asCut, now, side->polygons.size(),
			joined.polygons.size());

		// by hand: the cut face is 1000 by 100 mm at x = 505; it crosses the top's and the bottom's 11 lines across z (z = 0, 100 ... 1000), so its
		// outline has 22 corners and is cut into 20 triangles; 18 of those corners are in straight runs, and its 4 real corners make one quad
		Check(asCut == 20, "as cut, the slab's cut face is 20 triangles (" + std::to_string(asCut) + ")");
		bool corners = now == 1;

		for (PiecePolygon const &polygon : joined.polygons)
		{
			for (int k = 0; polygon.fromCut && k < polygon.cornerCount; k++)
			{
				PiecePoint const &point = joined.points[polygon.corners[k].point];
				corners = corners && polygon.cornerCount == 4 && point.x == 505 && (point.y == 0 || point.y == 100) && (point.z == 0 || point.z == 1000);
			}
		}

		Check(corners, "joined, it is one 4-cornered polygon at the face's 4 real corners (" + std::to_string(now) + " polygons)");
		Check(GoodPolygons(joined), "joined: every polygon has 3 or 4 corners, each a point of the piece");
		Check(Sealed(joined), "joined: still closed, the cap's long edges running past the side faces' corners");
		Check(!ClosedAndWoundAlike(joined), "joined: the side faces' corners along the cut are not the cap's (the T-junctions the code says it leaves)");
		double const volume = SixVolume(*side, PiecePoint{ 0, 0, 0 });
		Check(fabs(SixVolume(joined, PiecePoint{ 0, 0, 0 }) - volume) <= fabs(volume) * 1e-9, "joined: the same volume as cut");
		std::map<std::tuple<int32_t, int32_t, int32_t>, std::pair<float, float>> asCutPlaces, joinedPlaces;
		bool const onePlace = CapPlaces(*side, &asCutPlaces) && CapPlaces(joined, &joinedPlaces);
		bool samePlaces = onePlace && !joinedPlaces.empty();

		for (auto const &place : joinedPlaces)
		{
			auto const was = asCutPlaces.find(place.first);
			samePlaces = samePlaces && was != asCutPlaces.end() && was->second == place.second;
		}

		Check(samePlaces, "joined: each cap corner keeps the texture place it had as cut");
	}

	// A curve of small turns: every corner dropped is measured against the line between the two kept beside it, so the cap never strays more
	// than a millimetre from the side faces (measured against its neighbours of the moment only, a run of dropped corners strays further)
	PieceMesh const prism = FinePrism();
	Check(ClosedAndWoundAlike(prism), "the 512-cornered prism is closed and wound alike");
	PieceMesh top, bottom;
	bool const across = CutMesh(prism, SlicePlane{ 0, 1, 0, 50 }, true, &top, &bottom, &lines, &why);
	Check(across, "the prism is cut at y = 50" + (across ? std::string() : ": " + why));
	NumberedAsTheFirstCut(&top, &bottom);

	for (PieceMesh const *side : { &top, &bottom })
	{
		PieceMesh const joined = SlicerJoinedCaps(*side, 1);
		int const asCut = CapsIn(*side);
		int const now = CapsIn(joined);
		printf("  a side of the prism: %d caps as cut, %d joined\n", asCut, now);

		// by hand: 512 corners on the cut make 510 triangles; a chord over 7 of the circle's steps passes within 1000 * (1 - cos(7 * pi / 512)),
		// 0.92 mm, of the circle, so most runs of 7 steps (less for the whole millimetres) are one edge: far fewer than half the triangles are left
		Check(asCut == 510, "as cut, the prism's cut face is 510 triangles (" + std::to_string(asCut) + ")");
		Check(now > 0 && now < asCut / 2, "joined, fewer than half of them (" + std::to_string(now) + ")");
		Check(Sealed(joined), "joined: still closed, no cap edge more than 1.5 mm from the side faces' corners it runs past");
	}

	// The whole slicer: fewer caps, and pieces with more polygons than stock's are said in words, never refused
	SliceSettings settings;
	settings.seed = 1;
	settings.pieces = 2;
	SliceResult const halves = SliceShape(slab, settings);
	Check(halves.refused.empty() && halves.capPolygons < halves.capPolygonsAsCut,
		"the slab's halves: fewer caps joined than as cut (" + std::to_string(halves.capPolygonsAsCut) + " -> " + std::to_string(halves.capPolygons) + ")");

	// by hand: the slab's 240 polygons all go to one half or the other (or both, where cut), so one half has at least 120, more than 60
	Check(halves.refused.empty() && halves.warning.find("have more than 60 polygons") != std::string::npos,
		"the slab's halves have more polygons than stock's pieces: said, not refused: " + halves.warning);
	settings.joinCaps = false;
	SliceResult const unjoined = SliceShape(slab, settings);
	Check(unjoined.refused.empty() && unjoined.capPolygons == unjoined.capPolygonsAsCut && unjoined.capPolygons == halves.capPolygonsAsCut,
		"with joinCaps off, the caps are left as cut, the same cuts (" + std::to_string(unjoined.capPolygons) + ")");
	settings.joinCaps = true;

	// by hand: the prism's 1,536 polygons are in the halves, more than 1,200 in all
	SliceResult const prismHalves = SliceShape(prism, settings);
	Check(prismHalves.refused.empty() && prismHalves.warning.find("more than 1200") != std::string::npos,
		"the prism's halves have more than 1,200 polygons in all: said, not refused: " + prismHalves.warning);

	// by hand: a box's half has at most its 6 faces, each cut in at most 2 polygons, and a cut face of at most 6 corners in at most 4: 16 polygons
	SliceResult const box = SliceShape(MadeBox(-400, -300, -200, 400, 300, 200, false), settings);
	Check(box.refused.empty() && box.warning.empty(), "a box's halves have no more polygons than stock's pieces: no warning" +
		(box.warning.empty() ? std::string() : ": " + box.warning));
}

// ----- 13. the solid is the hull -----

// A box from 0 0 0 to 400 100 400 whose top is four triangles down to a point dent mm below its middle
static PieceMesh DentedTop(int32_t dent)
{
	PieceMesh box = MadeBox(0, 0, 0, 400, 100, 400, false);
	box.polygons.erase(box.polygons.begin() + 3);   // the top (y1, facing +y): corners 3, 7, 6, 2
	box.points.push_back(PiecePoint{ 200, 100 - dent, 200 });
	int32_t const top[4] = { 3, 7, 6, 2 };

	for (int k = 0; k < 4; k++)
	{
		box.polygons.push_back(MadeTriangle(top[k], top[(k + 1) % 4], 8));
	}

	return box;
}

// The area of a piece's polygons whose every corner is at height y in the parent's space; *pictured stays true while each has that picture
static double AreaAtHeight(ShapePiece const &piece, int32_t y, int32_t picture, bool *pictured)
{
	double area = 0;

	for (PiecePolygon const &polygon : piece.mesh.polygons)
	{
		bool level = true;
		double n[3] = { 0, 0, 0 };

		for (int k = 0; k < polygon.cornerCount; k++)
		{
			PiecePoint const &p = piece.mesh.points[polygon.corners[k].point];
			PiecePoint const &q = piece.mesh.points[polygon.corners[(k + 1) % polygon.cornerCount].point];
			level = level && p.y + piece.place.y == y;
			n[0] += ((double)p.y - q.y) * ((double)p.z + q.z);
			n[1] += ((double)p.z - q.z) * ((double)p.x + q.x);
			n[2] += ((double)p.x - q.x) * ((double)p.y + q.y);
		}

		if (level)
		{
			area += sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) / 2;
			*pictured = *pictured && polygon.picture == picture;
		}
	}

	return area;
}

static void SolidIsTheHull()
{
	printf("13. the solid is the hull\n");

	// an open box: its lid (y = 300) taken off; textured, picture 3
	PieceMesh open = MadeBox(-400, -300, -200, 400, 300, 200, false);
	open.polygons.erase(open.polygons.begin() + 3);
	Textured(&open);
	SliceSettings settings;
	settings.seed = 7;
	settings.pieces = 6;
	SliceResult const plain = SliceShape(open, settings);
	bool capped = false;

	for (ShapePiece const &piece : plain.pieces)
	{
		for (PiecePolygon const &polygon : piece.mesh.polygons)
		{
			capped = capped || polygon.fromCut;
		}
	}

	Check(plain.refused.empty() && plain.openShell && !capped, "the open box cut as it is: an open shell, no cut closed");

	settings.solidIsTheHull = true;
	SliceResult const solid = SliceShape(open, settings);
	SliceResult const again = SliceShape(open, settings);
	Check(solid.refused.empty() && solid.openShell && solid.pieces.size() == 6, "with the solid as the hull: 6 pieces of the open box" +
		(solid.refused.empty() ? std::string() : ": " + solid.refused));
	Check(SameSliceBytes(solid, again), "the same box, settings and seed give the same pieces, byte for byte");

	// by hand: every corner of the box is a corner of its hull
	Check(solid.hullDip == 0 && solid.warning.empty(), "its hull stands nowhere out past it (" + std::to_string(solid.hullDip) + " mm): no warning" +
		(solid.warning.empty() ? std::string() : ": " + solid.warning));

	bool sealed = true, capsPictured = true, lidPictured = true;
	double volume = 0, lid = 0;

	for (ShapePiece const &piece : solid.pieces)
	{
		sealed = sealed && Sealed(piece.mesh);
		volume += SixVolume(piece.mesh, piece.place);
		lid += AreaAtHeight(piece, 300, 3, &lidPictured);

		for (PiecePolygon const &polygon : piece.mesh.polygons)
		{
			capsPictured = capsPictured && (!polygon.fromCut || polygon.picture == 3);
		}
	}

	double const whole = SixVolume(MadeBox(-400, -300, -200, 400, 300, 200, false), PiecePoint{ 0, 0, 0 });
	Check(sealed, "every piece is closed: its cut faces from the hull, the lid from the hull's faces over the hole");
	Check(fabs(volume - whole) <= whole * 0.001, "the pieces' volumes add up to the box's");

	// by hand: the lid is 800 by 400 mm
	Check(fabs(lid - 320000) <= 320, "the hull's faces over the hole make the whole lid: 320,000 square mm (" + std::to_string(lid) + ")");
	Check(lidPictured && capsPictured, "the lid and every cut face take the box's own picture (3)");

	// a closed box 100 mm tall whose top dips at its middle: by hand, the hull stands out past it by the dip; 2 mm or less is not said, more is
	// said with the number, more than half the box's smallest size (100 mm) is refused
	for (int32_t dent : { 2, 3, 50, 51 })
	{
		SliceResult const dented = SliceShape(DentedTop(dent), settings);
		std::string const said = " (dip " + std::to_string(dented.hullDip) + "; refused: " + dented.refused + "; warning: " + dented.warning + ")";

		if (dent <= 2)
		{
			Check(dented.refused.empty() && fabs(dented.hullDip - dent) < 1e-9 && dented.warning.empty(), "a dip of 2 mm: not said" + said);
		}
		else if (dent <= 50)
		{
			Check(dented.refused.empty() && fabs(dented.hullDip - dent) < 1e-9 &&
				dented.warning.find("dips up to " + std::to_string(dent) + " mm under its hull") != std::string::npos,
				"a dip of " + std::to_string(dent) + " mm: said, with the number" + said);
		}
		else
		{
			Check(dented.pieces.empty() && dented.refused.find("dips up to 51 mm under its hull, more than half its smallest size (100 mm)") != std::string::npos,
				"a dip of 51 mm, more than half of 100: refused" + said);
		}
	}

	// a flat shape has no solid inside it
	PieceMesh pane;
	pane.points = { { 0, 0, 0 }, { 100, 0, 0 }, { 100, 100, 0 }, { 0, 100, 0 } };
	pane.polygons.push_back(MadeQuad(0, 1, 2, 3));
	SliceResult const flat = SliceShape(pane, settings);
	Check(flat.pieces.empty() && flat.refused.find("flat") != std::string::npos, "a flat pane: refused, " + flat.refused);
}

// ----- 14. the bound on one slice's work -----

// A slab from 0 0 0 to 100n 100 100n mm whose top and bottom are each n by n quads of 100 mm and whose 4 sides are n quads each, as GridSlab
static PieceMesh SlabOf(int32_t n)
{
	PieceMesh slab;
	auto const at = [n](int32_t i, int32_t j, int32_t level) { return (level * (n + 1) + i) * (n + 1) + j; };

	for (int32_t level = 0; level < 2; level++)
	{
		for (int32_t i = 0; i <= n; i++)
		{
			for (int32_t j = 0; j <= n; j++)
			{
				slab.points.push_back(PiecePoint{ i * 100, level * 100, j * 100 });
			}
		}
	}

	for (int32_t i = 0; i < n; i++)
	{
		for (int32_t j = 0; j < n; j++)
		{
			slab.polygons.push_back(MadeQuad(at(i, j, 1), at(i, j + 1, 1), at(i + 1, j + 1, 1), at(i + 1, j, 1)));
			slab.polygons.push_back(MadeQuad(at(i, j, 0), at(i + 1, j, 0), at(i + 1, j + 1, 0), at(i, j + 1, 0)));
		}

		slab.polygons.push_back(MadeQuad(at(i, 0, 0), at(i, 0, 1), at(i + 1, 0, 1), at(i + 1, 0, 0)));
		slab.polygons.push_back(MadeQuad(at(i, n, 0), at(i + 1, n, 0), at(i + 1, n, 1), at(i, n, 1)));
		slab.polygons.push_back(MadeQuad(at(0, i, 0), at(0, i + 1, 0), at(0, i + 1, 1), at(0, i, 1)));
		slab.polygons.push_back(MadeQuad(at(n, i, 0), at(n, i, 1), at(n, i + 1, 1), at(n, i + 1, 0)));
	}

	Textured(&slab);
	return slab;
}

// A ball of radius 1000 mm: a point at each pole and 40 rings of 50 points between them, at whole millimetres (so it dips a little under its
// hull in places), 4,000 triangles, each anticlockwise seen from outside
static PieceMesh Ball()
{
	int32_t const rings = 41, round = 50;
	PieceMesh ball;
	ball.points.push_back(PiecePoint{ 0, 1000, 0 });

	for (int32_t r = 1; r < rings; r++)
	{
		for (int32_t k = 0; k < round; k++)
		{
			double const down = 3.141592653589793 * r / rings, about = 6.283185307179586 * k / round;
			ball.points.push_back(PiecePoint{ (int32_t)floor(1000 * sin(down) * cos(about) + 0.5), (int32_t)floor(1000 * cos(down) + 0.5),
				(int32_t)floor(1000 * sin(down) * sin(about) + 0.5) });
		}
	}

	ball.points.push_back(PiecePoint{ 0, -1000, 0 });
	int32_t const bottom = (int32_t)ball.points.size() - 1;
	auto const at = [round](int32_t r, int32_t k) { return 1 + (r - 1) * round + (k % round); };

	for (int32_t k = 0; k < round; k++)
	{
		ball.polygons.push_back(MadeTriangle(0, at(1, k + 1), at(1, k)));
		ball.polygons.push_back(MadeTriangle(bottom, at(rings - 1, k), at(rings - 1, k + 1)));
	}

	for (int32_t r = 1; r + 1 < rings; r++)
	{
		for (int32_t k = 0; k < round; k++)
		{
			ball.polygons.push_back(MadeTriangle(at(r, k), at(r, k + 1), at(r + 1, k + 1)));
			ball.polygons.push_back(MadeTriangle(at(r, k), at(r + 1, k + 1), at(r + 1, k)));
		}
	}

	return ball;
}

static void WorkBound()
{
	printf("14. the bound on one slice's work (%lld steps)\n", (long long)kMostSlicerWork);

	PieceMesh const ball = Ball();
	SliceSettings settings;
	settings.pieces = 8;
	settings.seed = 1;
	settings.solidIsTheHull = true;
	SliceResult const balls = SliceShape(ball, settings);
	bool within = true;

	for (ShapePiece const &piece : balls.pieces)
	{
		within = within && piece.mesh.points.size() <= (size_t)kMostPiecePoints && piece.mesh.polygons.size() <= (size_t)kMostPiecePolygons;
	}

	Check(ball.polygons.size() == 4000 && balls.refused.empty() && balls.pieces.size() == 8 && within && balls.work > 0 && balls.work <= kMostSlicerWork,
		"a ball of 4,000 triangles, its hull the solid: 8 pieces within the game's limits, " + std::to_string((long long)balls.work) + " steps" +
		(balls.refused.empty() ? std::string() : ": " + balls.refused));

	PieceMesh const slab = SlabOf(43);
	settings.pieces = 100;
	SliceResult const tooMuch = SliceShape(slab, settings);
	Check(slab.polygons.size() == 3870 && tooMuch.pieces.empty() && tooMuch.refused.find("too big to cut into 100 pieces") != std::string::npos &&
		tooMuch.work > kMostSlicerWork, "a slab of 3,870 polygons at 100 pieces, its hull the solid: refused, " + tooMuch.refused);

	settings.pieces = 8;
	SliceResult const fewer = SliceShape(slab, settings);
	Check(fewer.refused.empty() && fewer.pieces.size() == 8 && fewer.work > 0 && fewer.work <= kMostSlicerWork,
		"the control: the same slab at 8 pieces is made, " + std::to_string((long long)fewer.work) + " steps" + (fewer.refused.empty() ? std::string() : ": " + fewer.refused));

	SliceSettings plain;
	plain.pieces = 8;
	plain.seed = 1;
	SliceResult const plainSlab = SliceShape(GridSlab(), plain);
	Check(plainSlab.refused.empty() && plainSlab.work > 0 && plainSlab.work < kMostSlicerWork / 100, "a slab of 10 by 10 quads at 8 pieces: " +
		std::to_string((long long)plainSlab.work) + " steps, under a hundredth of the bound");
}

// ----- 15. an open shape's cuts closed (capOpenShapes) -----

// A box from 0 to 1000 mm along each axis with no face at y = 1000 (its floor), wound as MadeBox winds it (otherWay: facing in)
static PieceMesh FloorlessBox(int32_t low, int32_t high, int32_t floorY, bool otherWay)
{
	PieceMesh box = MadeBox(low, low, low, high, floorY, high, otherWay);
	box.polygons.erase(box.polygons.begin() + 3);   // the face at y = floorY (y1)
	return box;
}

// A hut: walls and a roof 50 mm thick, open at the floor (y = 1000) and with no face along the walls' bottom edges, so its shell is open there.
// Its outside is the box 0 to 1000 facing out; its room is the box 50 to 950 along x and z, 50 to 1000 along y, facing in.
static PieceMesh Hut()
{
	PieceMesh hut = FloorlessBox(0, 1000, 1000, false);
	PieceMesh const room = FloorlessBox(50, 950, 1000, true);
	int32_t const first = (int32_t)hut.points.size();
	hut.points.insert(hut.points.end(), room.points.begin(), room.points.end());

	for (PiecePolygon polygon : room.polygons)
	{
		for (int k = 0; k < polygon.cornerCount; k++)
		{
			polygon.corners[k].point += first;
		}

		hut.polygons.push_back(polygon);
	}

	return hut;
}

// The caps' area (each polygon as a fan from its first corner), and whether every cap faces along way (the right hand's normal, dotted with it)
static double CapArea(PieceMesh const &mesh, double const way[3], bool *allFacing, int *caps)
{
	double area = 0;
	*allFacing = true;
	*caps = 0;

	for (PiecePolygon const &polygon : mesh.polygons)
	{
		if (!polygon.fromCut)
		{
			continue;
		}

		(*caps)++;
		PiecePoint const &a = mesh.points[polygon.corners[0].point];

		for (int k = 1; k + 1 < polygon.cornerCount; k++)
		{
			PiecePoint const &b = mesh.points[polygon.corners[k].point];
			PiecePoint const &c = mesh.points[polygon.corners[k + 1].point];
			double const u[3] = { (double)b.x - a.x, (double)b.y - a.y, (double)b.z - a.z };
			double const v[3] = { (double)c.x - a.x, (double)c.y - a.y, (double)c.z - a.z };
			double const n[3] = { u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0] };
			area += 0.5 * sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
			*allFacing = *allFacing && n[0] * way[0] + n[1] * way[1] + n[2] * way[2] > 0;
		}
	}

	return area;
}

// Whether the point (y, z) of the plane x = 500 is in a cap of the mesh, its edges too (by its triangles as fans: a point on a diagonal between two
// of a cap's triangles is in it)
static bool CapCovers(PieceMesh const &mesh, double y, double z)
{
	for (PiecePolygon const &polygon : mesh.polygons)
	{
		if (!polygon.fromCut)
		{
			continue;
		}

		for (int k = 1; k + 1 < polygon.cornerCount; k++)
		{
			PiecePoint const &a = mesh.points[polygon.corners[0].point];
			PiecePoint const &b = mesh.points[polygon.corners[k].point];
			PiecePoint const &c = mesh.points[polygon.corners[k + 1].point];
			double const d1 = (b.y - a.y) * (z - a.z) - (b.z - a.z) * (y - a.y);
			double const d2 = (c.y - b.y) * (z - b.z) - (c.z - b.z) * (y - b.y);
			double const d3 = (a.y - c.y) * (z - c.z) - (a.z - c.z) * (y - c.y);

			if ((d1 >= 0 && d2 >= 0 && d3 >= 0) || (d1 <= 0 && d2 <= 0 && d3 <= 0))
			{
				return true;
			}
		}
	}

	return false;
}

// A roof slab and one side wall, seen across x (each face a strip from x = 0 to x = 1000 along one edge of the outline below, in y and z), open
// at the wall's foot and at both ends along x. The roof is z 920 to 1000 over y 0 to 920; the wall is y 920 to 1000 from z 0 up to 1000, and its
// inner face (y = 920) goes on up through the roof, in two strips: its top strip is inside the roof's material. withOuterWall false leaves out
// the wall's outer face and the roof's top over it, so the wall has no thickness there.
static PieceMesh MeetingWalls(bool withOuterWall)
{
	// the outline's edges, each from -> to with the outside on its right (the strip's normal by the right hand points out)
	int32_t const edges[7][4] = {
		{ 920, 1000, 0, 1000 },      // the roof's top, facing +z
		{ 0, 920, 920, 920 },        // the roof's underside, facing -z
		{ 0, 1000, 0, 920 },         // the roof's end, facing -y
		{ 920, 920, 920, 0 },        // the wall's inner face, facing -y (into the room)
		{ 920, 1000, 920, 920 },     // the same face's top strip, inside the roof
		{ 1000, 1000, 920, 1000 },   // the roof's top over the wall, facing +z
		{ 1000, 0, 1000, 1000 },     // the wall's outer face, facing +y
	};
	PieceMesh mesh;

	for (int i = 0; i < (withOuterWall ? 7 : 5); i++)
	{
		int32_t const first = (int32_t)mesh.points.size();
		mesh.points.push_back({ 0, edges[i][0], edges[i][1] });
		mesh.points.push_back({ 0, edges[i][2], edges[i][3] });
		mesh.points.push_back({ 1000, edges[i][2], edges[i][3] });
		mesh.points.push_back({ 1000, edges[i][0], edges[i][1] });
		mesh.polygons.push_back(MadeQuad(first, first + 1, first + 2, first + 3));
	}

	return mesh;
}

static void MeetingWallsCapped()
{
	SlicePlane const across = { 1, 0, 0, 500 };
	double const towardBack[3] = { -1, 0, 0 }, towardFront[3] = { 1, 0, 0 };
	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	OpenCut open;
	bool facing = false, backFacing = false;
	int caps = 0, backCaps = 0;

	// cut across at x = 500: the wall's cut (80 x 1000, solid all round) and the roof's (920 x 80, its edge at y = 920 facing into the wall)
	PieceMesh const walls = MeetingWalls(true);
	bool cut = CutMesh(walls, across, true, &front, &back, &lines, &why, true, &open);
	double const area = CapArea(front, towardBack, &facing, &caps);
	double const backArea = CapArea(back, towardFront, &backFacing, &backCaps);
	Check(cut && !open.crossed && !open.hole && !open.mixed && open.edges == 7 && open.edgesLeftOpen == 0, "16. walls meeting inside each other, cut across: "
		"all 7 cut edges closed, none said mixed (" + std::to_string(open.edges) + " edges, " + std::to_string(open.edgesLeftOpen) + " left open, mixed " +
		std::to_string(open.mixed ? 1 : 0) + ")");
	Check(fabs(area - 153600) < 0.5 && fabs(backArea - 153600) < 0.5, "16. the caps are the wall's 80,000 mm2 and the roof's 73,600, on each side (" +
		std::to_string(area) + ", " + std::to_string(backArea) + ")");
	Check(facing && backFacing && caps > 0 && backCaps > 0, "16. the front part's caps face back (-x), the back part's face front (+x)");
	Check(CapCovers(front, 460, 960) && CapCovers(front, 960, 960) && CapCovers(front, 960, 460) && CapCovers(back, 460, 960), "16. the caps fill the roof "
		"(y 460 z 960), where the two meet (y 960 z 960) and the wall (y 960 z 460)");
	Check(!CapCovers(front, 460, 460) && !CapCovers(back, 460, 460), "16. no cap is across the room (y 460 z 460)");

	// the control: no outer face to the wall, so its cut is not solid all round; the roof's band, with its one edge facing away, is left open,
	// and said
	open = OpenCut();
	cut = CutMesh(MeetingWalls(false), across, true, &front, &back, &lines, &why, true, &open);
	Check(cut && CapArea(front, towardBack, &facing, &caps) == 0 && caps == 0 && open.mixed && open.edgesLeftOpen > 0, "16. the wall with no outer face: "
		"the roof's band is left open, and said mixed (" + std::to_string(open.edgesLeftOpen) + " of " + std::to_string(open.edges) + " edges left open)");
}

// ----- 17. an open shape's cut whose outline crosses itself -----

// Two slabs seen across x, each face a strip from x = 0 to x = 1000 along one edge of its outline in y and z (open at both ends along x), each
// outline going round with the outside on its right. A lies from y 0 to 1000, its top sloping from z 140 down to 100; B lies from y 200 to 800,
// z 120 to 220, so its corner at y 200 z 120 is inside A. A's top crosses B's left side at y 200 z 132 and B's underside at y 500 z 120 (both
// whole millimetres): from y 200 to 500 the two overlap (a triangle of 1,800 mm2), from y 500 on they part (a sliver open to the outside).
// alongTheTop instead lays A's top level at z 120, under B's underside along y 200 to 800: two edges along one line.
static PieceMesh CrossingSlabs(bool alongTheTop)
{
	int32_t const topLeft = alongTheTop ? 120 : 140, topRight = alongTheTop ? 120 : 100;
	int32_t const edges[8][4] = {
		{ 0, 0, 1000, 0 },                     // A's underside, facing -z
		{ 1000, 0, 1000, topRight },           // A's end, facing +y
		{ 1000, topRight, 0, topLeft },        // A's top, facing +z
		{ 0, topLeft, 0, 0 },                  // A's other end, facing -y
		{ 200, 120, 800, 120 },                // B's underside, facing -z
		{ 800, 120, 800, 220 },                // B's end, facing +y
		{ 800, 220, 200, 220 },                // B's top, facing +z
		{ 200, 220, 200, 120 },                // B's other end, facing -y
	};
	PieceMesh mesh;

	for (int i = 0; i < 8; i++)
	{
		int32_t const first = (int32_t)mesh.points.size();
		mesh.points.push_back({ 0, edges[i][0], edges[i][1] });
		mesh.points.push_back({ 0, edges[i][2], edges[i][3] });
		mesh.points.push_back({ 1000, edges[i][2], edges[i][3] });
		mesh.points.push_back({ 1000, edges[i][0], edges[i][1] });
		mesh.polygons.push_back(MadeQuad(first, first + 1, first + 2, first + 3));
	}

	return mesh;
}

// Whether one of the mesh's caps has a corner at (x, y, z)
static bool CapCorner(PieceMesh const &mesh, int32_t x, int32_t y, int32_t z)
{
	for (PiecePolygon const &polygon : mesh.polygons)
	{
		for (int k = 0; polygon.fromCut && k < polygon.cornerCount; k++)
		{
			PiecePoint const &p = mesh.points[polygon.corners[k].point];

			if (p.x == x && p.y == y && p.z == z)
			{
				return true;
			}
		}
	}

	return false;
}

static void CrossingSlabsCapped()
{
	SlicePlane const across = { 1, 0, 0, 500 };
	double const towardBack[3] = { -1, 0, 0 }, towardFront[3] = { 1, 0, 0 };
	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	OpenCut open;
	bool facing = false, backFacing = false;
	int caps = 0, backCaps = 0;

	// cut across at x = 500: the two crossings split, the slabs filled where either has material, the sliver where they part left out
	bool cut = CutMesh(CrossingSlabs(false), across, true, &front, &back, &lines, &why, true, &open);
	double const area = CapArea(front, towardBack, &facing, &caps);
	double const backArea = CapArea(back, towardFront, &backFacing, &backCaps);
	Check(cut && !open.crossed && !open.hole && !open.mixed && open.edges == 8 && open.edgesLeftOpen == 0 && open.crossings == 2, "17. two slabs whose faces "
		"cross, cut across: split at the 2 crossings, all 8 cut edges closed (" + std::to_string(open.edges) + " edges, " + std::to_string(open.edgesLeftOpen) +
		" left open, crossed " + std::to_string(open.crossed ? 1 : 0) + ", mixed " + std::to_string(open.mixed ? 1 : 0) + ", " + std::to_string(open.crossings) +
		" crossings)");
	Check(fabs(area - 178200) < 0.5 && fabs(backArea - 178200) < 0.5, "17. the caps are A's 120,000 mm2 and B's 60,000, less the 1,800 where they overlap, "
		"on each side (" + std::to_string(area) + ", " + std::to_string(backArea) + ")");
	Check(facing && backFacing && caps > 0 && backCaps > 0, "17. the front part's caps face back (-x), the back part's face front (+x)");
	Check(CapCovers(front, 500, 50) && CapCovers(front, 250, 125) && CapCovers(front, 500, 170) && CapCovers(back, 250, 125), "17. the caps fill A "
		"(y 500 z 50), the overlap (y 250 z 125) and B (y 500 z 170)");
	Check(!CapCovers(front, 700, 116) && !CapCovers(back, 700, 116) && !CapCovers(front, 100, 180), "17. no cap where they part (y 700 z 116), nor beside B "
		"over A (y 100 z 180)");
	Check(CapCorner(front, 500, 500, 120) && CapCorner(front, 500, 200, 132) && CapCorner(back, 500, 500, 120) && CapCorner(back, 500, 200, 132),
		"17. the caps of both parts have the two crossings as corners (the seam: no face the cut went through has them)");

	// the control: A's top along B's underside, two edges on one line, is a crossing of another kind: left open, and said, as before
	open = OpenCut();
	cut = CutMesh(CrossingSlabs(true), across, true, &front, &back, &lines, &why, true, &open);
	Check(cut && CapArea(front, towardBack, &facing, &caps) == 0 && caps == 0 && open.crossed && open.crossings == 0 && open.edgesLeftOpen == open.edges,
		"17. A's top along B's underside: left open, and said crossed (" + std::to_string(open.edgesLeftOpen) + " of " + std::to_string(open.edges) +
		" edges left open)");
}

static void OpenShapesCapped()
{
	SlicePlane const across = { 1, 0, 0, 500 };
	double const towardBack[3] = { -1, 0, 0 }, towardFront[3] = { 1, 0, 0 };
	PieceMesh front, back;
	std::vector<CutLine> lines;
	std::string why;
	OpenCut open;
	bool facing = false, backFacing = false;
	int caps = 0, backCaps = 0;

	// the hut cut across at x = 500: its outline is the outside's U (3 edges) and the room's U (3), each stopped at the floor; the U's ends
	// meet across the walls' 50 mm, so the cap is a band the walls' and roof's thickness: 1000 x 1000 less the room's 900 x 950 = 145,000 mm2
	PieceMesh const hut = Hut();
	bool cut = CutMesh(hut, across, true, &front, &back, &lines, &why, true, &open);
	double const area = CapArea(front, towardBack, &facing, &caps);
	double const backArea = CapArea(back, towardFront, &backFacing, &backCaps);
	Check(cut && !open.crossed && !open.hole && open.edges == 6 && open.edgesLeftOpen == 0, "15. the hut cut across: its 6 cut edges all closed (" +
		std::to_string(open.edges) + " edges, " + std::to_string(open.edgesLeftOpen) + " left open)");
	Check(fabs(area - 145000) < 0.5 && fabs(backArea - 145000) < 0.5, "15. the hut's caps are the band of its walls and roof, 145,000 mm2 on each side (" +
		std::to_string(area) + ", " + std::to_string(backArea) + ")");
	Check(facing && backFacing && caps > 0 && backCaps > 0, "15. the front part's caps face back (-x), the back part's face front (+x)");
	Check(!CapCovers(front, 500, 500) && !CapCovers(back, 500, 500), "15. no cap is across the room (its middle, y 500 z 500, is open)");
	Check(CapCovers(front, 497, 23) && CapCovers(front, 23, 509) && CapCovers(front, 991, 977), "15. the caps fill a wall (y 497 z 23), the roof (y 23 z 509), "
		"and a wall's foot (y 991 z 977)");

	// the same cut as before, the choice off: no cap (an open shape's cut stays open)
	cut = CutMesh(hut, across, true, &front, &back, &lines, &why);
	Check(cut && CapArea(front, towardBack, &facing, &caps) == 0 && caps == 0, "15. the choice off: the hut's cut has no cap, as before");

	// a room seen only from inside (its walls face in, with no thickness): its cut has nothing behind it to fill, and is said to be open
	PieceMesh const room = FloorlessBox(0, 1000, 1000, true);
	open = OpenCut();
	cut = CutMesh(room, across, true, &front, &back, &lines, &why, true, &open);
	Check(cut && CapArea(front, towardBack, &facing, &caps) == 0 && caps == 0 && open.edges == 3 && open.edgesLeftOpen == 3, "15. a room with walls of no "
		"thickness, facing in: no cap, its 3 cut edges said to be open (" + std::to_string(open.edgesLeftOpen) + ")");

	// a crate with no bottom (its faces face out, no thickness): the U's two ends meet each other straight across the floor, and the crate is
	// filled: 1000 x 1000
	PieceMesh const crate = FloorlessBox(0, 1000, 1000, false);
	open = OpenCut();
	cut = CutMesh(crate, across, true, &front, &back, &lines, &why, true, &open);
	double const crateArea = CapArea(front, towardBack, &facing, &caps);
	Check(cut && fabs(crateArea - 1000000) < 0.5 && facing && open.edgesLeftOpen == 0, "15. a crate with no bottom: its cut closed straight across its "
		"open floor, 1,000,000 mm2 (" + std::to_string(crateArea) + ")");

	// the hut cut level at y = 500: the outside's 4 walls and the room's 4 are two loops, one inside the other; the band between them has a
	// hole, which this version leaves open, and says
	open = OpenCut();
	cut = CutMesh(hut, SlicePlane{ 0, 1, 0, 500 }, true, &front, &back, &lines, &why, true, &open);
	Check(cut && CapArea(front, towardBack, &facing, &caps) == 0 && caps == 0 && open.hole && open.edges == 8 && open.edgesLeftOpen == 8, "15. the hut cut "
		"level: the band round the room has a hole, so it is left open, and said (" + std::to_string(open.edgesLeftOpen) + " of " + std::to_string(open.edges) + ")");

	// two panes that pass through each other (an X seen from above): their cut edges are split where they cross, and no face round that point
	// has the material on its side all round (each pane has it on one side only), so nothing is capped, no seam is counted, and it is said
	PieceMesh cross;
	cross.points = { { 0, 0, 0 }, { 1000, 0, 1000 }, { 1000, 1000, 1000 }, { 0, 1000, 0 }, { 0, 0, 1000 }, { 1000, 0, 0 }, { 1000, 1000, 0 }, { 0, 1000, 1000 } };
	cross.polygons = { MadeQuad(0, 1, 2, 3), MadeQuad(4, 5, 6, 7) };
	open = OpenCut();
	cut = CutMesh(cross, SlicePlane{ 0, 1, 0, 500 }, true, &front, &back, &lines, &why, true, &open);
	Check(cut && CapArea(front, towardBack, &facing, &caps) == 0 && caps == 0 && !open.crossed && open.crossings == 0 && open.mixed && open.edges == 2 &&
		open.edgesLeftOpen == 2, "15. two panes through each other: their cut edges split where they cross, no cap and no seam, said (" +
		std::to_string(open.crossings) + " seams, " + std::to_string(open.edgesLeftOpen) + " of " + std::to_string(open.edges) + " edges left open, mixed " + std::to_string(open.mixed ? 1 : 0) + ")");

	// the whole slicer on the hut: the same bytes twice; caps only where the hut has material (no cap's middle in the room); every cut left
	// open is counted and said; the choice off gives no caps
	SliceSettings settings;
	settings.pieces = 6;
	settings.seed = 1;
	settings.capOpenShapes = true;
	SliceResult const sliced = SliceShape(hut, settings);
	SliceResult const again = SliceShape(hut, settings);
	int capsInRoom = 0, capsOutside = 0, capsAll = 0;

	for (ShapePiece const &piece : sliced.pieces)
	{
		for (PiecePolygon const &polygon : piece.mesh.polygons)
		{
			if (!polygon.fromCut)
			{
				continue;
			}

			capsAll++;
			double middle[3] = { 0, 0, 0 };

			for (int k = 0; k < polygon.cornerCount; k++)
			{
				PiecePoint const &p = piece.mesh.points[polygon.corners[k].point];
				middle[0] += (double)(p.x + piece.place.x) / polygon.cornerCount;
				middle[1] += (double)(p.y + piece.place.y) / polygon.cornerCount;
				middle[2] += (double)(p.z + piece.place.z) / polygon.cornerCount;
			}

			capsInRoom += middle[0] > 51 && middle[0] < 949 && middle[1] > 51 && middle[2] > 51 && middle[2] < 949 ? 1 : 0;
			capsOutside += middle[0] < -1 || middle[0] > 1001 || middle[1] < -1 || middle[1] > 1001 || middle[2] < -1 || middle[2] > 1001 ? 1 : 0;
		}
	}

	bool const saysLeftOpen = sliced.warning.find("left open") != std::string::npos;
	Check(sliced.refused.empty() && sliced.pieces.size() == 6 && sliced.openShell && sliced.openShapeCuts > 0 && capsAll > 0, "15. the slicer closes the "
		"hut's cuts: 6 pieces, " + std::to_string(capsAll) + " caps, " + std::to_string(sliced.openShapeCuts) + " cuts through it (" + sliced.refused + ")");
	Check(capsInRoom == 0 && capsOutside == 0, "15. no cap's middle is in the hut's room or outside it (" + std::to_string(capsInRoom) + " in the room, " +
		std::to_string(capsOutside) + " outside)");
	Check(SameSliceBytes(sliced, again), "15. the same settings twice give the same bytes");
	Check((sliced.openShapeCutsLeftOpen > 0) == saysLeftOpen, "15. a cut left open is said in the words, and only then (" +
		std::to_string(sliced.openShapeCutsLeftOpen) + " left open: " + sliced.warning + ")");

	settings.capOpenShapes = false;
	SliceResult const off = SliceShape(hut, settings);
	Check(off.refused.empty() && off.capPolygons == 0 && off.openShapeCuts == 0, "15. the choice off: the hut's pieces have no caps, as before");

	// a closed shape is cut exactly as before with the choice on: the same bytes
	PieceMesh const box = MadeBox(0, 0, 0, 800, 400, 200, false);
	settings.pieces = 8;
	SliceResult const boxOff = SliceShape(box, settings);
	settings.capOpenShapes = true;
	Check(SameSliceBytes(boxOff, SliceShape(box, settings)), "15. a closed box gives the same bytes with the choice on as off");
}

int main()
{
	printf("shape_slicer_test\n");
	BoxCutOnce(false);
	BoxCutOnce(true);
	SlantedCutMeets();
	TwoCrossingsOnePlace();
	PaneCutInTwo();
	OpenBoxNoCap();
	WholeSlicer();
	Refusals();
	FromTheEditorsShape();
	PlaceNeverAllZeros();
	TexturedCaps();
	BentAndDentedQuads();
	JoinedCaps();
	SolidIsTheHull();
	WorkBound();
	OpenShapesCapped();
	MeetingWallsCapped();
	CrossingSlabsCapped();
	printf("%d checks, %d failed\n", checksRun, checksFailed);

	if (checksRun == 0)
	{
		printf("FAILED nothing was tested\n");
		return 1;
	}

	return checksFailed == 0 ? 0 : 1;
}
