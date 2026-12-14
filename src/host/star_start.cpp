// star_start.cpp: see star_start.h. Written 2026-12-12 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "star_start.h"

#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "star_system.h"

bool host::StarStart_Put(std::vector<char> *record, int64_t hundredths, StarSystem::System *after, std::string *why)
{
	// the reader's own range, asked first: the clock is a 64-bit number and may have been played past what the record's 32 bits may say
	if (hundredths < 0 || hundredths > (int64_t)StarSystem::kMostHundredths)
	{
		*why = "system hour " + StarStart_HourWords(hundredths) + " is past what the game reads as a start (0 to " +
			StarStart_HourWords(StarSystem::kMostHundredths) + ")";
		return false;
	}

	if (!record || record->size() < kStarRecordHeading + (size_t)StarSystem::kStartAt + 4)
	{
		*why = "the star system's record is too short to hold a start";
		return false;
	}

	// the copy that is changed and read: the record as it is, with the start put in at the game's own place
	std::vector<char> changed = *record;
	unsigned char *const body = reinterpret_cast<unsigned char *>(changed.data() + kStarRecordHeading);

	StarSystem::PutNumber(body, StarSystem::kStartAt, (int32_t)hundredths);

	// THE GAME'S CHECK: these very bytes, read by the game's own reader
	StarSystem::System read = {};
	StarSystem::Reading const reading = StarSystem::Read(changed.data() + kStarRecordHeading, (int)(changed.size() - kStarRecordHeading), &read);

	if (!reading.read)
	{
		*why = std::string("the game would refuse it: ") + (reading.why ? reading.why : "");
		return false;
	}

	*record = changed;
	*after = read;
	return true;
}

std::string host::StarStart_HourWords(int64_t hundredths)
{
	char words[48];
	// a start under 0 is said with its minus, to say why it is refused; its size taken unsigned, so even the lowest 64-bit number has one
	uint64_t const size = (hundredths < 0) ? 0 - (uint64_t)hundredths : (uint64_t)hundredths;

	_snprintf_s(words, sizeof(words), _TRUNCATE, "%s%llu.%02llu", hundredths < 0 ? "-" : "", (unsigned long long)(size / 100), (unsigned long long)(size % 100));
	return words;
}
