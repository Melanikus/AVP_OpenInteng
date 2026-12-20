// avpx_data.h: AVPX'S OWN BLOCK IN A LEVEL, AVPXDATA: the records only AvPx reads (a water surface, later the rain and the duck), kept and changed by kind.
// Written 2026-11-29 by Melanikus (Drake), from Melanikus (Dietrich)'s water_surface.cpp reader of the same day, for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// WHERE IT LIVES (Frost's design, AvP-docs director/design-frost-ghost-chunk.md; the owner approved it, 2026-11-29): ONE chunk named AVPXDATA at the TOP of
// the level, written LAST, holding one chunk per record: an 8-letter kind (AVPXWATR, AVPXRAIN, ...), then its size as a 32-bit little-endian whole number
// counting its own 12-byte heading, then its body. Every size is a multiple of 4 and ends inside its parent. Steam's AvP keeps the block as bytes it doesn't
// know and never looks inside (it played a level with an unknown top-level chunk, StrandedChunk.rif, 2026-11-29); only AvPx reads it.
//
// WHAT THIS FILE DOES: it reads the block into its records, each kept as the very bytes the file holds, and builds the level again with the records a kind's
// own code (avpx_water.h, ...) gives back: every other top chunk as it was and in its order, then AVPXDATA, last, holding the records; no AVPXDATA at all when
// there are none, so a level without AvPx data stays byte for byte what it was. The file's own size (bytes 8 to 11) is put right. What a record's body
// means is its kind's business, never this file's: a kind it doesn't know is kept as it is, in its place.
//
// HOSTILE BYTES (Tao 3): every size is checked as the chunks are walked (level_image.h's walk, and a record's size must also be a multiple of 4). Insides that
// can't be walked, a level with two AVPXDATA (AvPx reads the first and leaves the second out; moving either would change which one that is), or more records
// than kAvpxMostRecords make the editor refuse to change the block at all, and say why: it would have to guess what the bytes were. A record handed in to be
// written is checked the same way, so nothing written here has a size that lies (Steam's AvP, which checks less, is only safe with honest sizes).
#pragma once

#include <stddef.h>

#include <string>
#include <vector>

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	size_t const kAvpxMostRecords = 65536;   // records in one block, of every kind together (a level holds at most 64 water surfaces and 1024 rain records)

	// One record of the block: its kind (its chunk's 8 letters) and its whole chunk, heading included, exactly as the file holds it
	struct AvpxRecord
	{
		std::string kind;
		std::vector<char> bytes;
	};

	// The block as a level holds it
	struct AvpxBlock
	{
		std::vector<AvpxRecord> records;   // the first AVPXDATA's records, in the file's order (none when it has none, or when damaged)
		size_t containers = 0;             // AVPXDATA chunks at the top of the level
		bool damaged = false;              // the first AVPXDATA's insides can't be walked
		std::string damage;                // where, when damaged
	};

	enum class AvpxDataResult
	{
		Done,
		CantRead,        // the level itself can't be walked: not REBINFF2, its own size isn't its bytes', or a top chunk's size can't be real
		Damaged,         // the first AVPXDATA's insides can't be walked (AvpxBlock::damage says where)
		TwoContainers,   // the level holds more than one AVPXDATA
		BadRecord,       // a record handed in isn't a whole chunk of its kind with an honest size
		TooBig,          // the level would be bigger than a chunk's size can say
		NothingOpen,     // the open level's functions: no level is open
		LoaderRefused,   // the open level's functions: the game's own loader wouldn't take the changed level, so nothing changed
	};

	char const *AvpxDataWords(AvpxDataResult result);

	// A chunk's 8-letter name to show: a byte that is no plain letter (a hostile name) is shown as '.'
	std::string AvpxData_ShownKind(char const *eightLetters);

	// A whole record of that kind holding that body (the heading made here, its size right); the body's length must be a multiple of 4
	AvpxRecord AvpxData_Record(char const *kind, std::vector<char> const &body);

	// THE BYTES, on their own (the unit tests use these): a whole unpacked level, REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it.
	// Reads the level's block; false only when the level itself can't be walked (then *out holds nothing). Two AVPXDATA, or insides that can't be walked,
	// still read true: AvpxBlock says so, and AvpxData_ToImage refuses them.
	bool AvpxData_FromImage(std::vector<char> const &image, AvpxBlock *out);

	// The level holding these records, in this order, as its block: every top chunk but AVPXDATA as it was, then AVPXDATA, last (none when records is empty).
	// Refused, with *out untouched and the words in *why, as AvpxDataResult says.
	// ONE RECORD PER KIND (the game's avpx_data_rules.h; AvP #401, AVP_OpenInteng #150): a kind with items (AVPXWATR, AVPXRAIN, AVPXFALL, AVPXRIDE) is held in one
	// packed record. AvpxData_FromImage opens a packed record as its items, each the very record it was, in its place, so each kind's code reads items either way.
	// AvpxData_ToImage keeps each kind's form: it packs a kind's items again only when the level already holds that kind packed, so a block written back
	// unchanged is byte for byte what it was; AvpxData_ToImagePacked packs every kind (each at the place of its first item), as the next save writes the level.
	// Both refuse a level past the 32 MB the game's loader takes, in words
	AvpxDataResult AvpxData_ToImage(std::vector<char> const &image, std::vector<AvpxRecord> const &records, std::vector<char> *out, std::string *why);
	AvpxDataResult AvpxData_ToImagePacked(std::vector<char> const &image, std::vector<AvpxRecord> const &records, std::vector<char> *out, std::string *why);

	// A kind's records swapped for new ones IN THEIR PLACES, so a block written back unchanged is byte for byte what it was: each record whose `replaced` is
	// true is a place, filled in order by `fresh`; places left over drop out, and fresh records left over go at the end. Every other record (another kind's,
	// or one of this kind its code couldn't read) stays as it is, in its place. `replaced` has one entry for each record.
	std::vector<AvpxRecord> AvpxData_Swap(std::vector<AvpxRecord> const &records, std::vector<bool> const &replaced, std::vector<AvpxRecord> const &fresh);

	// THE OPEN LEVEL (avpx_data_level.cpp, apart so the unit tests need no level and no chunk library)
	// The level as the next save writes it (OpenLevelFile::BuildLevel): NothingOpen, CantRead, or Done
	AvpxDataResult AvpxData_LevelImage(OpenLevelFile *file, std::vector<char> *image);

	// Puts `made` in place of the level `before` was built from, through the game's own loader (OpenLevelFile::ReplaceLevel), as the special objects' edits
	// do. `made` byte for byte the same as `before` changes nothing, so the level isn't marked changed for an edit that changed nothing.
	AvpxDataResult AvpxData_PutLevel(OpenLevelFile *file, std::vector<char> const &before, std::vector<char> const &made);

	// The open level's block, and the open level with its block holding these records (AvpxData_ToImage, then AvpxData_PutLevel)
	AvpxDataResult AvpxData_Read(OpenLevelFile *file, AvpxBlock *out);
	AvpxDataResult AvpxData_Write(OpenLevelFile *file, std::vector<AvpxRecord> const &records, std::string *why);

	// THE VIEW'S KEY (added 2026-12-12 for the AvP port; editor_screen_keys.cpp ShowTheWorkingBytes says why): the SHA-256 of the level these bytes hold, but for
	// the two kinds of record that make its sky, AVPXSUNS (its own sun) and AVPXSYST (its star system), which the editor can read again into the game's view
	// on their own (AvPx's AvPxData_ReadSkyAgain). Every other kind is packed first, as the next save writes the level (AvpxData_ToImagePacked), so a level
	// the save packed has the same key as before it. So two levels with the same key are the same level but, at most, for their sky. False, and no key,
	// when the level can't be walked, its block is damaged or doubled, or it can't be built again: the caller then loads the view whole
	bool AvpxData_ViewKey(std::vector<char> const &image, unsigned char key[32]);

	// The open level's block with every kind packed (AvpxData_ToImagePacked), put in place before a save writes the file (never on opening): Done when
	// nothing needed packing too, and the level is then unchanged
	AvpxDataResult AvpxData_PackLevel(OpenLevelFile *file, std::string *why);
}
