// The test of a save whose replace fails (openinteng/engine/level/level_save.cpp, AfterAFailedReplace), and of a save while the editor closes on purpose. Written 2026-12-12 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: host_level_save_replace_test.exe <Invasion .rif> <a scratch folder>. The stock level is only copied: every file written is in a folder of the test's own inside the scratch
// folder, removed at the end.
//
// WHY. A save writes the level to "<file>.saving", then Windows' ReplaceFile puts it in place of the file. ReplaceFile can fail AFTER it has moved the file that was there out of the
// way. Windows' documentation of ReplaceFile says:
//   - ERROR_UNABLE_TO_MOVE_REPLACEMENT (1176): with a backup name, both files keep their names; with none, the file replaced is GONE and the new one keeps its own name;
//   - ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 (1177): the file replaced is under another name (the backup's, when one was given), and the new one keeps its own name;
//   - ERROR_UNABLE_TO_REMOVE_REPLACED (1175): both files keep their names.
// Until 2026-12-12 the save deleted the ".saving" after ANY failed replace, and at a sitting's first save it deleted the backup and tried again first: after a 1176 or a 1177 that
// deleted the only copies of the level on the disk.
//
// HOW. The replace step is the test's own (put_in_place.h PutInPlace_TestsStep): it leaves the files exactly as the documentation says for each error, then fails with it. In each case the
// level is a copy of Invasion with gARAGDOR's links cut from 7 to 6 (the edit), saved over the copy, and the disk is looked at after:
//   (A) a later save, 1176: the level file is gone. The save finishes the move: Saved, the file holds the edit.
//   (B) a sitting's first save, 1177: the level file is under the backup's name. The save finishes the move: Saved, the file holds the edit, its .bak the level as it was.
//   (C) a later save, 1175, and a first save, 1176 with a backup name: nothing moved. Refused, the file as it was, no ".saving" left (the edit is still in the editor).
//   (D) a later save, 1176, and the level file's name taken by a folder: the move can't be finished. Refused with ReplaceLeftFiles, NOTHING deleted, the ".saving" holding
//       the edit and named in the words.
//   (E) a later save, 1176, and no memory at all from the failure on: refused with ReplaceLeftFiles, no exception out, NOTHING deleted, the ".saving" holding the edit.
//   (F) a sitting's first save with a "<file>.bak.saving" already there (an earlier failed save's): refused before the replace, both files as they were, the words naming it.
//   (G) a sitting's first save with a READ-ONLY older .bak (the real ReplaceFile): Saved, the older .bak never deleted or written over, and the words name
//       "<file>.bak.saving", where the level as it was is; a later save of the sitting names no .bak.
//   (H) (D)'s leftover, the level file's name free again, and a later save: the ".saving" may be the only copy of the edit, so the save is refused before anything is
//       written, the ".saving" byte-same and named.
//   (I) the same with a file at the level file's name again that isn't as this editor left it (another program's bytes): refused too, both files byte-same.
//   (K) a sitting's first save with the level file gone and the level as it was kept under "<file>.bak.saving" (what a first save's ReplaceLeftFiles leaves, once the
//       mapper has kept the ".saving" elsewhere): Saved, and the save names the ".bak.saving".
//   (J) a sitting's first save, a later save and a view copy while the editor closes on purpose (LevelSave_RefuseWhile says yes): each refused with Closing before anything is
//       read or written, the level file byte-same and no ".saving", ".bak" or view copy made. Its positive control: with no close under way, the same first save is made.
//   (M) THE REPLACE UNDER WAY (put_in_place.h): a sitting's first save's replace is marked while the replace step runs, the mark naming the level's ".saving" and ".bak.saving"
//       by file name (no folder), and none is under way after the save. Then a close that begins while the save is being made (after its first look, once the mark is up):
//       refused with Closing just before the replace, the step never called, the level file byte-same and no ".saving" left.
// THE RULE EVERY CASE CHECKS: the edit is always somewhere on the disk and named (the level file after a save that was made, or a file the refusal's words name), or the
// refusal left the level file as it was.
// RED: with level_save.cpp as published until 2026-12-12 (its ReplaceFileA calls through the same step), (A), (B) and (D) end with the edit on no file at all, (B) with the level as
// it was on none either, and (E)'s bad_alloc comes out of the save. At 8ecf37fd (a ".saving" deleted at the save's first step whatever it was), (H)'s save is made over its
// leftover and (I)'s deletes it, and (K)'s save names no file. (J)'s red: with the close's refusal taken out of LevelSave_Over and the view copy's write, the save is made and
// the level file changes, and the view copy is written. (M)'s red: with level_save.cpp's refusal at the mark taken out, the replace step is called (and fails, 1175).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include <string>
#include <vector>

#include <windows.h>

#include "level_file.h"
#include "level_chunks.h"   // ReadModuleLinks and ModuleIdOfIndex (LinksIn, CutLinks)
#include "level_save.h"
#include "put_in_place.h"   // PutInPlace_TestsStep: the replace step the save uses, swapped for the test's
#include "module_links.h"
#include "object_edit.h"
#include "given_paths.h"   // the scratch folder from the command line, made whole and checked
#include "oom_sweep.h"     // the program's operator new ((E) refuses every block with it) and no Windows error report: the one file of this program that includes it

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// what the game's chunk code calls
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

int32_t const kGarage = 54;   // gARAGDOR's object number on Invasion (host_level_save_test), with 7 links in the stock level
int const kLinksAsItWas = 7;
int const kLinksEdited = 6;

static bool There(std::string const &path)
{
	return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

static std::vector<char> Bytes(std::string const &path)
{
	std::vector<char> out;

	oom::BytesOfFile(path, &out);
	return out;
}

// gARAGDOR's link count in a level file: -1 when it isn't there or does not load
static int LinksIn(std::string const &path)
{
	OpenLevelFile level;
	std::vector<host::LinkItem> items;

	if (!There(path) || level.Open(path.c_str()) != LevelOpenResult::Opened || !level.Level() || !host::ReadModuleLinks(level.Level(), kGarage, &items))
	{
		return -1;
	}

	return (int)items.size();
}

// gARAGDOR's links cut to their first `keep` items (no branch reaches past them), through the editor's own SetModuleLinks (as host_level_save_test)
static bool CutLinks(OpenLevelFile *open, size_t keep)
{
	std::vector<host::LinkItem> items;
	uint8_t id[8];

	if (!host::ReadModuleLinks(open->Level(), kGarage, &items) || items.size() < keep || !host::ModuleIdOfIndex(open->Level(), kGarage, id))
	{
		return false;
	}

	std::vector<host::ModuleLinkItem> kept;

	for (size_t i = 0; i < keep; i++)
	{
		host::ModuleLinkItem const one = { items[i].objectIndex, items[i].branchNo > (int32_t)keep ? (int32_t)keep : items[i].branchNo, items[i].flags, items[i].spare };

		kept.push_back(one);
	}

	return host::SetModuleLinks(open, id, kept.data(), kept.size()) == host::ObjectEditResult::Done;
}

// Every file in a case's folder deleted (read-only ones too), any folder in it removed (D's), then the folder: the names come from the folder itself
static void RemoveTheFolder(std::string const &folder)
{
	WIN32_FIND_DATAA found;
	HANDLE const walk = FindFirstFileA((folder + "\\*").c_str(), &found);

	if (walk != INVALID_HANDLE_VALUE)
	{
		do
		{
			std::string const path = folder + "\\" + found.cFileName;

			if (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY))
			{
				SetFileAttributesA(path.c_str(), FILE_ATTRIBUTE_NORMAL);
				DeleteFileA(path.c_str());
			}
			else if (strcmp(found.cFileName, ".") != 0 && strcmp(found.cFileName, "..") != 0)
			{
				RemoveDirectoryA(path.c_str());
			}
		} while (FindNextFileA(walk, &found));

		FindClose(walk);
	}

	RemoveDirectoryA(folder.c_str());
}

// THE TEST'S REPLACE STEP: the files left as Windows' documentation says for each error, then the failure
enum class Fail
{
	Code1175,               // ERROR_UNABLE_TO_REMOVE_REPLACED: both files keep their names
	Code1176,               // ERROR_UNABLE_TO_MOVE_REPLACEMENT: with a backup name both keep their names; with none the file replaced is gone
	Code1177,               // ERROR_UNABLE_TO_MOVE_REPLACEMENT_2: the file replaced is under the backup's name (or another name when none was given)
	Code1176ThenAFolder,    // 1176 with no backup name, and then a folder takes the file's name (so the move can't be finished)
	Code1176ThenNoMemory,   // 1176 with no backup name, and from then on every block of memory refused until the save returns
};

static Fail failing = Fail::Code1175;
static int replaceCalls = 0;
static int marksAtReplace = -1;            // (M): how many replaces were under way when the step was called (put_in_place.h), and their words
static char wordsAtReplace[2048] = "";

static int __stdcall FailingReplace(char const *replaced, char const *replacement, char const *backup, unsigned long, void *, void *)
{
	replaceCalls++;
	marksAtReplace = host::PutInPlace_TheMarks().underWay.load();
	wordsAtReplace[0] = 0;
	host::PutInPlace_AddUnderWayWords(wordsAtReplace, sizeof(wordsAtReplace));

	if (GetFileAttributesA(replaced) == INVALID_FILE_ATTRIBUTES || GetFileAttributesA(replacement) == INVALID_FILE_ATTRIBUTES)
	{
		SetLastError(ERROR_FILE_NOT_FOUND);   // as Windows: a file to replace, or to replace it with, that isn't there
		return 0;
	}

	DWORD code = 0;

	switch (failing)
	{
	case Fail::Code1175:
		code = ERROR_UNABLE_TO_REMOVE_REPLACED;
		break;

	case Fail::Code1176:
		if (!backup)
		{
			DeleteFileA(replaced);
		}

		code = ERROR_UNABLE_TO_MOVE_REPLACEMENT;
		break;

	case Fail::Code1177:
		MoveFileExA(replaced, backup ? backup : (std::string(replaced) + ".elsewhere").c_str(), 0);
		code = ERROR_UNABLE_TO_MOVE_REPLACEMENT_2;
		break;

	case Fail::Code1176ThenAFolder:
		DeleteFileA(replaced);
		CreateDirectoryA(replaced, nullptr);
		code = ERROR_UNABLE_TO_MOVE_REPLACEMENT;
		break;

	case Fail::Code1176ThenNoMemory:
		DeleteFileA(replaced);
		oom::Ready(1, oom::Mode::From);   // the save's very next block, and every one after it, refused: memory gone for good
		oom::armed = true;
		code = ERROR_UNABLE_TO_MOVE_REPLACEMENT;
		break;
	}

	SetLastError(code);   // last, as Windows leaves it: the calls above set their own
	return 0;
}

// A case: its own folder with the stock level copied in as Level.rif, opened, and the edit made (gARAGDOR's links cut to 6)
struct Case
{
	std::string folder;
	std::string target;
	std::vector<char> asItWas;
	OpenLevelFile open;
};

static bool Prepare(Case *one, std::string const &scratch, std::string const &stock, char const *name)
{
	one->folder = scratch + "\\" + name;
	one->target = one->folder + "\\Level.rif";

	if (There(one->folder) || !CreateDirectoryA(one->folder.c_str(), nullptr) || !CopyFileA(stock.c_str(), one->target.c_str(), TRUE))
	{
		Check(false, std::string(name) + ": its folder is already there, or the level can't be copied into it");
		return false;
	}

	one->asItWas = Bytes(one->target);

	bool const ready = !one->asItWas.empty() && one->open.Open(one->target.c_str()) == LevelOpenResult::Opened && one->open.Level() &&
	                   LinksIn(one->target) == kLinksAsItWas && CutLinks(&one->open, kLinksEdited);

	Check(ready, std::string(name) + ": the copy opens with gARAGDOR's 7 links, cut to 6 in the editor");
	return ready;
}

// THE RULE: the edit is on the disk and named (the level file after a save that was made, or a file the refusal's words name), or the refusal left the level file as it was
static void EditNeverLost(char const *name, Case const &one, host::LevelSaveOver result, std::string const &why)
{
	if (result == host::LevelSaveOver::Saved)
	{
		Check(LinksIn(one.target) == kLinksEdited, std::string(name) + ": saved, and the level file holds the edit");
		return;
	}

	if (Bytes(one.target) == one.asItWas)
	{
		Check(true, std::string(name) + ": refused, and the level file is as it was (the edit is still the editor's)");
		return;
	}

	// the level file is not as it was: a file the words name must hold the edit
	bool named = false;
	WIN32_FIND_DATAA found;
	HANDLE const walk = FindFirstFileA((one.folder + "\\*").c_str(), &found);

	if (walk != INVALID_HANDLE_VALUE)
	{
		do
		{
			std::string const path = one.folder + "\\" + found.cFileName;

			named = named || (!(found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && why.find(path) != std::string::npos && LinksIn(path) == kLinksEdited);
		} while (FindNextFileA(walk, &found));

		FindClose(walk);
	}

	Check(named, std::string(name) + ": refused with the level file changed, and a file the words name holds the edit: " + why);
}

// One save: through a sitting (first: the sitting's first save, which keeps the file as .bak), or LevelSave_Over with no backup (a later save), the replace failing as asked.
// A bad_alloc that comes out is a failure, said
static host::LevelSaveOver SaveWith(Fail how, bool useTheTestsStep, Case *one, host::LevelSaveSitting *sitting, std::string *backupPath, std::string *why, bool *escaped)
{
	failing = how;
	replaceCalls = 0;
	marksAtReplace = -1;
	*escaped = false;
	host::PutInPlace_TestsStep() = useTheTestsStep ? FailingReplace : nullptr;

	host::LevelSaveOver result = host::LevelSaveOver::BadTarget;

	try
	{
		result = sitting ? sitting->Save(&one->open, one->target.c_str(), backupPath, why) :
		                   host::LevelSave_Over(&one->open, one->target.c_str(), false, backupPath, why);
	}
	catch (std::bad_alloc const &)
	{
		*escaped = true;
	}

	oom::armed = false;   // (E)'s refusal ends with the save
	oom::Ready(0, oom::Mode::One);
	host::PutInPlace_TestsStep() = nullptr;
	return result;
}

// (J)'s stand-in for OomGuard_Closing: a close is under way
static bool ACloseIsUnderWay()
{
	return true;
}

// (M)'s: a close that begins once the save's replace is marked, after the save's first look (as a close on another thread can)
static bool ClosingOnceTheMarkIsUp()
{
	return host::PutInPlace_AnyUnderWay();
}

static void RunTheCases(std::string const &stock, std::string const &scratch)
{
	std::string backupPath, why;
	bool escaped = false;

	// ---- (A) a later save, 1176 with no backup name: the level file is gone, the ".saving" holds the edit
	{
		Case one;

		if (Prepare(&one, scratch, stock, "A"))
		{
			host::LevelSaveOver const result = SaveWith(Fail::Code1176, true, &one, nullptr, &backupPath, &why, &escaped);

			Check(!escaped && replaceCalls == 1 && result == host::LevelSaveOver::Saved, "(A) 1176 with the level file gone: the move is finished, saved: " +
				std::string(host::LevelSaveOverWords(result)) + " " + why);
			Check(LinksIn(one.target) == kLinksEdited && !There(one.target + ".saving"), "(A) the level file holds the edit, and no \".saving\" is left");
			EditNeverLost("(A)", one, result, why);
		}
	}

	RemoveTheFolder(scratch + "\\A");

	// ---- (B) a sitting's first save, 1177: the level file is under the backup's name
	{
		Case one;

		if (Prepare(&one, scratch, stock, "B"))
		{
			host::LevelSaveSitting sitting;
			host::LevelSaveOver const result = SaveWith(Fail::Code1177, true, &one, &sitting, &backupPath, &why, &escaped);

			Check(!escaped && replaceCalls == 1 && result == host::LevelSaveOver::Saved, "(B) 1177 with the level file under the backup's name: the move is finished, saved: " +
				std::string(host::LevelSaveOverWords(result)) + " " + why);
			Check(LinksIn(one.target) == kLinksEdited && Bytes(one.target + ".bak") == one.asItWas && _stricmp(backupPath.c_str(), (one.target + ".bak").c_str()) == 0,
				"(B) the level file holds the edit, and its .bak (named) is the level as it was, byte for byte: " + backupPath);
			Check(!There(one.target + ".saving") && !There(one.target + ".bak.saving"), "(B) no \".saving\" and no \".bak.saving\" are left");
			EditNeverLost("(B)", one, result, why);
		}
	}

	RemoveTheFolder(scratch + "\\B");

	// ---- (C) nothing moved: a later save's 1175, and a first save's 1176 with a backup name
	{
		Case one;

		if (Prepare(&one, scratch, stock, "C"))
		{
			host::LevelSaveOver const result = SaveWith(Fail::Code1175, true, &one, nullptr, &backupPath, &why, &escaped);

			Check(!escaped && result == host::LevelSaveOver::ReplaceFailed && Bytes(one.target) == one.asItWas && !There(one.target + ".saving") &&
				why.find(one.target) != std::string::npos && why.find("1175") != std::string::npos,
				"(C) 1175: refused, the level file as it was (named, with the error), no \".saving\" left: " + why);
			EditNeverLost("(C)", one, result, why);

			host::LevelSaveSitting sitting;
			host::LevelSaveOver const first = SaveWith(Fail::Code1176, true, &one, &sitting, &backupPath, &why, &escaped);

			Check(!escaped && first == host::LevelSaveOver::ReplaceFailed && Bytes(one.target) == one.asItWas && !There(one.target + ".saving") &&
				!There(one.target + ".bak") && !There(one.target + ".bak.saving") && backupPath.empty() && !sitting.SavedBefore(one.target.c_str()),
				"(C) a first save's 1176 with a backup name: refused, the level file as it was, no file left beside it, the sitting has no save of it: " + why);
			EditNeverLost("(C) first save", one, first, why);
		}
	}

	RemoveTheFolder(scratch + "\\C");

	// ---- (D) a later save, 1176, and the level file's name taken by a folder: the move can't be finished
	{
		Case one;

		if (Prepare(&one, scratch, stock, "D"))
		{
			host::LevelSaveOver const result = SaveWith(Fail::Code1176ThenAFolder, true, &one, nullptr, &backupPath, &why, &escaped);

			Check(!escaped && result == host::LevelSaveOver::ReplaceLeftFiles, "(D) the move can't be finished: refused, the files left as they are: " +
				std::string(host::LevelSaveOverWords(result)) + " " + why);
			Check(LinksIn(one.target + ".saving") == kLinksEdited && why.find(one.target + ".saving") != std::string::npos && why.find("NOTHING was deleted") != std::string::npos,
				"(D) the \".saving\" still holds the edit, and the words name it");
			EditNeverLost("(D)", one, result, why);
		}
	}

	RemoveTheFolder(scratch + "\\D");

	// ---- (E) a later save, 1176, and no memory at all from the failure on
	{
		Case one;

		if (Prepare(&one, scratch, stock, "E"))
		{
			host::LevelSaveOver const result = SaveWith(Fail::Code1176ThenNoMemory, true, &one, nullptr, &backupPath, &why, &escaped);

			Check(!escaped, "(E) no memory after the failed replace: no bad_alloc comes out of the save");
			Check(result == host::LevelSaveOver::ReplaceLeftFiles && LinksIn(one.target + ".saving") == kLinksEdited,
				std::string("(E) refused with nothing deleted, the \".saving\" still holding the edit: ") + host::LevelSaveOverWords(result));
		}
	}

	RemoveTheFolder(scratch + "\\E");

	// ---- (F) a sitting's first save with a "<file>.bak.saving" already there: never written over
	{
		Case one;

		if (Prepare(&one, scratch, stock, "F"))
		{
			std::string const aside = one.target + ".bak.saving";
			std::vector<char> const leftBefore(one.asItWas.begin(), one.asItWas.begin() + one.asItWas.size() / 2);   // half a level: any bytes of its own
			FILE *out = fopen(aside.c_str(), "wb");
			bool const made = out && fwrite(leftBefore.data(), 1, leftBefore.size(), out) == leftBefore.size();

			if (out)
			{
				fclose(out);
			}

			host::LevelSaveSitting sitting;
			host::LevelSaveOver const result = SaveWith(Fail::Code1175, false, &one, &sitting, &backupPath, &why, &escaped);

			Check(made && !escaped && result == host::LevelSaveOver::ReplaceFailed && Bytes(one.target) == one.asItWas && Bytes(aside) == leftBefore &&
				!There(one.target + ".saving") && why.find(aside) != std::string::npos,
				"(F) refused before the replace, the level file and the \".bak.saving\" as they were, the words naming it: " + why);
			EditNeverLost("(F)", one, result, why);
		}
	}

	RemoveTheFolder(scratch + "\\F");

	// ---- (G) a sitting's first save with a READ-ONLY older .bak, Windows' own replace
	{
		Case one;

		if (Prepare(&one, scratch, stock, "G"))
		{
			std::string const bak = one.target + ".bak";
			std::vector<char> const older(one.asItWas.begin(), one.asItWas.begin() + one.asItWas.size() / 3);
			FILE *out = fopen(bak.c_str(), "wb");
			bool const made = out && fwrite(older.data(), 1, older.size(), out) == older.size();

			if (out)
			{
				fclose(out);
			}

			bool const readOnly = made && SetFileAttributesA(bak.c_str(), FILE_ATTRIBUTE_READONLY);
			host::LevelSaveSitting sitting;
			host::LevelSaveOver const result = SaveWith(Fail::Code1175, false, &one, &sitting, &backupPath, &why, &escaped);

			Check(readOnly && !escaped && result == host::LevelSaveOver::Saved && LinksIn(one.target) == kLinksEdited,
				"(G) saved with a read-only older .bak: " + std::string(host::LevelSaveOverWords(result)) + " " + why);
			Check(Bytes(bak) == older && Bytes(one.target + ".bak.saving") == one.asItWas && _stricmp(backupPath.c_str(), (one.target + ".bak.saving").c_str()) == 0,
				"(G) the older .bak never deleted or written over, and the level as it was kept in the \".bak.saving\" the words name: " + backupPath);
			EditNeverLost("(G)", one, result, why);

			bool const cut = CutLinks(&one.open, 5);
			host::LevelSaveOver const later = SaveWith(Fail::Code1175, false, &one, &sitting, &backupPath, &why, &escaped);

			Check(cut && !escaped && later == host::LevelSaveOver::Saved && LinksIn(one.target) == 5 && backupPath.empty() && Bytes(bak) == older &&
				Bytes(one.target + ".bak.saving") == one.asItWas, "(G) a later save of the sitting: saved, naming no .bak, both kept files as they were");
		}
	}

	RemoveTheFolder(scratch + "\\G");

	// ---- (H) (D)'s leftover, the level file's name free again, and a later save
	{
		Case one;

		if (Prepare(&one, scratch, stock, "H"))
		{
			std::string const leftName = one.target + ".saving";
			host::LevelSaveOver const left = SaveWith(Fail::Code1176ThenAFolder, true, &one, nullptr, &backupPath, &why, &escaped);
			std::vector<char> const leftover = Bytes(leftName);
			bool const ready = !escaped && left == host::LevelSaveOver::ReplaceLeftFiles && LinksIn(leftName) == kLinksEdited && RemoveDirectoryA(one.target.c_str());
			host::LevelSaveOver const again = SaveWith(Fail::Code1175, true, &one, nullptr, &backupPath, &why, &escaped);

			Check(ready && !escaped && again == host::LevelSaveOver::ReplaceFailed && Bytes(leftName) == leftover && !There(one.target) &&
				why.find(leftName) != std::string::npos,
				"(H) (D)'s leftover with the level file's name free: the next save is refused, the \".saving\" byte-same and named: " +
				std::string(host::LevelSaveOverWords(again)) + " " + why);
		}
	}

	RemoveTheFolder(scratch + "\\H");

	// ---- (I) the same, with another program's file at the level file's name
	{
		Case one;

		if (Prepare(&one, scratch, stock, "I"))
		{
			std::string const leftName = one.target + ".saving";
			host::LevelSaveOver const left = SaveWith(Fail::Code1176ThenAFolder, true, &one, nullptr, &backupPath, &why, &escaped);
			std::vector<char> const leftover = Bytes(leftName);
			std::vector<char> const other(one.asItWas.begin(), one.asItWas.begin() + one.asItWas.size() / 2);
			bool const ready = !escaped && left == host::LevelSaveOver::ReplaceLeftFiles && LinksIn(leftName) == kLinksEdited && RemoveDirectoryA(one.target.c_str());
			FILE *out = ready ? fopen(one.target.c_str(), "wb") : nullptr;
			bool const made = out && fwrite(other.data(), 1, other.size(), out) == other.size();

			if (out)
			{
				fclose(out);
			}

			host::LevelSaveOver const again = SaveWith(Fail::Code1175, true, &one, nullptr, &backupPath, &why, &escaped);

			Check(made && !escaped && again == host::LevelSaveOver::ReplaceFailed && Bytes(leftName) == leftover && Bytes(one.target) == other &&
				why.find(leftName) != std::string::npos,
				"(I) the same with another program's file at the level file's name: refused, both files byte-same, the \".saving\" named: " +
				std::string(host::LevelSaveOverWords(again)) + " " + why);
		}
	}

	RemoveTheFolder(scratch + "\\I");

	// ---- (K) a sitting's first save with the level file gone and the level as it was under "<file>.bak.saving"
	{
		Case one;

		if (Prepare(&one, scratch, stock, "K"))
		{
			std::string const aside = one.target + ".bak.saving";
			bool const ready = MoveFileExA(one.target.c_str(), aside.c_str(), 0) != FALSE;
			host::LevelSaveSitting sitting;
			host::LevelSaveOver const result = SaveWith(Fail::Code1175, false, &one, &sitting, &backupPath, &why, &escaped);

			Check(ready && !escaped && result == host::LevelSaveOver::Saved && LinksIn(one.target) == kLinksEdited && Bytes(aside) == one.asItWas &&
				_stricmp(backupPath.c_str(), aside.c_str()) == 0,
				"(K) saved with the level file gone, and the save names the \".bak.saving\" that holds the level as it was: " + std::string(host::LevelSaveOverWords(result)) +
				" " + backupPath);
		}
	}

	RemoveTheFolder(scratch + "\\K");

	// ---- (J) a save and a view copy while the editor closes on purpose
	{
		Case one;

		if (Prepare(&one, scratch, stock, "J"))
		{
			std::string const view = one.folder + "\\View.rif";
			host::LevelSaveSitting sitting;

			host::LevelSave_RefuseWhile(ACloseIsUnderWay);

			host::LevelSaveOver const first = SaveWith(Fail::Code1175, false, &one, &sitting, &backupPath, &why, &escaped);
			bool const firstEscaped = escaped;
			host::LevelSaveOver const later = SaveWith(Fail::Code1175, false, &one, nullptr, &backupPath, &why, &escaped);
			bool const laterEscaped = escaped;
			host::LevelSaveOver const copy = host::LevelSave_ViewCopy(&one.open, view.c_str(), &why);

			host::LevelSave_RefuseWhile(nullptr);

			Check(!firstEscaped && !laterEscaped && first == host::LevelSaveOver::Closing && later == host::LevelSaveOver::Closing && copy == host::LevelSaveOver::Closing,
				"(J) while the editor closes: the first save, a later save and the view copy each refused: " + std::string(host::LevelSaveOverWords(first)) + ", " +
				host::LevelSaveOverWords(later) + ", " + host::LevelSaveOverWords(copy));
			Check(Bytes(one.target) == one.asItWas && !There(one.target + ".saving") && !There(one.target + ".bak") && !There(view) && !There(view + ".saving"),
				"(J) the level file byte-same, and no \".saving\", \".bak\" or view copy made");

			host::LevelSaveOver const after = SaveWith(Fail::Code1175, false, &one, &sitting, &backupPath, &why, &escaped);

			Check(!escaped && after == host::LevelSaveOver::Saved && LinksIn(one.target) == kLinksEdited,
				"(J) its positive control, no close under way: the same first save is made: " + std::string(host::LevelSaveOverWords(after)) + " " + why);
		}
	}

	RemoveTheFolder(scratch + "\\J");

	// ---- (M) the replace under way: marked while the step runs, naming the level's files; and a close that began during the save refuses it at the mark
	{
		Case one;

		if (Prepare(&one, scratch, stock, "M"))
		{
			host::LevelSaveSitting sitting;
			host::LevelSaveOver const marked = SaveWith(Fail::Code1175, true, &one, &sitting, &backupPath, &why, &escaped);
			bool const named = strstr(wordsAtReplace, "\"Level.rif.saving\"") && strstr(wordsAtReplace, "\"Level.rif.bak.saving\"") &&
			                   !strstr(wordsAtReplace, one.folder.c_str());

			Check(!escaped && marked == host::LevelSaveOver::ReplaceFailed && marksAtReplace == 1 && named && !host::PutInPlace_AnyUnderWay(),
				"(M) a sitting's first save: " + std::to_string(marksAtReplace) + " replace marked while the step runs, by file name (" + wordsAtReplace +
				"), and none after the save");

			host::LevelSave_RefuseWhile(ClosingOnceTheMarkIsUp);

			host::LevelSaveOver const cut = SaveWith(Fail::Code1175, true, &one, &sitting, &backupPath, &why, &escaped);

			host::LevelSave_RefuseWhile(nullptr);
			Check(!escaped && cut == host::LevelSaveOver::Closing && replaceCalls == 0 && Bytes(one.target) == one.asItWas && !There(one.target + ".saving") &&
				!host::PutInPlace_AnyUnderWay(),
				"(M) a close that began while the save was being made: " + std::string(host::LevelSaveOverWords(cut)) + ", the replace step called " +
				std::to_string(replaceCalls) + " times, the level file byte-same and no \".saving\" left");
		}
	}

	RemoveTheFolder(scratch + "\\M");
}

int main(int argc, char **argv)
{
	oom::NoErrorReports();
	signal(SIGABRT, oom::SayAborted);
	setvbuf(stdout, NULL, _IONBF, 0);

	std::string scratch, stock, stem;

	if (argc < 3 || !GivenFile(argv[1], ".rif", &stock, &stem) || !GivenScratchFolder(argv[2], &scratch))
	{
		printf("  FAILED  usage: host_level_save_replace_test <Invasion .rif> <a scratch folder>: nothing was tested\n");
		return 1;
	}

	// the test's own folder in the scratch folder, with a name it makes itself
	std::string const folder = scratch + "\\host_level_save_replace_test_" + std::to_string(GetCurrentProcessId());

	if (There(folder) || !CreateDirectoryA(folder.c_str(), nullptr))
	{
		printf("  FAILED  the test's folder %s is already there, or can't be made\n", folder.c_str());
		return 1;
	}

	RunTheCases(stock, folder);   // each case's level is closed when its block ends, so its folder can go
	RemoveTheFolder(folder);
	Check(!There(folder), "the test's folder is gone at the end");

	printf("%d checks failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
