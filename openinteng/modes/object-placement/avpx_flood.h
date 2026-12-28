// avpx_flood.h: THE LEVEL'S LOOK AND PLAY (AvPx), chosen in the editor: what builds up on the ground (snow or water) and the eleven settings of how it looks and plays
// (rain feeding the flood, the height fog, the water's bump, clearness, shake, mirror and roughness, the rain's look, the snow's edge, the snow at a wall's foot, the wall
// pattern). The game applies them at the level's load, with no launch word and no -dev. Written 2026-12-28 for AVP_OpenInteng, on avpx_weather.h's pattern. AVP_OpenInteng's
// own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHERE IT IS SHOWN: the Weather screen's form, Weather > The level's look and play (AvPx)... (weather_screen.h), which uses these parts and this write.
//
// ONE LIST, THE GAME'S: the fields, their keys, words and ranges, the record's writer and its hostile reader are the game's own flood_settings.h (FloodSettings: its table
// kFields), never typed in here a second time. Every row of the form is made by walking that table. What "the game's own" is today is read from the game: the water's own
// constant table (card_material.h) and the six switches as the game starts them (flood_apply.h: while the shown level's record is put on them, the values from before it), and
// only shown, never written: a field left as the game's own is -1 in the record.
//
// WHERE IT LIVES: one AVPXFLOD record in AvPx's own block, AVPXDATA (avpx_data.h). An AvPx from before the record leaves a kind it doesn't know out, and Steam's AvP keeps
// AVPXDATA as bytes it never looks inside, so both still play the level as before.
//
// THE RECORD THE GAME TAKES (projload.cpp, TakeFlood): the first AVPXFLOD its reader reads; a second is left out, and so is one the reader refuses whole. A write puts the new
// record in its place and drops every other AVPXFLOD that reads, so the level ends with one. Every record of another kind stays as it is, in its place, byte for byte.
// REFUSED, with nothing changed and the words why: a block that can't be walked or two AVPXDATA, a level holding an AVPXFLOD the reader refuses whole, and one holding an
// AVPXFLOD of a NEWER LAYOUT than this Open Inteng knows (writing ours over it would drop the newer fields, which this editor cannot read: what cannot be read is not written
// over).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "dialog_box.h"        // DialogWidget: the form's parts
#include "flood_settings.h"    // the game's one list of the level's flood and snow settings, the record's writer and its hostile reader (avpx/game/weather-water)

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	// The level's flood and snow settings as the game takes them
	struct FloodRead
	{
		bool has = false;                            // the level holds an AVPXFLOD record the game takes: the first its reader reads
		FloodSettings::Settings settings;            // that record's choices; with none, the game's own in every field (and snow)
		int fellBack = 0;                            // of that record: how many fields were outside their values, and took the game's own
		std::string firstBad;                        // the key of the first of them
		size_t records = 0;                          // AVPXFLOD records in the block, all of them
		std::vector<std::string> leftOut;            // each one the game leaves out, and why, in words
		bool refusedWhole = false;                   // one of them the reader refuses whole: the editor won't change the settings
		bool newerLayout = false;                    // one of them is of a layout newer than this editor knows: the editor won't write over it
		size_t containers = 0;                       // AVPXDATA chunks at the top of the level
		bool damaged = false;                        // AVPXDATA's insides can't be walked
		std::string damage;                          // where, when damaged
	};

	enum class FloodResult
	{
		Done,
		NothingOpen,     // no level is open
		CantRead,        // the level's AvPx data can't be read (damaged), or the level can't be put together: nothing is changed
		TwoContainers,   // the level holds more than one AVPXDATA: nothing is changed
		RefusedWhole,    // the level holds an AVPXFLOD record the game's reader refuses whole: nothing is changed
		NewerLayout,     // the level holds an AVPXFLOD of a newer layout than this editor writes: nothing is changed
		LoaderRefused,   // the game's loader wouldn't take the changed level, so nothing was changed
	};

	char const *FloodWords(FloodResult result);

	// Whether two sets of choices are the same, field for field (the material too)
	bool Flood_Same(FloodSettings::Settings const &a, FloodSettings::Settings const &b);

	// THE BYTES, on their own: a whole unpacked level, REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it.
	// Reads the level's flood and snow settings; false only when the level itself can't be walked (then *out holds nothing).
	bool Flood_FromImage(std::vector<char> const &image, FloodRead *out);

	// The level holding these settings (above, THE RECORD THE GAME TAKES). Refused, with *out untouched and the words in *why, as FloodResult says
	FloodResult Flood_ToImage(std::vector<char> const &image, FloodSettings::Settings const &settings, std::vector<char> *out, std::string *why);

	// THE OPEN LEVEL (avpx_flood_level.cpp, apart so a unit test needs no level and no chunk library)
	FloodResult Flood_Read(OpenLevelFile *file, FloodRead *out);
	FloodResult Flood_Write(OpenLevelFile *file, FloodSettings::Settings const &settings, std::string *why);

	// THE FORM'S PARTS IN THE WINDOW: a row for the material, then one for each field of the game's table, in its order. Each row, in this order: its words (the field's key
	// and what it serves), its choice (a drop-down list: the material's two kinds; for a field "the game's own (<today's>)", then the field's two values in the game's words
	// for a yes / no field, or "this level's" for a number), the box a number is typed in (a number's row only, and shown only with "this level's"), and the game's words of
	// what the field sets, with a number's range.
	size_t const kFloodRows = 1 + (size_t)FloodSettings::kFieldCount;
	size_t const kFloodPartsARow = 4;
	size_t const kFloodParts = kFloodRows * kFloodPartsARow;
	int32_t const kFloodRowPitch = 22;   // from one row's top to the next one's

	// a field's choices, in its drop-down list's order: the game's own first; then this level's number (a number's field), or the field's two values, kYes then kNo
	int32_t const kFloodGameOwnRow = 0;
	int32_t const kFloodThisLevelsRow = 1;

	typedef std::function<int32_t(const std::string &)> FloodWordsWidth;   // how wide some words are drawn, in pixels (the window's font)

	// What a field left as the game's own plays with today, in words: read from the game's own constant, or its switch as the game starts it (not as the shown level's record set
	// it), never written (the record holds -1)
	std::string Flood_GameOwnWords(int field);

	// A yes / no field's value (FloodSettings::kYes or kNo) in the game's own words for it (its table row's "sets": "1 on, 0 off" gives ON and OFF); "1" or "0" when they can't be read there
	std::string Flood_ValueWords(int field, int value);

	// Adds the form's parts at the end of *parts, showing these choices, all hidden (FloodForm_Show shows them). left: the window's left margin.
	// Gives back `first`, where they start, and in *right the rightmost pixel any of them reaches
	size_t FloodForm_Add(std::vector<DialogWidget> *parts, FloodSettings::Settings const &settings, int32_t left, FloodWordsWidth const &width, int32_t *right);

	// The lowest the rows reach, from `top`
	int32_t FloodForm_Foot(int32_t top);

	// Shows the rows from `top` (shown true) or hides them all (false); a number's box shows only with "this level's" picked
	void FloodForm_Show(std::vector<DialogWidget> &parts, size_t first, bool shown, int32_t top);

	// The choices the parts hold now: each pick as picked, each typed box's from `base` when it can't be read
	FloodSettings::Settings FloodForm_Picked(std::vector<DialogWidget> const &parts, size_t first, FloodSettings::Settings const &base);

	// The form's answers read into *settings. A box shown holding no whole number of its field's values: false, with *settings untouched and the words in *wrong
	bool FloodForm_Read(std::vector<DialogWidget> const &parts, size_t first, FloodSettings::Settings const &base, FloodSettings::Settings *settings, std::string *wrong);
}
