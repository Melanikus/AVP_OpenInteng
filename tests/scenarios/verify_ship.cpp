// verify_ship.cpp: the ships in a level's sky (AVPXSHIP) as a saved copy holds them, read back the way the GAME reads them. The copy is opened by
// the game's own loader (OpenLevelFile: a packed copy, REBCRIF1, is unpacked by its own checked decoder, as every save packs), its AVPXDATA
// records are walked by the game's own walk (AvPxRules::Walk), and each ship record is read by the game's own hostile reader (ShipRecord::Read),
// as the game's level load reads it. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: a check that looked for the record's name in the saved file's bytes (`indexOf('AVPXSHIP')`) found nothing in a packed copy, so it failed where
// it should pass, and one that checked a ship is GONE passed without looking. Here the numbers are the ones the game takes from the level, by name.
//
// USE: verify_ship <copy> <check> [<check>] ...
//   A check is <field><op><number or field>, with op one of = != > < >= <=, e.g. startAngle!=0, apparent=250, farthestKm>closestKm.
//   The fields are the FIRST ship the walk finds (as the scenes have one): closestKm farthestKm turn startAngle tilt node closestAngle yaw pitch
//   roll apparent home roomsRoll roomsPitch roomsYaw roomsX roomsY roomsZ size stepMm width height points triangles, and its record's layout
//   (the version's low 16 bits); and of the level, ships: how many ship records the walk finds (ships=0: there is none).
// CHECKED always: the copy is opened by the game's loader, its AvPx data can be walked, and every ship record the walk finds is read whole by the
// game's reader (a refused one fails, with the reader's words). A field of the first ship asked when there is none fails. The first ship's numbers
// are printed, so a run's log shows what was saved. Its exit code is 0 only when every check passes.
// WHERE (scene_copy_paths.h): the copy is a file of the editor's copy folder (AVP_OpenInteng\edited), made whole, with a plain .rif name and no link or junction
// on the way; anything else is refused before it is opened. A check is at most kMostCheckLetters long, so each of its sums is small and said before it is made.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <string>
#include <vector>

#include <windows.h>

#include "avpx_data.h"
#include "avpx_data_rules.h"
#include "level_file.h"
#include "scene_copy_paths.h"
#include "ship_record.h"
#include "checker_arguments.h"

static int checks = 0, checksFailed = 0;

size_t const kMostCheckLetters = 64;   // the longest a check may be: a field's name, a test of two letters and a field or a number of at most 13

// what the game's chunk code calls (as verify_sun.cpp gives it)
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

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

// The first ship's numbers by the names a check gives them, and the level's count of ships
static std::map<std::string, long long> Fields(ShipRecord::Ship const &ship, int layout, int ships)
{
	std::map<std::string, long long> f;
	f["closestKm"] = ship.closestKm;
	f["farthestKm"] = ship.farthestKm;
	f["turn"] = ship.turn;
	f["startAngle"] = ship.startAngle;
	f["tilt"] = ship.tilt;
	f["node"] = ship.node;
	f["closestAngle"] = ship.closestAngle;
	f["yaw"] = ship.yaw;
	f["pitch"] = ship.pitch;
	f["roll"] = ship.roll;
	f["apparent"] = ship.apparent;
	f["home"] = ship.home;
	f["roomsRoll"] = ship.roomsRoll;
	f["roomsPitch"] = ship.roomsPitch;
	f["roomsYaw"] = ship.roomsYaw;
	f["roomsX"] = ship.roomsX;
	f["roomsY"] = ship.roomsY;
	f["roomsZ"] = ship.roomsZ;
	f["size"] = ship.size;
	f["stepMm"] = ship.stepMm;
	f["width"] = ship.width;
	f["height"] = ship.height;
	f["points"] = (long long)(ship.points.size() / 3);
	f["triangles"] = (long long)(ship.corners.size() / 3);
	f["layout"] = layout;
	f["ships"] = ships;
	return f;
}

// A side of a check: a field's value, or a whole number written in decimal (a sign, then digits, nothing else). False when it is neither
static bool SideOf(std::string const &words, const std::map<std::string, long long> &fields, bool shipRead, long long *value, std::string *why)
{
	const std::map<std::string, long long>::const_iterator named = fields.find(words);   // (const first: the form Snyk Code can read)

	if (named != fields.end())
	{
		if (!shipRead && words != "ships")
		{
			*why = "the level holds no ship the game reads, so it has no " + words;
			return false;
		}

		*value = named->second;
		return true;
	}

	size_t at = words.size() > 0 && (words[0] == '-' || words[0] == '+') ? 1 : 0;

	if (at >= words.size() || words.size() - at > 12)
	{
		*why = "\"" + words + "\" is no field and no number";
		return false;
	}

	for (size_t i = at; i < words.size(); i++)
	{
		if (words[i] < '0' || words[i] > '9')
		{
			*why = "\"" + words + "\" is no field and no number";
			return false;
		}
	}

	*value = strtoll(words.c_str(), nullptr, 10);
	return true;
}

// One check as written: its two sides and the test between them (the two-letter tests are looked for first, so ">=" is never read as ">")
static void CheckOne(std::string const &check, const std::map<std::string, long long> &fields, bool shipRead)
{
	char const *const tests[] = { "!=", ">=", "<=", "=", ">", "<" };

	if (check.size() > kMostCheckLetters)
	{
		Check(false, "a check longer than " + std::to_string((unsigned long long)kMostCheckLetters) + " letters");
		return;
	}

	for (char const *test : tests)
	{
		size_t const at = check.find(test), length = strlen(test);

		// the test found at a place in the check, so it ends inside it: at + length is at most the check's size, at most kMostCheckLetters
		if (at == std::string::npos || at == 0 || length > check.size() - at)
		{
			continue;
		}

		std::string const left = check.substr(0, at), right = check.substr(at + length);
		long long a = 0, b = 0;
		std::string why;

		if (!SideOf(left, fields, shipRead, &a, &why) || !SideOf(right, fields, shipRead, &b, &why))
		{
			Check(false, check + ": " + why);
			return;
		}

		std::string const t = test;
		bool const ok = t == "!=" ? a != b : t == ">=" ? a >= b : t == "<=" ? a <= b : t == "=" ? a == b : t == ">" ? a > b : a < b;
		Check(ok, check + " (" + std::to_string(a) + " " + t + " " + std::to_string(b) + ")");
		return;
	}

	Check(false, check + ": no test in it (= != > < >= <=)");
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_ship", argc, argv, checker_arguments::kAnyNumber, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc < 3)
	{
		printf("  FAILED  usage: verify_ship <copy> <check> [<check>] ...\n");
		return 1;
	}

	// WHERE IT MAY READ: the copy, in the editor's own copy folder, as a whole path; never the argument itself
	std::string copyPath, why;

	if (!SceneCopyPaths::InCopyFolder(argv[1], true, &copyPath, &why))
	{
		Check(false, "refused: " + why);
		printf("%d checks, %d failed: FAILED\n", checks, checksFailed);
		return 1;
	}

	OpenLevelFile copy;
	Check(copy.Open(copyPath.c_str()) == LevelOpenResult::Opened && copy.Level(), "the game's loader reads the copy: " + copyPath);

	std::vector<char> image, records;
	host::AvpxBlock block;

	if (!copy.Level() || !copy.BuildLevel(image) || !host::AvpxData_FromImage(image, &block) || block.damaged || block.containers > 1)
	{
		Check(false, "the copy put together, and its AvPx data walked" + (block.damaged ? " (damaged: " + block.damage + ")" : std::string()));
		printf("%d checks, %d failed: FAILED\n", checks, checksFailed);
		return 1;
	}

	for (host::AvpxRecord const &record : block.records)
	{
		records.insert(records.end(), record.bytes.begin(), record.bytes.end());
	}

	if (records.size() > (size_t)0x7fffffff)
	{
		Check(false, "the copy's AvPx records fit the walk (" + std::to_string((unsigned long long)records.size()) + " bytes)");
		printf("%d checks, %d failed: FAILED\n", checks, checksFailed);
		return 1;
	}

	// the game's walk and reader: every ship record read, the first one's numbers kept
	int ships = 0, layout = 0;
	bool firstRead = false;
	ShipRecord::Ship first = {};

	for (AvPxRules::Found const &found : AvPxRules::Walk(records.empty() ? nullptr : records.data(), (int)records.size()))
	{
		if (found.kind != 'H')
		{
			continue;
		}

		ships++;
		ShipRecord::Ship ship = {};
		ShipRecord::Reading const reading = ShipRecord::Read(found.body, found.bytes, &ship);
		Check(reading.read, "ship record " + std::to_string(ships) + " is read whole by the game's reader" + (reading.why && reading.why[0] ? std::string(" (") + reading.why + ")" : ""));

		if (ships == 1 && reading.read)
		{
			first = ship;
			firstRead = true;
			layout = found.version & 0xffff;
		}
	}

	if (firstRead)
	{
		printf("  the first ship, as the game reads it: \"%.*s\" layout %d, orbit %d to %d km, start %d, tilt %d, node %d, turns %d %d %d, apparent %d, home %d,"
			" rooms %d %d %d at %d %d %d, size %d\n", (int)sizeof(first.name), first.name, layout, first.closestKm, first.farthestKm, first.startAngle, first.tilt,
			first.node, first.yaw, first.pitch, first.roll, first.apparent, first.home, first.roomsRoll, first.roomsPitch, first.roomsYaw, first.roomsX, first.roomsY,
			first.roomsZ, first.size);
	}
	else
	{
		printf("  the copy holds %d ship record(s) and no first ship the game reads\n", ships);
	}

	const std::map<std::string, long long> fields = Fields(first, layout, ships);   // (const first in these three: the form Snyk Code reads)

	for (int at = 2; at < argc; at++)
	{
		CheckOne(argv[at], fields, firstRead);
	}

	printf("%d checks, %d failed: %s\n", checks, checksFailed, checksFailed ? "FAILED" : "passed");
	return checksFailed ? 1 : 0;
}
