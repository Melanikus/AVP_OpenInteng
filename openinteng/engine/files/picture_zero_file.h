// picture_zero_file.h: THE REPAIR OF PICTURE 0 ON A FILE: a mended COPY is written, the file itself is never touched. Written 2026-12-26 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// picture_zero.h says what a picture 0 is and why no file this editor writes holds one. A file that exists already (a level, a shape file) is
// mended only here, when someone asks for it by the start word "-repair-picture-zero <in> <out>" (editor_main.cpp): the open and the save never
// mend it. The steps:
//
//   1. <in> is read as HOSTILE input on one handle (ShapeExtract_ReadMapFile: a plain file with one name, 1 byte to 16 MB, never through a link).
//   2. A packed file (REBCRIF1) is unpacked by the game's own checked decoder (ShapeExtract_MapBytes).
//   3. Every picture space of it is mended (PictureZero_RepairBytes): all or nothing. A space that can't be mended refuses the whole file.
//   4. A file that was packed is packed again by the one function that packs a level (level_pack.h LevelFile_Pack), and the package is unpacked and compared before
//      anything is written. A file that was not packed stays plain: the copy keeps the form of the file read, for whatever knows that file by its bytes (a shape file
//      is known to the shapes cache by its plain bytes).
//   5. <out> is MADE NEW (NewFile_Save: "create new", flushed, read back and compared). A file of that name already there is never written over,
//      whatever it holds, so <in> can't be named as <out> and a second run can't destroy the first one's file.
//
// Nothing is written when the file is refused, or when it holds no picture 0.
#pragma once

#include <string>
#include <vector>

namespace host
{
	enum class PictureZeroFileResult
	{
		Written,         // <out> was made and holds the mended file
		NothingToMend,   // <in> holds no picture 0: no file was made
		Refused,         // *why says why: no file was made, none was changed
	};

	// in, out: the two files' paths. out's folder has to be there already. lines (when asked for): one line of words a mended space, then one with
	// the totals; on NothingToMend one line that says so; on Refused none.
	PictureZeroFileResult PictureZero_RepairFile(std::string const &in, std::string const &out, std::vector<std::string> *lines, std::string *why);
}
