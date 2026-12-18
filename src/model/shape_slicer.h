// shape_slicer.h: breaks a shape into pieces with straight cuts (auto-frag), with no editor, game or Windows code, so it is tested alone
// (tests/shape_slicer_test.cpp). Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// ONE CUT IS ONE STEP: a mesh and a plane give the part in front of the plane and the part behind it (CutMesh). Every look is only a way of
// choosing the planes (now: planes from the settings and the seed; later: cells, splinters, a pane's rings and rays). The numbers that cross to
// the screen are in shape_pieces.h.
//
// WHOLE MILLIMETRES, AND HOW NEIGHBOURS STILL MEET. The game keeps a point as whole millimetres, so a point a cut makes is rounded. The plane is
// whole numbers too (SlicePlane), so which side a point is on is worked out exactly, with no rounding at all. A point is made once for each
// edge the plane crosses, from the edge's two ends taken in the same order whichever polygon asks, and every polygon on that edge, on both sides
// of the cut, is given that one point: so the two sides of a cut share their points exactly, and nothing opens between them. A piece's points
// are then moved about its own middle by whole numbers, so a piece's points plus its place are exactly where they were.
#pragma once

#include "shape_model.h"
#include "shape_pieces.h"
#include "uv_model.h"

#include <stdint.h>

#include <string>
#include <vector>

namespace model
{
	// A plane in whole numbers: the points with nx * x + ny * y + nz * z = d. In front is where that sum is more than d. Each of nx, ny and nz is
	// kept within +-kMostPlaneNumber, so the sums of a point within the game's farthest place are worked out exactly in 64 bits.
	int32_t const kMostPlaneNumber = 1024;

	struct SlicePlane
	{
		int32_t nx, ny, nz;
		int64_t d;
	};

	// The most work one slice may do (Tao 3: a level's shape is hostile input, and the slicer runs while the editor waits for it). The work is
	// counted, not timed: each turn of a loop that grows with the shape is a step, so a shape is cut or refused the same way on every computer,
	// fast or slow. Set 2026-12-18 (ours): the most any of the stock levels' 10,420 shapes takes is 23.5 million steps (Vaults' shape 402 at 100
	// pieces, half a second), and the computer it was set on did 39,000 to 120,000 steps a millisecond, so this many is a second and a half at
	// the most there. A slice that would take more is refused, in words; CutMesh and SlicerJoinedCaps give up past it too.
	int64_t const kMostSlicerWork = 64000000;

	// The shape as the editor reads it (shape_model.h, uv_model.h), as one mesh with each corner's texture place. False, with why, when a polygon
	// can't be taken as it is (more than 4 corners, a list of coordinates that doesn't exist or is too short).
	bool PieceMeshFromShape(ShapeModel const &shape, std::vector<UvList> const &uvLists, PieceMesh *mesh, std::string *why);

	// One cut: the part of mesh in front of the plane and the part behind it, each with only its own points, in the mesh's own space. A polygon
	// the plane crosses is split there, its texture places carried along in proportion; a part with 5 or 6 corners is made into 3s and 4s. With
	// closeCut, and only when mesh is closed with every face wound alike, each side's cut is closed with caps (fromCut) wound as the mesh is; a cap
	// takes the picture of a face it was cut from. lines gets the lines the cut drew across the surface. False, with why, when the mesh or the plane
	// isn't one this takes, or the cut would take more than kMostSlicerWork (nothing is given then).
	bool CutMesh(PieceMesh const &mesh, SlicePlane const &plane, bool closeCut, PieceMesh *front, PieceMesh *back, std::vector<CutLine> *lines,
		std::string *why);

	// A part as a piece: its place is the middle of its box (rounded down to whole millimetres), and its points are moved about it. A middle within
	// kPlaceSafeAtEveryScale of the shape's origin along every axis is placed that far along y instead: the game throws a piece whose place comes out
	// 0 0 0 at the level's scale from a random place (bh_debris.cpp MakeFragments).
	ShapePiece PieceAboutItsCentre(PieceMesh const &part);

	// The mesh with every 4-cornered polygon that is bent (its 4th corner more than a millimetre off the plane of its first three) or dented (a
	// corner turned inward) made two triangles, as SliceShape does before any cut: a dented one split from its inward corner, a bent one from its
	// first. Every other polygon, and every point, as it was.
	PieceMesh SlicerFlatAndConvex(PieceMesh const &mesh);

	// A cut piece with the caps of one cut (capOfCut == cut) made into as few polygons as their outline needs, as SliceShape does to every piece
	// when settings.joinCaps is on: a corner of the cut face's outline within a millimetre of the straight line between the corners kept beside it
	// is left out (it stays a corner of the side face it came from, a T-junction), and two triangles that make a flat, convex 4-cornered polygon
	// are made one. A cut face whose caps don't make simple outlines, or would take more than kMostSlicerWork to join, is left as it was.
	PieceMesh SlicerJoinedCaps(PieceMesh const &mesh, int32_t cut);

	// The shape cut into settings.pieces pieces by planes chosen from settings.seed: each piece about its own centre, with that centre's place in the shape's
	// space, and every texture place a whole number of texels, as the game cuts them. Each piece is one cell the cuts made, so there are exactly settings.pieces of them; a cell may hold several separate bits of the shape, and
	// they fly together. The same mesh and settings give the same pieces, byte for byte.
	//
	// THE SOLID IS THE HULL (settings.solidIsTheHull, for an open or hollow shape: a rock and the like). The cells are cut from the shape's convex
	// hull (shape_hull.h), so every cut is closed. Each piece is the shape's own polygons in its cell, the hull's faces over the shape's holes (a
	// face is drawn where a line straight in from its middle meets no polygon of the shape, or meets one first from behind), and its cell's
	// caps. The hull's faces, and so the caps, take the picture of the shape's polygon nearest them, laid flat in their own plane. A shape that
	// dips inside its hull by more than half its smallest size is refused; by more than 2 mm, the warning says how far (hullDip).
	//
	// A slice that would take more than kMostSlicerWork steps is refused, in words (work says how many it took). The cells it cuts on the way
	// may hold more points and polygons than one piece may (the shape with its bent polygons split in two, or its hull); every piece it gives
	// is within the game's limits.
	SliceResult SliceShape(PieceMesh const &shape, SliceSettings const &settings);
}
