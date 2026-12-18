// The test for src/model/shape_slicer.cpp: a shape broken into pieces by straight cuts (auto-frag). Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Every expected number below is worked out by hand from the shapes made here, never from the code under test:
//  1. a box cut once across its middle: two closed halves, each with 8 points and its cut closed, whose places are the halves' middles, and whose
//     points about those places give back the box's own points;
//  2. the same with the box's faces wound the other way: the caps follow the shape's own way;
//  3. a slanted cut: every point the cut makes is in both halves, at the same whole millimetres, so the halves meet with no gap;
//  4. one flat textured quad (an open shell, a pane of glass): cut in two one-polygon pieces, with no cap, the new corners' texture places in
//     proportion, and the shell said to be open;
//  5. a box with no lid (an open shell): cut, no cap;
//  6. the whole slicer: the same settings twice give the same bytes; another seed gives other pieces; the pieces are closed, inside the box,
//     at least as many as asked for, and their volumes add up to the box's;
//  7. what is refused, each with words and no pieces: a count of pieces outside 2 to 100, an offCentre outside 0 to 90, a negative thinnest,
//     an empty shape, a polygon of 2 or 5 corners, a corner that isn't a point, a point past the game's farthest place, a texture place that
//     isn't a number, more points than a shape may have, and a thinnest no cut can keep;
//  8. PieceMeshFromShape: the editor's shape and its lists as one mesh (the picture and each corner's place), a 5-corner polygon refused.

#include <math.h>
#include <stdio.h>
#include <string.h>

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
	Check(first.pieces.size() >= 6 && first.pieces.size() <= (size_t)kMostPieces, "at least the 6 pieces asked for, and no more than the game takes (" +
		std::to_string(first.pieces.size()) + ")");
	Check(!first.cutLines.empty(), "the cuts' lines are given for the screen");

	bool closed = true;
	bool inside = true;
	bool polygons = true;
	double volume = 0;

	for (ShapePiece const &piece : first.pieces)
	{
		closed = closed && ClosedAndWoundAlike(piece.mesh);
		polygons = polygons && GoodPolygons(piece.mesh) && piece.count == 1;
		volume += SixVolume(piece.mesh, piece.place);

		for (PiecePoint const &point : piece.mesh.points)
		{
			inside = inside && point.x + piece.place.x >= -400 && point.x + piece.place.x <= 400 && point.y + piece.place.y >= -300 &&
				point.y + piece.place.y <= 300 && point.z + piece.place.z >= -200 && point.z + piece.place.z <= 200;
		}
	}

	double const whole = SixVolume(box, PiecePoint{ 0, 0, 0 });
	Check(closed, "every piece is closed, its cuts capped, its faces wound alike");
	Check(polygons, "every piece's polygons have 3 or 4 corners, each a point of the piece, and each piece is thrown once");
	Check(inside, "every piece at its place is inside the box");
	Check(fabs(volume - whole) <= whole * 0.001, "the pieces' volumes add up to the box's, to within the rounding");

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

int main()
{
	printf("shape_slicer_test\n");
	BoxCutOnce(false);
	BoxCutOnce(true);
	SlantedCutMeets();
	PaneCutInTwo();
	OpenBoxNoCap();
	WholeSlicer();
	Refusals();
	FromTheEditorsShape();
	printf("%d checks, %d failed\n", checksRun, checksFailed);

	if (checksRun == 0)
	{
		printf("FAILED nothing was tested\n");
		return 1;
	}

	return checksFailed == 0 ? 0 : 1;
}
