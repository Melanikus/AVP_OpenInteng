// verify_water_taps: the check of a scenario's saved copy for its water sources and drains, read back through the game's own loader and the game's own record
// reader (water_tap_record.h, through avpx_water_taps.h). Written 2026-12-27 for AVP_OpenInteng (the water taps proof). AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// USE: verify_water_taps.exe <the copy it saved> <check> <its words> [<check> <its words>] ...   (each word its own word of the command line: none is split)
//   count <sources> <drains>     the copy holds that many of each the game takes
//   tap <id> <source|drain> <x> <y> <z> <radius> <ml> <name>   a tap with that id is exactly so, round (water_taps_words.h; "" for no name)
//   near <id> <x> <y> <z> <within>   the tap's place is within <within> of (x y z) on each axis: a place a mouse drag chose
//   turned <id>                  the source's stored turn is not the unturned (0, 0, 0, 1): the gizmo's rings reached the save
//   gone <id>                    no tap of the copy holds that id
//   kept <n>                     the copy holds n AVPXTAPS items the reader leaves out or keeps unchanged
// CHECKS: every one is said with ok or FAILED; the exit code is 0 when all are ok, 1 when one fails, 2 when the line is written wrong.

#include <math.h>
#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;
	checksFailed += ok ? 0 : 1;
	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

static int Wrong(std::string const &why)
{
	printf("verify_water_taps: %s\n", why.c_str());
	return 2;
}

static WaterTapRecord::Tap const *TapOf(host::WaterTapsRead const &read, int32_t id)
{
	for (WaterTapRecord::Tap const &tap : read.level.taps)
	{
		if (tap.id == id)
		{
			return &tap;
		}
	}

	return nullptr;
}

// A tap in the words a scenario writes it in (the name in quotes, so an empty one shows)
static std::string TapWords(WaterTapRecord::Tap const &t)
{
	return std::to_string(t.id) + " " + (t.kind == WaterTapRecord::kSource ? "source" : "drain") + " " + std::to_string(t.place[0]) + " " + std::to_string(t.place[1]) +
		" " + std::to_string(t.place[2]) + " " + std::to_string(t.across) + " " + std::to_string(t.flow) + " \"" + t.name + "\"" + (t.shape == WaterTapRecord::kCircle ? "" : " (not round)");
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_water_taps", argc, argv, checker_arguments::kAnyNumber, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc < 4)
	{
		return Wrong("usage: verify_water_taps <copy> count|tap|near|turned|gone|kept <its words> [...]");
	}

	OpenLevelFile copy;

	Check(copy.Open(argv[1]) == LevelOpenResult::Opened && copy.Level() != nullptr, std::string("the game's loader reads the copy: ") + argv[1]);

	host::WaterTapsRead read;

	Check(!checksFailed && host::WaterTaps_Read(&copy, &read) == host::WaterTapsResult::Done, "its AvPx data reads");

	if (checksFailed)
	{
		printf("FAILED verify_water_taps\n");
		return 1;
	}

	for (std::string const &kept : read.kept)
	{
		printf("    kept: %s\n", kept.c_str());
	}

	// each check is its keyword and then its own fixed number of words, read one by one: no word is split
	for (int a = 2; a < argc;)
	{
		std::string const what = argv[a];
		int const words = what == "count" ? 2 : what == "tap" ? kTapWords : what == "near" ? 5 : (what == "turned" || what == "gone" || what == "kept") ? 1 : -1;

		if (words < 0)
		{
			return Wrong("no check \"" + what + "\"");
		}

		if (argc - (a + 1) < words)
		{
			return Wrong(what + " takes " + std::to_string(words) + " words after it, and the line ends first");
		}

		const char *const *const w = argv + a + 1;
		std::string why;

		a += 1 + words;

		if (what == "count")
		{
			int32_t sources = 0, drains = 0;

			if (!TapWordNumber(w[0], &sources) || !TapWordNumber(w[1], &drains))
			{
				return Wrong(std::string("count takes <sources> <drains>, not \"") + w[0] + " " + w[1] + "\"");
			}

			Check(read.level.sources == sources && read.level.drains == drains, "the copy holds " + std::to_string(sources) + " sources and " + std::to_string(drains) +
				" drains (it holds " + std::to_string(read.level.sources) + " and " + std::to_string(read.level.drains) + ")");
		}
		else if (what == "tap")
		{
			WaterTapRecord::Tap want;

			if (!TapFromWords(w, &want, &why))
			{
				return Wrong(why);
			}

			WaterTapRecord::Tap const *const got = TapOf(read, want.id);

			Check(got && got->kind == want.kind && got->shape == want.shape && got->place[0] == want.place[0] && got->place[1] == want.place[1] &&
				got->place[2] == want.place[2] && got->across == want.across && got->along == 0 && got->flow == want.flow && got->name == want.name,
				"tap " + TapWords(want) + (got ? " (the copy's: " + TapWords(*got) + ")" : " (the copy has no tap with that id)"));
		}
		else if (what == "near")
		{
			int32_t n[5] = { 0, 0, 0, 0, 0 };

			if (!TapWordNumber(w[0], &n[0]) || !TapWordNumber(w[1], &n[1]) || !TapWordNumber(w[2], &n[2]) || !TapWordNumber(w[3], &n[3]) || !TapWordNumber(w[4], &n[4]) || n[4] < 0)
			{
				return Wrong("near takes <id> <x> <y> <z> <within>, each a whole number and within not under 0");
			}

			WaterTapRecord::Tap const *const got = TapOf(read, n[0]);
			bool within = got != nullptr;

			for (int i = 0; i < 3 && got; i++)
			{
				long long const off = (long long)got->place[i] - (long long)n[1 + i];

				within = within && off >= -(long long)n[4] && off <= (long long)n[4];
			}

			Check(within, "tap " + std::to_string(n[0]) + " is within " + std::to_string(n[4]) + " of " + std::to_string(n[1]) + " " + std::to_string(n[2]) + " " + std::to_string(n[3]) +
				(got ? " (it is at " + std::to_string(got->place[0]) + " " + std::to_string(got->place[1]) + " " + std::to_string(got->place[2]) + ")" : " (no such tap)"));
		}
		else if (what == "turned")
		{
			int32_t id = 0;

			if (!TapWordNumber(w[0], &id))
			{
				return Wrong(std::string("turned takes an id, not \"") + w[0] + "\"");
			}

			WaterTapRecord::Tap const *const got = TapOf(read, id);
			float const unturned[4] = { 0.0f, 0.0f, 0.0f, 1.0f };

			Check(got && got->kind == WaterTapRecord::kSource && memcmp(got->turn, unturned, sizeof(unturned)) != 0,
				"source " + std::to_string(id) + "'s stored turn is not the unturned one" + (got ? std::string() : " (no such tap)"));
		}
		else if (what == "gone")
		{
			int32_t id = 0;

			if (!TapWordNumber(w[0], &id))
			{
				return Wrong(std::string("gone takes an id, not \"") + w[0] + "\"");
			}

			Check(TapOf(read, id) == nullptr, "the copy holds no tap with id " + std::to_string(id));
		}
		else
		{
			int32_t n = 0;

			if (!TapWordNumber(w[0], &n) || n < 0)
			{
				return Wrong(std::string("kept takes a count, not \"") + w[0] + "\"");
			}

			Check(read.kept.size() == (size_t)n, "the copy keeps " + std::to_string(n) + " AVPXTAPS items unread (it keeps " + std::to_string(read.kept.size()) + ")");
		}
	}

	printf("%s verify_water_taps (%d checks)\n", checksFailed ? "FAILED" : "passed", checks);
	return checksFailed ? 1 : 0;
}
