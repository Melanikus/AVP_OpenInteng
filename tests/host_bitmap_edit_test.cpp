// The test of Texture Map's Rename texture... and Replace texture..., their files and the level's bytes (src/host/bitmap_edit.h;
// design-vasquez-bitmaps-rename-replace.md). Written 2026-11-27 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// USE: host_bitmap_edit_test.exe <Invasion .rif>. The level is only read. The test makes its own data folder, bitmap_edit_test_<process id>, in the folder it
// runs in (it stops if that is there already), and deletes what it made at the end. No word it's given becomes a path it writes to (Snyk Code's cpp/PT/test).
// THE CASES:
//  1. Invasion's list: its first entry is a stock picture, not the level's own;
//  2. a picture of the level's own made as the import makes one (an entry added, its file saved in graphics\Custom\Invasion): now it is the level's own;
//  3. RENAME it: the list names the new file at the SAME index, the old name is gone from the list, the new file holds the old one's bytes, and the old file is
//     still there (never deleted);
//  4. refused, the level unchanged: Rename on a stock picture (NotOwn); Rename to its own name (BadName); Rename to a name whose file is there with other bytes
//     (CantSave, that file untouched); an entry the list doesn't name, and no level (BadCall);
//  5. REPLACE the stock first entry: the list names a new file of the level's own at the SAME index, holding the bytes given; the stock name is gone.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "bitmap_add.h"
#include "bitmap_edit.h"
#include "rim_save.h"

static int checksFailed = 0;
static int checksDone = 0;

static void Check(bool good, std::string const &what)
{
	checksDone++;

	if (!good)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

// ---- Stand-ins for the parts of the game the chunk code calls: files are read by Windows' own (as host_acoustic_mode_test's)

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

static std::vector<model::BitmapListEntry> EntriesOf(OpenLevelFile &level)
{
	std::vector<char> image;
	std::vector<model::BitmapListEntry> entries;

	if (level.BuildLevel(image))
	{
		model::BitmapList_Entries(image, &entries);
	}

	return entries;
}

// The entry with that name (any capitals), or nullptr
static model::BitmapListEntry const *Named(std::vector<model::BitmapListEntry> const &entries, std::string const &name)
{
	for (model::BitmapListEntry const &e : entries)
	{
		if (_stricmp(e.name.c_str(), name.c_str()) == 0)
		{
			return &e;
		}
	}

	return nullptr;
}

// A file's bytes, for the checks. NEVER NAMED AFTER A WINDOWS CALL (it was "ReadFile" until 2026-11-29): Snyk Code joins functions by their names across the
// whole repository, so a ReadFile of ours that opens a path made every call of Windows' own ReadFile look like one, and Snyk found 436 path notes in tests
// and tools this file never touches (bishop-int 9dd25eb4 alone: none)
static bool BytesOfFile(std::string const &path, std::vector<uint8_t> *bytes)
{
	FILE *f = fopen(path.c_str(), "rb");

	if (!f)
	{
		return false;
	}

	bytes->clear();

	uint8_t block[4096];
	size_t got;

	while ((got = fread(block, 1, sizeof(block), f)) > 0)
	{
		bytes->insert(bytes->end(), block, block + got);
	}

	fclose(f);
	return true;
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);

	if (argc < 2)
	{
		printf("  FAILED  usage: host_bitmap_edit_test <Invasion .rif>\n");
		return 1;
	}

	char here[MAX_PATH] = "";
	DWORD const hereLength = GetCurrentDirectoryA(MAX_PATH, here);

	if (hereLength == 0 || hereLength >= MAX_PATH)
	{
		printf("  FAILED  the test couldn't read the folder it runs in\n");
		return 1;
	}

	std::string const data = std::string(here) + "\\bitmap_edit_test_" + std::to_string(GetCurrentProcessId());

	if (!CreateDirectoryA(data.c_str(), NULL))
	{
		printf("  FAILED  the test couldn't make its folder %s (is it there already?)\n", data.c_str());
		return 1;
	}

	std::string const pictures = data + "\\graphics\\Custom\\Invasion";
	OpenLevelFile level;

	if (level.Open(argv[1]) != LevelOpenResult::Opened || !level.Level())
	{
		Check(false, "the game's loader takes Invasion");
		return 1;
	}

	std::string const levelFile = "Invasion.RIF";
	std::string why, newEntry;

	// ---- 1. the first entry, a stock picture
	std::vector<model::BitmapListEntry> entries = EntriesOf(level);

	Check(!entries.empty(), "Invasion's list of pictures is read (" + std::to_string(entries.size()) + " entries)");

	if (entries.empty())
	{
		return 1;
	}

	model::BitmapListEntry const stock = entries[0];

	Check(!host::BitmapEdit_IsOwn(data, levelFile, stock.name), "the first entry, " + stock.name + ", isn't the level's own");

	// ---- 2. a picture of the level's own, as the import makes one
	std::string ownEntry;
	std::vector<uint8_t> const ownBytes = { 'R', 'I', 'M', ' ', 'o', 'w', 'n', 1, 2, 3 };
	std::string saved;
	std::vector<char> image, withOwn;
	int32_t ownIndex = -1;

	Check(host::RimSave_EntryName(levelFile, "TestPic", &ownEntry, &why) && ownEntry == "Custom\\Invasion\\TestPic.RIM", "the import's name: " + ownEntry);
	Check(level.BuildLevel(image) && model::BitmapAdd_ToImage(image, ownEntry, 128, 128, &withOwn, &ownIndex, &why) == model::BitmapAddResult::Added &&
		level.ReplaceLevel(withOwn) == LevelOpenResult::Opened, "its entry is added, through the game's loader (index " + std::to_string(ownIndex) + ")");
	Check(host::RimSave_New(data, ownEntry, ownBytes, &saved, &why) == host::RimSaveResult::Saved, "its file is saved: " + why);
	Check(host::BitmapEdit_IsOwn(data, levelFile, ownEntry), "now it is the level's own");

	// ---- 3. RENAME
	puts("Rename:");
	host::BitmapEditResult const renamed = host::BitmapEdit_Rename(&level, data, levelFile, ownEntry, "TestPic2", &newEntry, &why);

	entries = EntriesOf(level);

	Check(renamed == host::BitmapEditResult::Done && newEntry == "Custom\\Invasion\\TestPic2.RIM", std::string("renamed: ") + host::BitmapEditWords(renamed) + " (" + why + ")");
	Check(Named(entries, newEntry) && Named(entries, newEntry)->index == ownIndex && !Named(entries, ownEntry),
		"the list names the new file at the SAME index, and the old name is gone");

	std::vector<uint8_t> copied, kept;

	Check(BytesOfFile(pictures + "\\TestPic2.RIM", &copied) && copied == ownBytes, "the new file holds the old one's bytes");
	Check(BytesOfFile(pictures + "\\TestPic.RIM", &kept) && kept == ownBytes, "and the old file is still there, never deleted");

	// ---- 4. refused, the level unchanged
	puts("Refused:");
	unsigned const generation = level.Generation();
	host::BitmapEditResult got = host::BitmapEdit_Rename(&level, data, levelFile, stock.name, "Mine", &newEntry, &why);

	Check(got == host::BitmapEditResult::NotOwn && level.Generation() == generation, std::string("Rename on a stock picture: ") + host::BitmapEditWords(got) + " (" + why + ")");
	got = host::BitmapEdit_Rename(&level, data, levelFile, "Custom\\Invasion\\TestPic2.RIM", "testpic2", &newEntry, &why);
	Check(got == host::BitmapEditResult::BadName && level.Generation() == generation, std::string("Rename to its own name: ") + host::BitmapEditWords(got) + " (" + why + ")");

	std::vector<uint8_t> const takenBytes = { 'o', 't', 'h', 'e', 'r' };
	std::string takenEntry;

	Check(host::RimSave_EntryName(levelFile, "Taken", &takenEntry, &why) && host::RimSave_New(data, takenEntry, takenBytes, &saved, &why) == host::RimSaveResult::Saved,
		"a file Taken.RIM is there with other bytes");
	got = host::BitmapEdit_Rename(&level, data, levelFile, "Custom\\Invasion\\TestPic2.RIM", "Taken", &newEntry, &why);

	std::vector<uint8_t> takenNow;

	Check(got == host::BitmapEditResult::CantSave && level.Generation() == generation && BytesOfFile(pictures + "\\Taken.RIM", &takenNow) && takenNow == takenBytes,
		std::string("Rename onto it: ") + host::BitmapEditWords(got) + ", the level unchanged and Taken.RIM untouched (" + why + ")");
	got = host::BitmapEdit_Rename(&level, data, levelFile, "Custom\\Invasion\\NoSuch.RIM", "Other", &newEntry, &why);
	Check(got == host::BitmapEditResult::BadCall && level.Generation() == generation, std::string("an entry the list doesn't name: ") + host::BitmapEditWords(got));
	Check(host::BitmapEdit_Rename(nullptr, data, levelFile, ownEntry, "Other", &newEntry, &why) == host::BitmapEditResult::BadCall, "no level: BadCall");

	// ---- 4b. A LIST NAME THE GAME WON'T OPEN (Drake's review of 2a77529c, MUST 1, Tao 3): the level's own list names a picture past its Custom\<level>\
	// prefix through "..\", out of graphics to a plain file there. The game never opens such a name (projload.cpp holds every texture name to
	// level_file_name.h), and neither may Rename: it isn't the level's own, it is refused before any path is made of it, and nothing is read or saved.
	// The name is put in the list by hand (the add takes only names the rule allows): a name of the same length added, then its letters changed
	puts("A list name the game won't open:");
	std::string const hostile = "Custom\\Invasion\\..\\..\\..\\Outside.RIM";
	std::string const stand = "Custom\\Invasion\\XXXXXXXXXOutside.RIM";   // the same length, a name the rule takes
	std::vector<uint8_t> const secret = { 's', 'e', 'c', 'r', 'e', 't', ' ', 'b', 'y', 't', 'e', 's' };
	std::string const outside = data + "\\Outside.RIM";   // data\graphics\Custom\Invasion\..\..\..\Outside.RIM, out of graphics

	if (FILE *f = fopen(outside.c_str(), "wb"))
	{
		fwrite(secret.data(), 1, secret.size(), f);
		fclose(f);
	}

	std::vector<char> withBad;
	int32_t badIndex = -1;
	bool listed = stand.size() == hostile.size() && level.BuildLevel(image) &&
		model::BitmapAdd_ToImage(image, stand, 128, 128, &withBad, &badIndex, &why) == model::BitmapAddResult::Added;
	size_t found = 0;

	for (size_t at = 0; listed && at + stand.size() <= withBad.size(); at++)
	{
		if (memcmp(withBad.data() + at, stand.data(), stand.size()) == 0)
		{
			memcpy(withBad.data() + at, hostile.data(), hostile.size());
			found++;
		}
	}

	listed = listed && found == 1 && level.ReplaceLevel(withBad) == LevelOpenResult::Opened && Named(EntriesOf(level), hostile) != nullptr;
	Check(listed, "the list names " + hostile + " (index " + std::to_string(badIndex) + "), the level taken by the game's loader");

	unsigned const beforeBad = level.Generation();
	std::vector<uint8_t> stolen;

	Check(!host::BitmapEdit_IsOwn(data, levelFile, hostile), "that name isn't the level's own: the game's rule refuses it, though a plain file is there");
	got = host::BitmapEdit_Rename(&level, data, levelFile, hostile, "Stolen", &newEntry, &why);
	Check(got == host::BitmapEditResult::UnsafeName && level.Generation() == beforeBad, std::string("Rename on it: ") + host::BitmapEditWords(got) + ", the level unchanged (" +
		why + ")");
	Check(!BytesOfFile(pictures + "\\Stolen.RIM", &stolen), "and nothing was read or saved: no Stolen.RIM under graphics\\Custom\\Invasion");
	DeleteFileA(outside.c_str());

	// ---- 5. REPLACE the stock first entry
	puts("Replace:");
	std::vector<uint8_t> const replacement = { 'R', 'I', 'M', ' ', 'n', 'e', 'w', 9, 8, 7, 6 };
	host::BitmapEditResult const replaced = host::BitmapEdit_Replace(&level, data, levelFile, stock.name, replacement, "NewPic", &newEntry, &why);

	entries = EntriesOf(level);

	std::vector<uint8_t> written;

	Check(replaced == host::BitmapEditResult::Done && newEntry == "Custom\\Invasion\\NewPic.RIM", std::string("replaced: ") + host::BitmapEditWords(replaced) + " (" + why + ")");
	Check(Named(entries, newEntry) && Named(entries, newEntry)->index == stock.index && Named(entries, newEntry)->sizeWord == stock.sizeWord && !Named(entries, stock.name),
		"the stock slot now names the level's own file, at the SAME index and size; the stock name is gone from the list");
	Check(BytesOfFile(pictures + "\\NewPic.RIM", &written) && written == replacement, "the new file holds the bytes given");

	// ---- the test's own files go
	// (Stolen.RIM too: a Rename that wrongly reads a name the game won't open, as before the fix of 4b, would leave it)
	for (char const *one : { "\\TestPic.RIM", "\\TestPic2.RIM", "\\Taken.RIM", "\\NewPic.RIM", "\\Stolen.RIM" })
	{
		DeleteFileA((pictures + one).c_str());
	}

	RemoveDirectoryA(pictures.c_str());
	RemoveDirectoryA((data + "\\graphics\\Custom").c_str());
	RemoveDirectoryA((data + "\\graphics").c_str());
	RemoveDirectoryA(data.c_str());

	printf("%d checks, %d failed\n", checksDone, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
