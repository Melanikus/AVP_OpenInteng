// star_start.h: THE LEVEL'S CLOCK START put in a star system record, alone (no level, no game state), so a test can check it. Written 2026-12-12 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY (asked 2026-12-12: "We want to be able to set the start time of the system... obviously"): a star system's record (AVPXSYST, avpx
// avpx/game/weather-water/star_system.h) says where its clock stands as a new game starts (kStartAt, in hundredths of a system hour). Sky Map's clock could be played
// to any hour, but nothing wrote that hour into the record: Sky > Start the level's clock here does (star_home.h StarClock_SetStart puts it in the
// level; this file puts it in the record's bytes).
//
// THE GAME'S CHECK, NEVER A COPY: the start is put in the record's own bytes, at the game's own place (StarSystem::PutNumber at kStartAt), and those
// very bytes are read again by the game's own reader (StarSystem::Read). A start the reader can't take (under 0, or past kMostHundredths, about
// 2,300 years: Tao 3, the clock may have been played further than a record may say) is refused before anything is put in, and then the bytes are
// exactly as they were.

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "star_system.h"

namespace host
{
	// The AVPXSYST record's heading (its name and its length), before the body the game's reader reads
	size_t const kStarRecordHeading = 12;

	// The start (hundredths of a system hour) put in record (a whole AVPXSYST record: its heading, then its body), read back by the game's reader
	// into *after. True when the reader took it. False, with the record's bytes as they were and *why in words: a start past the reader's range, a
	// record too short to hold a start, or the reader refusing the record so changed
	bool StarStart_Put(std::vector<char> *record, int64_t hundredths, StarSystem::System *after, std::string *why);

	// Hundredths of a system hour as the status line says the clock: "114.91" (whole hours, then always two figures)
	std::string StarStart_HourWords(int64_t hundredths);

	// THE SYSTEM'S PACE (added 2026-12-14, Sky > Pace of the system...): how fast the whole system's clock runs. The record keeps it as real
	// milliseconds a system hour (kPaceAt; the reader takes 10 to 3,600,000, which is real time); a person reads it as times real time: 3,600,000
	// is 1 (one second a second), 60,000 is 60. Put as the start is, by the game's check: in the record's own bytes, read back by the game's reader
	bool StarPace_Put(std::vector<char> *record, int pace, StarSystem::System *after, std::string *why);

	// The pace as times real time, to the nearest hundredth, its decimals only where it has them: "1", "60", "52941.18"
	std::string StarPace_Shown(int pace);

	// The pace in words: "real time, 1 second a second" (3,600,000 exactly) or "60 times real time"
	std::string StarPace_Words(int pace);

	// THE PACE TYPED (Tao 3, a mapper's typing), as times real time: digits, then at most 2 decimals after a point, 1 to 360,000; anything else is
	// false. *pace: the real milliseconds a system hour nearest to it, always in the reader's 10 to 3,600,000
	bool StarPace_Read(std::string const &text, int *pace);
}
