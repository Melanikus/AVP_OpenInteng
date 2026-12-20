// avpx_pieces_mark.h: THE MARK THAT A SHAPE'S PIECES WERE SET IN SHAPE MODE (AVPXPCES, a kind of record of the level's AVPXDATA block). Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. An outside shape (one that names a file of its own, SHPEXTFL) is brought up to date from that file at every open of a level (shape_update.h, inteng's own rule): the level shape's pieces
// are dropped and the file shape's copied in. So an Apply or a Remove in Shape Mode on such a shape, when its file is in the shape folder, was thrown away at the next open. The mapper's choice
// (2026-12-18, asked "whose pieces should win?"): the LEVEL's, once changed in Shape Mode. This record is how the level remembers it. At the next open the update skips that shape's pieces and does
// the rest of the update as before. Nothing is written to any shape file.
//
// WHERE: one record kind, AVPXPCES, in AVPXDATA (avpx_data.h): ONE chunk at the top of the level, written last, which Steam's AvP keeps as bytes it does not know and never looks inside (it played a
// level with an unknown top-level chunk, 2026-11-29). No chunk is added inside the shape, so the stock game reads the shape as before. With AvPx=0 the editor keeps the block through a save as it
// does every kind (nothing here asks the AvPx switch), and makes the block when a level has none. Only the editor's open-time update reads the record; no game does.
//
// THE BODY (every number a 32-bit little-endian whole number): the version (1), the number of keys, then each key: its length in bytes, the bytes, and zeros up to the next multiple of 4. A key is
// the outside shape's own identity, from its chunk (ShapeUpdate_PiecesKey): the file's name without ".rif" in lower case, "|", the EXTOBJNM object's name in lower case. NOT the shape's number: a number can
// be given again to another shape once the highest one is deleted, and a stale number would mark the wrong shape.
//
// HOSTILE BYTES (Tao 3): the block's own checks first (avpx_data.h). Then this file's: the version is 1, the keys at most kPiecesMarkMostKeys, each key 3 to kPiecesMarkKeyMost bytes with no byte under
// 0x20, the lengths and padding exactly fill the body, no key twice. Anything else and the record is IGNORED (no mark is honoured, the update runs as it always did) and the words say why; the
// record's bytes are never changed by reading it. A record that can't be read is never rewritten by Add either: it is refused, so a newer editor's data is not thrown away.
#pragma once

#include <set>
#include <string>
#include <vector>

#include "avpx_data.h"

namespace host
{
	char const kPiecesMarkKind[] = "AVPXPCES";
	size_t const kPiecesMarkMostKeys = 4096;
	size_t const kPiecesMarkKeyMost = 511;   // two names of 255 and the "|"

	// The keys of the level's AVPXPCES record (the first one when it holds more). *keys is emptied first. True: the level's block was read (and no record, or a good one, is there). False: the block can't be
	// read or the record is not a good one: *keys is empty, *said says why (the update then honours no mark, and logs it).
	bool PiecesMark_Keys(std::vector<char> const &image, std::set<std::string> *keys, std::string *said);

	// The level (a whole unpacked image) with its AVPXDATA holding the AVPXPCES record with this key added to the ones it holds (the block and the record are made when they are not there; a key already
	// there is kept once). Done: *out is the new image. Anything else: *out is untouched and *why says why: the block can't be changed (avpx_data.h's reasons), the record there is not a good one, or the
	// key is not one this file takes.
	AvpxDataResult PiecesMark_Add(std::vector<char> const &image, std::string const &key, std::vector<char> *out, std::string *why);

	// The body of a record holding these keys, and the keys of a body: the two halves, for the tests
	bool PiecesMark_MakeBody(std::set<std::string> const &keys, std::vector<char> *body);
	bool PiecesMark_ReadBody(std::vector<char> const &body, std::set<std::string> *keys, std::string *why);
}
