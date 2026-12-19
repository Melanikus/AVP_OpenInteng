// host_star_air_test.cpp: a planet's or a moon's air as Sky Map's settings form sets it (openinteng/modes/sky-map/star_air.h). Written 2026-12-08 for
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

// THE WIND (added 2026-12-14): held by the body's number while the editor runs, so it goes with the level it was set on
static void TestTheWind()
{
	bool allDefault = true;

	for (int body = 0; body < StarSystem::kMostBodies; body++)
	{
		allDefault = allDefault && host::StarAir_WindOf(body) == host::kWindByDefault;
	}

	Check(allDefault, "a body whose wind was never set has the default, every body");

	host::StarAir_SetWind(4, 0);
	host::StarAir_SetWind(StarSystem::kMostBodies - 1, 1200);
	host::StarAir_SetWind(7, host::kMostWind + 500);
	Check(host::StarAir_WindOf(4) == 0 && host::StarAir_WindOf(StarSystem::kMostBodies - 1) == 1200 && host::StarAir_WindOf(7) == host::kMostWind,
		"a wind set is read back, held to its most, and 0 is a wind, not \"never set\"");
	Check(host::StarAir_WindOf(5) == host::kWindByDefault && host::StarAir_WindOf(-1) == host::kWindByDefault && host::StarAir_WindOf(StarSystem::kMostBodies) == host::kWindByDefault,
		"and the others, and a number that is no body's, keep the default");

	host::StarAir_ForgetWinds();

	bool forgotten = true;

	for (int body = 0; body < StarSystem::kMostBodies; body++)
	{
		forgotten = forgotten && host::StarAir_WindOf(body) == host::kWindByDefault;
	}

	Check(forgotten, "the winds forgotten: every body, the 0 too, has the default again (the level they were set on is gone)");

	host::StarAir_SetWind(4, 300);
	Check(host::StarAir_WindOf(4) == 300, "and a wind set after is kept as before");
	host::StarAir_ForgetWinds();
}

// THE WINDS FOLLOW THEIR BODIES (2026-12-14): Sky Map's Remove numbers the bodies after the removed one again, Ctrl+Z gives the old numbers back
static void TestTheWindsFollow()
{
	host::StarAir_ForgetWinds();

	// five bodies; body 3 (a planet) removed, so body 4 (a moon, its wind 0) is body 3 after it
	host::StarAir_SetWind(3, 300);
	host::StarAir_SetWind(4, 0);

	host::StarAirWinds const before = host::StarAir_Winds();
	std::vector<int> const removal = { 0, 1, 2, -1, 3 };

	host::StarAir_RenumberWinds(removal);
	Check(host::StarAir_WindOf(3) == 0, "the moon numbered 3 after the removal keeps its own wind, 0 (not the removed planet's 300)");
	Check(host::StarAir_WindOf(4) == host::kWindByDefault && host::StarAir_WindOf(2) == host::kWindByDefault,
		"no body has number 4 any more: no wind set there; the bodies before it keep theirs");

	// the removal taken back: the moon is body 4 again with its wind, the planet body 3 with its own
	host::StarAir_UnnumberWinds(removal, before);
	Check(host::StarAir_WindOf(3) == 300 && host::StarAir_WindOf(4) == 0, "taken back: the planet has its 300 again, the moon its 0, each at its old number");

	// a wind set between the removal and Ctrl+Z goes back with its body
	host::StarAir_RenumberWinds(removal);
	host::StarAir_SetWind(3, 500);
	host::StarAir_UnnumberWinds(removal, before);
	Check(host::StarAir_WindOf(4) == 500 && host::StarAir_WindOf(3) == 300, "a wind set on the moon after the removal stays the moon's when it is taken back");

	// an Add taken back (the numbers before it, 0 to 2): the added body's wind goes, so a body added later never takes it
	host::StarAir_ForgetWinds();
	host::StarAir_SetWind(1, 40);
	host::StarAir_SetWind(3, 900);
	host::StarAir_UnnumberWinds({ 0, 1, 2 }, host::StarAir_Winds());
	Check(host::StarAir_WindOf(3) == host::kWindByDefault && host::StarAir_WindOf(1) == 40, "an Add taken back drops the added body's wind, the others keep theirs");

	// numbers outside the table are ignored (StarEditDone::renumbered comes from our own sums, but nothing here reads past the table)
	host::StarAir_ForgetWinds();
	host::StarAir_SetWind(0, 70);
	host::StarAir_RenumberWinds({ StarSystem::kMostBodies + 5, -1 });
	Check(host::StarAir_WindOf(0) == host::kWindByDefault, "a number outside the table moves nothing there, and the body's old number has no wind set");
	host::StarAir_ForgetWinds();
}

int main()
{
	TestTheChoices();
	TestTheTint();
	TestSettingIt();
	TestTheRefusals();
	TestTheWind();
	TestTheWindsFollow();

	printf("%d checks, %d failed\n", checksDone, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
