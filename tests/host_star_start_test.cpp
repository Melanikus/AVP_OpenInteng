// THE LEVEL'S CLOCK START put in a star system record (star_start.h StarStart_Put, Sky > Start the level's clock here): the start goes in at the game's
// own place and the game's own reader (avpx avpx/game/weather-water/star_system.h StarSystem::Read) reads the written record back with that start, every other byte as it
// was; a start past the reader's range (Tao 3: the clock can be played further than a record may say), a record too short to hold one, and a record
// the reader refuses are each refused in words, the bytes then exactly as they were.
// Written 2026-12-12 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "star_start.h"
#include "star_system.h"

static int checks = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static void Name(char *to, char const *name)
{
	memset(to, 0, StarSystem::kNameBytes);
	memcpy(to, name, strlen(name));
}

// A STAR AT THE MIDDLE AND ONE PLANET round it, the map standing on the planet (so it spins), the clock starting at 100 hundredths
static StarSystem::System SmallSystem()
{
	StarSystem::System system;

	memset(&system, 0, sizeof(system));
	Name(system.name, "SMALL");
	system.count = 2;
	system.standsOn = 1;
	system.start = 100;
	system.pace = 1000;

	StarSystem::Body &star = system.bodies[0];
	StarSystem::Body &planet = system.bodies[1];

	star.kind = StarSystem::kStar;
	Name(star.name, "STAR");
	star.parent = -1;
	star.sizeKm = 1000000;
	star.red = star.green = star.blue = 200;
	star.heat = StarSystem::kOurSunHeat;
	star.used = true;

	planet.kind = StarSystem::kPlanet;
	Name(planet.name, "PLANET");
	planet.parent = 0;
	planet.sizeKm = 10000;
	planet.red = planet.green = planet.blue = 100;
	planet.closest = planet.farthest = 1000;
	planet.turn = planet.realTurn = 8000;
	planet.day = 2400;
	planet.used = true;
	return system;
}

// The whole AVPXSYST record, as a level holds it: its name, its length (the heading's 12 bytes and the body), then the body the game's writer makes
static std::vector<char> RecordOf(StarSystem::System const &system)
{
	int const bodyBytes = StarSystem::BytesFor(system.count);
	std::vector<char> record(host::kStarRecordHeading + (size_t)bodyBytes, 0);
	int32_t const length = (int32_t)record.size();

	memcpy(record.data(), StarSystem::kRecordName, 8);
	memcpy(record.data() + 8, &length, 4);
	StarSystem::Write(system, reinterpret_cast<unsigned char *>(record.data() + host::kStarRecordHeading), bodyBytes);
	return record;
}

// The record's body read by the game's own reader, as the game reads a level's
static StarSystem::Reading ReadBack(std::vector<char> const &record, StarSystem::System *system)
{
	return StarSystem::Read(record.data() + host::kStarRecordHeading, (int)(record.size() - host::kStarRecordHeading), system);
}

// Every byte of a and b the same but for the start's four
static bool SameButTheStart(std::vector<char> const &a, std::vector<char> const &b)
{
	size_t const startAt = host::kStarRecordHeading + (size_t)StarSystem::kStartAt;

	if (a.size() != b.size())
	{
		return false;
	}

	for (size_t i = 0; i < a.size(); i++)
	{
		if ((i < startAt || i >= startAt + 4) && a[i] != b[i])
		{
			return false;
		}
	}

	return true;
}

// A start the reader can't take: refused, its words naming why, the record's bytes exactly as they were
static void Refused(int64_t hundredths, char const *wordsHave, std::string const &what)
{
	std::vector<char> const original = RecordOf(SmallSystem());
	std::vector<char> record = original;
	StarSystem::System after = {};
	std::string why;
	bool const put = host::StarStart_Put(&record, hundredths, &after, &why);

	Check(!put && record == original && why.find(wordsHave) != std::string::npos, what + " (its words: " + why + ")");
}

int main()
{
	printf("THE LEVEL'S CLOCK START in a star system record (star_start.h)\n");

	// THE START PUT IN, read back by the game's own reader with that start, nothing else changed
	{
		std::vector<char> const original = RecordOf(SmallSystem());
		std::vector<char> record = original;
		StarSystem::System before = {};
		StarSystem::System after = {};
		std::string why;

		Check(ReadBack(original, &before).read && before.start == 100, "the made record is read by the game's reader, its clock starting at 100 hundredths");

		bool const put = host::StarStart_Put(&record, 11491, &after, &why);
		StarSystem::System again = {};
		StarSystem::Reading const reading = ReadBack(record, &again);

		Check(put && why.empty(), "a start of 11491 hundredths (system hour 114.91) is put in");
		Check(after.start == 11491, "the system given back starts at 11491");
		Check(reading.read && again.start == 11491, "the game's own reader reads the written record back, starting at 11491");
		Check(reading.read && SameButTheStart(RecordOf(again), RecordOf(before)), "and the rest of the system the reader reads is as it was (both written again by "
		      "the game's writer, every byte the same but the start's)");
		Check(SameButTheStart(record, original) && record != original, "only the start's four bytes changed, at the game's own place (kStartAt)");
	}

	// THE READER'S OWN ENDS: 0 and kMostHundredths are taken
	{
		std::vector<char> record = RecordOf(SmallSystem());
		StarSystem::System after = {};
		StarSystem::System again = {};
		std::string why;

		Check(host::StarStart_Put(&record, 0, &after, &why) && ReadBack(record, &again).read && again.start == 0, "a start of 0, the clock's very beginning, is taken");
		Check(host::StarStart_Put(&record, StarSystem::kMostHundredths, &after, &why) && ReadBack(record, &again).read &&
		      again.start == StarSystem::kMostHundredths, "a start of kMostHundredths (about 2,300 years), the most the reader takes, is taken");
	}

	// PAST THE READER'S RANGE: refused before anything is put in
	Refused(-1, "past what the game reads", "a start of -1 is refused");
	Refused((int64_t)StarSystem::kMostHundredths + 1, "past what the game reads", "a start a hundredth past kMostHundredths is refused");
	Refused((int64_t)1 << 40, "past what the game reads", "a start past 32 bits (a clock played on for long) is refused, never cut to 32 bits");
	Refused(INT64_MAX, "past what the game reads", "the highest 64-bit start is refused");
	Refused(INT64_MIN, "-92233720368547758.08", "the lowest 64-bit start is refused, its words saying it whole");

	// A RECORD TOO SHORT to hold a start, and one the reader refuses: refused, the bytes as they were
	{
		std::vector<char> const shortOriginal(host::kStarRecordHeading + (size_t)StarSystem::kStartAt + 3, 0);
		std::vector<char> record = shortOriginal;
		StarSystem::System after = {};
		std::string why;

		Check(!host::StarStart_Put(&record, 500, &after, &why) && record == shortOriginal && why.find("too short") != std::string::npos,
		      "a record a byte too short to hold a start is refused, nothing written past it (its words: " + why + ")");
		Check(!host::StarStart_Put(nullptr, 500, &after, &why) && why.find("too short") != std::string::npos, "no record at all is refused");

		StarSystem::System onTheStar = SmallSystem();

		onTheStar.standsOn = 0;   // the map on the star: the reader refuses the record whatever its start

		std::vector<char> const refusedOriginal = RecordOf(onTheStar);

		record = refusedOriginal;
		why.clear();
		Check(!host::StarStart_Put(&record, 500, &after, &why) && record == refusedOriginal && why.find("the game would refuse it") != std::string::npos,
		      "a record the game's reader refuses is refused, its bytes as they were (its words: " + why + ")");
	}

	// THE WORDS: the status line's way of saying the clock, whole hours and always two figures
	Check(host::StarStart_HourWords(11491) == "114.91", "11491 hundredths are said 114.91");
	Check(host::StarStart_HourWords(5) == "0.05", "5 hundredths are said 0.05");
	Check(host::StarStart_HourWords(0) == "0.00", "0 is said 0.00");
	Check(host::StarStart_HourWords(StarSystem::kMostHundredths) == "20000000.00", "kMostHundredths is said 20000000.00");
	Check(host::StarStart_HourWords(-1) == "-0.01", "-1 is said -0.01");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
