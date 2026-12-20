// The allocation-failure sweep (tests/oom_sweep.h) over opening a level, Texture Map's Rename texture... and Replace texture..., and Import
// texture (openinteng/engine/files/level_file.h Open, openinteng/modes/texture-map/bitmap_edit.h, openinteng/modes/texture-map/texture_import.h). Written 2026-12-12 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Modified 2026-12-14 for the AvP port: Import texture.
//
// USE: host_oom_bitmap_edit_test.exe <a stock level .rif> <a scratch folder>. The level is only read. Everything written goes in the scratch
// folder's "game" folder ("game-<k>" for the k-th sweep), emptied before each start. Each of the eight sweeps runs in a process of its own, side
// by side: the program runs itself again with "--sweep <k>" added (0 to 7, in the order below, One then From), which sweeps only the k-th.
// THE ACTIONS, each swept in both of oom_sweep.h's modes (one block refused; every block from it on refused):
//  1. Open a level: a new OpenLevelFile opens the level, as File > Open does;
//  2. Rename texture: a picture of the level's own (an entry added and its file saved, as host_bitmap_edit_test's case 2 makes one) renamed;
//  3. Replace texture: the level's first entry, a stock picture, pointed at a new file of the level's own;
//  4. Import texture: a picture of two halves (a .bmp made in the "game" folder at the start) imported as a new texture of the level's own.
// Each run passes only when the action is Done, or says no in words with the level and the "game" folder exactly as they were. A bad_alloc
// that comes out of the action fails: in the editor it would close it.
// The words of a refusal are never empty for these three actions: OpenWords (below) and BitmapEditWords (openinteng/modes/texture-map/bitmap_edit.cpp) give
// words for every result, so the sweep's "said no with no words" can't be met here; the sweep still checks it, for the actions that follow.
// RED FIRST: at 492577fb, Rename texture and Replace texture fail where BitmapRename_InImage's copy of the level is refused
// (model/bitmap_add.cpp, the reserve and the inserts): the bad_alloc comes out of BitmapEdit_Rename / BitmapEdit_Replace, and the new
// picture's file is left. That is the sweep's positive control.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <memory>
#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "bitmap_add.h"
#include "bitmap_edit.h"
#include "rim_save.h"
#include "texture_import.h"
#include "given_paths.h"   // the level and the scratch folder from the command line, made whole and checked
#include "oom_sweep.h"     // the program's operator new: this is the one file of this program that includes it

// ---- Stand-ins for the parts of the game the chunk code calls (as host_bitmap_edit_test's)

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

// The picture Import texture reads: a 24-bit .bmp, red on the left and blue on the right (as host_texture_import_test makes it)
static void Put(std::vector<uint8_t> *to, uint32_t value, int bytes)
{
	for (int i = 0; i < bytes; i++)
	{
		to->push_back((uint8_t)(value >> (8 * i)));
	}
}

static std::vector<uint8_t> HalvesBmp(uint32_t width, uint32_t height)
{
	uint32_t const row = (width * 3 + 3) & ~3u;
	std::vector<uint8_t> bmp = { 'B', 'M' };

	Put(&bmp, 54 + row * height, 4);
	Put(&bmp, 0, 4);
	Put(&bmp, 54, 4);
	Put(&bmp, 40, 4);
	Put(&bmp, width, 4);
	Put(&bmp, height, 4);
	Put(&bmp, 1, 2);
	Put(&bmp, 24, 2);
	Put(&bmp, 0, 4);
	Put(&bmp, row * height, 4);
	Put(&bmp, 2835, 4);
	Put(&bmp, 2835, 4);
	Put(&bmp, 0, 4);
	Put(&bmp, 0, 4);

	for (uint32_t y = 0; y < height; y++)
	{
		for (uint32_t x = 0; x < width; x++)
		{
			bool const left = x < width / 2;

			bmp.push_back(left ? 0 : 255);   // blue
			bmp.push_back(0);                // green
			bmp.push_back(left ? 255 : 0);   // red
		}

		for (uint32_t pad = width * 3; pad < row; pad++)
		{
			bmp.push_back(0);
		}
	}

	return bmp;
}

static bool WriteAll(std::string const &path, std::vector<uint8_t> const &bytes)
{
	FILE *file = fopen(path.c_str(), "wb");

	if (!file)
	{
		return false;
	}

	bool const written = fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();

	return fclose(file) == 0 && written;
}

// The open's answer in words (the editor says its own, editor_main's NotHeldWords; these are the result's names)
static char const *OpenWords(LevelOpenResult result)
{
	switch (result)
	{
	case LevelOpenResult::Opened:
		return "opened";
	case LevelOpenResult::NoPath:
		return "no path";
	case LevelOpenResult::CantRead:
		return "the file couldn't be read whole";
	case LevelOpenResult::LoaderRefused:
		return "the game's loader refused it";
	case LevelOpenResult::ChangedWhileOpening:
		return "the file changed while it was opened";
	case LevelOpenResult::DoesntPair:
		return "its chunks don't pair with the file's";
	case LevelOpenResult::TooManyChunks:
		return "too many chunks";
	case LevelOpenResult::NothingOpen:
		return "nothing open";
	}

	return "an answer with no words";
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	oom::NoErrorReports();   // no test raises a Windows error report
	signal(SIGABRT, oom::SayAborted);

	std::string levelPath, levelName, scratch;

	if (argc < 3 || !GivenFile(argv[1], ".rif", &levelPath, &levelName) || !GivenScratchFolder(argv[2], &scratch))
	{
		printf("  FAILED  give a stock level (a .rif file that is there) and a scratch folder (a plain folder, made when missing): nothing was tested\n");
		return 1;
	}

	OpenLevelFile::SetCantPutBack(oom::NoteHalfMade);

	// each sweep's own "game" folder: the sweeps run side by side (oom_sweep.h, SweepsInProcessesOfTheirOwn)
	int const asked = oom::SweepAsked(argc, argv);
	std::string const data = scratch + "\\game" + (asked >= 0 ? "-" + std::to_string(asked) : std::string());
	std::string const levelFile = levelName + ".RIF";   // the name the editor knows the level by: its own pictures go in graphics\Custom\<levelName>
	std::unique_ptr<OpenLevelFile> level;
	std::string why;

	// ---- 1. Open a level
	oom::Action open;

	open.name = "Open a level";
	open.level = [&]() { return level.get(); };
	open.start = [&](std::string *said) {
		oom::Fresh(&level);
		*said = "the scratch folder";
		return true;
	};
	open.run = [&]() {
		LevelOpenResult result;

		{
			oom::Window counted;
			result = level->Open(levelPath.c_str());
		}

		oom::Ended ended;
		ended.end = result == LevelOpenResult::Opened ? oom::End::Done : oom::End::Refused;
		ended.why = OpenWords(result);
		return ended;
	};

	// The start both texture actions share: a new level opened, the "game" folder empty
	auto openAndEmpty = [&](std::string *said) {
		oom::Fresh(&level);

		if (level->Open(levelPath.c_str()) != LevelOpenResult::Opened || !level->Level())
		{
			*said = "the game's loader didn't take " + levelPath;
			return false;
		}

		if (!oom::EmptyFolder(scratch, data))
		{
			*said = "the folder " + data + " couldn't be emptied";
			return false;
		}

		return true;
	};

	// ---- 2. Rename texture: a picture of the level's own, made at the start, renamed
	std::string ownEntry;
	std::vector<uint8_t> const ownBytes = { 'R', 'I', 'M', ' ', 'o', 'w', 'n', 1, 2, 3 };
	std::string const renamedTo = "OomPic2";
	oom::Action rename;

	if (!host::RimSave_EntryName(levelFile, "OomPic", &ownEntry, &why))
	{
		oom::Say(false, "the import's name for OomPic: " + why);
	}

	rename.name = "Rename texture";
	rename.level = [&]() { return level.get(); };
	rename.folders = { data };
	rename.start = [&](std::string *said) {
		if (!openAndEmpty(said))
		{
			return false;
		}

		std::vector<char> image, withOwn;
		int32_t index = -1;
		std::string saved;

		if (!level->BuildLevel(image) || model::BitmapAdd_ToImage(image, ownEntry, 128, 128, &withOwn, &index, said) != model::BitmapAddResult::Added ||
			level->ReplaceLevel(withOwn) != LevelOpenResult::Opened)
		{
			*said = "the level's own picture couldn't be added to its list: " + *said;
			return false;
		}

		if (host::RimSave_New(data, ownEntry, ownBytes, &saved, said) != host::RimSaveResult::Saved)
		{
			*said = "the level's own picture couldn't be saved: " + *said;
			return false;
		}

		return true;
	};
	rename.run = [&]() {
		std::string newEntry, said;
		host::BitmapEditResult result;

		{
			oom::Window counted;
			result = host::BitmapEdit_Rename(level.get(), data, levelFile, ownEntry, renamedTo, &newEntry, &said);
		}

		oom::Ended ended;
		ended.end = result == host::BitmapEditResult::Done ? oom::End::Done : oom::End::Refused;
		ended.why = std::string(host::BitmapEditWords(result)) + (said.empty() ? "" : ": " + said);
		return ended;
	};

	// ---- 3. Replace texture: the first entry, a stock picture, pointed at a new file of the level's own
	std::string stockEntry;
	std::vector<uint8_t> const replacement = { 'R', 'I', 'M', ' ', 'n', 'e', 'w', 9, 8, 7, 6 };
	std::string const replacedBy = "OomNew";
	oom::Action replace;

	replace.name = "Replace texture";
	replace.level = [&]() { return level.get(); };
	replace.folders = { data };
	replace.start = [&](std::string *said) {
		if (!openAndEmpty(said))
		{
			return false;
		}

		std::vector<char> image;
		std::vector<model::BitmapListEntry> entries;

		if (!level->BuildLevel(image) || !model::BitmapList_Entries(image, &entries) || entries.empty())
		{
			*said = "the level's list of pictures couldn't be read";
			return false;
		}

		stockEntry = entries[0].name;
		return true;
	};
	replace.run = [&]() {
		std::string newEntry, said;
		host::BitmapEditResult result;

		{
			oom::Window counted;
			result = host::BitmapEdit_Replace(level.get(), data, levelFile, stockEntry, replacement, replacedBy, &newEntry, &said);
		}

		oom::Ended ended;
		ended.end = result == host::BitmapEditResult::Done ? oom::End::Done : oom::End::Refused;
		ended.why = std::string(host::BitmapEditWords(result)) + (said.empty() ? "" : ": " + said);
		return ended;
	};

	// ---- 4. Import texture: a picture, written into the "game" folder at the start, made a new texture of the level's own
	std::vector<uint8_t> const halves = HalvesBmp(64, 32);
	std::string const picture = data + "\\halves.bmp";
	oom::Action importing;

	importing.name = "Import texture";
	importing.level = [&]() { return level.get(); };
	importing.folders = { data };
	importing.start = [&](std::string *said) {
		if (!openAndEmpty(said))
		{
			return false;
		}

		if (!WriteAll(picture, halves))
		{
			*said = "the picture to import couldn't be written";
			return false;
		}

		return true;
	};
	importing.run = [&]() {
		host::TextureImportChoice choice;
		host::TextureImportDone done;
		std::string said;
		host::TextureImportResult result;

		choice.picture = std::wstring(picture.begin(), picture.end());
		choice.name = "OomIn";
		choice.side = 128;
		choice.mode = model::ImageFitMode::Fit;

		{
			oom::Window counted;
			result = host::TextureImport_Make(level.get(), levelFile, data, choice, &done, &said);
		}

		oom::Ended ended;
		ended.end = result == host::TextureImportResult::Imported ? oom::End::Done : oom::End::Refused;
		ended.why = std::string(host::TextureImportResultWords(result)) + (said.empty() ? "" : ": " + said);
		return ended;
	};

	// ---- the sweeps, each action in both modes, each sweep in a process of its own (oom_sweep.h, SweepInItsOwnProcess): the program's own run
	// starts a child for each, and a child (asked with "--sweep <k>") runs only its own
	struct OneSweep
	{
		oom::Action const *action;
		oom::Mode mode;
	};

	OneSweep const sweeps[] = { { &open, oom::Mode::One }, { &open, oom::Mode::From }, { &rename, oom::Mode::One }, { &rename, oom::Mode::From },
	                            { &replace, oom::Mode::One }, { &replace, oom::Mode::From }, { &importing, oom::Mode::One }, { &importing, oom::Mode::From } };
	int const sweepCount = (int)(sizeof(sweeps) / sizeof(sweeps[0]));

	if (asked < 0)
	{
		std::vector<std::string> names;

		for (OneSweep const &one : sweeps)
		{
			names.push_back(one.action->name + " (" + oom::ModeWords(one.mode) + ")");
		}

		oom::SweepsInProcessesOfTheirOwn(names, scratch);

		// a child stopped on its way leaves its own folder: it goes too
		for (int k = 0; k < sweepCount; k++)
		{
			std::string const left = scratch + "\\game-" + std::to_string(k);

			oom::DeleteBelow(left);
			RemoveDirectoryA(left.c_str());
		}
	}
	else if (asked < sweepCount)
	{
		oom::Sweep(*sweeps[asked].action, sweeps[asked].mode);
	}
	else
	{
		oom::Say(false, "--sweep names no sweep of this program (0 to " + std::to_string(sweepCount - 1) + "): nothing was swept");
	}

	// ---- the test's own files go (the level was never saved). The last level is let go as Fresh lets one go: one a bad_alloc left half-made
	// is kept until the program ends (oom_sweep.h, HalfMade), never destroyed here; the new one Fresh makes goes at once
	oom::Fresh(&level);
	level.reset();
	oom::DeleteBelow(data);
	RemoveDirectoryA(data.c_str());

	printf("%d checks, %d failed\n", oom::linesOk + oom::linesFailed, oom::linesFailed);
	return oom::linesFailed == 0 ? 0 : 1;
}
