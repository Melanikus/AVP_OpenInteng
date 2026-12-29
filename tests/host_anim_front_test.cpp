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

	printf("%d checks, %d failed\n", checks, failures);
	return failures ? 1 : 0;
}
