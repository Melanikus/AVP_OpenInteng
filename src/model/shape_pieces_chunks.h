// shape_pieces_chunks.h: the slicer's pieces (shape_pieces.h) as the bytes of the chunks a level holds a shape's own pieces in. Pure: no file, no
// editor, no Windows; the host puts these bytes into a level (shape_pieces_write.h) and the game's own loader reads them before the level takes
// them. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT THE GAME READS (avpx 3dc/win95/chunk_shape.cpp and chunk_load.cpp, and the game's own levels, measured 2026-12-18 by reading every stock
// level's 11,163 pieces: 881 shapes). A shape's own pieces are the SUBSHAPE chunks inside its SHPFRAGS. Each SUBSHAPE is a whole small shape:
//   SUBSHPHD  44 bytes: flags (0), the number (-1), the counts of points and polygons, the radius (a float), the box (max x, min x, max y, min y,
//             max z, min z). Every stock piece has flags 0 and number -1;
//   SHPRAWVT  the points, 3 whole numbers each, about the piece's own centre;
//   SHPVNORM  one normal for each point; SHPPNORM one for each polygon;
//   SHPPOLYS  36 bytes a polygon: the engine's type, its normal's number, its flags, its colour, then 5 corner numbers ending in -1;
//   SHPUVCRD  a count of lists, then for each list a count of corners and a u and v for each;
//   FRAGDATA  16 bytes: how many of this piece one break throws, then 3 zeros;
//   FRAGLOCN  28 bytes: where the piece's centre starts, in the parent's space (3 whole numbers), then 4 zeros.
// The stock pieces also hold a name (SHPFNAME), merge data (SHPMRGDT) or a centre (SHPCENTR); the game's loader needs none of them for a piece,
// and none is written here. The chunks go in the second most common stock order: SUBSHPHD, SHPRAWVT, SHPVNORM, SHPPNORM, SHPPOLYS, SHPUVCRD,
// FRAGDATA, FRAGLOCN (2,308 stock pieces; the most common one puts FRAGDATA and FRAGLOCN before the points).
//
// THE NUMBERS MADE HERE:
// - normals as inteng's own Recalculate Normals and Extents makes them (shape_maths.h): a polygon's from its first three corners, a point's the
//   sum of its polygons' made one long. Measured on the stock pieces: 134,920 polygon normals point the same way as that, none the other way
//   (7,458 others differ by more than a little, my guess: bent quads); 123,702 of 143,709 point normals are that sum;
// - the box from the points; the radius is the farthest point from the piece's own origin (its centre);
// - each textured polygon gets a list of its own, numbered in polygon order, and its colour word is that number in the top 16 bits and its
//   picture in the low 15 (chunk_load.cpp copy_to_shapeheader); a polygon that isn't textured keeps the colour word it has.
//
// THE PIECES ARE HELD TO WHAT THE LOADER TAKES (Tao 3: they come from a level's shape, and the loader checks them again when the host puts them
// in): at most kMostPieces in all, counting each piece as many times as it is thrown; each piece has at least one polygon, at most
// kMostPiecePoints points and kMostPiecePolygons polygons; every point, box corner and place within kFarthestPiecePlace; 3 or 4 corners a
// polygon, each a point of the piece; a textured polygon (EngineTypeIsTextured) has a picture of 0 to 32767 and every u and v a real number
// within +-kMostTexel; a polygon that isn't textured has no picture. The lists made are read back by the editor's own checked reader before
// they are given. Anything else: false, nothing given, and *why says what, in plain words.
#pragma once

#include <string>
#include <vector>

#include "shape_pieces.h"

namespace model
{
	// The SUBSHAPE chunks of every piece, whole (each with its 12-byte heading), one after another, as they go inside a SHPFRAGS. False: *chunks
	// is left as it was, and *why (when given) says why.
	bool PiecesAsChunks(SliceResult const &result, std::vector<char> *chunks, std::string *why);
}
