// shape_hull.h: the convex hull of a shape's points, for the slicer's "the solid is the hull" (the auto-frag spec, 3.8: for a hollow or open
// shape, a rock and the like, its hull is the solid that is cut). No editor, game or Windows code, so it is tested alone
// (tests/shape_hull_test.cpp). Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE HULL is the smallest convex solid that holds every point: stretch a skin tight around the points and it is what the skin wraps. It is
// worked out on the points' whole millimetres with whole-number tests only, so which side of a face a point is on is never a rounding's
// guess, and the same points give the same hull on every machine and every build.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "shape_pieces.h"

namespace model
{
	// The most different points a hull is made of (ours, 2026-12-18: stock's parents have at most 174 different places, and a hull of this many
	// is worked out in well under a second)
	int const kMostHullPoints = 4096;

	// Which side of the plane through a, b and c the point p is on: 1 in front (where (b - a) x (c - a) points), -1 behind, 0 on it. Exact for
	// any points within kFarthestPiecePlace of the middle (the sums are carried in two whole numbers, as on paper, so none is ever too big).
	int ShapeHullSideOf(PiecePoint const &a, PiecePoint const &b, PiecePoint const &c, PiecePoint const &p);

	// The convex hull of the points: triangles, each anticlockwise seen from outside, over only the points that are its corners (each place
	// once). Every point given is on the hull or behind every one of its faces. False, with *why in plain words, when there is no point, a point
	// is past the game's farthest place, there are more than kMostHullPoints different ones, or they all lie in one plane (a flat shape has no
	// solid inside it to break).
	bool ShapeHullOf(std::vector<PiecePoint> const &points, PieceMesh *hull, std::string *why);

	// How far the hull stands out past the shape's surface, in millimetres: the most, over the shape's corners, from a corner straight out (the
	// way its polygons face there, added up) to the hull's surface. 0 for a convex shape; for a box with a dent in its top, the dent's depth.
	double ShapeHullGap(PieceMesh const &hull, PieceMesh const &shape);
}
