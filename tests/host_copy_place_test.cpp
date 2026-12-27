// host_copy_place_test: Copy Strategy's list of targets is searched by ID, and a place not in the list is not found (openinteng/modes/strategy-data/copy_place.h). Written 2026-12-26 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "copy_place.h"

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

struct Target { uint8_t id[8]; };

static Target Made(uint8_t first)
{
	Target one;

	memset(one.id, 0, sizeof(one.id));
	one.id[0] = first;
	one.id[7] = (uint8_t)(first ^ 0x5a);
	return one;
}

int main()
{
	std::vector<Target> list;

	list.push_back(Made(1));
	list.push_back(Made(2));
	list.push_back(Made(3));

	size_t place = 99;

	Check(host::CopyPlaceOf(list, Made(1).id, &place) && place == 0, "the first of the list is found at 0");
	Check(host::CopyPlaceOf(list, Made(3).id, &place) && place == 2, "the last is found at 2");
	Check(host::CopyPlaceOf(list, Made(2).id, &place) && place == 1, "the one between is found at 1");

	place = 99;
	Check(!host::CopyPlaceOf(list, Made(9).id, &place) && place == 99, "an ID that is not there is not found, and the place is left alone");

	// the same first seven bytes, the last one different: not the same ID
	Target near = Made(2);

	near.id[7] ^= 1;
	Check(!host::CopyPlaceOf(list, near.id, &place), "an ID that differs in its last byte is not found");

	std::vector<Target> empty;

	Check(!host::CopyPlaceOf(empty, Made(1).id, &place), "an empty list holds nothing");

	std::vector<Target> twice;

	twice.push_back(Made(4));
	twice.push_back(Made(5));
	twice.push_back(Made(4));
	Check(host::CopyPlaceOf(twice, Made(4).id, &place) && place == 0, "two equal IDs: the first");

	Check(!host::CopyPlaceOf(list, nullptr, &place) && !host::CopyPlaceOf(list, Made(1).id, nullptr), "no ID and no place to give are refused");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
