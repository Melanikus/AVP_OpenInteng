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

bool host::StarPace_Put(std::vector<char> *record, int pace, StarSystem::System *after, std::string *why)
{
	if (pace < StarSystem::kFewestPace || pace > StarSystem::kMostPace)
	{
		*why = "a pace of " + std::to_string((long long)pace) + " real milliseconds a system hour is past what the game reads (10 to 3600000)";
		return false;
	}

	if (!record || record->size() < kStarRecordHeading + (size_t)StarSystem::kPaceAt + 4)
	{
		*why = "the star system's record is too short to hold a pace";
		return false;
	}

	// the copy that is changed and read: the record as it is, with the pace put in at the game's own place
	std::vector<char> changed = *record;
	unsigned char *const body = reinterpret_cast<unsigned char *>(changed.data() + kStarRecordHeading);

	StarSystem::PutNumber(body, StarSystem::kPaceAt, (int32_t)pace);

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

namespace
{
	long long const kRealHourHundredths = 360000000LL;   // a real hour's milliseconds times 100: a pace's speed, in hundredths of real time
}

std::string host::StarPace_Shown(int pace)
{
	if (pace <= 0)
	{
		return "0";
	}

	long long const hundredths = (kRealHourHundredths + pace / 2) / pace;
	std::string shown = std::to_string(hundredths / 100);
	long long const part = hundredths % 100;

	if (part != 0)
	{
		shown += (part < 10 ? ".0" : ".") + std::to_string(part);
		shown = (shown.back() == '0') ? shown.substr(0, shown.size() - 1) : shown;
	}

	return shown;
}

std::string host::StarPace_Words(int pace)
{
	return (pace == StarSystem::kMostPace) ? std::string("real time, 1 second a second") : StarPace_Shown(pace) + " times real time";
}

bool host::StarPace_Read(std::string const &text, int *pace)
{
	if (text.empty() || text.size() > 9 || text[0] == '.')
	{
		return false;
	}

	long long whole = 0, part = 0;
	int decimals = -1;   // -1: no point yet

	for (char c : text)
	{
		if (c == '.' && decimals < 0)
		{
			decimals = 0;
		}
		else if (c >= '0' && c <= '9' && decimals < 0)
		{
			whole = whole * 10 + (c - '0');
		}
		else if (c >= '0' && c <= '9' && decimals < 2)
		{
			part = part * 10 + (c - '0');
			decimals++;
		}
		else
		{
			return false;
		}
	}

	if (decimals == 0)
	{
		return false;   // "60.": a digit after the point too
	}

	long long const hundredths = whole * 100 + (decimals == 1 ? part * 10 : part);

	if (hundredths < 100 || hundredths > kRealHourHundredths / StarSystem::kFewestPace)
	{
		return false;
	}

	long long const made = (kRealHourHundredths + hundredths / 2) / hundredths;

	if (made < StarSystem::kFewestPace || made > StarSystem::kMostPace)
	{
		return false;
	}

	*pace = (int)made;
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
