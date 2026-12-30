// host_star_ring_test.cpp: a planet's ring as Sky Map's forms set it (openinteng/modes/sky-map/star_ring.h). Written 2026-12-30 for the AvP port.
// AVP_OpenInteng's own code: see License.txt.
//
// What it holds: the drop-down's rows are None and the game's materials, and a material this editor doesn't know stays under its own name; a pick fills every
// number with the material's own; the numbers shown are read back as they were; everything typed is taken only whole and in its range, and a refusal changes
// nothing; and what is set is what the game's own reader reads (StarSystem::Write, then Read).

#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "sky_ring.h"
#include "star_ring.h"

static int checksDone = 0;
static int checksFailed = 0;

static void Check(bool good, const char *what)
{
	checksDone++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what);
}

// One star, a planet round it, a moon round the planet, the map standing on the moon
static StarSystem::System Plain()
{
	StarSystem::System system = {};
	StarSystem::Body &star = system.bodies[0];
	StarSystem::Body &planet = system.bodies[1];
	StarSystem::Body &moon = system.bodies[2];

	strcpy_s(system.name, sizeof(system.name), "A TEST SYSTEM");
	system.count = 3;
	system.standsOn = 2;
	system.pace = 100;

	star.used = planet.used = moon.used = true;
	strcpy_s(star.name, sizeof(star.name), "THE STAR");
	star.kind = StarSystem::kStar;
	star.parent = planet.parent = -1;
	star.sizeKm = 1400000;
	star.heat = 5800;
	star.red = star.green = star.blue = 255;

	strcpy_s(planet.name, sizeof(planet.name), "THE PLANET");
	planet.kind = StarSystem::kPlanet;
	planet.sizeKm = 120000;
	planet.closest = planet.farthest = 1500000;
	planet.turn = planet.realTurn = 876600;
	planet.day = 1050;
	planet.red = planet.green = planet.blue = 150;

	strcpy_s(moon.name, sizeof(moon.name), "THE MOON");
	moon.kind = StarSystem::kMoon;
	moon.parent = 1;
	moon.sizeKm = 3400;
	moon.closest = moon.farthest = 1200;
	moon.turn = moon.realTurn = moon.day = 38200;
	moon.red = moon.green = moon.blue = 140;
	return system;
}

static StarSystem::Ring Unknown()
{
	StarSystem::Ring ring = SkyRing::MaterialRing(0);

	memset(ring.material, 0, sizeof(ring.material));
	memcpy(ring.material, "iron-dust", 9);
	return ring;
}

static void TestTheRows()
{
	StarSystem::Ring const none = {};
	std::vector<std::string> const rows = host::StarRing_Choices(none);

	Check(rows.size() == 4 && rows[0] == "None" && rows[1] == "Saturn's" && rows[2] == "Narrow ice rings" && rows[3] == "Broad dust",
		"the rows are None, Saturn's, Narrow ice rings, Broad dust");
	Check(host::StarRing_ChoiceOf(none) == 0 && host::StarRing_Words(none) == "None", "a planet with no ring is on None");

	bool eachOnItsRow = true;

	for (int which = 0; which < SkyRing::kMaterials; which++)
	{
		StarSystem::Ring const picked = host::StarRing_Picked(none, which + 1);

		eachOnItsRow = eachOnItsRow && StarSystem::SameRing(picked, SkyRing::MaterialRing(which)) && host::StarRing_ChoiceOf(picked) == which + 1 && !host::StarRing_Tuned(picked) &&
			host::StarRing_Words(picked) == rows[(size_t)which + 1];
	}

	Check(eachOnItsRow, "a material picked is the game's own numbers for it, on its own row, not tuned");
	Check(StarSystem::NoRing(host::StarRing_Picked(SkyRing::MaterialRing(1), 0)), "None takes every number of a ring away");

	StarSystem::Ring const unknown = Unknown();

	Check(host::StarRing_Choices(unknown).size() == 5 && host::StarRing_Words(unknown) == "iron-dust" && host::StarRing_ChoiceOf(unknown) == 4,
		"a material this editor doesn't know has a row of its own, under its own name");
	Check(StarSystem::SameRing(host::StarRing_Picked(unknown, 4), unknown) && StarSystem::SameRing(host::StarRing_Picked(unknown, 5), unknown) && StarSystem::SameRing(host::StarRing_Picked(unknown, -1), unknown),
		"its row picked again, or a row the list doesn't have, leaves the ring as it was");
}

static void TestTheNumbers()
{
	std::vector<std::string> const shown = host::StarRing_Numbers(SkyRing::MaterialRing(0));
	std::vector<std::string> const want = { "1.4", "2.4", "0", "0", "FFFFFF", "100", "100", "6", "100" };

	Check(host::StarRing_Labels().size() == host::kStarRingRows && shown == want, "Saturn's numbers as shown: 1.4, 2.4, 0, 0, FFFFFF, 100, 100, 6, 100");

	StarSystem::Ring odd = SkyRing::MaterialRing(2);

	odd.inner = 1005;
	odd.outer = 20000;
	odd.tilt = 2670;
	odd.tiltWay = 35999;
	odd.colour = 0;
	std::vector<std::string> const words = host::StarRing_Numbers(odd);

	Check(words[0] == "1.005" && words[1] == "20" && words[2] == "26.7" && words[3] == "359.99" && words[4] == "000000", "1.005, 20, 26.7, 359.99 and black are shown so");

	StarSystem::Ring back = SkyRing::MaterialRing(2);
	std::string why;

	Check(host::StarRing_FromTyped(words, &back, &why) && StarSystem::SameRing(back, odd), "and the numbers shown, read back, are the same ring");
	Check(host::StarRing_Tuned(back) && host::StarRing_Words(back) == "Broad dust (tuned)" && host::StarRing_ChoiceOf(back) == 3, "a ring with other numbers keeps its material's row, marked as tuned");
	Check(StarSystem::SameRing(host::StarRing_Picked(back, host::StarRing_ChoiceOf(back)), SkyRing::MaterialRing(2)), "the material picked again puts its own numbers back");
}

// Each row's wrong words, one at a time in a form otherwise good: refused, in words, the ring left as it was
static void TestWhatIsTyped()
{
	StarSystem::Ring const before = SkyRing::MaterialRing(0);
	std::vector<std::string> const good = host::StarRing_Numbers(before);
	std::vector<std::vector<std::string>> const wrong =
	{
		{ "", "1", "1.0", "0.9", "-1.4", "+1.4", "1,4", "1.4 ", " 1.4", "1.4.1", "1.", ".5", "1.4001", "2.4", "3", "20.001", "1e1", "nan", "9999999999" },
		{ "", "1.4", "1.3", "20.001", "21", "-2", "999999.999", "99999999999" },
		{ "", "90.01", "91", "-1", "1.234", "x" },
		{ "", "360", "359.999", "-1" },
		{ "", "FFF", "#", "GGGGGG", "FFFFFFF", "0xFFFF", "-FFFFF" },
		{ "", "401", "-1", "100.5", "1." },
		{ "", "201", "-1", "100%" },
		{ "", "0", "9", "-1", "6.0" },
		{ "", "401", "-5", "4294967297" },
	};
	bool allRefused = true;

	for (size_t row = 0; row < wrong.size(); row++)
	{
		for (std::string const &text : wrong[row])
		{
			std::vector<std::string> typed = good;
			StarSystem::Ring ring = before;
			std::string why;

			typed[row] = text;

			if (host::StarRing_FromTyped(typed, &ring, &why) || why.empty() || !StarSystem::SameRing(ring, before))
			{
				printf("  (row %d took \"%s\")\n", (int)row, text.c_str());
				allRefused = false;
			}
		}
	}

	Check(allRefused, "words that are no number, or one out of its row's range, are refused, in words, and the ring left as it was");

	StarSystem::Ring ring = before;
	std::string why;

	Check(!host::StarRing_FromTyped({ "1.4", "2.4" }, &ring, &why) && !host::StarRing_FromTyped(good, nullptr, &why), "too few rows, or no ring, are refused");

	std::vector<std::string> const ends = { "1.001", "20", "90", "359.99", "#80c0ff", "400", "200", "8", "400" };

	Check(host::StarRing_FromTyped(ends, &ring, &why) && ring.inner == 1001 && ring.outer == 20000 && ring.tilt == 9000 && ring.tiltWay == 35999 && ring.colour == 0x80C0FF &&
		ring.brightness == 400 && ring.density == 200 && ring.shown == 8 && ring.gapWidth == 400, "each row's farthest number is taken");
	Check(ring.count == before.count && ring.ringlets == before.ringlets && ring.seed == before.seed && memcmp(ring.material, before.material, sizeof(ring.material)) == 0,
		"and what the form doesn't show (the bands, the ringlets, the material) is left");
}

static void TestSettingIt()
{
	StarSystem::System const before = Plain();
	StarSystem::System system = before;
	StarSystem::Ring tuned = SkyRing::MaterialRing(1);
	std::string words;

	tuned.tilt = 2670;
	Check(!host::StarRing_Set(&system, 0, tuned, &words) && !words.empty() && !host::StarRing_Set(&system, 2, tuned, &words) && !host::StarRing_Set(&system, 3, tuned, &words) &&
		!host::StarRing_Set(&system, -1, tuned, &words) && !host::StarRing_Set(&system, StarSystem::kMostBodies, tuned, &words) && !host::StarRing_Set(nullptr, 1, tuned, &words),
		"a star, a moon and a body that isn't there are given none");

	StarSystem::Ring bad = tuned;

	bad.bands[1].start = 0;
	Check(!host::StarRing_Set(&system, 1, bad, &words) && StarSystem::NoRing(system.bodies[1].ring), "a ring the game refuses is refused, and the planet left with none");
	Check(host::StarRing_Set(&system, 1, tuned, &words) && StarSystem::SameRing(system.bodies[1].ring, tuned), "the planet is given one");

	std::vector<unsigned char> bytes((size_t)StarSystem::kMostBytes);
	int const wrote = StarSystem::Write(system, bytes.data(), (int)bytes.size());
	StarSystem::System back = {};

	Check(wrote == StarSystem::BytesFor(system) && StarSystem::Read(bytes.data(), wrote, &back).read && StarSystem::SameRing(back.bodies[1].ring, tuned) && StarSystem::NoRing(back.bodies[2].ring),
		"the game's own reader reads it back, on that planet alone");

	Check(host::StarRing_Set(&system, 1, StarSystem::Ring{}, &words) && StarSystem::BytesFor(system) == StarSystem::BytesFor(before), "None takes it off, and the record is as long as before it");

	std::vector<unsigned char> first((size_t)StarSystem::kMostBytes), second((size_t)StarSystem::kMostBytes);

	Check(StarSystem::Write(system, first.data(), (int)first.size()) == StarSystem::Write(before, second.data(), (int)second.size()) && first == second, "and byte for byte what it was");
}

static void TestTheChangesWords()
{
	StarSystem::Ring const none = {}, saturn = SkyRing::MaterialRing(0);
	StarSystem::Ring tuned = saturn, more = saturn;

	tuned.brightness = 150;
	more.brightness = 200;
	Check(host::StarRing_ChangeWords(none, none).empty() && host::StarRing_ChangeWords(tuned, tuned).empty(), "nothing changed says nothing");
	Check(host::StarRing_ChangeWords(none, saturn) == "ring None to Saturn's" && host::StarRing_ChangeWords(saturn, tuned) == "ring Saturn's to Saturn's (tuned)" &&
		host::StarRing_ChangeWords(tuned, more) == "ring tuned", "a pick, a first tuning and a further one say themselves");
}

int main()
{
	TestTheRows();
	TestTheNumbers();
	TestWhatIsTyped();
	TestSettingIt();
	TestTheChangesWords();

	printf("%d checks, %d failed\n", checksDone, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
