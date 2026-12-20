// star_home.h (written 2026-12-08 for the AvP port): Sky Map's HOME, the body of the level's star system the map stands
// on and where on it, read and written in the level's own star system record (AVPXSYST, avpx avpx/game/weather-water/star_system.h). The ask of 2026-12-08:
// "where are... WE? the goal is we're in a planet like any other right, we're not the center of the system, we orbit the stars we have a 'set
// home' we choose which side of the planet we're looking from and we see the rest of the system".
//
// THE ONE RECORD: the record changed is the one the game takes, the first AVPXSYST that the game's own reader (StarSystem::Read) accepts, found
// by the same function the orbit view reads it with (star_orbit_sums.h StarOrbit_TakeRecord). Only its three home numbers change, in place, at
// the game's own places in it (kStandsOnAt, kLatitudeAt, kLongitudeAt, put by StarSystem::PutNumber); every other record of the level's AvPx
// block, and every other byte of this one, stays as it was.
//
// THE GAME'S CHECK, NEVER A COPY: the changed bytes, the very bytes that will be written, are read again by StarSystem::Read before anything is
// written. If the game would refuse them (a star, a body that doesn't spin, a number past its range: star_system.h Read), nothing is written and
// the game's own words say why.
//
// WHERE IT GOES: into the level the editor holds (avpx_data.h AvpxData_Write, through the game's loader, OpenLevelFile::ReplaceLevel), as the sun
// window's and the rain's writes go; the file on disk changes at the next save (Sky Map's Mode > Exit asks). There is no undo: the words say what the home was, so it
// can be set back. Then the game's sky is given the new system at once (sun_light.h SunLight_SetSystem), at the same moment of its clock.

#pragma once

#include <stdint.h>

#include <string>

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	// The open level's home as the game takes it: read (false when the level has no star system the game reads; why says so), the body the map
	// stands on (its number in the system), the system's body count, and where on it in hundredths of a degree
	struct StarHome
	{
		bool read = false;
		int standsOn = -1;
		int count = 0;
		int32_t latitude = 0;    // -9000 (its south pole) to 9000 (its north pole)
		int32_t longitude = 0;   // 0 to 35999
		std::string standsOnName;
		std::string homeShip;    // the name of the ship the map stands on (a ship as the home: avpx ship_record.h layout 2), "" when it stands on a body
		std::string why;
	};

	StarHome StarHome_Get(OpenLevelFile *open);

	// The home set to standsOn, latitude, longitude (hundredths of a degree): true when written (THE ONE RECORD, THE GAME'S CHECK and WHERE IT
	// GOES, above). *words: the status line's, either way: what was written and what the home was, or why nothing was
	bool StarHome_Set(OpenLevelFile *open, int standsOn, int32_t latitude, int32_t longitude, std::string *words);

	// A SHIP AS THE HOME (asked for 2026-12-14: "when on ship we show the compass ribbon but no ground so you can look down"). The level's ship
	// number ship (its place among the ships the game's reader takes, the order Sky Map counts them in) becomes the home: its record is marked as the
	// home (avpx ship_record.h kHomeAt) and every other ship's mark is taken off, in one write. The star system's own home (its body, latitude and
	// longitude) stays as it is, the planet stock AvP and an older AvPx stand on. Refused, in words, when there is no such ship, or when the game
	// would leave it out (its orbit doesn't fit the star system). There is no undo of this: a Set home on a body takes the mark off again
	bool StarHome_SetShip(OpenLevelFile *open, int ship, std::string *words);

	// StarHome_SetShip's checks alone, nothing written: true when it would set that ship as the home now; else false, and *words the words it would say
	bool StarHome_CheckShip(OpenLevelFile *open, int ship, std::string *words);

	// StarHome_Set's checks alone, nothing written: true when it would set that home now; else false, and *words the very words it would say.
	// Sky Map's right-click pop-up asks it whether its Set home row is on (added 2026-12-14)
	bool StarHome_Check(OpenLevelFile *open, int standsOn, int32_t latitude, int32_t longitude, std::string *words);

	// Degrees as typed (hostile: what a person typed), into hundredths: an optional minus, up to 5 whole digits, and up to 2 decimals after a point
	// or a comma, nothing else (no spaces, no exponent). Whether the game takes the value (its ranges) is its own reader's to say, at StarHome_Set
	bool StarHome_ReadDegrees(std::string const &text, int32_t *hundredths);

	// Hundredths of a degree as words: "-12.5", "0", "359.99"
	std::string StarHome_DegreesWords(int32_t hundredths);

	// THE LEVEL'S CLOCK START (added 2026-12-12: Sky > Start the level's clock here; star_start.h says why). The system's start, the clock as a new
	// game starts, set to hundredths (of a system hour), in THE ONE RECORD, by THE GAME'S CHECK, and WHERE IT GOES, as the home (above): only
	// the start changes, it is refused in words past the reader's range (star_start.h StarStart_Put), and the game's clock stays where it was.
	// True when written; *words: the status line's, either way: the new start and the old one (Sky Map has no undo, so it can be set back), or
	// why nothing was
	bool StarClock_SetStart(OpenLevelFile *open, int64_t hundredths, std::string *words);

	// THE SYSTEM'S PACE (Sky > Pace of the system..., added 2026-12-14): real milliseconds a system hour, set in THE ONE RECORD (the one the game
	// takes) by THE GAME'S CHECK (star_start.h StarPace_Put), as the clock's start is. The game's clock keeps its system hour: its steps are made
	// again at the new pace. *pace: the record's pace now (false: no record, *words why). True when written; *words, either way: the new pace and
	// the old one, or why nothing was
	bool StarPace_Get(OpenLevelFile *open, int *pace, std::string *words);
	bool StarPace_Set(OpenLevelFile *open, int pace, std::string *words);

	// THE STAR SYSTEM UPDATED AS A LEVEL IS OPENED (2026-12-08, asked that day: "We just update the chunks if possible/clear them if outdated"; the
	// editor's half of the game's own, avpx projload.cpp TakeSystem and FoldTheLevelsHole). The level's AVPXSYST records are taken as the game takes
	// them: one of an older layout is updated (avpx star_system.h StarSystem::Update) and judged by the reader; one that can't be updated, or that the
	// reader refuses once updated, is CLEARED (taken out of the level). On a map with a system whose own sun record (AVPXSUNS) makes it a black hole,
	// the hole is folded into the system (StarSystem::FoldTheHole: the sun body of kind kBlackHole with the gas's colour the sun record gives it, then
	// the sun record's star the default, its hole fields kept); a system that can't be folded is cleared. All of it in the level the editor holds
	// (written at the next File > Save); nothing when there is nothing to do. Gives back the status line's words, "" for nothing done
	std::string StarRecords_UpdateAtOpen(OpenLevelFile *open);
}
