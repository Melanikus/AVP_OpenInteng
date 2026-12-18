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

class OpenLevelFile;   // the editor's own open of a level (src/io/level_file.h)

namespace host
{
	// What a shape holds now, for the screen's question before Apply
	struct ShapePiecesNow
	{
		int ownPieces = 0;            // SUBSHAPE chunks in its SHPFRAGS
		bool fragmentType = false;    // a SHPFRGTP: the game breaks it into a level-wide type's pieces, not its own
		bool breakSound = false;      // a FRGSOUND: kept by Apply
		bool outsideShape = false;    // a SHPEXTFL: the editor's next open may copy the outside file's pieces over the ones written (above)
	};

	// What the shape of that number (its SHPHEAD1's) holds. False, with *why, when no level is open, the level can't be walked, no shape or two
	// shapes hold that number, or the shape holds two SHPFRAGS.
	bool ShapePieces_Now(OpenLevelFile *file, int32_t shapeNumber, ShapePiecesNow *now, std::string *why);

	// The level as it was just before an Apply, and the open level and the state Apply left it in
	struct ShapePiecesWayBack
	{
		std::vector<char> before;
		OpenLevelFile const *level = nullptr;
		unsigned generation = 0;
		unsigned changes = 0;
	};

	// Puts the pieces into the shape of that number. True: the level holds them now, the game's loader took it, *wayBack (when given) holds the
	// way back, and *words says what was done. False: nothing has changed, and *words says why (the slicer's refusal, a piece past the game's
	// limits, no such shape, pieces or a type already there without replaceExisting, or the loader's refusal).
	bool ShapePieces_Apply(OpenLevelFile *file, int32_t shapeNumber, model::SliceResult const &result, bool replaceExisting, ShapePiecesWayBack *wayBack,
		std::string *words);

	// The level put back as it was before the Apply that gave wayBack. False, with nothing changed and *words saying why, when the level is
	// not the one Apply left (another level, or any edit since), or the loader refuses it.
	bool ShapePieces_PutBack(OpenLevelFile *file, ShapePiecesWayBack const &wayBack, std::string *words);
}
