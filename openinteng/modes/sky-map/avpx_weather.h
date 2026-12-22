// avpx_weather.h: THE LEVEL'S OWN WEATHER (AvPx), chosen in the editor: snow or rain on every module of the level, how fast it builds up, how thick it falls, and how
// many of the snow's flakes are single crystals against clumps. Written 2026-12-22 for AVP_OpenInteng, on avpx_sun.h's pattern. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// WHERE IT IS SHOWN: a WEATHER tab on Sky Map's window (sky_map_screen.h), after the sun's tabs.
//
// ONE LIST, THE GAME'S: the choices, their ranges and defaults, the record's writer and its hostile reader come from the game's own weather_settings.h
// (WeatherSettings), never typed in here a second time.
//
// WHERE IT LIVES: one AVPXWTHR record in AvPx's own block, AVPXDATA (avpx_data.h). Steam's AvP keeps AVPXDATA as bytes it never looks inside, and an AvPx from before the
// record leaves a kind it doesn't know out (avpx_data_rules.cpp), so both still play the level without weather.
//
// THE RECORD THE GAME TAKES (projload.cpp, TakeWeather): the first AVPXWTHR its reader reads; a second is left out, and so is one the reader refuses whole. A write puts the new
// record in its place and drops every other AVPXWTHR that reads, so the level ends with one; NO WEATHER writes none. Every record of another kind stays as it is, in its place,
// byte for byte.
// REFUSED, with nothing changed and the words why: a block that can't be walked or two AVPXDATA, and a level holding an AVPXWTHR the reader refuses whole.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "dialog_box.h"        // DialogWidget: the form's parts
#include "weather_settings.h"  // the game's one list of a level's weather choices, the record's writer and its hostile reader (avpx/avpx)

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	// The level's weather as the game takes it
	struct WeatherRead
	{
		bool has = false;                           // the level holds an AVPXWTHR record the game takes: the first its reader reads
		WeatherSettings::Settings settings = {};    // that record's choices; with none, the defaults (no weather)
		int fellBack = 0;                           // of that record: how many choices were bad, or cut off, and took their default
		std::string firstBad;                       // the key of the first of them
		size_t records = 0;                         // AVPXWTHR records in the block, all of them
		std::vector<std::string> leftOut;           // each one the game leaves out, and why, in words
		bool refusedWhole = false;                  // one of them the reader refuses whole: the editor won't change the weather
		size_t containers = 0;                      // AVPXDATA chunks at the top of the level
		bool damaged = false;                       // AVPXDATA's insides can't be walked
		std::string damage;                         // where, when damaged
	};

	enum class WeatherResult
	{
		Done,
		NothingOpen,     // no level is open
		CantRead,        // the level's AvPx data can't be read (damaged), or the level can't be put together: nothing is changed
		TwoContainers,   // the level holds more than one AVPXDATA: nothing is changed
		RefusedWhole,    // the level holds an AVPXWTHR record the game's reader refuses whole: nothing is changed
		LoaderRefused,   // the game's loader wouldn't take the changed level, so nothing was changed
	};

	char const *WeatherWords(WeatherResult result);

	// Whether two sets of choices are the same, choice for choice
	bool Weather_Same(WeatherSettings::Settings const &a, WeatherSettings::Settings const &b);

	// THE BYTES, on their own: a whole unpacked level, REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it.
	// Reads the level's weather; false only when the level itself can't be walked (then *out holds nothing).
	bool Weather_FromImage(std::vector<char> const &image, WeatherRead *out);

	// The level holding this weather (above, THE RECORD THE GAME TAKES). Refused, with *out untouched and the words in *why, as WeatherResult says
	WeatherResult Weather_ToImage(std::vector<char> const &image, WeatherSettings::Settings const &settings, std::vector<char> *out, std::string *why);

	// THE OPEN LEVEL (avpx_weather_level.cpp, apart so a unit test needs no level and no chunk library)
	WeatherResult Weather_Read(OpenLevelFile *file, WeatherRead *out);
	WeatherResult Weather_Write(OpenLevelFile *file, WeatherSettings::Settings const &settings, std::string *why);

	// THE WEATHER'S PARTS IN THE WINDOW: for each of the four rows, in this order: the row's words, its control, and its range.
	// The kind is a drop-down list (NO WEATHER, RAIN, SNOW); the others are boxes to type a whole number in.
	size_t const kWeatherRows = 4;
	size_t const kWeatherPartsARow = 3;
	size_t const kWeatherParts = kWeatherRows * kWeatherPartsARow;
	int32_t const kWeatherRowPitch = 22;   // from one row's top to the next one's

	typedef std::function<int32_t(const std::string &)> WeatherWordsWidth;   // how wide some words are drawn, in pixels (the window's font)

	// Adds the weather's parts at the end of *parts, showing these choices, all hidden (WeatherForm_Show shows them). left: the window's left margin.
	// Gives back `first`, where they start, and in *right the rightmost pixel any of them reaches
	size_t WeatherForm_Add(std::vector<DialogWidget> *parts, WeatherSettings::Settings const &settings, int32_t left, WeatherWordsWidth const &width, int32_t *right);

	// The lowest the rows reach, from `top`
	int32_t WeatherForm_Foot(int32_t top);

	// Shows the rows from `top` (shown true) or hides them all (false). The crystals row shows only for snow
	void WeatherForm_Show(std::vector<DialogWidget> &parts, size_t first, bool shown, int32_t top);

	// The choices the parts hold now: the kind as picked, each typed box's from `base` when it can't be read
	WeatherSettings::Settings WeatherForm_Picked(std::vector<DialogWidget> const &parts, size_t first, WeatherSettings::Settings const &base);

	// The form's answers read into *settings. A box whose row is shown holding no whole number in its range: false, with *settings untouched and the words in *wrong
	bool WeatherForm_Read(std::vector<DialogWidget> const &parts, size_t first, WeatherSettings::Settings const &base, WeatherSettings::Settings *settings, std::string *wrong);

	// The tab's head
	char const *WeatherForm_PageWords();
}
