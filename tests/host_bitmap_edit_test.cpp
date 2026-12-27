// The test of Texture Map's Rename texture... and Replace texture..., their files and the level's bytes (openinteng/modes/texture-map/bitmap_edit.h;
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
//  6. OUT OF MEMORY in a Rename and in a Replace (2026-12-12): each is refused in words, never a bad_alloc out of it; the level as it was, byte for byte;
//     the new picture's file it made deleted again. Then, with the memory there again, the same Replace is done.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <new>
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

// ---- Memory that can run out on purpose (case 6), as level_file_test's. The blocks come from the process's own Windows heap, and every delete gives its
// block back there once (HeapFree). One allocator of the test's own for every new and delete, so nothing here pairs with the C library's malloc / free.
// refuseNewFrom, when it isn't 0: every block of at least that many bytes is refused with bad_alloc, as when the computer has no memory left for it. Set
// only around the one call a check is about, and put back to 0 before anything else runs.
static size_t refuseNewFrom = 0;

// The biggest block asked for since it was last set to 0: case 6 measures what building the level's bytes asks for, and refuses just above it
static size_t biggestAsked = 0;

void * operator new(size_t bytes)
{
	size_t const asked = bytes ? bytes : 1;

	biggestAsked = asked > biggestAsked ? asked : biggestAsked;

	if (refuseNewFrom != 0 && asked >= refuseNewFrom)
	{
		throw std::bad_alloc();
	}

	void * const block = HeapAlloc(GetProcessHeap(), 0, asked);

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
	unsigned const generation = (unsigned)level.Identity().swap;
	host::BitmapEditResult got = host::BitmapEdit_Rename(&level, data, levelFile, stock.name, "Mine", &newEntry, &why);

	Check(got == host::BitmapEditResult::NotOwn && (unsigned)level.Identity().swap == generation, std::string("Rename on a stock picture: ") + host::BitmapEditWords(got) + " (" + why + ")");
	got = host::BitmapEdit_Rename(&level, data, levelFile, "Custom\\Invasion\\TestPic2.RIM", "testpic2", &newEntry, &why);
	Check(got == host::BitmapEditResult::BadName && (unsigned)level.Identity().swap == generation, std::string("Rename to its own name: ") + host::BitmapEditWords(got) + " (" + why + ")");

	std::vector<uint8_t> const takenBytes = { 'o', 't', 'h', 'e', 'r' };
	std::string takenEntry;

	Check(host::RimSave_EntryName(levelFile, "Taken", &takenEntry, &why) && host::RimSave_New(data, takenEntry, takenBytes, &saved, &why) == host::RimSaveResult::Saved,
		"a file Taken.RIM is there with other bytes");
	got = host::BitmapEdit_Rename(&level, data, levelFile, "Custom\\Invasion\\TestPic2.RIM", "Taken", &newEntry, &why);

	std::vector<uint8_t> takenNow;

	Check(got == host::BitmapEditResult::CantSave && (unsigned)level.Identity().swap == generation && BytesOfFile(pictures + "\\Taken.RIM", &takenNow) && takenNow == takenBytes,
		std::string("Rename onto it: ") + host::BitmapEditWords(got) + ", the level unchanged and Taken.RIM untouched (" + why + ")");
	got = host::BitmapEdit_Rename(&level, data, levelFile, "Custom\\Invasion\\NoSuch.RIM", "Other", &newEntry, &why);
	Check(got == host::BitmapEditResult::BadCall && (unsigned)level.Identity().swap == generation, std::string("an entry the list doesn't name: ") + host::BitmapEditWords(got));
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

	unsigned const beforeBad = (unsigned)level.Identity().swap;
	std::vector<uint8_t> stolen;

	Check(!host::BitmapEdit_IsOwn(data, levelFile, hostile), "that name isn't the level's own: the game's rule refuses it, though a plain file is there");
	got = host::BitmapEdit_Rename(&level, data, levelFile, hostile, "Stolen", &newEntry, &why);
	Check(got == host::BitmapEditResult::UnsafeName && (unsigned)level.Identity().swap == beforeBad, std::string("Rename on it: ") + host::BitmapEditWords(got) + ", the level unchanged (" +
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

	// ---- 6. OUT OF MEMORY (2026-12-12; a crash is a security bug). Rename and Replace save the new picture's file first, then copy the whole level with the
	// entry's new name in it (model::BitmapRename_InImage). Until the fix, a computer out of memory at that copy threw bad_alloc out of both: nothing on the
	// editor's way out catches it, so the editor ended, and the new file stayed on the disk. Now each is refused in words, the level as it was, the file
	// deleted again.
	// The level is opened from a file of its own here (case 2's Invasion with TestPic.RIM in its list), so it is unchanged. The biggest block that building
	// its bytes asks for is MEASURED first (at its first run, 2026-12-12 04:40, "the level's size" was a guess, and wrong: refused from the level's size + 1,
	// the build itself ran out). Every block bigger than that is then refused. The renamed copy is longer, so only it runs out (both shown first: the build
	// is taken, the copy refused). A block in a block: the level is closed before its file is deleted at the end.
	// Each check's value is worked out BEFORE its words are made: C++ may make a call's words before the call's other argument, so words made in the same
	// call could show the values from before it.
	puts("Out of memory:");
	std::string const oomFile = data + "\\OutOfMemory.RIF";
	std::string renamedEntry, replacedEntry;

	{
		OpenLevelFile oom;
		std::vector<char> oomImage;
		FILE *out = fopen(oomFile.c_str(), "wb");
		bool const fileWritten = out && fwrite(withOwn.data(), 1, withOwn.size(), out) == withOwn.size();

		if (out)
		{
			fclose(out);
		}

		bool const opened = fileWritten && oom.Open(oomFile.c_str()) == LevelOpenResult::Opened;

		biggestAsked = 0;

		bool const builtWhole = opened && oom.BuildLevel(oomImage) && oomImage == withOwn;
		size_t const buildAsks = biggestAsked;

		Check(builtWhole, "Invasion with TestPic.RIM in its list, opened from a file of its own (" + std::to_string(oomImage.size()) + " bytes; building them asks " +
			std::to_string(buildAsks) + " bytes at most in one block)");

		bool const named = host::RimSave_EntryName(levelFile, "OutOfMemoryRenamedPicture", &renamedEntry, &why) &&
			host::RimSave_EntryName(levelFile, "OutOfMemoryReplacedPicture", &replacedEntry, &why);

		Check(named, "the new names: " + renamedEntry + ", " + replacedEntry);

		// the two controls: under the refusal the level's bytes are still built, and the copy with each longer name in it is refused
		size_t const refuseFrom = (buildAsks > oomImage.size() ? buildAsks : oomImage.size()) + 1;
		std::vector<char> built, copy;
		std::string copyWhy;
		auto copyRunsOut = [&](std::string const &oldName, std::string const &newName)
		{
			try
			{
				model::BitmapRename_InImage(oomImage, oldName, newName, &copy, &copyWhy);
				return 0;
			}
			catch (std::bad_alloc const &)
			{
				return 1;
			}
		};

		refuseNewFrom = refuseFrom;

		bool const builtUnder = oom.BuildLevel(built);
		int const copiesRefused = copyRunsOut(ownEntry, renamedEntry) + copyRunsOut(stock.name, replacedEntry);

		refuseNewFrom = 0;
		Check(builtUnder && built == oomImage, "with every block of " + std::to_string(refuseFrom) + " bytes or more refused, the level's bytes are still built");
		Check(copiesRefused == 2, "and the copy with the longer name in it runs out, for the Rename and for the Replace (" + std::to_string(copiesRefused) + " of 2)");

		// One Rename or Replace under the same refusal. A bad_alloc out of it is caught here only to say so: in the editor nothing catches it
		auto runsOut = [&](char const *what, auto call, std::string const &newFile)
		{
			unsigned const before = (unsigned)oom.Identity().swap;
			host::BitmapEditResult result = host::BitmapEditResult::Done;
			bool thrown = false;
			std::vector<char> after;
			std::vector<uint8_t> left;

			newEntry = "?";
			why.clear();
			refuseNewFrom = refuseFrom;

			try
			{
				result = call();
			}
			catch (std::bad_alloc const &)
			{
				thrown = true;
			}

			refuseNewFrom = 0;
			Check(!thrown, std::string(what) + ": no bad_alloc comes out of it (in the editor, that ends the editor)");
			Check(!thrown && result == host::BitmapEditResult::CantBuild && why == "there is not the memory for it, so nothing was changed" && newEntry.empty(),
				std::string(what) + ": refused in words: " + host::BitmapEditWords(result) + " (" + why + "), no new name");
			Check((unsigned)oom.Identity().swap == before && oom.BuildLevel(after) && after == oomImage, std::string(what) + ": the level is as it was, byte for byte");
			Check(!BytesOfFile(pictures + newFile, &left), std::string(what) + ": the new picture's file it made is deleted again (" + newFile.substr(1) + ")");
		};

		runsOut("Rename texture", [&] { return host::BitmapEdit_Rename(&oom, data, levelFile, ownEntry, "OutOfMemoryRenamedPicture", &newEntry, &why); },
			"\\OutOfMemoryRenamedPicture.RIM");
		runsOut("Replace texture", [&] { return host::BitmapEdit_Replace(&oom, data, levelFile, stock.name, replacement, "OutOfMemoryReplacedPicture", &newEntry,
			&why); }, "\\OutOfMemoryReplacedPicture.RIM");

		// A GAME FOLDER WHERE graphics\Custom IS THERE ALREADY, AND EMPTY (added 2026-12-14 for the AvP port). Running out takes back what the Replace made:
		// the level's folder and the file in it. The empty folder that was there before stays, since only what the call made itself is taken back
		std::string const bare = data + "\\bare";
		std::string const bareCustom = bare + "\\graphics\\Custom";

		Check(CreateDirectoryA(bare.c_str(), nullptr) && CreateDirectoryA((bare + "\\graphics").c_str(), nullptr) && CreateDirectoryA(bareCustom.c_str(), nullptr),
			"a game folder with an empty graphics\\Custom is made");

		newEntry = "?";
		why.clear();
		refuseNewFrom = refuseFrom;

		host::BitmapEditResult const onBare = host::BitmapEdit_Replace(&oom, bare, levelFile, stock.name, replacement, "OutOfMemoryReplacedPicture", &newEntry, &why);

		refuseNewFrom = 0;
		Check(onBare == host::BitmapEditResult::CantBuild && why == "there is not the memory for it, so nothing was changed",
			"Replace texture there, out of memory: refused in words (" + why + ")");
		Check(GetFileAttributesA(bareCustom.c_str()) != INVALID_FILE_ATTRIBUTES, "graphics\\Custom, there before, is still there");
		Check(GetFileAttributesA((bareCustom + pictures.substr(pictures.find_last_of('\\'))).c_str()) == INVALID_FILE_ATTRIBUTES,
			"the level's folder it made is gone again, with the file in it");

		// the memory there again: the same Replace is done (the refusal above was the memory's alone)
		got = host::BitmapEdit_Replace(&oom, data, levelFile, stock.name, replacement, "OutOfMemoryReplacedPicture", &newEntry, &why);
		Check(got == host::BitmapEditResult::Done && newEntry == replacedEntry && Named(EntriesOf(oom), replacedEntry),
			std::string("with the memory there again, the same Replace: ") + host::BitmapEditWords(got) + " (" + why + ")");
	}

	// ---- the test's own files go
	// (Stolen.RIM too: a Rename that wrongly reads a name the game won't open, as before the fix of 4b, would leave it)
	for (char const *one : { "\\TestPic.RIM", "\\TestPic2.RIM", "\\Taken.RIM", "\\NewPic.RIM", "\\Stolen.RIM", "\\OutOfMemoryRenamedPicture.RIM",
		"\\OutOfMemoryReplacedPicture.RIM" })
	{
		DeleteFileA((pictures + one).c_str());
	}

	DeleteFileA(oomFile.c_str());

	RemoveDirectoryA(pictures.c_str());
	RemoveDirectoryA((data + "\\graphics\\Custom").c_str());
	RemoveDirectoryA((data + "\\graphics").c_str());
	RemoveDirectoryA((data + "\\bare\\graphics\\Custom").c_str());
	RemoveDirectoryA((data + "\\bare\\graphics").c_str());
	RemoveDirectoryA((data + "\\bare").c_str());
	RemoveDirectoryA(data.c_str());

	printf("%d checks, %d failed\n", checksDone, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
