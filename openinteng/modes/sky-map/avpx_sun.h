// avpx_sun.h: THE LEVEL'S OWN SUN (AvPx), chosen in the editor (asked for 2026-12-06: "I want all the devs, right now, porting this to AvPx
// and OpenInteng, OI will choose astra type and parameters", and "put in environment settings a dropdown for orbit, period and a shitload of
// options in Open Inteng with defaults from our runs"). Written 2026-12-06 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHERE IT IS SHOWN (his answers of 2026-12-06, 06:55: "Environment Settings with tabs"; for a choice that doesn't apply, "Hide them"; "presets on
// known good configurations"): as tabs, one for each of the game's pages of choices: the star, the air, the day. First on the
// AvP Environment Settings window (Strategy Data), after the window's own; since 2026-12-08 on Sky Map's own window, Sky > Sun, air and day
// (AvPx)..., alone (his words that day: "the dome and its configurations (which we'll improve) goes into the Sky Map mode, we'll set AvPx
// atmospheres there"; sky_map_screen.h). "The star is not a
// physical object, it is a setting": nothing is placed in the map. A choice that doesn't apply to the star, the path or the air chosen is
// hidden, not greyed. At the top of the star's tab, a preset fills every choice from a look known to be good.
//
// ONE LIST, THE GAME'S: every choice, its page, its words, its range, its default, a pick's words and the presets come from the game's own
// table, avpx/game/weather-water/sun_settings.h (SunSettings::RowOf, SunSettings::PresetSettings), never typed in here a second time, and what applies is the
// table's own rule (SunSettings::Applies). A pick the table names but the game doesn't draw yet (the TILTED orbit) is shown and refused.
//
// WHERE IT LIVES: one AVPXSUNS record in AvPx's own block, AVPXDATA (avpx_data.h), written by the game's own writer (SunSettings::Write) and read
// by its own hostile reader (SunSettings::Read), so the editor and the game can't disagree about a byte. Steam's AvP keeps AVPXDATA as bytes it
// never looks inside, and an AvPx from before the record leaves a kind it doesn't know out (avpx_data_rules.cpp), so both still play the level
// with the sky they always gave it.
//
// THE RECORD THE GAME TAKES (projload.cpp, TakeSun): the first AVPXSUNS its reader reads; a second is left out, and so is one the reader refuses
// whole. The editor shows that one. A write puts the new record in its place and drops every other AVPXSUNS that reads (a game would take the
// next one if the first went), so the level ends with one; NO SUN writes none, and the level plays with its own sky, as before. Every record of
// another kind stays as it is, in its place, byte for byte.
// REFUSED, with nothing changed and the words why: a block that can't be walked or two AVPXDATA (avpx_data.h), and a level holding an AVPXSUNS the
// reader refuses whole (a newer editor's, or broken): the editor can't tell what that one was meant to hold, and a newer game might take it
// before the editor's own.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "dialog_box.h"     // DialogWidget: the form's parts
#include "sun_settings.h"   // the game's one list of a level's sun choices, its presets, the record's writer and its hostile reader (avpx/avpx)

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	// The level's sun as the game takes it
	struct SunRead
	{
		bool has = false;                         // the level holds an AVPXSUNS record the game takes: the first its reader reads
		SunSettings::Settings settings = {};      // that record's choices; with none, the defaults with the star NO SUN (Sun_NoneOfItsOwn)
		int fellBack = 0;                         // of that record: how many choices were bad, or cut off, and took their default
		std::string firstBad;                     // the key of the first of them
		size_t records = 0;                       // AVPXSUNS records in the block, all of them
		std::vector<std::string> leftOut;         // each one the game leaves out, and why, in words
		bool refusedWhole = false;                // one of them the reader refuses whole: the editor won't change the sun (above)
		size_t containers = 0;                    // AVPXDATA chunks at the top of the level
		bool damaged = false;                     // AVPXDATA's insides can't be walked
		std::string damage;                       // where, when damaged
	};

	enum class SunResult
	{
		Done,
		NothingOpen,     // no level is open
		CantRead,        // the level's AvPx data can't be read (damaged), or the level can't be put together: nothing is changed
		TwoContainers,   // the level holds more than one AVPXDATA: nothing is changed
		RefusedWhole,    // the level holds an AVPXSUNS record the game's reader refuses whole: nothing is changed
		LoaderRefused,   // the game's loader wouldn't take the changed level, so nothing was changed
	};

	char const *SunWords(SunResult result);

	// What a level with no record of its own shows: every default, with the star NO SUN (its own sky, as before)
	SunSettings::Settings Sun_NoneOfItsOwn();

	// Whether two sets of choices are the same, choice for choice
	bool Sun_Same(SunSettings::Settings const &a, SunSettings::Settings const &b);

	// THE BYTES, on their own (the unit tests use these): a whole unpacked level, REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it.
	// Reads the level's sun; false only when the level itself can't be walked (then *out holds nothing).
	bool Sun_FromImage(std::vector<char> const &image, SunRead *out);

	// The level holding this sun (above, THE RECORD THE GAME TAKES). Refused, with *out untouched and the words in *why, as SunResult says
	SunResult Sun_ToImage(std::vector<char> const &image, SunSettings::Settings const &settings, std::vector<char> *out, std::string *why);

	// THE OPEN LEVEL (avpx_sun_level.cpp, apart so the unit tests need no level and no chunk library)
	SunResult Sun_Read(OpenLevelFile *file, SunRead *out);
	SunResult Sun_Write(OpenLevelFile *file, SunSettings::Settings const &settings, std::string *why);

	// THE SUN'S TABS IN THE WINDOW. The window's parts hold, from `first` on, the sun's own: the preset's words and its drop-down list, then three
	// for each row of the table, in its order: the row's words, its control, and its range. The control is a drop-down list for a pick (the star,
	// the air by name, the path, the orbit, the banks, the jets), a tick box for a tick, and a box to type in for a number or an hour (HH:MM).
	size_t const kSunPresetParts = 2;
	size_t const kSunPartsARow = 3;
	size_t const kSunParts = kSunPresetParts + kSunPartsARow * (size_t)SunSettings::kRows;
	int32_t const kSunRowPitch = 22;   // from one row's top to the next one's

	// The game's pages of choices, each a tab in the window after its own: the star, the air, the day (the numbers the game's table gives them)
	int const kSunStarPage = 0;
	int const kSunAirPage = 1;
	int const kSunDayPage = 2;
	int const kSunPages = 3;

	static_assert(kSunStarPage == SunSettings::kStarPage && kSunAirPage == SunSettings::kAirPage && kSunDayPage == SunSettings::kDayPage &&
	              kSunPages == SunSettings::kPages, "the window's tabs are the game's pages, in its order");

	// How wide some words are drawn, in pixels (the window's font: strategy_screen.cpp's FormWordsWidth; a test's own measure)
	typedef std::function<int32_t(const std::string &)> SunWordsWidth;   // const first in a template's words: Snyk Code can read no other form there

	// Adds the sun's parts at the end of *parts, showing these choices, all hidden (SunForm_Show shows a page). left: the window's left margin.
	// Gives back `first`, where they start, and in *right the rightmost pixel any of them reaches
	size_t SunForm_Add(std::vector<DialogWidget> *parts, SunSettings::Settings const &settings, int32_t left, SunWordsWidth const &width, int32_t *right);

	// The lowest a page's rows can reach when every one of them is shown, from `top`: the window must be that tall
	int32_t SunForm_Foot(int page, int32_t top);

	// Shows one of the game's pages (kSunStarPage, ...) from `top`: its rows that apply to the picks the parts hold now, one under another,
	// and the preset on the star's page; every other sun part is hidden. A page of -1 hides them all (the window's own tab is shown)
	void SunForm_Show(std::vector<DialogWidget> &parts, size_t first, int page, int32_t top);

	// The choices the parts hold now: each pick and tick as the parts hold it, each typed box's from `base` when it can't be read (what the rules
	// of SunSettings::Applies need, the star, the path and the air, are picks, so they are always the parts')
	SunSettings::Settings SunForm_Picked(std::vector<DialogWidget> const &parts, size_t first, SunSettings::Settings const &base);

	// A pick the table names but the game doesn't draw yet (past its row's highest: the TILTED orbit): put back to the row's default. True when one
	// was, with the row's words and why in *why, for the window to say
	bool SunForm_HoldToDrawn(std::vector<DialogWidget> &parts, size_t first, std::string *why);

	// The preset picked (the part `first + 1`): every control set from it (SunSettings::PresetSettings). False for no preset picked
	bool SunForm_UsePreset(std::vector<DialogWidget> &parts, size_t first);

	// The form's answers read into *settings, every row from its control. A row the picks use (on any tab) whose box holds no whole number in its
	// range, or no hour: false, with *settings untouched and the words in *wrong, its tab named. A row they don't use keeps base's when its box
	// can't be read: it is hidden, so it isn't the user's to put right
	bool SunForm_Read(std::vector<DialogWidget> const &parts, size_t first, SunSettings::Settings const &base, SunSettings::Settings *settings,
	                  std::string *wrong);

	// A page's words, for its tab: STAR, AIR, DAY
	char const *SunForm_PageWords(int page);

	// An hour as the form shows it, HH:MM, from minutes after midnight; and back: false when the words are no hour from 00:00 to 23:59
	std::string SunForm_Hour(int minutes);
	bool SunForm_ReadHour(std::string const &words, int *minutes);
}
