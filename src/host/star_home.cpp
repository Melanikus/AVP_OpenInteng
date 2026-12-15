// star_home.cpp: see star_home.h. Written 2026-12-08 for the AvP port.

#include "star_home.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_data.h"
#include "avpx_sun.h"          // the level's own sun record, read and written by the game's sun_settings.h
#include "level_sky.h"         // LevelSky::PlanFor: the colour the game gives a sun record's BLACK HOLE (its gas's)
#include "star_orbit_sums.h"   // StarOrbit_TakeRecord: the record the game takes (and the orbit view reads)
#include "star_start.h"        // StarStart_Put: the clock's start put in the record, read back by the game's reader
#include "star_system.h"
#include "ship_record.h"       // a ship as the home (layout 2's home mark)

// avpx's sun_light.cpp (declared in its sun_light.h, which needs Direct3D's headers first): the system put on the game's sky, and its one clock
void SunLight_SetSystem(const StarSystem::System *system);
int64_t SunLight_SystemClockNow();
void SunLight_SystemClockSet(int64_t clock);
void SunLight_SystemClockHold(bool held);
bool SunLight_SystemClockHeld();
// and AvPx's ships read again from the records the editor holds (avpx avp/avpx_data.h): not the sun, the system or the clock
void AvPxData_ReadShipsAgain(char const *data, int bytes);

namespace
{
	size_t const kRecordHeading = 12;   // every record starts with its name and length; the body after it is the reader's

	// Words for the status line: a double quote in them would end the harness's quoted status field, so each is said as a single one (the game's
	// own reasons quote names: "PULSAR" is the system's sun; and a body's name is the record's, hostile)
	std::string StatusSafe(std::string words)
	{
		for (char &c : words)
		{
			c = (c == '"') ? '\'' : c;
		}

		return words;
	}

	std::string NameOf(StarSystem::System const &system, int body)
	{
		if (body < 0 || body >= system.count || body >= StarSystem::kMostBodies)
		{
			return "body " + std::to_string((long long)body);
		}

		char const *const name = system.bodies[body].name;

		return StatusSafe(std::string(name, strnlen(name, sizeof(system.bodies[body].name))));   // for the status line's words only
	}

	// A LEVEL'S SHIPS as the game keeps them: each AVPXSHIP record its reader takes, kMostShips at most, with its place among the block's records
	struct ShipAt
	{
		size_t record = 0;
		ShipRecord::Ship ship = {};
	};

	std::vector<ShipAt> ShipsOf(std::vector<host::AvpxRecord> const &records)
	{
		std::vector<ShipAt> ships;

		for (size_t i = 0; i < records.size() && (int)ships.size() < ShipRecord::kMostShips; i++)
		{
			ShipAt one;

			if (records[i].kind == ShipRecord::kRecordName && records[i].bytes.size() > kRecordHeading &&
				ShipRecord::Read(records[i].bytes.data() + kRecordHeading, (int)(records[i].bytes.size() - kRecordHeading), &one.ship).read)
			{
				one.record = i;
				ships.push_back(std::move(one));
			}
		}

		return ships;
	}

	// The game's ships read again from these records (a home mark changed): their bytes joined in the file's order, as the water's read again is handed them
	void GiveTheGameItsShipsAgain(std::vector<host::AvpxRecord> const &records)
	{
		std::vector<char> joined;

		for (host::AvpxRecord const &record : records)
		{
			joined.insert(joined.end(), record.bytes.begin(), record.bytes.end());
		}

		if (joined.size() <= (size_t)INT_MAX)
		{
			AvPxData_ReadShipsAgain(joined.empty() ? nullptr : joined.data(), (int)joined.size());
		}
	}

	std::string ShipName(ShipRecord::Ship const &ship)
	{
		return StatusSafe(std::string(ship.name, strnlen(ship.name, sizeof(ship.name))));
	}

	// The ship record at place i written again from this ship (the game's reader reads it back before it is kept); false when it doesn't read
	bool PutShip(std::vector<host::AvpxRecord> *records, size_t i, ShipRecord::Ship const &ship)
	{
		std::vector<unsigned char> body;
		ShipRecord::Ship back = {};

		if (!ShipRecord::Write(ship, &body) || !ShipRecord::Read(body.data(), (int)body.size(), &back).read)
		{
			return false;
		}

		(*records)[i] = host::AvpxData_Record(ShipRecord::kRecordName, std::vector<char>(body.begin(), body.end()));
		return true;
	}

	// Every ship's home mark taken off (the home is a body again): *name the one that had it ("" for none). False when a record won't write again
	bool TakeOffShipHomes(std::vector<host::AvpxRecord> *records, std::string *name)
	{
		name->clear();

		for (ShipAt const &one : ShipsOf(*records))
		{
			if (one.ship.home == 1)
			{
				ShipRecord::Ship off = one.ship;

				off.home = 0;

				if (!PutShip(records, one.record, off))
				{
					return false;
				}

				*name = name->empty() ? ShipName(one.ship) : *name;
			}
		}

		return true;
	}

	// The level's AvPx block and the record the game takes in it (its place in the block's records); false with *why when there is none
	bool TheRecord(OpenLevelFile *open, host::AvpxBlock *block, size_t *at, StarSystem::System *system, std::string *why)
	{
		if (!open || host::AvpxData_Read(open, block) != host::AvpxDataResult::Done || block->damaged)
		{
			*why = "the level's AvPx data can't be read";
			return false;
		}

		bool has = false;
		StarSystem::Reading const reading = host::StarOrbit_TakeRecord(block->records, system, &has, at);

		if (!has)
		{
			*why = "this level has no star system (no AVPXSYST record)";
			return false;
		}

		if (!reading.read || *at >= block->records.size())
		{
			*why = std::string("the level's star system isn't read: ") + (reading.why ? reading.why : "");
			return false;
		}

		return true;
	}
}

host::StarHome host::StarHome_Get(OpenLevelFile *open)
{
	StarHome home;
	AvpxBlock block;
	size_t at = 0;
	StarSystem::System system = {};

	if (!TheRecord(open, &block, &at, &system, &home.why))
	{
		return home;
	}

	home.read = true;
	home.standsOn = system.standsOn;
	home.count = system.count;
	home.latitude = system.latitude;
	home.longitude = system.longitude;
	home.standsOnName = NameOf(system, system.standsOn);

	// the first ship marked as the home, as the game takes it (ship_record.h HomeIndex)
	for (ShipAt const &one : ShipsOf(block.records))
	{
		if (one.ship.home == 1)
		{
			home.homeShip = ShipName(one.ship);
			break;
		}
	}

	return home;
}

namespace
{
	// THE HOME'S RECORDS, MADE AND CHECKED (StarHome_Set and StarHome_Check share them): the level's AvPx records with the three home numbers put in
	// the star system's own bytes, read by the game's own reader. True when the game would take them: *records the copy to write, *before the system
	// as it was, *after the new one as the game reads it. Else false, and *words why, in the words StarHome_Set says
	bool HomeRecords(OpenLevelFile *open, int standsOn, int32_t latitude, int32_t longitude, std::vector<host::AvpxRecord> *records, StarSystem::System *before,
		StarSystem::System *after, std::string *words, std::string *shipWas)
	{
		host::AvpxBlock block;
		size_t at = 0;
		std::string why;

		if (!TheRecord(open, &block, &at, before, &why))
		{
			*words = "Sky Map: the home isn't set: " + StatusSafe(why);
			return false;
		}

		// the copy that will be written: the block's records as they are, with the three home numbers put in the taken one's own bytes
		*records = block.records;
		std::vector<char> &bytes = (*records)[at].bytes;

		if (bytes.size() < kRecordHeading + (size_t)StarSystem::kLongitudeAt + 4)
		{
			*words = "Sky Map: the home isn't set: the star system's record is too short to hold a home";
			return false;
		}

		unsigned char *const body = reinterpret_cast<unsigned char *>(bytes.data() + kRecordHeading);

		StarSystem::PutNumber(body, StarSystem::kStandsOnAt, (int32_t)standsOn);
		StarSystem::PutNumber(body, StarSystem::kLatitudeAt, latitude);
		StarSystem::PutNumber(body, StarSystem::kLongitudeAt, longitude);

		// THE GAME'S CHECK: these very bytes, read by the game's own reader; it refuses a body that isn't in the system (star_system.h Read, "the map
		// stands on a body it doesn't have"), a star, one that doesn't spin, and a latitude or longitude past its range, each with its own words
		*after = {};
		StarSystem::Reading const reading = StarSystem::Read(bytes.data() + kRecordHeading, (int)(bytes.size() - kRecordHeading), after);

		if (!reading.read)
		{
			*words = "Sky Map: the home isn't set: the game would refuse it: " + StatusSafe(reading.why ? reading.why : "");
			return false;
		}

		// a body is the home: no ship is (its mark is taken off, in this same write)
		std::string wasShip;

		if (!TakeOffShipHomes(records, &wasShip))
		{
			*words = "Sky Map: the home isn't set: a ship's record won't write again";
			return false;
		}

		if (!wasShip.empty())
		{
			*shipWas = wasShip;
		}

		return true;
	}

	// THE SHIP AS THE HOME, MADE AND CHECKED (StarHome_SetShip and StarHome_CheckShip share it): the level's records with that ship marked as the
	// home and every other one's mark off, each read by the game's reader, and the ship held to the star system as the game holds it (projload.cpp
	// CheckTheShips: its parent is a body of the system by that name, and its orbit clears it). *system the star system as it is, *wasShip the ship
	// that was the home ("" for none), *name the new one's name. Else false, and *words why
	bool ShipHomeRecords(OpenLevelFile *open, int ship, std::vector<host::AvpxRecord> *records, StarSystem::System *system, std::string *wasShip,
		std::string *name, std::string *words)
	{
		host::AvpxBlock block;
		size_t at = 0;
		std::string why;

		if (!TheRecord(open, &block, &at, system, &why))
		{
			*words = "Sky Map: the home isn't set: " + StatusSafe(why);
			return false;
		}

		std::vector<ShipAt> const ships = ShipsOf(block.records);

		if (ship < 0 || (size_t)ship >= ships.size())
		{
			*words = "Sky Map: select a ship first (click its icon on the orbits), then Set home";
			return false;
		}

		ShipRecord::Ship const &chosen = ships[(size_t)ship].ship;

		*name = ShipName(chosen);

		if (chosen.parent >= system->count || !system->bodies[chosen.parent].used || strncmp(system->bodies[chosen.parent].name, chosen.parentName, StarSystem::kNameBytes) != 0)
		{
			*words = "Sky Map: the home isn't set: the game would leave " + *name + " out: the body it goes round isn't in the star system";
			return false;
		}

		if ((double)chosen.closestKm <= (double)system->bodies[chosen.parent].sizeKm / 2.0 + ShipRecord::RadiusMm(chosen) / 1000000.0)
		{
			*words = "Sky Map: the home isn't set: the game would leave " + *name + " out: its orbit doesn't clear the body it goes round";
			return false;
		}

		*records = block.records;
		wasShip->clear();

		for (size_t i = 0; i < ships.size(); i++)
		{
			ShipRecord::Ship changed = ships[i].ship;
			int const mark = ((int)i == ship) ? 1 : 0;

			if (changed.home == 1 && (int)i != ship && wasShip->empty())
			{
				*wasShip = ShipName(changed);
			}

			// the chosen one is written again whatever it was (a layout 1 record becomes layout 2 with its mark); the others only when they carried one
			if (changed.home == mark && (int)i != ship)
			{
				continue;
			}

			changed.home = mark;

			if (!PutShip(records, ships[i].record, changed))
			{
				*words = "Sky Map: the home isn't set: " + ShipName(ships[i].ship) + "'s record won't write again";
				return false;
			}
		}

		return true;
	}
}

bool host::StarHome_Check(OpenLevelFile *open, int standsOn, int32_t latitude, int32_t longitude, std::string *words)
{
	std::vector<AvpxRecord> records;
	StarSystem::System before = {}, after = {};
	std::string shipWas;

	return HomeRecords(open, standsOn, latitude, longitude, &records, &before, &after, words, &shipWas);
}

bool host::StarHome_CheckShip(OpenLevelFile *open, int ship, std::string *words)
{
	std::vector<AvpxRecord> records;
	StarSystem::System system = {};
	std::string wasShip, name;

	return ShipHomeRecords(open, ship, &records, &system, &wasShip, &name, words);
}

bool host::StarHome_SetShip(OpenLevelFile *open, int ship, std::string *words)
{
	std::vector<AvpxRecord> records;
	StarSystem::System system = {};
	std::string wasShip, name, why;

	if (!ShipHomeRecords(open, ship, &records, &system, &wasShip, &name, words))
	{
		return false;
	}

	// the home as it was, for the words
	StarHome const was = StarHome_Get(open);

	// the game's clock as it is now, read BEFORE the write: the level swapped in may put its system on again, which starts the clock again
	int64_t const clock = SunLight_SystemClockNow();
	bool const held = SunLight_SystemClockHeld();

	if (AvpxData_Write(open, records, &why) != AvpxDataResult::Done)
	{
		*words = "Sky Map: the home isn't set: the level wasn't changed: " + StatusSafe(why);
		return false;
	}

	// the game's ships again, with the home mark on the chosen one, then its sky from the ship at once, at the moment of its one clock
	GiveTheGameItsShipsAgain(records);
	SunLight_SetSystem(&system);
	SunLight_SystemClockSet(clock);
	SunLight_SystemClockHold(held);

	*words = "Sky Map: home set: the ship " + name + " (it was " + (was.homeShip.empty() ? NameOf(system, system.standsOn) + ", latitude " + StarHome_DegreesWords(system.latitude) +
		", longitude " + StarHome_DegreesWords(system.longitude) : "the ship " + was.homeShip) + "); save with Mode > Exit, Yes";
	return true;
}

bool host::StarHome_Set(OpenLevelFile *open, int standsOn, int32_t latitude, int32_t longitude, std::string *words)
{
	std::vector<AvpxRecord> records;
	StarSystem::System before = {}, after = {};
	std::string why, shipWas;

	if (!HomeRecords(open, standsOn, latitude, longitude, &records, &before, &after, words, &shipWas))
	{
		return false;
	}

	// the game's clock as it is now, read BEFORE the write: the level swapped in may put its system on again, which starts the clock again
	int64_t const clock = SunLight_SystemClockNow();
	bool const held = SunLight_SystemClockHeld();

	if (AvpxData_Write(open, records, &why) != AvpxDataResult::Done)
	{
		*words = "Sky Map: the home isn't set: the level wasn't changed: " + StatusSafe(why);
		return false;
	}

	// the game's ships again (a ship's home mark may have come off)
	GiveTheGameItsShipsAgain(records);

	// the game's sky from the new home at once, at the moment of its one clock read before the write (a system put on starts its clock again)
	SunLight_SetSystem(&after);
	SunLight_SystemClockSet(clock);
	SunLight_SystemClockHold(held);

	*words = "Sky Map: home set: " + NameOf(after, after.standsOn) + ", latitude " + StarHome_DegreesWords(after.latitude) + ", longitude " +
		StarHome_DegreesWords(after.longitude) + " (it was " + (shipWas.empty() ? NameOf(before, before.standsOn) + ", " + StarHome_DegreesWords(before.latitude) + ", " +
		StarHome_DegreesWords(before.longitude) : "the ship " + shipWas) + "); save with Mode > Exit, Yes";
	return true;
}

bool host::StarClock_SetStart(OpenLevelFile *open, int64_t hundredths, std::string *words)
{
	AvpxBlock block;
	size_t at = 0;
	StarSystem::System before = {};
	std::string why;

	if (!TheRecord(open, &block, &at, &before, &why))
	{
		*words = "Sky Map: the clock's start isn't set: " + StatusSafe(why);
		return false;
	}

	// the copy that will be written: the block's records as they are, with the start put in the taken one's own bytes and read back by the game
	std::vector<AvpxRecord> records = block.records;
	StarSystem::System after = {};

	if (!StarStart_Put(&records[at].bytes, hundredths, &after, &why))
	{
		*words = "Sky Map: the clock's start isn't set: " + StatusSafe(why);
		return false;
	}

	// the game's clock as it is now, read BEFORE the write (as the home's: the level swapped in may put its system on again)
	int64_t const clock = SunLight_SystemClockNow();
	bool const held = SunLight_SystemClockHeld();

	if (AvpxData_Write(open, records, &why) != AvpxDataResult::Done)
	{
		*words = "Sky Map: the clock's start isn't set: the level wasn't changed: " + StatusSafe(why);
		return false;
	}

	SunLight_SetSystem(&after);
	SunLight_SystemClockSet(clock);
	SunLight_SystemClockHold(held);

	*words = "Sky Map: the level's clock starts at system hour " + StarStart_HourWords(after.start) + " (it started at " + StarStart_HourWords(before.start) +
		"); Home goes there; save with Mode > Exit, Yes";
	return true;
}

bool host::StarPace_Get(OpenLevelFile *open, int *pace, std::string *words)
{
	AvpxBlock block;
	size_t at = 0;
	StarSystem::System now = {};
	std::string why;

	if (!TheRecord(open, &block, &at, &now, &why))
	{
		*words = "Sky Map: no pace: " + StatusSafe(why);
		return false;
	}

	*pace = now.pace;
	return true;
}

bool host::StarPace_Set(OpenLevelFile *open, int pace, std::string *words)
{
	AvpxBlock block;
	size_t at = 0;
	StarSystem::System before = {};
	std::string why;

	if (!TheRecord(open, &block, &at, &before, &why))
	{
		*words = "Sky Map: the pace isn't set: " + StatusSafe(why);
		return false;
	}

	std::vector<AvpxRecord> records = block.records;
	StarSystem::System after = {};

	if (!StarPace_Put(&records[at].bytes, pace, &after, &why))
	{
		*words = "Sky Map: the pace isn't set: " + StatusSafe(why);
		return false;
	}

	// the game's clock as it is now, read BEFORE the write, then made again at the new pace so it stays at the same system hour: its whole
	// hundredths (at most the reader's kMostHundredths, so times any pace stays under 2^53) and the part of one left
	int64_t const clock = SunLight_SystemClockNow();
	bool const held = SunLight_SystemClockHeld();
	int64_t const oldPace = (before.pace > 0) ? before.pace : 1;
	int64_t hundredths = (clock > 0) ? clock / oldPace : 0;
	int64_t const left = (clock > 0) ? clock % oldPace : 0;

	hundredths = (hundredths > (int64_t)StarSystem::kMostHundredths) ? (int64_t)StarSystem::kMostHundredths : hundredths;

	if (AvpxData_Write(open, records, &why) != AvpxDataResult::Done)
	{
		*words = "Sky Map: the pace isn't set: the level wasn't changed: " + StatusSafe(why);
		return false;
	}

	SunLight_SetSystem(&after);
	SunLight_SystemClockSet(hundredths * (int64_t)after.pace + left * (int64_t)after.pace / oldPace);
	SunLight_SystemClockHold(held);

	*words = "Sky Map: the system's pace is " + StarPace_Words(after.pace) + " (it was " + StarPace_Words(before.pace) + "); save with Mode > Exit, Yes";
	return true;
}

std::string host::StarRecords_UpdateAtOpen(OpenLevelFile *open)
{
	AvpxBlock block;

	if (!open || AvpxData_Read(open, &block) != AvpxDataResult::Done || block.damaged)
	{
		return std::string();
	}

	std::vector<AvpxRecord> records;
	std::string updated, cleared;
	int taken = -1;                 // the system the game takes, in records
	StarSystem::System system = {};

	for (AvpxRecord const &record : block.records)
	{
		if (record.kind != StarSystem::kRecordName || record.bytes.size() < kRecordHeading || record.bytes.size() - kRecordHeading > 1000000u || taken >= 0)
		{
			records.push_back(record);   // not a star system, or one after the one taken (the game leaves it out): as it is
			continue;
		}

		unsigned char const *const old = reinterpret_cast<unsigned char const *>(record.bytes.data() + kRecordHeading);
		int const oldBytes = (int)(record.bytes.size() - kRecordHeading);
		uint32_t const version = oldBytes >= 4 ? (uint32_t)StarSystem::NumberAt(old, 0) : 0u;

		if ((version >> 16) != 0 || (version & 0xFFFFu) >= (uint32_t)StarSystem::kLayout)
		{
			// the current layout (or a later game's, which the game judges): as it is, and the one taken if the reader takes it
			StarSystem::System read = {};

			if (StarSystem::Read(old, oldBytes, &read).read)
			{
				taken = (int)records.size();
				system = read;
			}

			records.push_back(record);
			continue;
		}

		// AN OLDER LAYOUT: updated and judged, or cleared
		std::vector<unsigned char> made((size_t)StarSystem::BytesFor(StarSystem::kMostBodies));
		StarSystem::Updating const updating = StarSystem::Update(old, oldBytes, made.data(), (int)made.size());
		StarSystem::System read = {};
		StarSystem::Reading const reading = updating.done ? StarSystem::Read(made.data(), updating.bytes, &read) : StarSystem::Reading{ false, updating.why, 0 };

		if (!reading.read)
		{
			cleared = StatusSafe(reading.why ? reading.why : "");
			continue;   // taken out of the level
		}

		taken = (int)records.size();
		system = read;
		updated = "from layout " + std::to_string((long long)updating.fromLayout);
		records.push_back(AvpxData_Record(StarSystem::kRecordName, std::vector<char>(made.begin(), made.begin() + updating.bytes)));
	}

	// THE LEVEL'S OWN BLACK HOLE, folded into the system it has
	SunRead sun;
	bool foldSun = false;
	SunSettings::Settings sunAfter = {};

	if (taken >= 0 && Sun_Read(open, &sun) == SunResult::Done && sun.has && sun.settings.star == SunSettings::kBlackHole)
	{
		StarSystem::System folded = system;
		std::string why = StarSystem::FoldTheHole(&folded);
		LevelSky::Plan const gas = LevelSky::PlanFor(sun.settings, std::vector<std::string>(), SunSums::HumanSun(), 0.0f, false);
		int const hole = StarSystem::SunOf(folded);
		std::vector<unsigned char> made((size_t)StarSystem::BytesFor(StarSystem::kMostBodies));
		StarSystem::System checked = {};

		if (why.empty() && gas.starSet && hole >= 0)
		{
			folded.bodies[hole].red = gas.red;
			folded.bodies[hole].green = gas.green;
			folded.bodies[hole].blue = gas.blue;
		}

		int const wrote = why.empty() ? StarSystem::Write(folded, made.data(), (int)made.size()) : 0;
		StarSystem::Reading const reading = (wrote > 0) ? StarSystem::Read(made.data(), wrote, &checked) : StarSystem::Reading{ false, "", 0 };

		why = why.empty() && !reading.read ? std::string(reading.why ? reading.why : "") : why;

		if (!why.empty())
		{
			cleared = "its sun record's black hole can't be its sun: " + StatusSafe(why);
			records.erase(records.begin() + taken);
			taken = -1;
		}
		else
		{
			records[(size_t)taken] = AvpxData_Record(StarSystem::kRecordName, std::vector<char>(made.begin(), made.begin() + wrote));
			sunAfter = sun.settings;
			sunAfter.star = SunSettings::kOurSun;
			foldSun = true;
			updated += std::string(updated.empty() ? "" : ", ") + "its sun record's black hole now its sun body";
		}
	}

	if (updated.empty() && cleared.empty())
	{
		return std::string();
	}

	std::string why;

	if (AvpxData_Write(open, records, &why) != AvpxDataResult::Done)
	{
		return "Star system: the level couldn't be changed to bring it up to date: " + StatusSafe(why);
	}

	if (foldSun && Sun_Write(open, sunAfter, &why) != SunResult::Done)
	{
		return "Star system updated, but the sun record's black hole couldn't be put away: " + StatusSafe(why);
	}

	std::string words;

	if (!updated.empty())
	{
		words = "Star system updated to the current layout (" + updated + "); File > Save keeps it";
	}

	if (!cleared.empty())
	{
		words += std::string(words.empty() ? "" : " - ") + "Star system cleared, it couldn't be brought up to date: " + cleared + "; File > Save keeps the map without it";
	}

	return words;
}

bool host::StarHome_ReadDegrees(std::string const &text, int32_t *hundredths)
{
	size_t i = 0;
	bool const minus = !text.empty() && text[0] == '-';
	int32_t whole = 0, part = 0;
	int wholeDigits = 0, partDigits = 0;

	i = minus ? 1 : 0;

	for (; i < text.size() && text[i] >= '0' && text[i] <= '9'; i++)
	{
		if (++wholeDigits > 5)
		{
			return false;
		}

		whole = whole * 10 + (text[i] - '0');
	}

	if (i < text.size() && (text[i] == '.' || text[i] == ','))   // a point or a comma: the editor's machines write both (pt-BR "12,5")
	{
		for (i++; i < text.size() && text[i] >= '0' && text[i] <= '9'; i++)
		{
			if (++partDigits > 2)
			{
				return false;
			}

			part = part * 10 + (text[i] - '0');
		}
	}

	if (i != text.size() || wholeDigits == 0)
	{
		return false;
	}

	part = (partDigits == 1) ? part * 10 : part;   // "12.5" is 12.50

	int32_t const value = whole * 100 + part;   // at most 99999.99, so 9,999,999: inside 32 bits

	*hundredths = minus ? -value : value;
	return true;
}

std::string host::StarHome_DegreesWords(int32_t hundredths)
{
	int64_t const size = hundredths < 0 ? -(int64_t)hundredths : (int64_t)hundredths;
	int64_t const part = size % 100;
	std::string words = (hundredths < 0 ? "-" : "") + std::to_string((long long)(size / 100));

	if (part != 0)
	{
		words += "." + std::string(part < 10 ? "0" : "") + std::to_string((long long)(part % 10 == 0 ? part / 10 : part));
	}

	return words;
}
