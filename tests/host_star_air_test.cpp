// host_star_air_test.cpp: a planet's or a moon's air as Sky Map's settings form sets it (src/host/star_air.h). Written 2026-12-08 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
//
// What it holds: the combo's items are "VACUUM" (air kind 0) and the game's airs in the record's own numbering; the tint is read only as nothing or six
// hexadecimal digits; a star never gets an air; a tint never goes without an air; a refusal changes nothing; and what is set is read by the
// game's own reader (StarSystem::Write, then Read), as the form's one write gates it.

#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "star_air.h"
#include "sun_light.h"

static int checksDone = 0;
static int checksFailed = 0;

static void Check(bool good, const char *what)
{
	checksDone++;

	if (!good)
	{
		checksFailed++;
		printf("  FAILED  %s\n", what);
	}
	else
	{
		printf("  ok  %s\n", what);
	}
}

// A system the game's reader takes: one star at the middle, a planet round it, a moon round the planet, standing on the moon
static StarSystem::System Plain()
{
	StarSystem::System system;

	memset(&system, 0, sizeof(system));
	strcpy_s(system.name, sizeof(system.name), "A TEST SYSTEM");
	system.count = 3;
	system.standsOn = 2;
	system.pace = 100;

	StarSystem::Body &star = system.bodies[0];
	StarSystem::Body &planet = system.bodies[1];
	StarSystem::Body &moon = system.bodies[2];

	star.used = true;
	strcpy_s(star.name, sizeof(star.name), "THE STAR");
	star.kind = StarSystem::kStar;
	star.parent = -1;
	star.sizeKm = 1400000;
	star.heat = 5800;
	star.red = 255;
	star.green = 237;
	star.blue = 222;

	planet.used = true;
	strcpy_s(planet.name, sizeof(planet.name), "THE PLANET");
	planet.kind = StarSystem::kPlanet;
	planet.parent = -1;
	planet.sizeKm = 12000;
	planet.closest = 150000;
	planet.farthest = 150000;
	planet.turn = 876600;
	planet.day = 2400;
	planet.realTurn = planet.turn;
	planet.red = 100;
	planet.green = 120;
	planet.blue = 200;

	moon.used = true;
	strcpy_s(moon.name, sizeof(moon.name), "THE MOON");
	moon.kind = StarSystem::kMoon;
	moon.parent = 1;
	moon.sizeKm = 3400;
	moon.closest = 384;
	moon.farthest = 384;
	moon.turn = 65500;
	moon.day = 65500;
	moon.realTurn = moon.turn;
	moon.red = 150;
	moon.green = 140;
	moon.blue = 130;

	return system;
}

// Whether the game's own reader takes the system as written, and gives back the moon's air and tint
static bool ReadByTheGame(StarSystem::System const &system, int body, int *kind, int *tint)
{
	int const bytes = StarSystem::BytesFor(system.count);
	std::vector<unsigned char> out((size_t)bytes);

	if (StarSystem::Write(system, out.data(), bytes) != bytes)
	{
		return false;
	}

	StarSystem::System back;
	StarSystem::Reading const reading = StarSystem::Read(out.data(), bytes, &back);

	if (!reading.read)
	{
		printf("  (the game's reader: %s)\n", reading.why);
		return false;
	}

	*kind = back.bodies[body].airKind;
	*tint = back.bodies[body].airTint;
	return true;
}

static void TestTheChoices()
{
	std::vector<std::string> const choices = host::StarAir_Choices();

	Check(choices.size() == (size_t)StarSystem::kMostAir + 1, "the combo has VACUUM and every air the record can name, 38 items");
	Check(!choices.empty() && choices[0] == "VACUUM", "its first item, 0, is VACUUM");
	Check(choices.size() > 5 && choices[1] == "EARTH" && choices[5] == "SODIUM", "item 1 is EARTH and item 5 SODIUM, the record's numbering");
	Check(choices.size() == 38 && choices[37] == SunSums::AirOf(SunSums::kAirs - 1).name, "the last item is the game's last air");
}

static void TestTheTint()
{
	int tint = -7;

	Check(host::StarAir_TintFrom("", &tint) && tint == 0, "an empty tint is the air's own day sky, 0");
	Check(host::StarAir_TintFrom("FFA040", &tint) && tint == 0xFFA040, "six digits are the tint");
	Check(host::StarAir_TintFrom("#ffa040", &tint) && tint == 0xFFA040, "a leading # and small letters are taken");

	char const *const refused[] = { "FFA04", "FFA0400", "GGA040", "#", "##FFA040", " FFA040", "FFA040 ", "-FFA04", "0xFFA0" };
	bool allRefused = true;

	for (char const *text : refused)
	{
		tint = -7;
		allRefused = allRefused && !host::StarAir_TintFrom(text, &tint) && tint == -7;
	}

	Check(allRefused, "anything but nothing or six hexadecimal digits is refused, and the tint left as it was");
	Check(host::StarAir_TintWords(0).empty() && host::StarAir_TintWords(0xFFA040) == "FFA040" && host::StarAir_TintWords(0x0000FF) == "0000FF",
		"the tint shown is nothing for 0, else six capital digits");
}

static void TestSettingIt()
{
	StarSystem::System system = Plain();
	std::string words;
	int kind = -1, tint = -1;

	Check(host::StarAir_Set(&system, 2, 5, "", &words) && system.bodies[2].airKind == 5 && system.bodies[2].airTint == 0,
		"the moon given SODIUM with its own day sky");
	Check(words.find("THE MOON") != std::string::npos && words.find("SODIUM") != std::string::npos, "the words name the body and its air");
	Check(ReadByTheGame(system, 2, &kind, &tint) && kind == 5 && tint == 0, "the game's own reader takes it and reads SODIUM back");

	Check(host::StarAir_Set(&system, 1, 1, "80C0FF", &words) && system.bodies[1].airKind == 1 && system.bodies[1].airTint == 0x80C0FF,
		"the planet given EARTH with a tint");
	Check(ReadByTheGame(system, 1, &kind, &tint) && kind == 1 && tint == 0x80C0FF, "the game's own reader reads the tint back");

	Check(host::StarAir_Set(&system, 2, 0, "", &words) && system.bodies[2].airKind == 0 && system.bodies[2].airTint == 0,
		"VACUUM takes the moon's air away, and its tint");
}

static void TestTheRefusals()
{
	StarSystem::System const before = Plain();
	StarSystem::System system = before;
	std::string words;

	Check(!host::StarAir_Set(&system, 0, 5, "", &words) && !words.empty(), "a star is never given an air, in words");
	Check(!host::StarAir_Set(&system, 2, 0, "FFA040", &words), "a tint with no air is refused");
	Check(!host::StarAir_Set(&system, 2, 5, "FFA04", &words), "a tint that isn't one is refused");
	Check(!host::StarAir_Set(&system, 2, StarSystem::kMostAir + 1, "", &words) && !host::StarAir_Set(&system, 2, -1, "", &words),
		"a choice past the list, or under it, is refused");
	Check(!host::StarAir_Set(&system, 3, 5, "", &words) && !host::StarAir_Set(&system, -1, 5, "", &words) &&
		!host::StarAir_Set(&system, StarSystem::kMostBodies, 5, "", &words), "a body that isn't one of the system's is refused");
	Check(!host::StarAir_Set(nullptr, 2, 5, "", &words), "no system is refused");
	Check(memcmp(&system, &before, sizeof(system)) == 0, "every refusal leaves the system exactly as it was");
}

int main()
{
	TestTheChoices();
	TestTheTint();
	TestSettingIt();
	TestTheRefusals();

	printf("%d checks, %d failed\n", checksDone, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
