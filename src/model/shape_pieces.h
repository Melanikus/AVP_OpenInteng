// shape_pieces.h: what crosses between Shape Mode's screen and the slicer that breaks a shape into pieces (auto-frag): the shape going in, the
// numbers that choose the cuts, and the pieces coming out. Plain numbers only: no editor, game or Windows type, so the slicer (shape_slicer.h) is
// tested alone. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT A PIECE IS IN THE GAME. A shape that breaks throws its own pieces: each is a SUBSHAPE under the shape's SHPFRAGS, with a FRAGDATA (how many
// of it) and a FRAGLOCN (where it starts, in the parent's space) (avpx 3dc/win95/chunk_shape.cpp, chunk_load.cpp). So a piece here is a whole small
// shape whose points are about its own centre, and the place of that centre in the parent shape's space, which becomes its FRAGLOCN.
//
// THE GAME'S LIMITS, which every result is held to (the slicer refuses rather than gives anything past them):
// - a polygon has 3 or 4 corners (avpx 3dc/win95/chunk_type.hpp, ChunkPoly vert_ind[4]);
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
		int32_t picture = -1;         // its picture's number in the shape's picture list (SHPTEXFN); -1: not textured
		int32_t colour = 0;           // a polygon that isn't textured: its colour word as the file holds it; a textured one: 0 (the writer makes the word)
		bool fromCut = false;         // true for a face the slicer made to close a cut (a cap); a split piece of an old face is false
	};

	// A shape, or a piece of one.
	struct PieceMesh
	{
		std::vector<PiecePoint> points;
		std::vector<PiecePolygon> polygons;
	};

	// How a shape is cut. The same mesh, numbers and seed always give the same pieces, byte for byte.
	struct SliceSettings
	{
		uint32_t seed = 1;            // chooses the planes
		int cuts = 1;                 // how many planes, 1 to kMostPieces - 1
		int32_t thinnest = 4;         // a piece thinner than this (mm, along any of its own box's sides) is refused as a sliver
		bool closeCuts = true;        // close each cut with caps where it can (a closed loop of cut edges); an open shell is always left open
	};

	// One piece: its mesh about its own centre, and where that centre is in the parent shape's space (its FRAGLOCN).
	struct ShapePiece
	{
		PieceMesh mesh;
		PiecePoint place;
	};

	// What the slicer gives: the pieces, or why there are none. Nothing is half done: a refusal gives no pieces.
	struct SliceResult
	{
		std::vector<ShapePiece> pieces;
		std::string refused;          // empty when the pieces are good; else plain words for the screen
		bool openShell = false;       // the shape had an edge with only one polygon: no cut was closed
	};
}
