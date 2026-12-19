// THE STAR SYSTEM BROUGHT UP TO DATE AS A LEVEL OPENS, WRITTEN ONLY AT THE NEXT SAVE (star_home.h StarRecords_UpdateAtOpen; layout 4 then 5, 2026-12-14,
// added a body's tidal lock). A level whose star system record is layout 3 is opened and updated as the editor opens one: the level the editor
// holds now has the record in the newest layout (its locks 0, its fields as a body starts with one, every other number as it was), while the file on disk is byte for byte as it was until a
// save. Saved, the file holds the newest layout (5), and the game's own reader (avpx avpx/game/weather-water/star_system.h StarSystem::Read) reads it as the same system.
// Written 2026-12-14 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: host_star_records_open_test.exe <a stock level .rif> <a scratch folder>. The stock level is only read. Everything written goes in the
// scratch folder.

#include <windows.h>

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <iterator>
#include <new>
#include <string>
#include <vector>

#include "avpx_data.h"
#include "given_paths.h"   // the level and the scratch folder from the command line, made whole and checked
#include "level_file.h"
#include "star_home.h"
#include "star_system.h"
#include "FastFile.h"

using namespace host;

// Every block asked for with new is counted, and one of them, when a check says which, is refused with bad_alloc, as on a computer with no
// memory left (level_file_test refuses by size the same way). The blocks come from the process's own heap, and go back to it.
static long long blocksAsked = 0;
static long long blockRefused = 0;   // the count's number of the one block to refuse; 0: none

void * operator new(size_t bytes)
{
	if (++blocksAsked == blockRefused)
	{
		throw std::bad_alloc();
	}

	void * const block = HeapAlloc(GetProcessHeap(), 0, bytes ? bytes : 1);

	if (!block)
	{
		throw std::bad_alloc();
	}

	return block;
}

static void GiveBack(void * block) noexcept
{
	if (block)
	{
		HeapFree(GetProcessHeap(), 0, block);
	}
}

void * operator new[](size_t bytes) { return operator new(bytes); }
void operator delete(void * block) noexcept { GiveBack(block); }
void operator delete[](void * block) noexcept { GiveBack(block); }
void operator delete(void * block, size_t) noexcept { GiveBack(block); }
void operator delete[](void * block, size_t) noexcept { GiveBack(block); }

static int checksDone = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksDone++;

	if (!good)
	{
		checksFailed++;
	}
}

// ---- Stand-ins for the parts of the game the chunk code calls (as host_texture_import_test's)
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

FastFileHandle *FF_Find(const std::string &)
{
	return 0;
}

const std::string &FF_GetFastFileName(int32_t)
{
	static std::string const none;
	return none;
}

namespace Util
{
	void FtoBslash(std::string &text)
	{
		for (char &letter : text)
		{
			letter = letter == '/' ? '\\' : letter;
		}
	}
}

// ---- Stand-ins for the game's sky the editor hands a system to (star_home.cpp's other functions; none is called here)
void SunLight_SetSystem(const StarSystem::System *)
{
}

void SunLight_SetPulsarStandIn(bool, const char *, int)
{
}

int64_t SunLight_SystemClockNow()
{
	return 0;
}

void SunLight_SystemClockSet(int64_t)
{
}

bool SunLight_SystemClockHeld()
{
	return false;
}

void AvPxData_ReadShipsAgain(char const *, int)
{
}

void SunLight_SystemClockHold(bool)
{
}

static void Name(char *field, char const *name)
{
	memset(field, 0, StarSystem::kNameBytes);
	memcpy(field, name, strlen(name));
}

// A star standing at the middle and a planet going round it, the map on the planet
static StarSystem::System SmallSystem()
{
	StarSystem::System system;

	memset(&system, 0, sizeof(system));
	Name(system.name, "AN OLD SYSTEM");
	system.systemVersion = 1;
	system.count = 2;
	system.standsOn = 1;
	system.latitude = 1000;
	system.longitude = 4500;
	system.pace = 1000;

	StarSystem::Body &star = system.bodies[0];

	star.kind = StarSystem::kStar;
	Name(star.name, "THE SUN");
	star.parent = -1;
	star.sizeKm = 1392700;
	star.red = 255, star.green = 240, star.blue = 220;
	star.heat = StarSystem::kOurSunHeat;
	star.used = true;

	StarSystem::Body &planet = system.bodies[1];

	planet.kind = StarSystem::kPlanet;
	Name(planet.name, "THE HOME");
	planet.parent = -1;
	planet.sizeKm = 12742;
	planet.red = 80, planet.green = 120, planet.blue = 200;
	planet.closest = planet.farthest = 149598;
	planet.turn = planet.realTurn = 876600;
	planet.day = 2400;
	planet.axisTilt = 2344;
	planet.used = true;
	return system;
}

// The same record in layout 3: version 3 and 148-byte bodies, each body's first 148 bytes
static std::vector<char> AsLayout3(std::vector<char> const &bytes)
{
	unsigned char const *const at = reinterpret_cast<unsigned char const *>(bytes.data());
	int const header = StarSystem::NumberAt(at, StarSystem::kHeaderBytesAt);
	int const bodyBytes = StarSystem::NumberAt(at, StarSystem::kBodyBytesAt);
	int const count = StarSystem::NumberAt(at, StarSystem::kCountAt);
	std::vector<char> out(bytes.begin(), bytes.begin() + header);

	for (int which = 0; which < count; which++)
	{
		auto const from = bytes.begin() + header + which * bodyBytes;

		out.insert(out.end(), from, from + 148);
	}

	StarSystem::PutNumber(reinterpret_cast<unsigned char *>(out.data()), 0, 3);
	StarSystem::PutNumber(reinterpret_cast<unsigned char *>(out.data()), StarSystem::kBodyBytesAt, 148);
	return out;
}

static std::vector<char> FileBytes(std::string const &path)
{
	std::ifstream in(path, std::ios::binary);

	return std::vector<char>((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// The level's star system record's body (its 12-byte heading left off), empty for none
static std::vector<char> SystemRecord(OpenLevelFile &level)
{
	AvpxBlock block;

	if (AvpxData_Read(&level, &block) != AvpxDataResult::Done)
	{
		return std::vector<char>();
	}

	for (AvpxRecord const &record : block.records)
	{
		if (record.kind == StarSystem::kRecordName && record.bytes.size() > 12)
		{
			return std::vector<char>(record.bytes.begin() + 12, record.bytes.end());
		}
	}

	return std::vector<char>();
}

static int VersionOf(std::vector<char> const &record)
{
	return record.size() >= 4 ? StarSystem::NumberAt(reinterpret_cast<unsigned char const *>(record.data()), 0) : -1;
}

static bool SameNumbers(StarSystem::System const &a, StarSystem::System const &b)
{
	if (memcmp(a.name, b.name, StarSystem::kNameBytes) != 0 || a.count != b.count || a.standsOn != b.standsOn || a.latitude != b.latitude
		|| a.longitude != b.longitude || a.pace != b.pace)
	{
		return false;
	}

	for (int which = 0; which < a.count; which++)
	{
		StarSystem::Body const &x = a.bodies[which], &y = b.bodies[which];

		if (x.kind != y.kind || memcmp(x.name, y.name, StarSystem::kNameBytes) != 0 || x.closest != y.closest || x.turn != y.turn || x.day != y.day
			|| x.axisTilt != y.axisTilt || x.heat != y.heat || x.tidalLock != y.tidalLock)
		{
			return false;
		}
	}

	return true;
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);

	std::string levelPath, levelName, scratch;

	if (argc < 3 || !GivenFile(argv[1], ".rif", &levelPath, &levelName) || !GivenScratchFolder(argv[2], &scratch))
	{
		printf("  FAILED  give a stock level (a .rif file that is there) and a scratch folder: nothing was tested\n");
		return 1;
	}

	std::string const old = scratch + "\\layout3-" + std::to_string(GetCurrentProcessId()) + ".rif";
	std::string const saved = scratch + "\\saved-" + std::to_string(GetCurrentProcessId()) + ".rif";

	// ---- a level holding a layout-3 star system, written as an older editor wrote one
	StarSystem::System const system = SmallSystem();
	std::vector<char> four((size_t)StarSystem::BytesFor(system.count));
	bool const written = StarSystem::Write(system, reinterpret_cast<unsigned char *>(four.data()), (int)four.size()) == (int)four.size();
	std::vector<char> const three = AsLayout3(four);

	{
		OpenLevelFile stock;
		std::string why;
		bool const opened = stock.Open(levelPath.c_str()) == LevelOpenResult::Opened;
		AvpxBlock block;

		if (opened)
		{
			AvpxData_Read(&stock, &block);
		}

		block.records.push_back(AvpxData_Record(StarSystem::kRecordName, three));

		bool const put = opened && written && AvpxData_Write(&stock, block.records, &why) == AvpxDataResult::Done;

		Check(put && stock.SaveAs(old.c_str()) == LevelSaveResult::Saved, "the stock level saved with a layout-3 star system (" + levelPath + ")");
	}

	std::vector<char> const before = FileBytes(old);

	// ---- opened, and brought up to date as the editor does it at open
	OpenLevelFile level;
	bool const opened = level.Open(old.c_str()) == LevelOpenResult::Opened;
	std::vector<char> const atOpen = opened ? SystemRecord(level) : std::vector<char>();
	std::string const words = opened ? StarRecords_UpdateAtOpen(&level) : std::string();
	std::vector<char> const held = opened ? SystemRecord(level) : std::vector<char>();

	Check(opened && VersionOf(atOpen) == 3, "the level opens with its record in layout 3");
	Check(words.find("updated") != std::string::npos && words.find("File > Save keeps it") != std::string::npos,
	      "the editor says it was updated, and that a save keeps it: \"" + words + "\"");
	Check(VersionOf(held) == StarSystem::kLayout && held.size() == (size_t)StarSystem::BytesFor(system.count),
	      "the level the editor holds has it in this layout (" + std::to_string(held.size()) + " bytes)");

	// ---- the read is kept while the level stands (AvpxData_Read, added 2026-12-14 for the AvP port): every write is seen by the next read
	{
		AvpxBlock first, again, none, back;
		std::string why;
		bool const read = opened && AvpxData_Read(&level, &first) == AvpxDataResult::Done && AvpxData_Read(&level, &again) == AvpxDataResult::Done;

		Check(read && !first.records.empty() && again.records.size() == first.records.size() && again.records[0].bytes == first.records[0].bytes,
		      "read twice with nothing changed: the same records");

		bool const emptied = read && AvpxData_Write(&level, std::vector<AvpxRecord>(), &why) == AvpxDataResult::Done
			&& AvpxData_Read(&level, &none) == AvpxDataResult::Done;

		Check(emptied && none.records.empty(), "written with no records: the next read has none");

		bool const putBack = emptied && AvpxData_Write(&level, first.records, &why) == AvpxDataResult::Done
			&& AvpxData_Read(&level, &back) == AvpxDataResult::Done;

		Check(putBack && back.records.size() == first.records.size() && back.records[0].bytes == first.records[0].bytes,
		      "written again: the next read has them");
	}

	// ---- the read kept is not kept across a reopen: the same file object opened on another level has Changes() at 0 again, and only the
	// file's Generation() (a number of its own at each open) tells the two levels apart
	{
		OpenLevelFile one;
		AvpxBlock withSystem, stockOnly;
		bool const first = one.Open(old.c_str()) == LevelOpenResult::Opened && AvpxData_Read(&one, &withSystem) == AvpxDataResult::Done;
		bool const second = first && one.Open(levelPath.c_str()) == LevelOpenResult::Opened && AvpxData_Read(&one, &stockOnly) == AvpxDataResult::Done;

		Check(second && withSystem.records.size() == stockOnly.records.size() + 1,
		      "the same file object opened on another level: the read is that level's (" + std::to_string(withSystem.records.size()) + " records, then " +
		      std::to_string(stockOnly.records.size()) + ")");
	}

	// ---- out of memory in the copy that is kept: the answer is still given, whole, and nothing half kept. The last block a fresh read asks
	// for is in that copy; a fresh read each time, by opening the level again
	{
		OpenLevelFile one;
		AvpxBlock good, refused, after;
		bool const read = one.Open(old.c_str()) == LevelOpenResult::Opened && AvpxData_Read(&one, &good) == AvpxDataResult::Done
			&& one.Open(old.c_str()) == LevelOpenResult::Opened;
		long long const start = blocksAsked;
		bool const counted = read && AvpxData_Read(&one, &refused) == AvpxDataResult::Done;
		long long const asked = blocksAsked - start;
		bool threw = false, answered = false;

		if (counted && one.Open(old.c_str()) == LevelOpenResult::Opened)
		{
			refused = AvpxBlock();
			blockRefused = blocksAsked + asked;

			try
			{
				answered = AvpxData_Read(&one, &refused) == AvpxDataResult::Done;
			}
			catch (std::bad_alloc const &)
			{
				threw = true;
			}

			blockRefused = 0;
		}

		Check(!threw && answered && !good.records.empty() && refused.records.size() == good.records.size() && refused.records.back().bytes == good.records.back().bytes,
		      "no memory for the copy kept: the read still answers, whole (" + std::to_string(asked) + " blocks asked for, the last refused)");
		Check(answered && AvpxData_Read(&one, &after) == AvpxDataResult::Done && after.records.size() == good.records.size(),
		      "and the next read makes it again");
	}

	// ---- not saved: the file is as it was
	std::vector<char> const after = FileBytes(old);

	Check(!before.empty() && after == before, "NOT SAVED: the file on disk is byte for byte as it was (" + std::to_string(after.size()) + " bytes)");

	// ---- saved: this layout in the file, the same system
	Check(level.SaveAs(saved.c_str()) == LevelSaveResult::Saved, "saved");

	OpenLevelFile again;
	std::vector<char> const kept = (again.Open(saved.c_str()) == LevelOpenResult::Opened) ? SystemRecord(again) : std::vector<char>();
	StarSystem::System read;
	StarSystem::Reading const reading = StarSystem::Read(kept.data(), (int)kept.size(), &read);

	Check(VersionOf(kept) == StarSystem::kLayout && reading.read && SameNumbers(read, system) && read.bodies[1].tidalLock == 0,
	      "SAVED: the file holds this layout, read by the game's reader as the same system, its lock 0");

	DeleteFileA(old.c_str());
	DeleteFileA(saved.c_str());

	printf("%d checks, %d failed\n", checksDone, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
