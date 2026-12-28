// water_taps_words.h: how a scenario names a water source or drain on a verify_water_taps or make_water_taps line, read as plain words. Written 2026-12-27 for
// AVP_OpenInteng (the water taps proof). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A TAP ON A LINE is the keyword tap and then eight words of the command line, one for each field, never one word split into its parts:
//   tap <id> <source|drain> <x> <y> <z> <radius> <millilitres a second> <name>
// the place in the file's units (y down), a round tap (the proof makes no other), the name 0 to 31 plain letters ("" for none). A drain's turn is none; a
// source's is the unturned one (it pours down). Every number is ONE word, read whole, as a number and nothing more: a word that isn't one refuses the line
// (the scenario is written wrong, and says so). The tools take every other check the same way: a keyword, then its fixed number of words.
#pragma once

#include <errno.h>
#include <limits.h>
#include <stdlib.h>

#include <string>

#include "water_tap_record.h"   // the game's record

// A whole number, all of the word and within a 32-bit one: a digit, or a sign and a digit, first (strtoll would step over spaces before it), then digits only;
// false for anything else
inline bool TapWordNumber(std::string const &word, int32_t *number)
{
	if (word.empty() || word.size() > 12)
	{
		return false;
	}

	size_t const first = word[0] == '-' || word[0] == '+' ? 1 : 0;

	if (first >= word.size() || word[first] < '0' || word[first] > '9')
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

// A tap's name: the word as it is, 0 to 31 plain letters (the bytes 32 to 126: the record's own rule, water_tap_record.h, said here before anything is written)
inline bool TapWordName(std::string const &word, std::string *name, std::string *why)
{
	if (word.size() > (size_t)(WaterTapRecord::kNameBytes - 1))
	{
		*why = "a tap's name is " + std::to_string((unsigned long long)word.size()) + " letters, past " + std::to_string(WaterTapRecord::kNameBytes - 1);
		return false;
	}

	for (char const letter : word)
	{
		unsigned char const byte = (unsigned char)letter;

		if (byte < 32 || byte > 126)
		{
			*why = "a tap's name has a byte that isn't a plain letter (32 to 126)";
			return false;
		}
	}

	*name = word;
	return true;
}

// The number of words that follow the keyword tap
int const kTapWords = 8;

// A tap from the kTapWords words after the keyword tap (words holds that many): false, with *why, when they aren't one. (Its words are written const first
// for the parser, not for a finding: Snyk Code's parser leaves out a whole file it cannot read, FAILED_PARSING, and some const-last forms are such, as
// host_level_holders_test.cpp's lambdas were; the same type either way.)
inline bool TapFromWords(const char *const *words, WaterTapRecord::Tap *tap, std::string *why)
{
	WaterTapRecord::Tap made;
	std::string const kind = words[1];

	if (kind != "source" && kind != "drain")
	{
		*why = "\"" + kind + "\" is neither source nor drain";
		return false;
	}

	made.kind = kind == "source" ? WaterTapRecord::kSource : WaterTapRecord::kDrain;
	made.shape = WaterTapRecord::kCircle;
	made.along = 0;

	if (!TapWordNumber(words[0], &made.id) || !TapWordNumber(words[2], &made.place[0]) || !TapWordNumber(words[3], &made.place[1]) ||
		!TapWordNumber(words[4], &made.place[2]) || !TapWordNumber(words[5], &made.across) || !TapWordNumber(words[6], &made.flow))
	{
		*why = std::string("tap ") + words[0] + " " + words[1] + ": its id, place, radius and millilitres a second are whole numbers, one word each";
		return false;
	}

	if (!TapWordName(words[7], &made.name, why))
	{
		return false;
	}

	*tap = made;
	return true;
}
