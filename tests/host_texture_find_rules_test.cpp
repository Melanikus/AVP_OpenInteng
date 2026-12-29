// host_texture_find_rules_test: the two rules of Texture Map's Find (openinteng/modes/texture-map/find_rules.h): a merged pair is listed once (its second), and an imported shape
// is looked into only by the current texture's Find with Show Imported Shapes on. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// The numbers are made up here and only read. The rows' wording is inteng's: its three compares are "partner == -1 || partner < polygon" (0x561ad7, 0x561ff8, 0x562944).

#include <limits.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "find_rules.h"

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
	puts("1. a merged pair is listed once: its second, the higher number");
	Numbers const pairs({ 1, 0, -1, 4, 3 });   // 0-1 a pair, 2 alone, 3-4 a pair
	Check(!FindListsPolygon(pairs, 0), "the first of the pair 0-1 is not listed");
	Check(FindListsPolygon(pairs, 1), "the second of the pair 0-1 is listed");
	Check(FindListsPolygon(pairs, 2), "a polygon with no partner is listed");
	Check(!FindListsPolygon(pairs, 3), "the first of the pair 3-4 is not listed");
	Check(FindListsPolygon(pairs, 4), "the second of the pair 3-4 is listed");

	int listed = 0;

	for (int32_t p = 0; p < 5; p++)
	{
		listed += FindListsPolygon(pairs, p) ? 1 : 0;
	}

	Check(listed == 3, "five polygons, two pairs and one alone: three are listed");

	puts("2. a pair's numbers need not be next to each other");
	Numbers const apart({ 3, -1, 4, 0, 2 });   // 0-3 and 2-4
	Check(!FindListsPolygon(apart, 0), "polygon 0, whose partner is 3, is not listed");
	Check(FindListsPolygon(apart, 3), "polygon 3, whose partner is 0, is listed");
	Check(!FindListsPolygon(apart, 2), "polygon 2, whose partner is 4, is not listed");
	Check(FindListsPolygon(apart, 4), "polygon 4, whose partner is 2, is listed");
	Check(FindListsPolygon(apart, 1), "polygon 1, with none, is listed");

	puts("3. no pairing, or numbers that name no polygon");
	Check(FindListsPolygon(Numbers(), 0), "a shape with no merge numbers lists every polygon (0)");
	Check(FindListsPolygon(Numbers(), 7), "a shape with no merge numbers lists every polygon (7)");
	Check(FindListsPolygon(Numbers({ 9, -1 }), 0), "a partner past the end is no partner: listed");
	Check(FindListsPolygon(Numbers({ INT_MAX, -1 }), 0), "the largest partner is no partner: listed");
	Check(FindListsPolygon(Numbers({ -2, -1 }), 0), "a partner below -1 is no partner: listed");
	Check(FindListsPolygon(Numbers({ INT_MIN, -1 }), 0), "the smallest partner is no partner: listed");
	Check(FindListsPolygon(pairs, -1), "a polygon number below 0 asks about no polygon: listed");
	Check(FindListsPolygon(pairs, 5), "a polygon number past the end asks about no polygon: listed");

	puts("4. a shape with no SHPEXTFL is looked into by every Find");
	for (int32_t kind : { kFindUntextured, kFindCurrentTexture, kFindInvalidUv })
	{
		Check(FindLooksIntoShape(kind, false, false), "find " + std::to_string(kind) + ", Show Imported Shapes off");
		Check(FindLooksIntoShape(kind, false, true), "find " + std::to_string(kind) + ", Show Imported Shapes on");
	}

	puts("5. a shape with a SHPEXTFL");
	Check(!FindLooksIntoShape(kFindCurrentTexture, true, false), "the current texture's Find passes it over while Show Imported Shapes is off");
	Check(FindLooksIntoShape(kFindCurrentTexture, true, true), "the current texture's Find looks into it while Show Imported Shapes is on");
	Check(!FindLooksIntoShape(kFindUntextured, true, false), "the Untextured Find passes it over, Show Imported Shapes off");
	Check(!FindLooksIntoShape(kFindUntextured, true, true), "the Untextured Find passes it over, Show Imported Shapes on");
	Check(!FindLooksIntoShape(kFindInvalidUv, true, false), "the Invalid PSX UV Find passes it over, Show Imported Shapes off");
	Check(!FindLooksIntoShape(kFindInvalidUv, true, true), "the Invalid PSX UV Find passes it over, Show Imported Shapes on");
	Check(!FindLooksIntoShape(-1, true, true), "a find that is none of the three never looks into an imported shape (-1)");
	Check(!FindLooksIntoShape(3, true, true), "a find that is none of the three never looks into an imported shape (3)");
	Check(FindLooksIntoShape(-1, false, false), "a shape with no SHPEXTFL is looked into whatever the number");

	printf("%d checks, %d failed\n", checks, failures);
	return failures ? 1 : 0;
}
