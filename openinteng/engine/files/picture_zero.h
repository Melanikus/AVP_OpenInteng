// picture_zero.h: NO PICTURE NUMBERED 0. A picture that an outside file numbers 0 is given a free number of its own list, and everything that
// named 0 names that number. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. A textured polygon names its picture by a NUMBER, the low bits of its colour word. The number is looked up among the `index` numbers of a
// picture list: the shape's own list (BMPLSTST) when it came from a shape file, else the level's (BMPNAMES). The game takes any number from 0 up
// (avpx chunk_load.cpp: its table runs from 0 to the highest index). The original editor does not: with its "No Textures" view on it loads no
// picture table, and its shape loader lets exactly one number through to the table that is not there: 0. It stops there. So no file this editor
// writes holds a picture 0.
//
// ONE PICTURE SPACE is one picture list and every chunk that names pictures by it. These name them (the game's loader reads its table for these
// and for nothing else):
//   - SHPPOLYS, a shape's polygons: 36 bytes each, the type at +0, the colour at +12. A polygon counts when its type is a textured one
//     (model/textured_types.h: the game's own eight) and its colour has bit 0x8000 clear; its picture number is the colour's low 15 bits;
//   - the SHPPOLYS of each of the shape's SUB-SHAPES, which use their shape's list: the pieces it breaks into (a SUBSHAPE in its SHPFRAGS), its other
//     skins (a SUBSHAPE in its ASALTTEX) and its morph frames (a SUBSHAPE in its SHPMORPH);
//   - TEXTANIM, the textures that change: each frame of each sequence holds a picture number (model/texture_anim.h has the layout).
//
// WHAT IS DONE, in place: no chunk changes its size, so every byte this does not mean to change stays as it was.
//   - the FREE NUMBER is the lowest number from 1 up that no entry of the list has and no polygon or frame names, and at most 0xfff (the original editor reads twelve bits of
//     the colour, the game fifteen: up to 0xfff both read the same number);
//   - every entry whose index is 0 gets it; every counted polygon naming 0 gets it in its colour's low bits (the other bits kept); every frame
//     naming 0 gets it. A polygon or a frame that named 0 with no entry 0 in the list is moved too: it named no picture before and names none after;
//   - a counted polygon whose low twelve bits are 0 while bits 12 to 14 are not (a number past 4095, which the original editor would read as 0)
//     is COUNTED and not changed: the caller says it.
//
// EVERY BYTE IS HOSTILE (a shape file and a level are outside input). Every size is checked before a byte is read through it, and on ANY
// refusal nothing is changed:
//   - a list whose count its bytes cannot hold, an entry that runs past the list, a name with no end, an index outside 0 to 32767 (the game's
//     own bounds);
//   - a SHPPOLYS that is not whole 36-byte records;
//   - a TEXTANIM that is not exactly its size by the game's own walk (a polygon with other than 3 corners or no sequence, a sequence with no
//     frame or more than 32767);
//   - a span that does not lie inside the bytes, or two spans that share a byte;
// AND TWO REFUSALS THAT ONLY MATTER WHEN SOMETHING HAS TO MOVE (a space with no 0 in it is left alone and is not refused for these):
//   - a shape that keeps its own list of picture NAMES (SHPTEXFN): the editor's Texture Map reads a polygon's picture name there by POSITION,
//     so moving a number would change which name is read. No stock file has one;
//   - a list with every number from 1 to 0xfff taken.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace host
{
	// Where a chunk's PAYLOAD lies in the bytes (after its 12-byte heading)
	struct PictureZeroSpan
	{
		size_t at = 0;
		size_t size = 0;
	};

	struct PictureZeroSpace
	{
		PictureZeroSpan list;                     // ONE BMPLSTST or BMPNAMES
		std::vector<PictureZeroSpan> polygons;    // each SHPPOLYS that uses it: the shape's own and each of its pieces'
		std::vector<PictureZeroSpan> anims;       // each TEXTANIM that uses it
		bool ownNames = false;                    // a shape of this space holds a SHPTEXFN: nothing of it may be moved
	};

	enum class PictureZeroResult
	{
		Done,          // something named 0 and was moved
		NothingToDo,   // no entry had index 0 and nothing named 0: the bytes are untouched
		Refused,       // the words say why: the bytes are untouched
	};

	struct PictureZeroDone
	{
		int32_t movedTo = 0;         // the free number (0 when nothing was moved)
		size_t entries = 0;          // list entries that had index 0
		size_t polygons = 0;         // counted polygons that named 0
		size_t frames = 0;           // animation frames that named 0
		size_t pastTwelveBits = 0;   // counted polygons whose low twelve bits are 0 and whose number is past 4095: not changed
	};

	// The lowest number a picture may be moved to, and the highest: what both editors and the game read alike
	int32_t const kPictureZeroFirstFree = 1;
	int32_t const kPictureZeroLastFree = 0xfff;

	// One picture space mended in place, by the rules above. `done` and `why` may be null. The same call again on its own output has nothing to do.
	PictureZeroResult PictureZero_Renumber(std::vector<char> *bytes, PictureZeroSpace const &space, PictureZeroDone *done, std::string *why);

	// THE WORDS for what a renumber did to one shape or file, the same on every status line and in the log; "" when there is nothing to say. `of`: whose pictures
	// ("barrel.rif"). A picture moved: "picture 0 of <of> is numbered <n> here". Polygons that name a number past 4095 which the original editor reads as 0
	// (counted, never changed): "<k> polygons of <of> name a picture numbered past 4095, which the original editor reads as picture 0: not changed".
	std::string PictureZero_Words(PictureZeroDone const &done, std::string const &of);

	// THE PICTURE SPACE OF ONE SHAPE: the REBSHAPE chunk whose 12-byte heading begins at shapeAt and which is shapeSize bytes long. Found by walking
	// its chunks, every size checked inside its parent: its SHPPOLYS and TEXTANIM, those of each SUBSHAPE in its SHPFRAGS, a SHPTEXFN in the shape
	// or in a piece (ownNames), and its own list, the BMPLSTST inside its SHPEXTFL. *ownList is false, and the space's list is left empty, for a
	// shape with no list of its own (it uses the level's): such a space is not one PictureZero_Renumber can take. False, with words, when the
	// chunks cannot be walked, or when the shape holds two SHPEXTFL or two lists (which one its polygons use would be a guess).
	bool PictureZero_SpaceOfShape(std::vector<char> const &bytes, size_t shapeAt, size_t shapeSize, PictureZeroSpace *space, bool *ownList, std::string *why);

	// THE PICTURE SPACE OF A SHAPE FILE: a whole REBINFF2. Its list is the BMPNAMES of its environment data (REBENVDT); its users are every shape of
	// the file that has no list of its own, each with its pieces and animations (a file may hold several shapes: they share the file's list).
	// *hasList is false, and the list left empty, for a file with no BMPNAMES. False, with words, when the chunks cannot be walked, or when the
	// file holds two environments or two lists.
	bool PictureZero_SpaceOfFile(std::vector<char> const &bytes, PictureZeroSpace *space, bool *hasList, std::string *why);

	// THE REPAIR OF A WHOLE FILE, a level or a shape file (a REBINFF2, unpacked): every picture space in it is mended. The file's own space first (its
	// BMPNAMES with every shape that has no list of its own), then each shape that has a list of its own. One line of words a space that was mended
	// (which space, the number the picture got, how many entries, polygons and frames named 0), and the totals. All or nothing: when any space is
	// refused the bytes are untouched and *why says which space and why. True with nothing changed when no space had a picture 0.
	// The picture lists that game modes keep for outside shapes (SHBMPNAM in a GAMEMODE) are counted and left as they are: the game never reads them.
	struct PictureZeroRepair
	{
		std::vector<std::string> lines;   // one a mended space, in the file's order
		size_t spaces = 0;                // spaces mended
		size_t entries = 0, polygons = 0, frames = 0;   // what named 0, over all of them
		size_t pastTwelveBits = 0;        // polygons counted and not changed (a number past 4095)
		size_t modeLists = 0;             // the game modes' own picture lists for outside shapes (SHBMPNAM) the file holds: left as they are
	};

	bool PictureZero_RepairBytes(std::vector<char> *bytes, PictureZeroRepair *repair, std::string *why);
}
