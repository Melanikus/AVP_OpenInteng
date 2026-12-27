// water_taps_words.h: how a scenario names a water source or drain on a verify_water_taps or make_water_taps line, read as plain words. Written 2026-12-27 for
// AVP_OpenInteng (the water taps proof). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A TAP ON A LINE: <id>|<source|drain>|<x>|<y>|<z>|<radius>|<millilitres a second>|<name>, the place in the file's units (y down), a round tap (the proof makes no
// other), the name 0 to 31 plain letters with no space (one word of the command line). A drain's turn is none; a source's is the unturned one (it pours down).
// Every number is read whole, as a number and nothing more: a word that isn't one refuses the line (the scenario is written wrong, and says so).
#pragma once

#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include <string>
#include <vector>

#include "water_tap_record.h"   // the game's record

// The parts of a word between its '|', the empty ones kept ("a||b" is three parts, "a|" two)
inline std::vector<std::string> TapWordParts(std::string const &word)
{
	std::vector<std::string> parts;
	size_t from = 0;

	for (;;)
	{
		size_t const bar = word.find('|', from);

		parts.push_back(word.substr(from, bar == std::string::npos ? std::string::npos : bar - from));

		if (bar == std::string::npos)
		{
			return parts;
		}

		from = bar + 1;
	}
}

// A whole number, all of the word and within a 32-bit one: false for anything else
inline bool TapWordNumber(std::string const &word, int32_t *number)
{
	if (word.empty() || word.size() > 12)
	{
		return false;
	}

	char *end = nullptr;

	errno = 0;

	long long const value = strtoll(word.c_str(), &end, 10);

	if (errno != 0 || end != word.c_str() + word.size() || value < INT_MIN || value > INT_MAX)
	{
		return false;
	}

	*number = (int32_t)value;
	return true;
}

// A tap from its line's word: false, with *why, when the word isn't one
inline bool TapFromWord(std::string const &word, WaterTapRecord::Tap *tap, std::string *why)
{
	std::vector<std::string> const parts = TapWordParts(word);

	if (parts.size() != 8)
	{
		*why = "\"" + word + "\" isn't <id>|<source|drain>|<x>|<y>|<z>|<radius>|<millilitres a second>|<name>";
		return false;
	}

	WaterTapRecord::Tap made;

	if (parts[1] != "source" && parts[1] != "drain")
	{
		*why = "\"" + parts[1] + "\" is neither source nor drain";
		return false;
	}

	made.kind = parts[1] == "source" ? WaterTapRecord::kSource : WaterTapRecord::kDrain;
	made.shape = WaterTapRecord::kCircle;
	made.along = 0;

	if (!TapWordNumber(parts[0], &made.id) || !TapWordNumber(parts[2], &made.place[0]) || !TapWordNumber(parts[3], &made.place[1]) ||
		!TapWordNumber(parts[4], &made.place[2]) || !TapWordNumber(parts[5], &made.across) || !TapWordNumber(parts[6], &made.flow))
	{
		*why = "\"" + word + "\" has a part that isn't a whole number";
		return false;
	}

	made.name = parts[7];
	*tap = made;
	return true;
}
