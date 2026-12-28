// shape_pieces.h: what crosses between Shape Mode's screen and the slicer that breaks a shape into pieces (auto-frag): the shape going in, the
// numbers that choose the cuts, and the pieces coming out. Plain numbers only: no editor, game or Windows type, so the slicer (shape_slicer.h) is
// tested alone. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT A PIECE IS IN THE GAME. A shape that breaks throws its own pieces: each is a SUBSHAPE under the shape's SHPFRAGS, with a FRAGDATA (how many
// of it) and a FRAGLOCN (where it starts, in the parent's space) (avpx avpx/engine/files/chunk_shape.cpp, chunk_load.cpp). So a piece here is a whole small
// shape whose points are about its own centre, and the place of that centre in the parent shape's space, which becomes its FRAGLOCN.
//
// THE GAME'S LIMITS, which every result is held to (the slicer refuses rather than gives anything past them):
// - a polygon has 3 or 4 corners (avpx avpx/engine/files/chunk_type.hpp, ChunkPoly vert_ind[4]);
// - a point is whole millimetres, and every point and place is within kFarthestPiecePlace of the middle (chunk.hpp, CheckPlace);
// - one break makes at most kMostPieces pieces (chunk.hpp, MostPiecesFromOneBreak);
// - one piece has at most kMostPiecePoints points (avpx system.h, maxrotpts) and kMostPiecePolygons polygons (system.h, maxpolys).
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace model
{
	int const kMostPieces = 100;                 // chunk.hpp MostPiecesFromOneBreak
	int const kMostPiecePoints = 16384;          // system.h maxrotpts
	int const kMostPiecePolygons = 4000;         // system.h maxpolys
	int32_t const kFarthestPiecePlace = 1 << 24; // chunk.hpp FarthestPlace, in millimetres, along each of x, y and z

	// The least a piece's place must be along one of x, y and z for the game to keep it at every level scale. The game takes a piece's place
	// times the level's scale, cut toward 0 to a whole number (chunk_load.cpp ScaledWithin, level_scale.h), and throws a piece whose place came
	// out 0 0 0 from a random place in the parent's box (bh_debris.cpp MakeFragments). The least scale a level may have is 1/16
	// (environment_chunk.hpp LevelScaleLeast), so a place with one part 16 or more across never comes out 0 0 0. (A place of 0 1 0 does, at
	// the 0.8 and 0.9 scales some stock levels have.)
	int32_t const kPlaceSafeAtEveryScale = 16;

	// A point, in whole millimetres, as the file holds it (SHPRAWVT).
	struct PiecePoint
	{
		int32_t x, y, z;
	};

	// One corner of a polygon: which point, and where on the polygon's picture it is (texels, as SHPUVCRD holds them; 0, 0 when untextured).
	struct PieceCorner
	{
		int32_t point;
		float u, v;
	};

	// A polygon of 3 or 4 corners, in the order the file holds them.
	struct PiecePolygon
	{
		int cornerCount = 0;          // 3 or 4
		PieceCorner corners[4] = {};
		int32_t engineType = 0;       // as the shape's own polygon (SHPPOLYS), copied
		int32_t flags = 0;            // as the shape's own polygon, copied
		int32_t picture = -1;         // a textured polygon's picture number as its colour word holds it (the low 15 bits), copied as it is; -1: not textured
		int32_t colour = 0;           // a polygon that isn't textured: its colour word as the file holds it; a textured one: 0 (the writer makes the word)
		bool fromCut = false;         // true for a face the slicer made to close a cut (a cap); a split piece of an old face is false
		int32_t capOfCut = -1;        // a cap: which of SliceShape's cuts made it (1 for the first); -1 for any other polygon, and for CutMesh's own caps
	};

	// A shape, or a piece of one.
	struct PieceMesh
	{
		std::vector<PiecePoint> points;
		std::vector<PiecePolygon> polygons;
	};

	// How the planes are chosen. Every pattern is only a way of choosing planes; the cut itself is the same.
	enum class SlicePattern
	{
		Planes,                       // the biggest piece so far is cut by a plane through near its middle, at an angle from the seed, until there are enough
	};

	// How a shape is cut. The same mesh, numbers and seed always give the same pieces, byte for byte.
	struct SliceSettings
	{
		SlicePattern pattern = SlicePattern::Planes;
		uint32_t seed = 1;            // chooses the planes
		int pieces = 8;               // how many pieces, 2 to kMostPieces (exactly this many: separate bits in one cell fly as one piece)
		int offCentre = 40;           // how far from a piece's middle a plane may pass, in percent of the piece's size, 0 to 90
		int32_t thinnest = 8;         // a plane that would leave a piece thinner than this (mm) is not used, and the next one from the seed is tried
		bool closeCuts = true;        // close each cut with caps where it can (a closed loop of cut edges); an open shell is always left open
		bool joinCaps = true;         // once cut, each piece's caps of one cut made into as few polygons as their outline needs (SlicerJoinedCaps says how);
		                              // off: every cap edge meets a side face's edge point for point, as cut
		bool solidIsTheHull = false;  // the auto-frag spec's "rock" style (3.8), for an open or hollow shape: its convex hull is the solid that is cut,
		                              // and each piece is the shape's own polygons in its cell, the hull's faces where the shape has a hole, and
		                              // its cut faces (SliceShape says how)
		bool capOpenShapes = false;   // with closeCuts: a cut of an open shape is closed too, where the shape has material (shape_slicer.h, CutMesh,
		                              // says how); off, an open shape's cuts stay open, as before. solidIsTheHull wins when both are on
	};

	// One piece: its mesh about its own centre, and where that centre is in the parent shape's space (its FRAGLOCN).
	struct ShapePiece
	{
		PieceMesh mesh;
		PiecePoint place;
		int32_t count = 1;            // how many of it one break throws (FRAGDATA)
	};

	// Whether a piece stands anywhere but where a drag found it: its place is not `place`, or its points are not those of `mesh` (a count or any point's x, y or z). A drag that ends where it began is no
	// move; a press and release with the pointer still is none either (SM-2: only a move is a hand edit of the pieces)
	inline bool PieceMovedFrom(ShapePiece const &piece, int32_t const place[3], PieceMesh const &mesh)
	{
		if (piece.place.x != place[0] || piece.place.y != place[1] || piece.place.z != place[2] || piece.mesh.points.size() != mesh.points.size())
		{
			return true;
		}

		for (size_t p = 0; p < mesh.points.size(); p++)
		{
			if (piece.mesh.points[p].x != mesh.points[p].x || piece.mesh.points[p].y != mesh.points[p].y || piece.mesh.points[p].z != mesh.points[p].z)
			{
				return true;
			}
		}

		return false;
	}

	// One straight line a cut made across the shape's surface, in the shape's space, for the screen to draw.
	struct CutLine
	{
		PiecePoint a, b;
	};

	// What the slicer gives: the pieces, or why there are none. Nothing is half done: a refusal gives no pieces.
	struct SliceResult
	{
		std::vector<ShapePiece> pieces;
		std::vector<CutLine> cutLines;
		std::string refused;          // empty when the pieces are good; else plain words for the screen
		std::string warning;          // pieces with more polygons than stock's (the words give the numbers); empty when none. Never a refusal.
		int capPolygonsAsCut = 0;     // the caps the cuts made, before they were joined (joinCaps), in all the pieces
		int capPolygons = 0;          // the caps the pieces hold
		bool openShell = false;       // the shape had an edge with only one polygon (or more than two): no cut was closed (but with solidIsTheHull)
		int openShapeCuts = 0;        // with capOpenShapes: the cuts that went through an open part's polygons
		int openShapeCutsLeftOpen = 0;// of them, the ones left open, all or in part (the warning says where and why)
		int openShapeCutsWithASeam = 0;// of them, the ones closed across a crossing, with a point the shape's faces don't have (the warning says so)
		double hullDip = 0;           // with solidIsTheHull: how far the hull stands out past the shape's surface where it dips in (mm), so how
		                              // far the pieces' cut faces may stand out past it there (shape_hull.h, ShapeHullGap)
		int64_t work = 0;             // the steps of work the slice took (shape_slicer.h, kMostSlicerWork, the most it may take)
	};
}
