// avpx_water_taps.h: THE WATER SOURCES AND WATER DRAINS (AvPx) as a level holds them, for the editor. Written 2026-12-27 for AVP_OpenInteng (the proof that lets
// a mapper place them himself: Object Placement > Create > Water Source (AvPx) and Water Drain (AvPx)). AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHAT A TAP IS, AND ITS BYTES, ARE THE GAME'S: one AVPXTAPS item each, in AvPx's own block, AVPXDATA (avpx_data.h). Its fields, their ranges, its writer and its
// hostile reader are the game's own header, water_tap_record.h (namespace WaterTapRecord), so the editor and the game cannot disagree about a byte. This file only
// finds the items in the level's block, hands each to that reader, and puts the list back in their places. It has no field list of its own.
//
// WHAT THE EDITOR KEEPS UNCHANGED (each one named in WaterTapsRead::kept, and written back byte for byte, in its place):
//   - an item the game's reader leaves out (a bad size, a number out of range, a turn that isn't one, a second id, a 65th source or drain);
//   - an item of a NEWER LAYOUT than 1 that the game still reads: the editor writes only layout 1, so editing it would lose its newer fields. It is not editable,
//     but it is a tap of the level: its id and its kind count for the next id and for the level's caps (WaterTapsRead::level).
// The taps it reads as layout 1 are WaterTapsRead::taps, in the file's order; WaterTaps_Write puts a list back in their places (AvpxData_Swap), so a list written
// back unchanged changes no byte.
//
// IDS (decided 2026-12-27): unique in the level, a new one the highest the level holds plus one. Nothing names a tap by its id across a save yet.
//
// HOSTILE BYTES (Tao 3): every item goes through WaterTapRecord::Take, the game's own reader and the level's rules, in the file's order, as the game reads them.
// A write is refused, nothing changed, when a tap breaks the record's rules (WaterTapRecord::WhyNot) or the level's (WhyNotIn: the caps, one id a tap), when
// the level as written would not give the game every tap of the list as it is (the written bytes read back the game's way: an item kept because the game
// refused it can be taken once the list changes, and then push one of the list's out), and when the game's own loader won't take the changed level.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "water_tap_record.h"   // the game's record: WaterTapRecord::Tap, its rules, its writer and reader (avpx/game/weather-water)

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	enum class WaterTapsResult
	{
		Done,
		NothingOpen,      // no level is open
		CantRead,         // the level's bytes can't be walked, or its AvPx data can't (WaterTapsRead::damage says where)
		TwoContainers,    // the level holds more than one AVPXDATA: nothing is changed
		Refused,          // a tap breaks the record's rules or the level's: nothing is changed (*why holds the record's own words)
		LoaderRefused,    // the game's own loader wouldn't take the changed level: nothing is changed
	};

	char const *WaterTapsWords(WaterTapsResult result);

	// What the level holds
	struct WaterTapsRead
	{
		std::vector<WaterTapRecord::Tap> taps;   // the layout-1 taps, editable, in the file's order
		WaterTapRecord::Level level;             // every tap the game takes, in the file's order: the editable ones and the newer layouts kept (for ids and caps)
		std::vector<std::string> kept;           // the words for each AVPXTAPS item kept unchanged, e.g. "AVPXTAPS item 3: its flow -5 is not 0 to ...; kept as it is"
		std::vector<int32_t> keptIds;            // the id field of each kept item long enough to hold one: a new tap never takes one (a kept item can be taken later)
		size_t containers = 0;                   // AVPXDATA chunks at the top of the level
		bool damaged = false;                    // AVPXDATA's insides can't be walked
		std::string damage;                      // where, when damaged
	};

	// THE BYTES, on their own: a whole unpacked level (REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it). False only when the level itself can't be
	// walked (then *out holds nothing)
	bool WaterTaps_FromImage(std::vector<char> const &image, WaterTapsRead *out);

	// The level with its editable taps replaced by these, in their places: every other record, and every AVPXTAPS item kept, as it was and where it was. Refused
	// (and *out untouched) as WaterTapsResult says, with the words in *why
	WaterTapsResult WaterTaps_ToImage(std::vector<char> const &image, std::vector<WaterTapRecord::Tap> const &taps, std::vector<char> *out, std::string *why);

	// THE OPEN LEVEL (avpx_water_taps_level.cpp): read, and written through the game's own loader (OpenLevelFile::ReplaceLevel)
	WaterTapsResult WaterTaps_Read(OpenLevelFile *file, WaterTapsRead *out);
	WaterTapsResult WaterTaps_Write(OpenLevelFile *file, std::vector<WaterTapRecord::Tap> const &taps, std::string *why);

	// The id a new tap gets: the highest any tap of the level holds, and any id a kept item holds, plus one; 0 when that is already the largest an id may be
	int32_t WaterTaps_NextId(WaterTapsRead const &read);

	// The record's own words for why this tap may not join the level ("" when it may): its own rules, then the level's (the caps, one id a tap)
	std::string WaterTaps_WhyNotNew(WaterTapsRead const &read, WaterTapRecord::Tap const &tap);

	// The same for an edit of the tap with this tap's id: the level's rules beside the OTHER taps only
	std::string WaterTaps_WhyNotEdit(WaterTapsRead const &read, WaterTapRecord::Tap const &tap);
}
