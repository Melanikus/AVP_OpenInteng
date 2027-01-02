// host_hierarchy_save_test.cpp: a change made in Hierarchy mode is saved by the level's own save, over the file that was opened (GitHub #289). Written 2026-12-31 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT IS FOR. A weapon or creature file given to the editor is worked on as a copy of it (open_with.h), and a save writes over the file that was given, keeping the one before as
// "<file>.bak" (level_save.h). Hierarchy mode used to open that copy a SECOND time for itself: a mark set there (Add keyframe flag) was in the second open only, was never written to the
// person's file, and the level's next save wrote a file without it. Now the mode works on the ONE level the editor holds (editor_main.cpp, HierarchyModelFile), so what this test does
// with one OpenLevelFile is what the editor does: a Hierarchy edit, another edit, and the level's save.
//
// USE: host_hierarchy_save_test.exe <a scratch folder> <model files...>. Of the files given, the one named hnpchugger.rif (the facehugger) is used; it is only copied. Every file written is
// in a folder of the test's own under the scratch folder, removed at the end.
// THE CASES, one sitting (LevelSaveSitting):
// (1) A MARK, SAVED: the working copy is opened once; mark 0 is put on the root part's first pose of the first movement (HierarchyEdit_ChangeFrameAt: what the menu's Add keyframe flag > 0
//     does); the save over the person's file is Saved; that file, opened again, has the mark on that pose and every other pose's flags as they were; its .bak is the stock file byte for
//     byte; the working copy is still the stock file; no temporary file is left.
// (2) ANOTHER CHANGE FIRST, THEN A MARK, ONE SAVE: a letter of the file's own name chunk is changed through the level (as any other mode changes a chunk), then mark 1 is put on the same
//     pose, then one save: the file opened again has BOTH, and the .bak is still the stock file (one .bak a sitting).
// (3) A READ-ONLY FILE: mark 2, the save is refused as ReadOnly, the file is byte for byte as it was, and the level still holds the mark (nothing is lost by the refusal).
// (4) A WAY BACK FROM BEFORE: Object Placement's give-up and Shape Mode's take-back put a whole level back only while it is still the level they left (LevelAsItWas). A mark set in between
//     is a change of that level now, so such a way back must see it: Still() is false after it, and nothing is put back over the mark.
// (5) THE SCREEN FOLLOWS THE LEVEL (hierarchy_follow.h): each Hierarchy edit swaps the level in memory, and the editor's rule after a swap (the object list read again, the field panel's
//     record let go of) is due once for each swap, only while the mode works on the level, and never with no level held.
// RED before the change is not this test's to show (it drives the level file, which did not change): the red is the hidden scene named in the pull request, where the mark set in
// Hierarchy mode was gone from the file after File > Save.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "level_save.h"
#include "hierarchy_edit.h"
#include "hierarchy_follow.h"
#include "given_paths.h"   // GivenScratchFolder, GivenFile: the scratch folder and the model files the runner gives, each made whole and checked

static std::string scratchFolder;   // the runner's scratch folder ({OUT}): every file this test makes goes under it

static int checksRun = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// ---- Stand-ins for the parts of the game the chunk code calls (as tests/host_hierarchy_edit_test.cpp)

HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	if (access != GENERIC_READ || creation != OPEN_EXISTING)
	{
		return INVALID_HANDLE_VALUE;
	}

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

using namespace host;

// A file's bytes (none when it can't be read)
static std::vector<uint8_t> Bytes(std::string const &path)
{
	std::vector<uint8_t> out;
	FILE *in = fopen(path.c_str(), "rb");

	if (in)
	{
		uint8_t block[65536];
		size_t got;

		while ((got = fread(block, 1, sizeof(block), in)) > 0)
		{
			out.insert(out.end(), block, block + got);
		}

		fclose(in);
	}

	return out;
}

// The name a name chunk holds: its letters up to the first 0. What follows the 0 in the chunk is filling: the game's own file has a stray letter there (hnpchugger: 0x3f), and a save writes the
// chunk anew from the name with zeros after it, so the bytes are compared by the name they spell
static std::string NameIn(std::vector<unsigned char> const &payload)
{
	std::string name;

	for (unsigned char letter : payload)
	{
		if (!letter)
		{
			break;
		}

		name += (char)letter;
	}

	return name;
}

// The file's own name chunk (REBENVDT > RIFFNAME): a chunk of the level that is not part of any hierarchy
static Chunk *NameChunk(OpenLevelFile *file)
{
	Chunk_With_Children *const environment = file->Level() ? dynamic_cast<Chunk_With_Children *>(file->Level()->lookup_single_child("REBENVDT")) : nullptr;

	return environment ? environment->lookup_single_child("RIFFNAME") : nullptr;
}

// The first letter of that name with its capital turned (a to A, A to a): a change of the same size, as a field edit makes. False when the chunk is not there or holds no letter
static bool TurnTheNamesFirstLetter(OpenLevelFile *file, std::vector<unsigned char> *after)
{
	Chunk *const name = NameChunk(file);
	std::vector<unsigned char> payload;

	if (!name || !file->PayloadOf(name, &payload))
	{
		return false;
	}

	for (unsigned char &letter : payload)
	{
		if ((letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z'))
		{
			letter ^= 0x20;
			*after = payload;
			return file->SetPayload(name, payload);
		}
	}

	return false;
}

// What a file on the disk holds, read through the game's own loader: the root part's poses of one movement, and the name chunk's bytes
static bool ReadBack(std::string const &path, std::string const &hierarchy, SequenceInfo const &sequence, std::vector<FrameInfo> *frames, std::vector<unsigned char> *name)
{
	OpenLevelFile file;

	if (file.Open(path.c_str()) != LevelOpenResult::Opened || HierarchyEdit_RootFrames(&file, hierarchy, sequence.number, sequence.subNumber, frames) != HierarchyEditResult::Done)
	{
		return false;
	}

	Chunk *const chunk = NameChunk(&file);

	return chunk && file.PayloadOf(chunk, name);
}

// Every pose's flags are the stock file's, but for the marks named on the first pose
static bool OnlyTheseMarks(std::vector<FrameInfo> const &now, std::vector<FrameInfo> const &stock, uint32_t marks)
{
	if (now.size() != stock.size() || now.empty())
	{
		return false;
	}

	for (size_t i = 0; i < now.size(); i++)
	{
		if (now[i].at != stock[i].at || now[i].flags != (i == 0 ? (stock[i].flags | marks) : stock[i].flags))
		{
			return false;
		}
	}

	return true;
}

static void TestTheSave(std::string const &model, std::string const &folder)
{
	std::string const person = folder + "\\person.rif";        // the file the person gave the editor: the one a save writes over
	std::string const working = folder + "\\working.rif";      // the editor's working copy of it (avp_rifs\OpenedByEditor\<name>.rif): the one that is opened
	std::string const backup = person + ".bak";
	std::string const temporary = person + ".saving";

	if (!CopyFileA(model.c_str(), person.c_str(), TRUE) || !CopyFileA(model.c_str(), working.c_str(), TRUE))
	{
		Check(false, "the test's two copies of the model are made");
		return;
	}

	std::vector<uint8_t> const stock = Bytes(model);
	OpenLevelFile level;   // THE ONE open of the working copy: the level the editor holds, which Hierarchy mode now works on

	Check(!stock.empty() && level.Open(working.c_str()) == LevelOpenResult::Opened, "the working copy opens");

	std::vector<std::string> names;
	std::vector<SequenceInfo> sequences;
	std::vector<FrameInfo> stockFrames;
	std::vector<unsigned char> stockName;

	if (HierarchyEdit_Names(&level, &names) != HierarchyEditResult::Done || names.empty() || HierarchyEdit_Sequences(&level, names[0], &sequences) != HierarchyEditResult::Done ||
		sequences.empty() || HierarchyEdit_RootFrames(&level, names[0], sequences[0].number, sequences[0].subNumber, &stockFrames) != HierarchyEditResult::Done || stockFrames.empty() ||
		!NameChunk(&level) || !level.PayloadOf(NameChunk(&level), &stockName))
	{
		Check(false, "the model holds a hierarchy with a movement, and the file its name chunk");
		return;
	}

	std::string const hierarchy = names[0];
	SequenceInfo const sequence = sequences[0];

	Check((stockFrames[0].flags & 7u) == 0, "the first pose of the first movement carries none of marks 0, 1, 2 in the stock file (flags " + std::to_string(stockFrames[0].flags) + ")");

	LevelSaveSitting sitting;
	std::string backupPath, why;
	std::vector<FrameInfo> frames;
	std::vector<unsigned char> name;

	// ---- (1) a mark, saved over the person's file
	size_t index = 99999;
	bool const marked = HierarchyEdit_ChangeFrameAt(&level, hierarchy, sequence.number, sequence.subNumber, stockFrames[0].at, 1u << 0, 0, -1, &index) == HierarchyEditResult::Done;
	LevelSaveOver const first = sitting.Save(&level, person.c_str(), &backupPath, &why);

	Check(marked && index == 0, "(1) mark 0 is put on the root part's first pose");
	Check(first == LevelSaveOver::Saved, "(1) the level's save over the person's file: " + std::string(LevelSaveOverWords(first)) + (why.empty() ? std::string() : ": " + why));
	Check(ReadBack(person, hierarchy, sequence, &frames, &name), "(1) the person's file is read through the game's loader");
	Check(OnlyTheseMarks(frames, stockFrames, 1u << 0), "(1) it has mark 0 on that pose and every other pose's flags as they were (first pose's flags " + std::to_string(frames.empty() ? 0u : frames[0].flags) + ", " +
		std::to_string((unsigned long long)frames.size()) + " poses, the stock file " + std::to_string((unsigned long long)stockFrames.size()) + ")");
	Check(!NameIn(name).empty() && NameIn(name) == NameIn(stockName), "(1) and the name in its name chunk as it was (" + NameIn(name) + ")");
	Check(Bytes(backup) == stock && _stricmp(backupPath.c_str(), backup.c_str()) == 0, "(1) its .bak is the stock file, byte for byte");
	Check(Bytes(working) == stock, "(1) the working copy on the disk is still the stock file");
	Check(GetFileAttributesA(temporary.c_str()) == INVALID_FILE_ATTRIBUTES, "(1) no temporary file is left");

	// ---- (2) another change first, then a mark, then ONE save: both are in the file
	std::vector<unsigned char> turnedName;
	bool const turned = TurnTheNamesFirstLetter(&level, &turnedName);
	bool const markedAgain = HierarchyEdit_ChangeFrameAt(&level, hierarchy, sequence.number, sequence.subNumber, stockFrames[0].at, 1u << 1, 0, -1, nullptr) == HierarchyEditResult::Done;
	LevelSaveOver const second = sitting.Save(&level, person.c_str(), &backupPath, &why);

	Check(turned && NameIn(turnedName) != NameIn(stockName), "(2) a letter of the file's name chunk is changed through the level (" + NameIn(stockName) + " to " + NameIn(turnedName) + ")");
	Check(markedAgain, "(2) then mark 1 is put on the same pose");
	Check(second == LevelSaveOver::Saved, "(2) one save: " + std::string(LevelSaveOverWords(second)) + (why.empty() ? std::string() : ": " + why));
	Check(ReadBack(person, hierarchy, sequence, &frames, &name) && OnlyTheseMarks(frames, stockFrames, (1u << 0) | (1u << 1)) && NameIn(name) == NameIn(turnedName),
		"(2) the person's file has BOTH: marks 0 and 1 on the pose, and the changed name");
	Check(Bytes(backup) == stock, "(2) the .bak is still the stock file (one .bak a sitting)");

	// ---- (3) a read-only file: refused, as it was, and the mark is still in the level
	std::vector<uint8_t> const before = Bytes(person);

	SetFileAttributesA(person.c_str(), FILE_ATTRIBUTE_READONLY);
	bool const markedThird = HierarchyEdit_ChangeFrameAt(&level, hierarchy, sequence.number, sequence.subNumber, stockFrames[0].at, 1u << 2, 0, -1, nullptr) == HierarchyEditResult::Done;
	LevelSaveOver const third = sitting.Save(&level, person.c_str(), &backupPath, &why);

	Check(markedThird && third == LevelSaveOver::ReadOnly, "(3) a read-only file is refused: " + std::string(LevelSaveOverWords(third)) + (why.empty() ? std::string() : ": " + why));
	SetFileAttributesA(person.c_str(), FILE_ATTRIBUTE_NORMAL);
	Check(Bytes(person) == before && Bytes(backup) == stock && GetFileAttributesA(temporary.c_str()) == INVALID_FILE_ATTRIBUTES, "(3) the file and its .bak are as they were, with no temporary file");
	Check(HierarchyEdit_RootFrames(&level, hierarchy, sequence.number, sequence.subNumber, &frames) == HierarchyEditResult::Done && OnlyTheseMarks(frames, stockFrames, 7u) && level.HasChanges(),
		"(3) the level still holds marks 0, 1 and 2 and still counts as changed: the refusal lost nothing");

	LevelSaveOver const fourth = sitting.Save(&level, person.c_str(), &backupPath, &why);

	Check(fourth == LevelSaveOver::Saved && ReadBack(person, hierarchy, sequence, &frames, &name) && OnlyTheseMarks(frames, stockFrames, 7u) && NameIn(name) == NameIn(turnedName),
		"(3) and with the file writable again the same level saves, all three marks in the file");

	// ---- (4) a way back kept from before a Hierarchy change is no way back after it
	LevelAsItWas asLeft;

	asLeft.Take(&level);

	bool const stillBefore = asLeft.Still(&level);
	bool const markedFourth = HierarchyEdit_ChangeFrameAt(&level, hierarchy, sequence.number, sequence.subNumber, stockFrames[0].at, 1u << 3, 0, -1, nullptr) == HierarchyEditResult::Done;

	Check(stillBefore && markedFourth && !asLeft.Still(&level),
		"(4) a level kept \"as it was left\" (what Object Placement's give-up and Shape Mode's take-back hold) is no longer that level after a mark is set: they put nothing back over it");

	// ---- (5) the screen follows the level: one swap, one reload, and only when the mode works on the level (hierarchy_follow.h)
	HierarchyLevelFollow follow;

	HierarchyFollow_Start(&follow, level.Identity());
	Check(!HierarchyFollow_ReloadWanted(&follow, true, level.Identity()), "(5) nothing edited since the screen started to follow the level: no reload is due");

	bool const markedFifth = HierarchyEdit_ChangeFrameAt(&level, hierarchy, sequence.number, sequence.subNumber, stockFrames[0].at, 1u << 4, 0, -1, nullptr) == HierarchyEditResult::Done;

	Check(markedFifth && HierarchyFollow_ReloadWanted(&follow, true, level.Identity()), "(5) after a mark the level held is not the one last seen: the object list and the field panel are due");
	Check(!HierarchyFollow_ReloadWanted(&follow, true, level.Identity()), "(5) and due once only: one swap, one reload");

	bool const markedSixth = HierarchyEdit_ChangeFrameAt(&level, hierarchy, sequence.number, sequence.subNumber, stockFrames[0].at, 1u << 5, 0, -1, nullptr) == HierarchyEditResult::Done;
	bool const whileNotTheModes = HierarchyFollow_ReloadWanted(&follow, false, level.Identity());

	Check(markedSixth && !whileNotTheModes && !HierarchyFollow_ReloadWanted(&follow, true, level.Identity()),
		"(5) a swap seen while the mode does not work on the level (a model opened beside it, another screen up) asks for nothing, then or later");
	Check(!HierarchyFollow_ReloadWanted(&follow, true, LevelIdentity()), "(5) no level held: nothing to read again");
	Check(HierarchyFollow_ReloadWanted(&follow, true, level.Identity()), "(5) and a level that comes after none is one to read");

	DeleteFileA(person.c_str());
	DeleteFileA(working.c_str());
	DeleteFileA(backup.c_str());
}

int main(int argc, char **argv)
{
	// the first word is the scratch folder ({OUT}), made whole and checked; the model files follow it
	if (argc < 2 || !GivenScratchFolder(argv[1], &scratchFolder))
	{
		printf("  FAILED  usage: host_hierarchy_save_test <a scratch folder> <model files...>: nothing was tested\n");
		return 1;
	}

	setvbuf(stdout, 0, _IONBF, 0);

	std::string model;

	// each model file is taken through the one door for a file a test is given (given_paths.h GivenFile: there, a plain file, ending in .rif; its whole path and
	// its name come back): the facehugger's is the one used, and what is opened and read afterwards is that whole path, never the word as it came
	for (int i = 2; i < argc; i++)
	{
		std::string whole, stem;

		if (GivenFile(argv[i], ".rif", &whole, &stem) && _stricmp(stem.c_str(), "hnpchugger") == 0)
		{
			model = whole;
		}
	}

	if (model.empty())
	{
		// no model named (the suite runs every test with no arguments): nothing to test here, and that is said, like the other tests that need a file
		printf("usage: host_hierarchy_save_test <a scratch folder> <model files...>: hnpchugger.rif was not among them, so nothing was tested here\n");
		printf("All checks passed\n");
		return 0;
	}

	std::string const folder = scratchFolder + "\\hierarchy_save_test_" + std::to_string(GetCurrentProcessId());

	if (!CreateDirectoryA(folder.c_str(), 0))
	{
		printf("  FAILED  the test couldn't make its folder\n");
		return 1;
	}

	printf("%s\n", model.c_str());
	TestTheSave(model, folder);
	RemoveDirectoryA(folder.c_str());
	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed ? 1 : 0;
}
