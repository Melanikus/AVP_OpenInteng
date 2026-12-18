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
		int32_t picture = -1;         // a textured polygon's picture number as its colour word holds it (the low 15 bits), copied as it is; -1: not textured
		int32_t colour = 0;           // a polygon that isn't textured: its colour word as the file holds it; a textured one: 0 (the writer makes the word)
		bool fromCut = false;         // true for a face the slicer made to close a cut (a cap); a split piece of an old face is false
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
		int pieces = 6;               // how many pieces, 2 to kMostPieces (a piece that falls apart in two counts as two)
		int offCentre = 40;           // how far from a piece's middle a plane may pass, in percent of the piece's size, 0 to 90
		int32_t thinnest = 8;         // a plane that would leave a piece thinner than this (mm) is not used, and the next one from the seed is tried
		bool closeCuts = true;        // close each cut with caps where it can (a closed loop of cut edges); an open shell is always left open
	};

	// One piece: its mesh about its own centre, and where that centre is in the parent shape's space (its FRAGLOCN).
	struct ShapePiece
	{
		PieceMesh mesh;
		PiecePoint place;
		int32_t count = 1;            // how many of it one break throws (FRAGDATA)
	};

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
		bool openShell = false;       // the shape had an edge with only one polygon (or more than two): no cut was closed
	};
}
