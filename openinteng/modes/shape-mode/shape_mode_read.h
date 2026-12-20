// shape_mode_read.h: WHAT SHAPE MODE READS FROM A LEVEL FOR ONE PLACED OBJECT. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHY A FILE OF ITS OWN. shape_mode.cpp holds the screen: the drawing, the camera, the pointer, the game's break played in the room. Nothing of that can be linked into
// a unit test. But the bytes a level hands to Shape Mode are hostile (Tao 3): a shape's points and polygons, its sub-shapes (the pieces), their counts and places,
// their picture names and numbers. That reading is here, with no drawing in it, so a unit test can feed it real levels with their real fields spoiled and run it under the
// address sanitizer (tests/host_shape_mode_read_test.cpp, run by AvP-docs/tools/po/run-units-asan.sh).
//
// WHAT IT DOES. ShapeMode_ReadShape takes the object's shape, its texture places, the names of its pictures, its own pieces (REBSHAPE > SHPFRAGS > SUBSHAPE), the words
// that say whether the game would break it, the stack view's numbers, and the shape as the slicer takes it. A shape it cannot show it refuses with a plain sentence and
// changes nothing it was given. A piece it cannot read is left out and counted. It writes nothing to the level.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "shape_model.h"    // model::ShapeModel
#include "shape_slicer.h"   // model::PieceMesh, PieceMeshFromShape
#include "uv_model.h"       // model::PolygonUv, model::UvList

class File_Chunk;      // the game's chunk library
class OpenLevelFile;   // the editor's own open of a level

namespace host
{
	// A piece the shape already has: its own points and polygons about its own middle, where that middle is in the shape's space (FRAGLOCN, the shape's units),
	// and how many of it one break throws (FRAGDATA, 1 when it has none)
	struct ShapeModePiece
	{
		model::ShapeModel shape;
		std::vector<model::UvList> lists;   // its own texture places (SHPUVCRD), by the list number its polygons' colour words hold
		int32_t place[3] = { 0, 0, 0 };
		int32_t count = 1;
		// THE STACK VIEW: what this piece is among the others
		uint64_t meshHash = 0;          // its points and faces, not its place
		int sameAs = -1;                // the first earlier piece with the same points, faces and place (-1: none)
		int atPlace = 1;                // how many pieces sit at this very place (itself included)
		int32_t spread[3] = { 0, 0, 0 };   // where Shape > Display overlapping shapes puts it, beside the others at its place (drawn only)
	};

	// What was read for one object
	struct ShapeModeRead
	{
		model::ShapeModel shape;
		std::vector<model::PolygonUv> uvs;   // each polygon's picture and texture places, as the Texture Map mode reads them (empty when they couldn't be read)
		size_t users = 0;
		std::vector<std::string> userNames;      // the first few names of the objects that use the shape (for the questions: which objects a change reaches)
		double centre[3] = { 0.0, 0.0, 0.0 };   // the middle of the points' box, in the shape's units
		double radius = 1.0;                     // the farthest point from the middle, in the shape's own units
		std::vector<ShapeModePiece> pieces;
		std::string pieceNote;                   // why the pieces are none or fewer than the file has, in words ("" when all was read)
		// the stack view of the shape's own pieces
		size_t places = 0, mostAtPlace = 0, different = 0, setSize = 0, setRepeats = 1, atOrigin = 0;
		bool piecesMissTheShape = false;         // the pieces' box and the shape's do not overlap (the file puts them elsewhere)
		std::string breaks;                      // whether the game would break the object, in words
		// the pictures' names by picture number, which the pieces use too (the game gives them the parent's list)
		std::vector<std::string> names;
		bool outsideList = false;                // the names came from the outside file's own picture list
		bool outsideShape = false;               // the shape comes from an outside file (SHPEXTFL): its pictures are that file's list, not the level's
		// the shape as the slicer takes it
		model::PieceMesh mesh;
		bool meshOk = false;
		std::string meshWhy;                     // why the shape is not a mesh the slicer takes, in words
	};

	// The bytes of one SUBSHAPE as the file holds them, chunk by chunk (a chunk the sub-shape does not have: has... false). This is what the level's chunks give to the piece
	// reader, and what a unit test hands it straight, so its own bounds are tried whatever the game's loader would have refused at open.
	struct ShapeModePieceBytes
	{
		bool hasHeader = false, hasPoints = false, hasPolygons = false, hasPolyNormals = false, hasPointNormals = false, hasUv = false, hasData = false, hasPlace = false;
		bool unreadable = false;   // a chunk of it was there and its bytes could not be taken from the file
		std::vector<unsigned char> header;        // SUBSHPHD (44 bytes: flags, number, points, polygons, radius, six extents)
		std::vector<unsigned char> points;        // SHPRAWVT
		std::vector<unsigned char> polygons;      // SHPPOLYS
		std::vector<unsigned char> polyNormals;   // SHPPNORM
		std::vector<unsigned char> pointNormals;  // SHPVNORM
		std::vector<unsigned char> uv;            // SHPUVCRD
		std::vector<unsigned char> data;          // FRAGDATA (how many of it one break throws)
		std::vector<unsigned char> place;         // FRAGLOCN (where, three whole numbers)
	};

	// One piece from its bytes: false when the sub-shape cannot be read (no header, points or polygons, a header under 44 bytes, a shape the model refuses, more polygons than the
	// screen shows). Never reads past the bytes it is given. A place farther out than the game's farthest (2^24 either way, as the loader holds it) is taken as no place; a missing or short FRAGDATA as 1 piece.
	bool ShapeMode_PieceFromBytes(ShapeModePieceBytes const &in, ShapeModePiece *out);

	// The pieces of all the sub-shapes, the first kShapeModeReadMostPieces that can be read; the others are left out and said in into->pieceNote. beyond: sub-shapes past the most that were
	// not even taken from the file; notChunks: SUBSHAPEs that are not chunks with children (left out too).
	void ShapeMode_PiecesFromBytes(std::vector<ShapeModePieceBytes> const &subs, size_t beyond, size_t notChunks, ShapeModeRead *into);

	// The stack view's numbers for what.pieces (how many places, how many together at one place, how many different, whether one set repeats), and each piece's sameAs,
	// atPlace and spread. A piece at place 0, 0, 0 is not "at the origin" in the game: it starts at a random spot in the shape's box (said in the words)
	void ShapeMode_AnalysePieces(ShapeModeRead *what);

	// Reads the object `id` of `level` (opened as `store`) for Shape Mode. True: *out is whole. False: *words says why the shape cannot be shown ("Shape Mode: ..."), and *out
	// holds nothing to use. At most kShapeModeReadMostPieces pieces are read; more are left out and said in pieceNote.
	bool ShapeMode_ReadShape(File_Chunk *level, OpenLevelFile const *store, uint8_t const *id, ShapeModeRead *out, std::string *words);

	size_t const kShapeModeReadMostPieces = 1000;

	// The most polygons one shape is drawn with; a shape with more is refused, with the words
	size_t const kShapeModeMostPolygons = 50000;
}
