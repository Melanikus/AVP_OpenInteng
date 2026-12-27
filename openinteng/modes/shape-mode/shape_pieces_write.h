// shape_pieces_write.h: puts the slicer's pieces (shape_pieces.h) into the open level as one shape's own pieces, the way a level holds them: a
// SUBSHAPE for each piece, with its FRAGDATA and FRAGLOCN, inside the shape's SHPFRAGS (shape_pieces_chunks.h makes their bytes). Shape Mode's
// screen calls it after the mapper says yes. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// HOW IT WRITES (as every edit that adds chunks: anim_edit.h, object_edit.h). The level as the next save writes it (BuildLevel) is walked, the
// shape is found by the number its SHPHEAD1 holds, its SHPFRAGS is made again with the new pieces, and the whole new level is handed to
// OpenLevelFile::ReplaceLevel: the game's own loader reads it first, every piece through the same checked readers as any level file's (Tao 3), and
// only a level it takes is swapped in. When it refuses, nothing has changed.
//
// WHAT IS KEPT AND WHAT IS REPLACED. In the shape's SHPFRAGS: its own pieces (SUBSHAPE) and a fragment type (SHPFRGTP, which the game takes
// instead of own pieces, chunk_load.cpp) are replaced, and only when the caller says the mapper said yes (replaceExisting); without it a shape
// that has either is refused, with nothing changed. Its break sound (FRGSOUND) and anything else in it are kept as they were, after the new
// pieces. A shape with no SHPFRAGS gets one at the end of its chunks. A fragment type's own sound goes with the type.
//
// THE WAY BACK. Apply gives back the level as it was just before (ShapePiecesWayBack), and PutBack puts it back through
// OpenLevelFile::PutBackLevel, but only while the level is still the one Apply left: the same open level, with no other edit since (its
// Generation and Changes as Apply left them). Then the level is byte for byte what it was, and it is marked changed only if that differs from the
// file (PutBackLevel's own rule).
//
// AN OUTSIDE SHAPE (one with SHPEXTFL: 488 of the 878 stock shapes with own pieces, measured 2026-12-18). The game reads the level's own pieces
// as written here. But the editor, at every open, copies an outside shape's pieces from its own shape file over the level's when it finds that
// file in the shape folder (shape_update.h, as inteng does): then the pieces written here are replaced at the next open. ShapePieces_Now says
// whether a shape is an outside one, so the screen can say so before the mapper says yes.
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "shape_pieces.h"

#include "level_file.h"   // OpenLevelFile, the editor's own open of a level; LevelAsItWas, what a way back keeps of it

namespace host
{
	// What a shape holds now, for the screen's question before Apply
	struct ShapePiecesNow
	{
		int ownPieces = 0;            // SUBSHAPE chunks in its SHPFRAGS
		bool fragmentType = false;    // a SHPFRGTP: the game breaks it into a level-wide type's pieces, not its own
		bool breakSound = false;      // a FRGSOUND: kept by Apply
		bool outsideShape = false;    // a SHPEXTFL: the editor's next open may copy the outside file's pieces over the ones written (above)

		// A LIST THAT REPEATS. Some stock shapes hold the same pieces more than once: Sulaco_a's and Sulaco_p's missile3 holds one set of 19
		// pieces five times over (95 SUBSHAPE chunks, 19 different, at 19 places), and 46 of the 878 stock shapes with pieces of their own
		// hold one set repeated in order (measured 2026-12-18). The game throws every copy, so a break throws each piece that many times,
		// one on top of another. These say so, for the screen:
		long long thrownPerBreak = 0; // what one break throws: each SUBSHAPE as many times as its FRAGDATA says, once with none (chunk_load.cpp)
		int differentPieces = 0;      // SUBSHAPE chunks that differ from every other, byte for byte (a copy holds the same place too)
		int differentPlaces = 0;      // different FRAGLOCN places (every piece with no FRAGLOCN counts as the one place "none")
		int setRepeats = 1;           // more than 1: the list is its first ownPieces / setRepeats pieces, then the same again, byte for byte, this many times
	};

	// What the shape of that number (its SHPHEAD1's) holds. False, with *why, when no level is open, the level can't be walked, no shape or two
	// shapes hold that number, or the shape holds two SHPFRAGS.
	bool ShapePieces_Now(OpenLevelFile *file, int32_t shapeNumber, ShapePiecesNow *now, std::string *why);

	// The shape's whole REBSHAPE chunk as the level holds it now (for the questions: an outside shape's file name is read from it, shape_update.h ShapeUpdate_FileName). False, with *why,
	// for the reasons ShapePieces_Now gives.
	bool ShapePieces_ShapeChunk(OpenLevelFile *file, int32_t shapeNumber, std::vector<char> *chunk, std::string *why);

	// THE SHAPE FOR THE SLICER: the shape of that number as one mesh (model::PieceMeshFromShape), read from the level as the next save writes it: its
	// SHPHEAD1, SHPRAWVT, SHPPOLYS, normals and SHPUVCRD (the first of each name, as the loader takes them), each read by the editor's own checked
	// reader (shape_model.h, uv_model.h). So the screen hands the slicer a shape number and nothing it holds itself. False, with *why: the reasons
	// ShapePieces_Now gives, a shape with no header, points or polygons, numbers the readers refuse, or a polygon of 5 corners or a texture list
	// it can't take (PieceMeshFromShape).
	bool ShapePieces_MeshOf(OpenLevelFile *file, int32_t shapeNumber, model::PieceMesh *mesh, std::string *why);

	// The level as it was just before an Apply, and the open level and the state Apply left it in
	struct ShapePiecesWayBack
	{
		std::vector<char> before;
		LevelAsItWas asLeft;   // the level as the write left it (level_file.h): the way back is good only for that very level, not swapped and not edited since
		bool trial = false;   // made by ShapePieces_Try: pieces in for a look, never the mapper's yes; the screen puts them back (below)
	};

	// Puts the pieces into the shape of that number. True: the level holds them now, the game's loader took it, *wayBack (when given) holds the
	// way back, and *words says what was done. False: nothing has changed, and *words says why (the slicer's refusal, a piece past the game's
	// limits, no such shape, a picture number its parent's table doesn't hold (the loader would silently draw that polygon as a line), pieces
	// or a type already there without replaceExisting, or the loader's refusal).
	//
	// markPieces (Shape Mode's Apply, not a trial): for an OUTSIDE shape, the level is also made to remember that this shape's pieces were set here (avpx_pieces_mark.h: a record in the level's AVPXDATA, written in the
	// SAME image as the pieces, so the mark and the pieces are one step or neither), so the next open's update from the shape's file keeps them. A shape that is not an outside shape, or whose file name the update could never take it from, gets no mark (nothing refreshes it).
	// When the mark can't be made (the level's block can't be changed, or its AVPXPCES record is one this can't read) the whole Apply is refused with the reason: pieces that would be thrown away at the next open
	// are never written.
	bool ShapePieces_Apply(OpenLevelFile *file, int32_t shapeNumber, model::SliceResult const &result, bool replaceExisting, ShapePiecesWayBack *wayBack,
		std::string *words, bool markPieces = false);

	// A TRIAL: the pieces put in for a look (Shape Mode's Play), written as Apply writes them, in place of any pieces or type the shape has, because
	// a trial is never the mapper's yes: it is always taken out again by ShapePieces_PutBack before anything else happens to the level (a new
	// slice, Exit, the level going, a Save, the mapper's Add). So it refuses without a wayBack to take it out with, and marks it a trial. The view's
	// reload leaves a trial able to be put back (it only builds and writes the view's copy), unless Placement Gravity is on: then the reload
	// writes every moved object (PlacementGravityFlush, an edit), and the put-back is refused. The screen keeps a trial and Gravity apart.
	bool ShapePieces_Try(OpenLevelFile *file, int32_t shapeNumber, model::SliceResult const &result, ShapePiecesWayBack *wayBack, std::string *words);

	// REMOVE (Shape > Remove the pieces..., on the mapper's yes): the shape of that number loses its own pieces (every SUBSHAPE) or its link to a fragment type
	// (SHPFRGTP: the type itself stays in the level, for the other shapes that name it); its break sound and anything else in its SHPFRAGS stay, and a SHPFRAGS
	// with nothing left is left out. The game takes a shape with a SHPFRAGS that holds no piece and no type for one with no SHPFRAGS (chunk_load.cpp), so the
	// object breaks with no pieces: the explosion and its sound happen and nothing flies (bh_debris.cpp). Written as Apply writes, and with its way back (PutBack
	// below). True: the game's loader took it and *words says what was taken out. False: nothing has changed and *words says why (no such shape, the shape holds
	// no pieces and no type, or the loader's refusal).
	// markPieces: as Apply's: an outside shape's Remove is remembered the same way, so the next open does not bring the file's pieces back.
	bool ShapePieces_Remove(OpenLevelFile *file, int32_t shapeNumber, ShapePiecesWayBack *wayBack, std::string *words, bool markPieces = false);

	// The level put back as it was before the Apply that gave wayBack. False, with nothing changed and *words saying why, when the level is
	// not the one Apply left (another level, or any edit since), or the loader refuses it.
	bool ShapePieces_PutBack(OpenLevelFile *file, ShapePiecesWayBack const &wayBack, std::string *words);
}
