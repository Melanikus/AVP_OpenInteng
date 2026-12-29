// verify_flood.cpp: a level's look and play (AvPx: what builds up on the ground, snow or water, and the eleven settings of how it looks and plays) as a saved copy holds it, read
// back the way the GAME reads it: the copy opened by the game's own loader (OpenLevelFile), its AVPXDATA records walked by the game's own walk (AvPxRules::Walk), and the first
// AVPXFLOD record the walk finds read by the game's own hostile reader (FloodSettings::Read), as projload.cpp's TakeFlood reads it. Checked: the copy holds one such record, read
// whole with no field fallen back; its material is the one named; each field named holds its value and EVERY OTHER FIELD IS -1, the game's own; and the copy is the original in
// every other byte: the two are the same once each one's AVPXDATA is taken away, and the records of other kinds are the original's, in order.
// The original is best the editor's own save of the level before the form's OK ({prev}): the editor's save may write a level's other chunks otherwise than the file it opened held them.
//   verify_flood <original> <copy> <snow | water> [<key> <value>] ...      (a key is the game's table's: flood_settings.h, e.g. wave 30)
// Its exit code is 0 only when every check passes. Written 2026-12-28 for AVP_OpenInteng, on verify_sun.cpp's pattern. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "avpx_data.h"
#include "avpx_data_rules.h"
#include "level_file.h"
#include "flood_settings.h"
#include "checker_arguments.h"

static int checks = 0, checksFailed = 0;

// what the game's chunk code calls (as verify_envgen.cpp gives it)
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

// A level's records, as AVPXDATA holds them (the bytes the game's walk takes), and its records of kinds other than the look and play's
static bool Records(OpenLevelFile &level, std::vector<char> *image, std::vector<char> *records, std::vector<std::vector<char>> *others)
{
	host::AvpxBlock block;

	if (!level.BuildLevel(*image) || !host::AvpxData_FromImage(*image, &block) || block.damaged || block.containers > 1)
	{
		return false;
	}

	for (host::AvpxRecord const &record : block.records)
	{
		records->insert(records->end(), record.bytes.begin(), record.bytes.end());

		if (record.kind != FloodSettings::kRecordName)
		{
			others->push_back(record.bytes);
		}
	}

	return true;
}

// The chunks that hold a byte of a level's image, from the top down (names of 8 letters, sizes kept inside the image), to say where it is
static std::string Where(std::vector<char> const &image, size_t byte)
{
	std::string where;

	for (size_t at = 12, end = image.size(); at + 12 <= end;)
	{
		int32_t size = 0;

		memcpy(&size, image.data() + at + 8, 4);

		if (size < 12 || (size_t)size > end - at)
		{
			break;
		}

		if (byte >= at && byte < at + (size_t)size)
		{
			where += (where.empty() ? "" : " > ") + std::string(image.data() + at, 8) + " at " + std::to_string(at);
			end = at + (size_t)size;
			at += 12;   // into it: a chunk with children holds them right after its heading (one without shows its own name last)
			continue;
		}

		at += (size_t)size;
	}

	return where;
}

// EVERY SAVE ADDS 1 TO THE LEVEL'S VERSION COUNTERS: the game's chunk library counts each save into each object's header (chunk_object.cpp,
// Object_Header_Chunk::prepare_for_output: OBJHEAD1's version_no) and each shape's (SHPHEAD1), so two saves of one level differ there whatever
// else they hold. Two images of one size are compared 4 bytes at a time (every chunk's size is a multiple of 4, from a multiple of 4): a word one
// more in the copy is such a counter, counted in *counters; the first word unlike in any other way is given back (its byte), or the size if none
static size_t Unlike(std::vector<char> const &original, std::vector<char> const &copy, size_t *counters)
{
	*counters = 0;

	if (original.size() != copy.size() || original.size() % 4 != 0)
	{
		return 0;
	}

	for (size_t at = 0; at < original.size(); at += 4)
	{
		uint32_t was = 0, now = 0;

		memcpy(&was, original.data() + at, 4);
		memcpy(&now, copy.data() + at, 4);

		if (was == now)
		{
			continue;
		}

		if (now != was + 1u)
		{
			return at;
		}

		(*counters)++;
	}

	return original.size();
}


// A whole number with nothing after it
static bool Number(char const *words, int *value)
{
	char *end = nullptr;
	long const read = strtol(words, &end, 10);

	if (!end || end == words || *end != 0 || read < -1000000000L || read > 1000000000L)
	{
		return false;
	}

	*value = (int)read;
	return true;
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_flood", argc, argv, checker_arguments::kAnyNumber, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc < 4 || (argc - 4) % 2 != 0)
	{
		printf("  FAILED  usage: verify_flood <original> <copy> <snow | water> [<key> <value>] ...\n");
		return 1;
	}

	OpenLevelFile original, copy;

	Check(original.Open(argv[1]) == LevelOpenResult::Opened && original.Level(), std::string("the game's loader reads the original: ") + argv[1]);
	Check(copy.Open(argv[2]) == LevelOpenResult::Opened && copy.Level(), std::string("the game's loader reads the copy: ") + argv[2]);

	std::vector<char> originalImage, copyImage, originalRecords, copyRecords;
	std::vector<std::vector<char>> originalOthers, copyOthers;

	if (!original.Level() || !copy.Level() || !Records(original, &originalImage, &originalRecords, &originalOthers) ||
		!Records(copy, &copyImage, &copyRecords, &copyOthers) || copyRecords.size() > (size_t)0x7fffffff)
	{
		Check(false, "both levels put together, and their AvPx data walked");
		printf("%d checks, %d failed: FAILED\n", checks, checksFailed);
		return 1;
	}

	// the game's own walk and reader, as TakeFlood takes the first look and play record its walk finds
	int floods = 0;
	bool read = false;
	FloodSettings::Settings settings;
	FloodSettings::Reading reading = { false, "", 0, "" };

	for (AvPxRules::Found const &found : AvPxRules::Walk(copyRecords.empty() ? nullptr : copyRecords.data(), (int)copyRecords.size()))
	{
		if (found.kind != 'L')
		{
			continue;
		}

		floods++;

		if (!read)
		{
			reading = FloodSettings::Read(reinterpret_cast<unsigned char const *>(found.body), found.bytes, &settings);
			read = reading.read;
		}
	}

	Check(floods == 1, "the copy holds one look and play record the game's walk takes (" + std::to_string(floods) + ")");
	Check(read && reading.fellBack == 0, std::string("the game's reader reads it whole, no field fallen back") + (reading.why && reading.why[0] ? std::string(" (") + reading.why + ")" : "") +
	                                         (reading.fellBack ? std::string(" (first: ") + reading.firstBad + ")" : ""));

	std::string const material = argv[3];
	int const asked = material == "water" ? kAvPxCardMaterialWater : material == "snow" ? kAvPxCardMaterialSnow : -1;

	Check(asked >= 0 && settings.material == asked, std::string("its material: ") + (settings.material == kAvPxCardMaterialWater ? "water" : "snow") + ", asked " + material);

	bool named[FloodSettings::kFieldCount] = {};

	for (int at = 4; at + 1 < argc; at += 2)
	{
		int field = -1, value = 0;

		for (int which = 0; which < FloodSettings::kFieldCount; which++)
		{
			field = strcmp(FloodSettings::Fields()[which].key, argv[at]) == 0 ? which : field;
		}

		bool const given = Number(argv[at + 1], &value);
		int const held = field >= 0 ? settings.field[field] : 0;

		if (field >= 0)
		{
			named[field] = true;
		}

		Check(field >= 0 && given && held == value, std::string(argv[at]) + ": " + std::to_string(held) + ", asked " + argv[at + 1]);
	}

	// every field not named: -1, the game's own
	std::string notOwn;

	for (int which = 0; which < FloodSettings::kFieldCount; which++)
	{
		notOwn += !named[which] && settings.field[which] != FloodSettings::kGameOwn ? std::string(notOwn.empty() ? "" : ", ") + FloodSettings::Fields()[which].key + " " + std::to_string(settings.field[which]) : "";
	}

	Check(notOwn.empty(), "every field not named is -1, the game's own" + (notOwn.empty() ? std::string() : " (not: " + notOwn + ")"));

	// every other byte the original's: the two levels the same with their AvPx data taken away, and the other records the original's, in order
	std::vector<char> originalBare, copyBare;
	std::string why;

	// worked out first, so the words below show the sizes made (a call's arguments are worked out in no set order)
	bool const bare = host::AvpxData_ToImage(originalImage, {}, &originalBare, &why) == host::AvpxDataResult::Done &&
	                  host::AvpxData_ToImage(copyImage, {}, &copyBare, &why) == host::AvpxDataResult::Done;
	size_t counters = 0;
	size_t const differ = bare ? Unlike(originalBare, copyBare, &counters) : 0;
	bool const same = bare && originalBare.size() == copyBare.size() && differ == originalBare.size();

	Check(same, "the copy is the original in every byte outside AvPx's own block, but for " + std::to_string(counters) +
	                " save counters each one more (" + std::to_string(originalBare.size()) + " and " + std::to_string(copyBare.size()) + " bytes" +
	                (same ? std::string() : ", first unlike at " + std::to_string(differ) + ", in " + Where(originalBare, differ)) + ")");
	Check(originalOthers == copyOthers, "the records of other kinds are the original's, in its order (" + std::to_string(copyOthers.size()) + ")");

	printf("%d checks, %d failed: %s\n", checks, checksFailed, checksFailed == 0 ? "passed" : "FAILED");
	return checksFailed == 0 ? 0 : 1;
}
