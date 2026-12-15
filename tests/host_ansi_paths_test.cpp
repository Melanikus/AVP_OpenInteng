// The test of a game folder whose name has a letter outside ASCII (c with a cedilla, U+00E7), for the paths the editor holds as text. Written 2026-12-12
// by Melanikus for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// (Not host_code_page_test: that one guards the editor's wide-to-ANSI calls on a PC whose code page is UTF-8. This one is about the ANSI paths read back.)
//
// WHY: every path the editor holds as text is in the ANSI code page. The program's folder comes from GetModuleFileNameA, DataFolder= from
// GetPrivateProfileStringA, the first-launch pick and the command line through WideCharToMultiByte(CP_ACP), and Documents from SHGetFolderPathA. A few
// readers took such a path back as UTF-8, and a letter outside ASCII then gave them no path at all. The ANSI c-cedilla is one byte, 0xE7 in Windows-1252,
// and is not UTF-8. So, in a game folder with that letter, Texture Map's own pictures read as nobody's, and Rename texture was refused for every one; and the sound
// import's writer (NewFile_Save) refused every file.
//
// USE: host_ansi_paths_test.exe <Invasion .rif>. The level is only read. The test makes its own data folder in the folder it runs in, named
// ansi_paths_test_<c-cedilla>_<process id> (it stops if that is there already), and deletes what it made at the end. No word it's given becomes a path it
// writes to.
// THE CASES:
//  0. the case itself: this machine's ANSI code page has the c-cedilla (Windows-1252 has it, on a Western or Brazilian Windows and on GitHub's Windows
//     runners); the folder's ANSI name holds a byte outside ASCII for it, and names the folder made from the wide name. A code page without it fails the
//     test in words, and so does a UTF-8 ANSI code page (where the two readings agree): the case can't be made there;
//  1. a picture of the level's own, made as the import makes one (an entry added, its file saved by RimSave_New, which read ANSI already): BitmapEdit_IsOwn
//     must say it is the level's own;
//  2. RENAME it: Done, the list naming the new file at the SAME index, the new file holding the old one's bytes;
//  3. NewFile_Save (the sound import's writer, and Export map's) saves a file below the folder, read back with the same bytes.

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
#include "new_file_save.h"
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

// ---- Stand-ins for the parts of the game the chunk code calls: files are read by Windows' own (as host_bitmap_edit_test's)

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

// A file's bytes, for the checks, read by its ANSI name (fopen reads the name as the "A" functions do). Not named after a Windows call: Snyk Code joins
// functions by their names across the whole repository (host_bitmap_edit_test's BytesOfFile says why)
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
		printf("  FAILED  usage: host_ansi_paths_test <Invasion .rif>\n");
		return 1;
	}

	// ---- 0. THE CASE: the folder's name made wide, then in this machine's ANSI code page, a letter that code page hasn't got refused (never a look-alike)
	wchar_t here[MAX_PATH] = L"";
	DWORD const hereLength = GetCurrentDirectoryW(MAX_PATH, here);

	if (hereLength == 0 || hereLength >= MAX_PATH)
	{
		printf("  FAILED  the test couldn't read the folder it runs in\n");
		return 1;
	}

	std::wstring const wideData = std::wstring(here) + L"\\ansi_paths_test_\u00e7_" + std::to_wstring(GetCurrentProcessId());
	char narrow[MAX_PATH] = "";
	BOOL lost = FALSE;

	if (GetACP() == CP_UTF8)
	{
		printf("  FAILED  this machine's ANSI code page is UTF-8 (65001), where a path's ANSI text and its UTF-8 text are the same: the case can't be made here\n");
		return 1;
	}

	int const made = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, wideData.c_str(), -1, narrow, (int)sizeof(narrow), nullptr, &lost);

	if (made <= 0 || lost)
	{
		printf("  FAILED  this machine's ANSI code page (%u) has no letter for \"\\u00e7\", so a game folder with it can't be named in it: the case can't be made "
			"here\n", GetACP());
		return 1;
	}

	std::string const data = narrow;
	bool outsideAscii = false;

	for (char const letter : data)
	{
		outsideAscii = outsideAscii || (unsigned char)letter >= 0x80;
	}

	Check(outsideAscii, "the folder's ANSI name (code page " + std::to_string(GetACP()) + ") holds a byte outside ASCII for the letter");

	if (!CreateDirectoryW(wideData.c_str(), NULL))
	{
		printf("  FAILED  the test couldn't make its folder (is it there already?)\n");
		return 1;
	}

	DWORD const kind = GetFileAttributesA(data.c_str());

	Check(kind != INVALID_FILE_ATTRIBUTES && (kind & FILE_ATTRIBUTE_DIRECTORY), "the ANSI name names the folder made from the wide one");

	std::string const pictures = data + "\\graphics\\Custom\\Invasion";
	OpenLevelFile level;

	if (level.Open(argv[1]) != LevelOpenResult::Opened || !level.Level())
	{
		Check(false, "the game's loader takes Invasion");
		RemoveDirectoryW(wideData.c_str());
		return 1;
	}

	std::string const levelFile = "Invasion.RIF";
	std::string why, newEntry, saved, ownEntry;

	// ---- 1. a picture of the level's own, as the import makes one
	std::vector<uint8_t> const ownBytes = { 'R', 'I', 'M', ' ', 'o', 'w', 'n', 1, 2, 3 };
	std::vector<char> image, withOwn;
	int32_t ownIndex = -1;

	Check(host::RimSave_EntryName(levelFile, "TestPic", &ownEntry, &why) && ownEntry == "Custom\\Invasion\\TestPic.RIM", "the import's name: " + ownEntry);
	Check(level.BuildLevel(image) && model::BitmapAdd_ToImage(image, ownEntry, 128, 128, &withOwn, &ownIndex, &why) == model::BitmapAddResult::Added &&
		level.ReplaceLevel(withOwn) == LevelOpenResult::Opened, "its entry is added, through the game's loader (index " + std::to_string(ownIndex) + ")");
	Check(host::RimSave_New(data, ownEntry, ownBytes, &saved, &why) == host::RimSaveResult::Saved, "its file is saved in the folder: " + why);
	Check(host::BitmapEdit_IsOwn(data, levelFile, ownEntry), "it is the level's own picture, in a game folder whose name has the letter");

	// ---- 2. RENAME it
	host::BitmapEditResult const renamed = host::BitmapEdit_Rename(&level, data, levelFile, ownEntry, "TestPic2", &newEntry, &why);
	std::vector<model::BitmapListEntry> const entries = EntriesOf(level);
	std::vector<uint8_t> copied;

	Check(renamed == host::BitmapEditResult::Done && newEntry == "Custom\\Invasion\\TestPic2.RIM", std::string("Rename texture: ") + host::BitmapEditWords(renamed) +
		" (" + why + ")");
	Check(Named(entries, "Custom\\Invasion\\TestPic2.RIM") && Named(entries, "Custom\\Invasion\\TestPic2.RIM")->index == ownIndex && !Named(entries, ownEntry),
		"the list names the new file at the SAME index, and the old name is gone");
	Check(BytesOfFile(pictures + "\\TestPic2.RIM", &copied) && copied == ownBytes, "the new file holds the old one's bytes");

	// ---- 3. NewFile_Save: the sound import's writer, below the same folder
	std::vector<uint8_t> const soundBytes = { 'R', 'I', 'F', 'F', 4, 0, 0, 0, 'W', 'A', 'V', 'E' };
	std::vector<uint8_t> soundBack;
	host::NewFileSaved const soundSaved = host::NewFile_Save(data, { "sound", "CodepageTest" }, "test.wav", soundBytes, "sound\\CodepageTest\\test.wav",
		soundBytes.size() + 1, "Load sound", &why);

	Check(soundSaved == host::NewFileSaved::Made, "NewFile_Save saves sound\\CodepageTest\\test.wav in the folder (" + why + ")");
	Check(BytesOfFile(data + "\\sound\\CodepageTest\\test.wav", &soundBack) && soundBack == soundBytes, "and it holds the bytes given");

	// ---- the test's own files go (by their ANSI names, as they were made)
	for (char const *one : { "\\TestPic.RIM", "\\TestPic2.RIM" })
	{
		DeleteFileA((pictures + one).c_str());
	}

	DeleteFileA((data + "\\sound\\CodepageTest\\test.wav").c_str());
	RemoveDirectoryA((data + "\\sound\\CodepageTest").c_str());
	RemoveDirectoryA((data + "\\sound").c_str());
	RemoveDirectoryA(pictures.c_str());
	RemoveDirectoryA((data + "\\graphics\\Custom").c_str());
	RemoveDirectoryA((data + "\\graphics").c_str());
	RemoveDirectoryW(wideData.c_str());

	printf("%d checks, %d failed\n", checksDone, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
