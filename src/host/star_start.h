// star_start.h: THE LEVEL'S CLOCK START put in a star system record, alone (no level, no game state), so a test can check it. Written 2026-12-12 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY (asked 2026-12-12: "We want to be able to set the start time of the system... obviously"): a star system's record (AVPXSYST, avpx
// 3dc/star_system.h) says where its clock stands as a new game starts (kStartAt, in hundredths of a system hour). Sky Map's clock could be played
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
}
