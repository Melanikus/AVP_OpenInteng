// shape_file_parts.h: ONE SHAPE AS A SHAPE FILE, for the placement picker's tiles (shape_picker.h), pure: no file, no Windows, no chunk library. Written
// 2026-12-09 for the AvP port. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. A tile's picture is drawn from a SHAPE FILE's bytes (shape_thumb.h ShapeThumb_Read: a REBINFF2 holding a REBSHAPE and a REBENVDT with the picture
// list and the file's name). Two kinds of tile hold a shape that no file on the disk holds:
//   - the level's own shape ("in this level", or the level's alone): the picker makes it a file from the level's chunks (shape_picker_screen.cpp
//     LevelShapeAsFile);
//   - a Predator pick-up (AvP #430): its shape is cut from the player's own hnpcpredator.rif as the picker opens (pred_models.h PredModel_Shape gives one
//     whole REBSHAPE chunk), and nothing is written to the disk.
// Both are made into a file by the SAME assembly, here, so a tile's picture is made one way whatever the shape came from.
//
// WHAT THE FILE HOLDS (as LevelShapeAsFile made it before this was shared, byte for byte): REBINFF2 { REBSHAPE { SHPHEAD1, SHPRAWVT, SHPPOLYS, SHPPNORM,
// SHPVNORM, SHPUVCRD: those the shape has, in that order }, REBENVDT { BMPNAMES: the shape's outside-file picture list (its SHPEXTFL's BMPLSTST: the same
// bytes, BMPNAMES's very form, shape_import.h), RIFFNAME: its SHPEXTFL's own, those it has } }. The REBENVDT is written even when it holds nothing (then
// the drawing shades every polygon). Each chunk is its 8-letter name, its size (12 + what it holds) and what it holds, copied as given: a shape's numbers
// are judged where they are read (ShapeThumb_Read checks every count against its bytes), never here.
//
// THE CHUNK IS HOSTILE (Tao 3): ShapeFile_PartsOfShapeChunk walks it inside itself, every child inside its parent and every size checked
// (shape_import.h shape_chunks), before a byte of it is copied. A chunk that doesn't walk is refused whole: nothing half read is given.
#pragma once

#include <string>
#include <vector>

namespace host
{
	// One chunk of the shape: the bytes after its 12-byte heading. present false: the shape has no chunk of that name (it is not written)
	struct ShapeFilePart
	{
		bool present = false;
		std::vector<char> payload;
	};

	int const kShapeFileShapeChunks = 6;

	// The shape's own chunks a drawing reads, in the order the file holds them: "SHPHEAD1", "SHPRAWVT", "SHPPOLYS", "SHPPNORM", "SHPVNORM", "SHPUVCRD"
	extern char const *const kShapeFileShapeChunkNames[kShapeFileShapeChunks];

	struct ShapeFileParts
	{
		ShapeFilePart shape[kShapeFileShapeChunks];   // in kShapeFileShapeChunkNames' order
		ShapeFilePart pictures;                       // the shape's SHPEXTFL's BMPLSTST: written as the file's BMPNAMES
		ShapeFilePart fileName;                       // the shape's SHPEXTFL's RIFFNAME
	};

	// THE ASSEMBLY: the file's bytes from the parts, as above. False, with *file untouched, only when a chunk would be bigger than its size word can say
	// (2^31 - 1 bytes; never for a real shape: the most a shape file may be read is far under it, shape_import.h)
	bool ShapeFile_FromParts(ShapeFileParts const &parts, std::vector<char> *file);

	// A REBSHAPE chunk's bytes, its heading included and nothing after it (what pred_models.h PredModel_Shape gives), into its parts: of each name, the
	// FIRST child that has it (as the chunk library's lookup_single_child takes it). False, with *why in words and *parts untouched, when: the bytes are
	// not one REBSHAPE chunk (shorter than a heading, another name, a size word that isn't exactly the bytes' size), a child is shorter than a heading or
	// runs past the shape, a tail too short to be a chunk is left, or its SHPEXTFL's own children don't walk in the same way
	bool ShapeFile_PartsOfShapeChunk(std::vector<char> const &rebshape, ShapeFileParts *parts, std::string *why);
}
