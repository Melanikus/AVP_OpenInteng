// host_poly_link_total_test: a module's polygon count adds up the objects its list of links names (openinteng/modes/module-linking/poly_counts.h, PolyCounts_AddLinked). Written 2026-12-26
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE RULES (from the code that ran before this test): an item takes the FIRST object, in the level's order, with its number that is not used yet; the module itself is used first; an
// item with no such object adds nothing; a taken object with a shape is used up and counted; one without a shape ends the item and is not used up; the sum is held at 0x7fffffff.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <chrono>
#include <string>
#include <vector>

#include <windows.h>

#include "poly_counts.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// what the game's chunk code calls
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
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

using host::PolyLinkTarget;

static PolyLinkTarget Object(int32_t number, bool hasShape, int32_t count)
{
	PolyLinkTarget one = { number, hasShape, count };

	return one;
}

// What the module at self adds: its own count 100, seen 1, then its list
static std::string Added(std::vector<PolyLinkTarget> const &objects, size_t self, std::vector<int32_t> const &wanted)
{
	int32_t count = 100, seen = 1;
	host::PolyLinkLevel level;

	level.Build(objects);
	host::PolyCounts_AddLinked(level, self, wanted.data(), wanted.size(), &count, &seen);
	return std::to_string(count) + " in " + std::to_string(seen);
}

// The rule written the plainest way, kept here as the yardstick the function is held to
static void Plainly(std::vector<PolyLinkTarget> const &objects, size_t self, std::vector<int32_t> const &wanted, int32_t *count, int32_t *seen)
{
	std::vector<bool> used(objects.size(), false);

	used[self] = true;

	for (int32_t const number : wanted)
	{
		for (size_t j = 0; j < objects.size(); j++)
		{
			if (!used[j] && objects[j].number == number)
			{
				if (objects[j].hasShape)
				{
					used[j] = true;
					(*seen)++;

					long long const sum = (long long)*count + objects[j].count;

					*count = sum > 0x7fffffff ? 0x7fffffff : (int32_t)sum;
				}

				break;
			}
		}
	}
}

int main()
{
	puts("1. the rules, on made objects");
	{
		std::vector<PolyLinkTarget> const two = { Object(1, true, 100), Object(7, true, 10), Object(7, true, 20) };

		Check(Added(two, 0, { 7, 7 }) == "130 in 3", "two objects of one number: the first item takes the first, the second item the second: " + Added(two, 0, { 7, 7 }));
		Check(Added(two, 0, { 7, 7, 7 }) == "130 in 3", "a third item of that number finds none left: " + Added(two, 0, { 7, 7, 7 }));

		std::vector<PolyLinkTarget> const one = { Object(1, true, 100), Object(7, true, 10) };

		Check(Added(one, 0, { 7, 7 }) == "110 in 2", "an item twice, one object: counted once: " + Added(one, 0, { 7, 7 }));
		Check(Added(one, 1, { 7 }) == "100 in 1", "an item naming its own object adds nothing: " + Added(one, 1, { 7 }));
		Check(Added(one, 0, { 99 }) == "100 in 1", "an item that names no object adds nothing: " + Added(one, 0, { 99 }));

		std::vector<PolyLinkTarget> const noShape = { Object(1, true, 100), Object(7, false, 0), Object(7, true, 20) };

		Check(Added(noShape, 0, { 7, 7 }) == "100 in 1", "an object with no shape before one with a shape of the same number ends each item, and is not used up: " + Added(noShape, 0, { 7, 7 }));
		Check(Added(noShape, 0, { 7, 8, 7 }) == "100 in 1", "and so for an item of that number later too: " + Added(noShape, 0, { 7, 8, 7 }));

		std::vector<PolyLinkTarget> const big = { Object(1, true, 100), Object(7, true, 0x7ffffff0), Object(8, true, 100) };

		Check(Added(big, 0, { 7, 8 }) == "2147483647 in 3", "the sum is held at 0x7fffffff: " + Added(big, 0, { 7, 8 }));

		std::vector<PolyLinkTarget> const same = { Object(7, true, 100), Object(7, true, 10) };

		Check(Added(same, 0, { 7 }) == "110 in 2", "a module and another object of its own number: the other is taken: " + Added(same, 0, { 7 }));
		Check(Added(same, 0, {}) == "100 in 1", "no items: the module's own count, seen 1");
	}

	puts("2. the same as the rule written plainly, on 20000 made lists");
	{
		unsigned long long seed = 777;
		auto const next = [&seed](unsigned range) { seed = seed * 6364136223846793005ULL + 1442695040888963407ULL; return (unsigned)((seed >> 33) % range); };
		int different = 0;

		for (int made = 0; made < 20000; made++)
		{
			std::vector<PolyLinkTarget> objects;
			unsigned const count = next(12) + 1;

			for (unsigned i = 0; i < count; i++)
			{
				objects.push_back(Object((int32_t)next(6), next(4) != 0, next(8) == 0 ? (int32_t)(0x7fffffff - next(50)) : (int32_t)next(1000)));
			}

			std::vector<int32_t> wanted;

			for (unsigned i = next(14); i > 0; i--)
			{
				wanted.push_back((int32_t)next(7));
			}

			size_t const self = next(count);
			int32_t nowCount = (int32_t)next(1000), nowSeen = 1;
			int32_t plainCount = nowCount, plainSeen = 1;

			host::PolyLinkLevel level;

			level.Build(objects);
			host::PolyCounts_AddLinked(level, self, wanted.data(), wanted.size(), &nowCount, &nowSeen);
			Plainly(objects, self, wanted, &plainCount, &plainSeen);

			if (nowCount != plainCount || nowSeen != plainSeen)
			{
				different++;
			}
		}

		Check(different == 0, "the same count and seen as the plain rule (" + std::to_string(different) + " differ)");
	}

	puts("3. a long list on a long level");
	{
		int const n = 60000;
		std::vector<PolyLinkTarget> objects;
		std::vector<int32_t> wanted;

		for (int i = 0; i < n; i++)
		{
			objects.push_back(Object(i + 1, true, 1));
			wanted.push_back(n - i);   // the last object first: each item has the most objects to pass
		}

		int32_t count = 0, seen = 1;
		host::PolyLinkLevel level;

		level.Build(objects);

		auto const start = std::chrono::steady_clock::now();

		host::PolyCounts_AddLinked(level, 0, wanted.data(), wanted.size(), &count, &seen);

		long long const milliseconds = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();

		Check(count == n - 1 && seen == n, "60,000 objects, a list of 60,000 items: every object but the module counted");
		Check(milliseconds < 500, "and in under 500 ms: " + std::to_string(milliseconds) + " ms");
	}

	printf("%d checks failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
