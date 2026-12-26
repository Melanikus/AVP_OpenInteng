// host_merge_numbers_test: the rule for a shape's merge numbers (openinteng/modes/texture-map/merge_numbers.h): a partner number names a polygon of the shape, or none.
// Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The numbers are made up here and only read: the test never reads memory through a number.

#include <limits.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "merge_numbers.h"

using namespace host;

static int checks = 0;
static int failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

typedef std::vector<int32_t> Numbers;

int main()
{
	puts("1. numbers that are sound");
	Check(MergeNumbersAreSound(Numbers(), 0), "no polygons, no numbers");
	Check(MergeNumbersAreSound(Numbers({ -1, -1, -1 }), 3), "no polygon paired");
	Check(MergeNumbersAreSound(Numbers({ 1, 0, -1, -1 }), 4), "one pair, two polygons alone");
	Check(MergeNumbersAreSound(Numbers({ 1, 0, 3, 2 }), 4), "two pairs");

	puts("2. numbers that are not");
	Check(!MergeNumbersAreSound(Numbers({ -1, -1, -1 }), 4), "one number short of the polygons");
	Check(!MergeNumbersAreSound(Numbers({ -1, -1, -1, -1, -1 }), 4), "one number too many");
	Check(!MergeNumbersAreSound(Numbers({ 4, -1, -1, -1 }), 4), "a partner equal to the count");
	Check(!MergeNumbersAreSound(Numbers({ 1000000, -1, -1, -1 }), 4), "a partner far past the end");
	Check(!MergeNumbersAreSound(Numbers({ INT_MAX, -1, -1, -1 }), 4), "the largest partner");
	Check(!MergeNumbersAreSound(Numbers({ -2, -1, -1, -1 }), 4), "a partner below -1");
	Check(!MergeNumbersAreSound(Numbers({ INT_MIN, -1, -1, -1 }), 4), "the smallest partner");
	Check(!MergeNumbersAreSound(Numbers({ 0, -1, -1, -1 }), 4), "a polygon that names itself");
	Check(!MergeNumbersAreSound(Numbers({ 1, -1, -1, -1 }), 4), "a pairing that goes one way only");
	Check(!MergeNumbersAreSound(Numbers({ 2, 2, 0, -1 }), 4), "two polygons naming one partner");

	puts("3. the partner of a polygon");
	Numbers const sound({ 1, 0, -1 });

	Check(MergePartnerOf(sound, 0) == 1 && MergePartnerOf(sound, 1) == 0, "a pair: each is the other's partner");
	Check(MergePartnerOf(sound, 2) == -1, "a polygon alone: none");
	Check(MergePartnerOf(sound, -1) == -1 && MergePartnerOf(sound, 3) == -1 && MergePartnerOf(sound, INT_MIN) == -1 && MergePartnerOf(sound, INT_MAX) == -1, "a polygon that is none of the shape's: none");
	Check(MergePartnerOf(Numbers(), 0) == -1, "no numbers at all: none");

	Numbers const hostile({ 5, 1000000, -2, INT_MIN, INT_MAX });

	Check(MergePartnerOf(hostile, 0) == -1 && MergePartnerOf(hostile, 1) == -1 && MergePartnerOf(hostile, 2) == -1 && MergePartnerOf(hostile, 3) == -1 && MergePartnerOf(hostile, 4) == -1,
		"a number that names no polygon of the shape is never given back: none");

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
