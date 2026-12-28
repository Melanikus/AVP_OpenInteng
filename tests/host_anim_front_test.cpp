// host_anim_front_test: which Anim rows of Texture Map bring the selected polygons onto their picture first (openinteng/modes/texture-map/anim_front.h): the eight rows
// inteng's command switch gives FUN_005702e0 to (dump-full-4:7441-7511). Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include <limits.h>
#include <stdio.h>

#include <string>

#include "anim_front.h"

using namespace host;

static int checks = 0;
static int failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

int main()
{
	puts("1. the eight rows that do");
	Check(AnimRowWrapsFirst(0xa2), "Play");
	Check(AnimRowWrapsFirst(0xa6), "Sequence: Next");
	Check(AnimRowWrapsFirst(0xa7), "Sequence: Previous");
	Check(AnimRowWrapsFirst(0xa8), "Sequence: Add");
	Check(AnimRowWrapsFirst(0xaa), "Sequence: Copy");
	Check(AnimRowWrapsFirst(0xad), "Frame: Next");
	Check(AnimRowWrapsFirst(0xae), "Frame: Previous");
	Check(AnimRowWrapsFirst(0xaf), "Frame: Add");

	puts("2. the rows of the same menu that do not");
	Check(!AnimRowWrapsFirst(0x9d), "Select");
	Check(!AnimRowWrapsFirst(0x9e), "Create");
	Check(!AnimRowWrapsFirst(0x9f), "Destroy");
	Check(!AnimRowWrapsFirst(0xa3), "Play All");
	Check(!AnimRowWrapsFirst(0xa4), "Set Anim Number");
	Check(!AnimRowWrapsFirst(0xa9), "Sequence: Remove");
	Check(!AnimRowWrapsFirst(0xab), "Number");
	Check(!AnimRowWrapsFirst(0xb0), "0xb0 (an Anim row with no front step: FUN_00540490)");
	Check(!AnimRowWrapsFirst(0xb3), "Get Anim");

	puts("3. numbers that are no row");
	Check(!AnimRowWrapsFirst(0), "0");
	Check(!AnimRowWrapsFirst(-1), "-1");
	Check(!AnimRowWrapsFirst(0xa1), "0xa1, just under Play");
	Check(!AnimRowWrapsFirst(0xa5), "0xa5, between Set Anim Number and Sequence: Next");
	Check(!AnimRowWrapsFirst(0xac), "0xac, between Copy and Frame: Next");
	Check(!AnimRowWrapsFirst(0xb0 + 0x100), "a number past the menu");
	Check(!AnimRowWrapsFirst(INT_MAX), "the largest number");
	Check(!AnimRowWrapsFirst(INT_MIN), "the smallest number");

	puts("the nineteen rows that wait for a picture (TM-10)");
	{
		int32_t const nineteen[19] = { 0x9d, 0x9e, 0x9f, 0xa2, 0xa3, 0xa4, 0xa6, 0xa7, 0xa8, 0xa9, 0xaa, 0xab, 0xad, 0xae, 0xaf, 0xb0, 0xb1, 0xb2, 0xb3 };
		int count = 0;

		for (int i = 0; i < 19; i++)
		{
			bool const yes = AnimRowNeedsAPicture(nineteen[i]);

			count += yes ? 1 : 0;
			Check(yes, std::string("row ") + std::to_string((long long)nineteen[i]) + " (decimal) waits for a picture");
		}

		Check(count == 19, "all nineteen");

		int others = 0;

		for (int32_t command = 0; command < 0x200; command++)
		{
			bool listed = false;

			for (int i = 0; i < 19; i++)
			{
				listed = listed || nineteen[i] == command;
			}

			others += (!listed && AnimRowNeedsAPicture(command)) ? 1 : 0;
		}

		Check(others == 0, "no other command number of the editor is one of them (0 to 0x1ff)");
		Check(!AnimRowNeedsAPicture(0xa5) && !AnimRowNeedsAPicture(0xac) && !AnimRowNeedsAPicture(0xb4), "the numbers between them that are no Anim row (0xa5, 0xac, 0xb4) are not");
		Check(!AnimRowNeedsAPicture(-1) && !AnimRowNeedsAPicture(INT_MAX) && !AnimRowNeedsAPicture(INT_MIN), "a number far outside is not");
	}

	puts("whether the level has a picture");
	{
		AnimPicture const one[1] = { { 5, 128, 128 } };
		AnimPicture const zeroTexture[1] = { { 0, 64, 64 } };
		AnimPicture const noWidth[1] = { { 5, 0, 128 } };
		AnimPicture const noHeight[1] = { { 5, 128, 0 } };
		AnimPicture const negative[1] = { { -1, 128, 128 } };
		AnimPicture const narrow[2] = { { 5, -3, 128 }, { 6, 128, -3 } };
		AnimPicture const allBad[3] = { { -1, 128, 128 }, { 7, 0, 0 }, { 8, 64, 0 } };
		AnimPicture const badThenGood[3] = { { -1, 128, 128 }, { 7, 0, 0 }, { 9, 32, 16 } };

		Check(!AnimLevelHasAPicture(nullptr, 0), "none at all: no picture");
		Check(!AnimLevelHasAPicture(one, 0), "a list of no entries: no picture");
		Check(AnimLevelHasAPicture(one, 1), "one picture: yes");
		Check(AnimLevelHasAPicture(zeroTexture, 1), "texture number 0 is a number: yes");
		Check(!AnimLevelHasAPicture(noWidth, 1) && !AnimLevelHasAPicture(noHeight, 1), "an entry with no width, or no height, is not a picture");
		Check(!AnimLevelHasAPicture(negative, 1), "an entry with no texture number (-1) is not a picture");
		Check(!AnimLevelHasAPicture(narrow, 2), "negative sizes are not a picture");
		Check(!AnimLevelHasAPicture(allBad, 3), "a list of only bad entries: no picture");
		Check(AnimLevelHasAPicture(badThenGood, 3), "bad entries and then a good one: yes");
		Check(!AnimLevelHasAPicture(nullptr, 5), "a count with no list: no picture, and no read");
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures ? 1 : 0;
}
