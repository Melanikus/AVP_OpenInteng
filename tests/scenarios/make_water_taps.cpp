// make_water_taps: a level for a scenario, made from a level of the game's with water sources and drains added, by the game's own loader and the game's own
// record writer (water_tap_record.h, through avpx_water_taps.h), so a scenario can open a level that already holds them. Written 2026-12-27 for AVP_OpenInteng
// (the water taps proof). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: make_water_taps.exe <a level> <the level to make> tap <id> <source|drain> <x> <y> <z> <radius> <ml> <name> [tap ...]   (water_taps_words.h: each its own word)
// The taps are added after any the level holds, each held to the record's rules and the level's (the same refusals as the editor's own Create); the level made
// is saved through the editor's own save (OpenLevelFile::SaveAs, with the game's loader checking it). Exit 0 when made, 1 when refused, 2 when the line is
// written wrong. The level to make must not be the level read.

#include <windows.h>

#include <stdio.h>
#include <stdlib.h>

#include <string>
#include <vector>

#include "avpx_water_taps.h"
#include "level_file.h"
#include "water_taps_words.h"
#include "checker_arguments.h"

// WHAT THE GAME'S CHUNK LIBRARY CALLS, as every program built from it gives (verify_objects.cpp): its stop says FAILED and ends the program; its error
// log and its sound hook have nothing to do here;
// and its file calls (its own, utilities.cpp, would bring the game's test player with them): Windows' own, as anim_verify.cpp gives them
HANDLE avp_CreateFile(const char *n, DWORD a, DWORD s, LPSECURITY_ATTRIBUTES sa, DWORD c, DWORD f, HANDLE m)
{
	return CreateFileA(n, a, s, sa, c, f, m);
}

DWORD avp_GetFileAttributes(const char *n)
{
	return GetFileAttributesA(n);
}

void avp_MessageBox(const char *m, int)
{
	printf("  the game's code says: %s\n", m ? m : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

static int Refuse(std::string const &why, int code)
{
	printf("make_water_taps: %s\n", why.c_str());
	return code;
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("make_water_taps", argc, argv, checker_arguments::kAnyNumber, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc < 4)
	{
		return Refuse("usage: make_water_taps <a level> <the level to make> tap <id> <source|drain> <x> <y> <z> <radius> <ml> <name> [tap ...]", 2);
	}

	if (std::string(argv[1]) == argv[2])
	{
		return Refuse("the level to make is the level read", 2);
	}

	std::vector<WaterTapRecord::Tap> wanted;
	std::string why;

	// each tap is the keyword tap and its kTapWords words, read one by one: no word is split
	for (int a = 3; a < argc; a += 1 + kTapWords)
	{
		if (std::string(argv[a]) != "tap")
		{
			return Refuse(std::string("\"") + argv[a] + "\" is not the keyword tap", 2);
		}

		if (argc - (a + 1) < kTapWords)
		{
			return Refuse("tap takes " + std::to_string(kTapWords) + " words after it, and the line ends first", 2);
		}

		WaterTapRecord::Tap tap;

		if (!TapFromWords(argv + a + 1, &tap, &why))
		{
			return Refuse(why, 2);
		}

		wanted.push_back(tap);
	}

	OpenLevelFile level;

	if (level.Open(argv[1]) != LevelOpenResult::Opened || level.Level() == nullptr)
	{
		return Refuse(std::string("the game's loader can't read ") + argv[1], 1);
	}

	host::WaterTapsRead read;

	if (host::WaterTaps_Read(&level, &read) != host::WaterTapsResult::Done)
	{
		return Refuse("its AvPx data can't be read", 1);
	}

	std::vector<WaterTapRecord::Tap> taps = read.taps;

	taps.insert(taps.end(), wanted.begin(), wanted.end());

	host::WaterTapsResult const wrote = host::WaterTaps_Write(&level, taps, &why);

	if (wrote != host::WaterTapsResult::Done)
	{
		return Refuse(std::string(host::WaterTapsWords(wrote)) + (why.empty() ? std::string() : ": " + why), 1);
	}

	if (level.SaveAs(argv[2]) != LevelSaveResult::Saved)
	{
		return Refuse(std::string("the level made can't be saved as ") + argv[2], 1);
	}

	printf("make_water_taps: %s made from %s with %d taps added\n", argv[2], argv[1], (int)wanted.size());
	return 0;
}
