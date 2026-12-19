// The test of the settings file written over in one step (openinteng/engine/files/put_in_place.h PutInPlace_WriteSmallFile, which first_launch_screen.cpp's
// FirstLaunch_WriteIni is, and PutInPlace_WriteSetting, every other setting the editor keeps: the (S) cases below). Written 2026-12-12 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: host_put_in_place_test.exe <a scratch folder>. Every file written is in a folder of the test's own inside it, removed at the end.
//
// WHY. AVP_OpenInteng.ini holds the game's folder and the lists of maps searched; lost, the editor starts as on its first launch, the folder forgotten.
// It is written to "<ini>.writing", then Windows' ReplaceFile puts it in place. ReplaceFile can fail AFTER it has moved the old file away (put_in_place.h
// quotes Windows' documentation: 1176 with no backup name leaves the old file gone, 1177 leaves it under another name). Until 2026-12-12 the new copy was
// deleted after ANY failed replace, so after a 1176 or a 1177 neither the old settings nor the new ones were under the ini's name.
//
// HOW. The replace step is the test's own (PutInPlace_TestsStep): it leaves the files as the documentation says for each error, then fails with it.
//   (1) the ini there, Windows' own replace: written, no ".writing" left;
//   (2) no ini yet: made by a move, no ".writing" left;
//   (3) 1176, the ini gone: the move is finished, the ini holds the new settings;
//   (4) 1177, the ini moved to another name: the move is finished, the ini holds the new settings;
//   (5) 1175, nothing moved: refused, the ini as it was, no ".writing" left;
//   (6) 1176 and a folder taking the ini's name, so the move can't be finished: refused, NOTHING deleted, the ".writing" holding the new settings and
//       named in the words;
//   (7) a ".writing" an earlier write left while no ini is there: refused, kept byte for byte, named;
//   (8) a ".writing" an earlier write left while the ini is there: deleted, and the ini written as usual;
//   (9) THE REPLACE UNDER WAY: the write's replace is marked while the step runs, naming "settings.ini.writing" by file name, and none is under way
//       after it. Then a close that begins while the write is being made (once the mark is up, PutInPlace_RefuseWhile): refused just before the replace,
//       the step never called, the ini as it was, no ".writing" left. Red: with the refusal at the mark taken out, the step is called.
// THE RULE EVERY CASE CHECKS: the ini's name holds the new settings or the old ones, or a file the words name holds the new ones: never neither. And no
// words hold a folder (the editor logs them): only file names.
// RED: with FirstLaunch_WriteIni as published until 2026-12-12 (its ReplaceFileA through the same step), (3), (4) and (6) leave neither, and (7)
// deletes the file it was given.

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <utility>
#include <vector>

#include <windows.h>

#include "given_paths.h"    // the scratch folder from the command line, made whole and checked
#include "put_in_place.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// ---- No Windows error report from this test: abort, a bad argument and an uncaught exception each end it with an exit code of its own
static void __cdecl SayAborted(int)
{
	fputs("  FAILED  the program was stopped by abort\n", stdout);
	fflush(stdout);
	ExitProcess(3);
}

static void __cdecl BadArgument(wchar_t const *, wchar_t const *, wchar_t const *, unsigned int, uintptr_t)
{
	ExitProcess(10);
}

static LONG WINAPI NothingCaught(EXCEPTION_POINTERS *)
{
	ExitProcess(9);
}

static void NoErrorReports()
{
	_set_abort_behavior(0, _CALL_REPORTFAULT | _WRITE_ABORT_MSG);
	_set_invalid_parameter_handler(BadArgument);
	SetUnhandledExceptionFilter(NothingCaught);
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX);
	signal(SIGABRT, SayAborted);
}

static bool There(std::string const &path)
{
	return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// A file's bytes as text; "(none)" when it isn't there or can't be read (a folder)
static std::string Text(std::string const &path)
{
	FILE *in = fopen(path.c_str(), "rb");

	if (!in)
	{
		return "(none)";
	}

	std::string out;
	char block[4096];
	size_t got;

	while ((got = fread(block, 1, sizeof(block), in)) > 0)
	{
		out.append(block, got);
	}

	fclose(in);
	return out;
}

static bool WriteText(std::string const &path, std::string const &text)
{
	FILE *out = nullptr;

	if (fopen_s(&out, path.c_str(), "wb") != 0 || !out)
	{
		return false;
	}

	bool const wrote = fwrite(text.data(), 1, text.size(), out) == text.size();

	return fclose(out) == 0 && wrote;
}

// Every file in a case's folder deleted, any folder in it removed ((6)'s), then the folder: the names come from the folder itself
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

// ---- THE TEST'S REPLACE STEP: the files left as Windows' documentation says for each error, then the failure
enum class Fail
{
	Code1175,              // ERROR_UNABLE_TO_REMOVE_REPLACED: both files keep their names
	Code1176,              // ERROR_UNABLE_TO_MOVE_REPLACEMENT with no backup name: the file replaced is gone
	Code1177,              // ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 with no backup name: the file replaced is under another name
	Code1176ThenAFolder,   // 1176, and then a folder takes the file's name (so the move can't be finished)
};

static Fail failing = Fail::Code1175;
static int replaceCalls = 0;
static int marksAtReplace = -1;            // (9): how many replaces were under way when the step was called, and their words
static char wordsAtReplace[2048] = "";
static std::string replacementSeen;   // the new copy's bytes as the step was given them (the setting cases' control)

static BOOL WINAPI FailingReplace(LPCSTR replaced, LPCSTR replacement, LPCSTR backup, DWORD, LPVOID, LPVOID)
{
	replaceCalls++;
	marksAtReplace = host::PutInPlace_TheMarks().underWay.load();
	wordsAtReplace[0] = 0;
	host::PutInPlace_AddUnderWayWords(wordsAtReplace, sizeof(wordsAtReplace));
	replacementSeen = replacement ? Text(replacement) : std::string("(none)");

	if (GetFileAttributesA(replaced) == INVALID_FILE_ATTRIBUTES || GetFileAttributesA(replacement) == INVALID_FILE_ATTRIBUTES)
	{
		SetLastError(ERROR_FILE_NOT_FOUND);
		return FALSE;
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
	}

	SetLastError(code);   // last, as Windows leaves it: the calls above set their own
	return FALSE;
}

std::string const kOld = "[Editor]\r\nDataFolder=old folder\r\n";
std::string const kNew = "[Editor]\r\nDataFolder=new folder\r\n[Shapes]\r\nScanned=1\r\n";

struct Outcome
{
	bool done = false;
	bool filesLeft = false;
	std::string why;
};

// One write of the new settings over folder\settings.ini, the replace step the test's (useTheTestsStep) or Windows' own
static Outcome Write(std::string const &ini, bool there, bool useTheTestsStep, Fail how)
{
	Outcome out;

	failing = how;
	replaceCalls = 0;
	marksAtReplace = -1;
	host::PutInPlace_TestsStep() = useTheTestsStep ? FailingReplace : nullptr;
	out.done = host::PutInPlace_WriteSmallFile(ini.c_str(), kNew, there, &out.why, &out.filesLeft);
	host::PutInPlace_TestsStep() = nullptr;
	return out;
}

// THE RULE: the new settings or the old ones under the ini's name, or the new ones in a file the words name; and no folder in the words
static void NeverNeither(char const *name, std::string const &folder, std::string const &ini, Outcome const &out)
{
	std::string const atTheName = Text(ini);
	std::string const newCopy = ini + ".writing";
	bool const namedNew = out.why.find("\"settings.ini.writing\"") != std::string::npos && Text(newCopy) == kNew;

	Check(atTheName == kNew || atTheName == kOld || namedNew, std::string(name) + ": the ini holds the new settings or the old ones, or the words name the file holding the new ones");
	Check(out.why.find(folder) == std::string::npos && out.why.find(":\\") == std::string::npos, std::string(name) + ": the words hold no folder: " + out.why);
}

// (9)'s stand-in for OomGuard_Closing: a close that begins once the write's replace is marked (as a close on another thread can)
static bool ClosingOnceTheMarkIsUp()
{
	return host::PutInPlace_AnyUnderWay();
}

// A case's own folder, with the old settings in it when there
static std::string Prepare(std::string const &scratch, char const *name, bool there)
{
	std::string const folder = scratch + "\\" + name;

	Check(!There(folder) && CreateDirectoryA(folder.c_str(), nullptr) && (!there || WriteText(folder + "\\settings.ini", kOld)), std::string(name) + ": its folder is made");
	return folder;
}

static void RunTheCases(std::string const &scratch)
{
	// ---- (1) the ini there, Windows' own replace
	{
		std::string const folder = Prepare(scratch, "1", true), ini = folder + "\\settings.ini";
		Outcome const out = Write(ini, true, false, Fail::Code1175);

		Check(out.done && Text(ini) == kNew && !There(ini + ".writing"), "(1) Windows' own replace: written, no \".writing\" left: " + out.why);
		NeverNeither("(1)", folder, ini, out);
		RemoveTheFolder(folder);
	}

	// ---- (2) no ini yet
	{
		std::string const folder = Prepare(scratch, "2", false), ini = folder + "\\settings.ini";
		Outcome const out = Write(ini, false, true, Fail::Code1175);

		Check(out.done && replaceCalls == 0 && Text(ini) == kNew && !There(ini + ".writing"), "(2) no ini yet: made by a move, no replace asked for, no \".writing\" left: " + out.why);
		NeverNeither("(2)", folder, ini, out);
		RemoveTheFolder(folder);
	}

	// ---- (3) 1176: the ini gone
	{
		std::string const folder = Prepare(scratch, "3", true), ini = folder + "\\settings.ini";
		Outcome const out = Write(ini, true, true, Fail::Code1176);

		Check(out.done && replaceCalls == 1 && Text(ini) == kNew && !There(ini + ".writing"), "(3) 1176 with the ini gone: the move is finished, the ini holds the new settings: " + out.why);
		NeverNeither("(3)", folder, ini, out);
		RemoveTheFolder(folder);
	}

	// ---- (4) 1177: the ini under another name
	{
		std::string const folder = Prepare(scratch, "4", true), ini = folder + "\\settings.ini";
		Outcome const out = Write(ini, true, true, Fail::Code1177);

		Check(out.done && Text(ini) == kNew && !There(ini + ".writing"), "(4) 1177 with the ini moved to another name: the move is finished, the ini holds the new settings: " + out.why);
		NeverNeither("(4)", folder, ini, out);
		RemoveTheFolder(folder);
	}

	// ---- (5) 1175: nothing moved
	{
		std::string const folder = Prepare(scratch, "5", true), ini = folder + "\\settings.ini";
		Outcome const out = Write(ini, true, true, Fail::Code1175);

		Check(!out.done && !out.filesLeft && Text(ini) == kOld && !There(ini + ".writing") && out.why.find("1175") != std::string::npos,
			"(5) 1175: refused, the ini as it was, no \".writing\" left, the error said: " + out.why);
		NeverNeither("(5)", folder, ini, out);
		RemoveTheFolder(folder);
	}

	// ---- (6) 1176 and the move can't be finished
	{
		std::string const folder = Prepare(scratch, "6", true), ini = folder + "\\settings.ini";
		Outcome const out = Write(ini, true, true, Fail::Code1176ThenAFolder);

		Check(!out.done && out.filesLeft && Text(ini + ".writing") == kNew && out.why.find("\"settings.ini.writing\"") != std::string::npos && out.why.find("nothing was deleted") != std::string::npos,
			"(6) the move can't be finished: refused, nothing deleted, the \".writing\" holds the new settings and the words name it: " + out.why);
		NeverNeither("(6)", folder, ini, out);
		RemoveTheFolder(folder);
	}

	// ---- (7) a ".writing" left while no ini is there: it may be the only copy
	{
		std::string const folder = Prepare(scratch, "7", false), ini = folder + "\\settings.ini";
		std::string const left = "[Editor]\r\nDataFolder=the settings a stopped write left\r\n";
		bool const made = WriteText(ini + ".writing", left);
		Outcome const out = Write(ini, false, true, Fail::Code1175);

		Check(made && !out.done && !out.filesLeft && Text(ini + ".writing") == left && !There(ini) && out.why.find("\"settings.ini.writing\"") != std::string::npos,
			"(7) a \".writing\" left with no ini: refused, kept byte for byte, named: " + out.why);
		Check(out.why.find(folder) == std::string::npos, "(7) the words hold no folder");
		RemoveTheFolder(folder);
	}

	// ---- (8) a ".writing" left while the ini is there: the ini holds the settings, so it goes
	{
		std::string const folder = Prepare(scratch, "8", true), ini = folder + "\\settings.ini";
		bool const made = WriteText(ini + ".writing", "half a write");
		Outcome const out = Write(ini, true, false, Fail::Code1175);

		Check(made && out.done && Text(ini) == kNew && !There(ini + ".writing"), "(8) a \".writing\" left with the ini there: deleted, the ini written as usual: " + out.why);
		NeverNeither("(8)", folder, ini, out);
		RemoveTheFolder(folder);
	}

	// ---- (9) the replace under way: marked while the step runs; and a close that began during the write refuses it at the mark
	{
		std::string const folder = Prepare(scratch, "9", true), ini = folder + "\\settings.ini";
		Outcome const marked = Write(ini, true, true, Fail::Code1175);
		bool const named = strstr(wordsAtReplace, "\"settings.ini.writing\"") && !strstr(wordsAtReplace, folder.c_str());

		Check(!marked.done && marksAtReplace == 1 && named && !host::PutInPlace_AnyUnderWay(),
			"(9) " + std::to_string(marksAtReplace) + " replace marked while the step runs, by file name (" + wordsAtReplace + "), and none after the write");

		host::PutInPlace_RefuseWhile() = ClosingOnceTheMarkIsUp;

		Outcome const cut = Write(ini, true, true, Fail::Code1175);

		host::PutInPlace_RefuseWhile() = nullptr;
		Check(!cut.done && !cut.filesLeft && replaceCalls == 0 && Text(ini) == kOld && !There(ini + ".writing") && !host::PutInPlace_AnyUnderWay(),
			"(9) a close that began while the write was being made: refused, the replace step called " + std::to_string(replaceCalls) +
			" times, the ini as it was, no \".writing\" left: " + cut.why);
		NeverNeither("(9)", folder, ini, cut);
		RemoveTheFolder(folder);
	}
}

// ---- THE SETTINGS THE EDITOR KEEPS (PutInPlace_WriteSetting, 2026-12-12): Windows' own writer, pointed at the new copy, then the copy put in place
//
// THE RED, AND WHY IT IS A CONTROL: the code before it (WritePrivateProfileStringA straight on the ini) can't be made to fail partway here: that is
// Windows' own write, inside Windows. So no true red of it can be built. The control is the test's replace step: it reads the new copy it is given
// before it fails, which shows that Windows' writer had already put the key in the copy, and that the failure came after that write. The ini must then be
// byte for byte as it was, with no new copy left beside it.
//   (S1) the ini there, Windows' own replace: the key is in the ini, its other lines as they were, and nothing left beside it;
//   (S2) no ini yet: made with the key, nothing left beside it;
//   (S3) THE CONTROL: 1175 after the key is written into the copy: refused, the ini byte-same, no ".writing" left, the words name the key and the file;
//   (S4) 1176 and the move can't be finished: refused, NOTHING deleted, the ".writing" holding the old lines and the key, named, and kept for the editor's
//        next frame (PutInPlace_SettingsLeftWords);
//   (S5) a ".writing" an earlier write left while no ini is there: refused, kept byte for byte, named;
//   (S6) the ini open to write in another program: it isn't read, so it is refused, and the ini is byte-same;
//   (S7) a settings file not named by a whole path (a bare name, a relative one, "\name", "C:name", "C:/name"), run from the ini's own folder: refused
//        before anything is read or made, the ini byte-same, no ".writing" beside it, none at the top of its drive (where "\name" points) and none in
//        the Windows folder (where Windows' writer looks a name with no whole path up). Its red is NOT run: without the check, Windows' writer would be
//        pointed at the Windows folder. Then Windows' own device names (2026-12-12): "\\.\" naming no device there is, and "\\?\" naming this very ini,
//        refused the same way. Their red IS run, on the rule before them (ba8aed2e), which still refuses every name above: it takes both for shares,
//        the first's copy can't be made (no such device), and the second's goes through steps 1 to 3 and the test's replace that fails (1175).
//   (S8) a close on purpose that begins while the setting is being written (once the replace's mark is up, PutInPlace_RefuseWhile, as (9) does for the
//        settings file's own write): refused before the replace step is called, the ini byte-same, no ".writing" left, no mark left. Its red is run by
//        taking the mark out of PutInPlace_NewCopyIntoPlace: then the replace step is called.
// The words of every case hold no folder. NOT TESTED HERE (by reading only, put_in_place.h step 3): a new copy that something else replaces while Windows'
// writer has it; the test can't put a step inside Windows' writer.

static std::string const kSettingsOld = "[Editor]\r\nDataFolder=old folder\r\nTextured=1\r\n";

// The key's value as Windows reads it back from file; "(none)" when it isn't there
static std::string SettingIn(std::string const &file, char const *key)
{
	char value[256] = {};

	GetPrivateProfileStringA("Editor", key, "(none)", value, (DWORD)sizeof(value), file.c_str());
	return value;
}

static Outcome WriteSetting(std::string const &ini, bool useTheTestsStep, Fail how)
{
	Outcome out;

	failing = how;
	replaceCalls = 0;
	replacementSeen.clear();
	host::PutInPlace_SettingsLeftWords().clear();
	host::PutInPlace_TestsStep() = useTheTestsStep ? FailingReplace : nullptr;
	out.done = host::PutInPlace_WriteSetting(ini.c_str(), "Editor", "CameraSpeed", "21", &out.why, &out.filesLeft);
	host::PutInPlace_TestsStep() = nullptr;
	return out;
}

static void NoFolderIn(char const *name, std::string const &folder, Outcome const &out)
{
	Check(out.why.find(folder) == std::string::npos && out.why.find(":\\") == std::string::npos, std::string(name) + ": the words hold no folder: " + out.why);
}

static void RunTheSettingCases(std::string const &scratch)
{
	// ---- (S1) the ini there, Windows' own replace
	{
		std::string const folder = scratch + "\\S1", ini = folder + "\\settings.ini";
		bool const made = CreateDirectoryA(folder.c_str(), nullptr) && WriteText(ini, kSettingsOld);
		Outcome const out = WriteSetting(ini, false, Fail::Code1175);

		Check(made && out.done && SettingIn(ini, "CameraSpeed") == "21" && SettingIn(ini, "DataFolder") == "old folder" && SettingIn(ini, "Textured") == "1" &&
			!There(ini + ".writing"), "(S1) the ini there: the key in it, its other lines as they were, nothing left beside it: " + out.why);
		RemoveTheFolder(folder);
	}

	// ---- (S2) no ini yet
	{
		std::string const folder = scratch + "\\S2", ini = folder + "\\settings.ini";
		bool const made = CreateDirectoryA(folder.c_str(), nullptr) != FALSE;
		Outcome const out = WriteSetting(ini, true, Fail::Code1175);

		Check(made && out.done && replaceCalls == 0 && SettingIn(ini, "CameraSpeed") == "21" && !There(ini + ".writing"),
			"(S2) no ini yet: made with the key by a move, no replace asked for, nothing left beside it: " + out.why);
		RemoveTheFolder(folder);
	}

	// ---- (S3) THE CONTROL: 1175 after the key is in the copy
	{
		std::string const folder = scratch + "\\S3", ini = folder + "\\settings.ini";
		bool const made = CreateDirectoryA(folder.c_str(), nullptr) && WriteText(ini, kSettingsOld);
		Outcome const out = WriteSetting(ini, true, Fail::Code1175);
		bool const keyWasWritten = replaceCalls == 1 && replacementSeen.find("CameraSpeed=21") != std::string::npos &&
		                           replacementSeen.find("DataFolder=old folder") != std::string::npos;

		Check(made && keyWasWritten, "(S3) the control: the replace step was given the new copy with the key in it and the old lines kept, so the failure "
			"comes after Windows' writer wrote it");
		Check(!out.done && !out.filesLeft && Text(ini) == kSettingsOld && !There(ini + ".writing") && out.why.find("1175") != std::string::npos &&
			out.why.find("CameraSpeed") != std::string::npos && out.why.find("\"settings.ini\"") != std::string::npos,
			"(S3) the replace refused (1175): the ini byte for byte as it was, no \".writing\" left, the words name the key and the file: " + out.why);
		Check(host::PutInPlace_SettingsLeftWords().empty(), "(S3) no files left, so nothing for the editor's next frame to say");
		NoFolderIn("(S3)", folder, out);
		RemoveTheFolder(folder);
	}

	// ---- (S4) 1176 and the move can't be finished
	{
		std::string const folder = scratch + "\\S4", ini = folder + "\\settings.ini";
		bool const made = CreateDirectoryA(folder.c_str(), nullptr) && WriteText(ini, kSettingsOld);
		Outcome const out = WriteSetting(ini, true, Fail::Code1176ThenAFolder);
		std::string const left = Text(ini + ".writing");

		Check(made && !out.done && out.filesLeft && left.find("CameraSpeed=21") != std::string::npos && left.find("DataFolder=old folder") != std::string::npos &&
			out.why.find("\"settings.ini.writing\"") != std::string::npos && out.why.find("nothing was deleted") != std::string::npos,
			"(S4) the move can't be finished: refused, nothing deleted, the \".writing\" holds the old lines and the key, and the words name it: " + out.why);
		Check(host::PutInPlace_SettingsLeftWords() == out.why, "(S4) and the same words are kept for the editor's next frame to say");
		NoFolderIn("(S4)", folder, out);
		host::PutInPlace_SettingsLeftWords().clear();
		RemoveTheFolder(folder);
	}

	// ---- (S5) a ".writing" left while no ini is there: it may be the only copy
	{
		std::string const folder = scratch + "\\S5", ini = folder + "\\settings.ini";
		std::string const leftover = "[Editor]\r\nDataFolder=the settings a stopped write left\r\n";
		bool const made = CreateDirectoryA(folder.c_str(), nullptr) && WriteText(ini + ".writing", leftover);
		Outcome const out = WriteSetting(ini, true, Fail::Code1175);

		Check(made && !out.done && !out.filesLeft && Text(ini + ".writing") == leftover && !There(ini) && out.why.find("\"settings.ini.writing\"") != std::string::npos,
			"(S5) a \".writing\" left with no ini: refused, kept byte for byte, named: " + out.why);
		NoFolderIn("(S5)", folder, out);
		RemoveTheFolder(folder);
	}

	// ---- (S6) the ini open to write in another program
	{
		std::string const folder = scratch + "\\S6", ini = folder + "\\settings.ini";
		bool const made = CreateDirectoryA(folder.c_str(), nullptr) && WriteText(ini, kSettingsOld);
		HANDLE const other = CreateFileA(ini.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		Outcome const out = WriteSetting(ini, false, Fail::Code1175);

		if (other != INVALID_HANDLE_VALUE)
		{
			CloseHandle(other);
		}

		Check(made && other != INVALID_HANDLE_VALUE && !out.done && !out.filesLeft && Text(ini) == kSettingsOld && !There(ini + ".writing"),
			"(S6) the ini open to write in another program: not read, so refused, the ini byte-same and nothing left beside it: " + out.why);
		NoFolderIn("(S6)", folder, out);
		RemoveTheFolder(folder);
	}

	// ---- (S7) a settings file not named by a whole path, from the ini's own folder as the current one
	{
		std::string const folder = scratch + "\\S7", ini = folder + "\\settings.ini";
		bool const made = CreateDirectoryA(folder.c_str(), nullptr) && WriteText(ini, kSettingsOld);
		char before[MAX_PATH] = "";
		char windows[MAX_PATH] = "";
		DWORD const beforeLength = GetCurrentDirectoryA((DWORD)sizeof(before), before);
		UINT const windowsLength = GetWindowsDirectoryA(windows, (UINT)sizeof(windows));
		bool const moved = made && beforeLength > 0 && beforeLength < sizeof(before) && windowsLength > 0 && windowsLength < sizeof(windows) &&
			SetCurrentDirectoryA(folder.c_str());

		// Each name, and how the check's words show it (the long form's whole path would put the test's folder in its words)
		std::string const top = folder.substr(0, 3);
		std::pair<std::string, std::string> const names[] = {
			{ "settings.ini", "settings.ini" }, { "S7\\settings.ini", "S7\\settings.ini" }, { ".\\settings.ini", ".\\settings.ini" },
			{ "\\settings.ini", "\\settings.ini" }, { "C:settings.ini", "C:settings.ini" }, { "C:/settings.ini", "C:/settings.ini" },
			{ "\\\\.\\no-such-device-for-this-test\\settings.ini", "\\\\.\\no-such-device-for-this-test\\settings.ini" },
			{ "\\\\?\\" + ini, "\\\\?\\ and this ini's whole path" } };

		for (std::pair<std::string, std::string> const &name : names)
		{
			Outcome const out = WriteSetting(name.first, true, Fail::Code1175);
			bool const refused = !out.done && !out.filesLeft && out.why.find("isn't named by a whole path") != std::string::npos;
			bool const untouched = Text(ini) == kSettingsOld && !There(ini + ".writing") && !There(top + "settings.ini.writing") &&
				!There(std::string(windows) + "\\settings.ini.writing");

			Check(moved && refused && untouched, "(S7) \"" + name.second + "\": refused before anything is read or made, the ini byte-same, no \".writing\" "
				"beside it, at the top of its drive or in the Windows folder: " + out.why);
		}

		if (beforeLength > 0 && beforeLength < sizeof(before))
		{
			SetCurrentDirectoryA(before);
		}

		RemoveTheFolder(folder);
	}

	// ---- (S8) a close on purpose that begins while the setting is being written: refused at the mark, before the replace step
	{
		std::string const folder = scratch + "\\S8", ini = folder + "\\settings.ini";
		bool const made = CreateDirectoryA(folder.c_str(), nullptr) && WriteText(ini, kSettingsOld);

		host::PutInPlace_RefuseWhile() = ClosingOnceTheMarkIsUp;

		Outcome const out = WriteSetting(ini, true, Fail::Code1175);

		host::PutInPlace_RefuseWhile() = nullptr;
		Check(made && !out.done && !out.filesLeft && replaceCalls == 0 && Text(ini) == kSettingsOld && !There(ini + ".writing") && !host::PutInPlace_AnyUnderWay(),
			"(S8) a close that began while the setting was being written: refused, the replace step called " + std::to_string(replaceCalls) +
			" times, the ini byte-same, no \".writing\" left, no mark left: " + out.why);
		NoFolderIn("(S8)", folder, out);
		RemoveTheFolder(folder);
	}
}

int main(int argc, char **argv)
{
	NoErrorReports();
	setvbuf(stdout, NULL, _IONBF, 0);

	std::string scratch;

	if (argc < 2 || !GivenScratchFolder(argv[1], &scratch))
	{
		printf("  FAILED  usage: host_put_in_place_test <a scratch folder>: nothing was tested\n");
		return 1;
	}

	// the test's own folder in the scratch folder, with a name it makes itself
	std::string const folder = scratch + "\\host_put_in_place_test_" + std::to_string(GetCurrentProcessId());

	if (There(folder) || !CreateDirectoryA(folder.c_str(), nullptr))
	{
		printf("  FAILED  the test's folder %s is already there, or can't be made\n", folder.c_str());
		return 1;
	}

	RunTheCases(folder);
	RunTheSettingCases(folder);
	RemoveTheFolder(folder);
	Check(!There(folder), "the test's folder is gone at the end");

	printf("%d checks failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
