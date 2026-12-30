// P2 of the out-of-memory catch at the editor's ways in (the catch's design, section 6: the tests): the guard itself,
// openinteng/platform/windows/oom_guard.h, on its own. Written 2026-12-12 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code".
//
// USE: host_oom_guard_test.exe <a scratch folder>. It needs nothing of the game's, so CI runs it too.
// IN THIS PROGRAM: the guard's refusal, after which the editor goes on:
//   1. an action that ends as usual: true, and no words wait;
//   2. an action out of memory with no level open: refused, its words wait until they are shown, and the reserve is given back;
//   3. the reserve taken again at the next way in;
//   4. an action out of memory with a level open whose counters are as they were: refused;
//   5. any other exception goes on out of OomGuard_Refusable (the editor's own catch closes for it).
// IN A CHILD PROGRAM EACH: the guard's close, which ends the program. This program runs itself again with "child <case> <log>", then reads
// the child's exit code and the log it wrote:
//   6-8. refused when the level is another one, or when one of its two counters moved: the close (exit code 3, and the line in the log);
//   9. the close with no reserve, and every block refused from the first one (the sweep's allocator, mode From): still the line and exit 3.
//      So the close asks for no memory: a block asked for would end the child with 7;
//  10. a std::thread whose function lets an exception out: the line, and exit 3 (std::terminate calls abort, and the guard catches abort's
//      signal, and never returns: in a Release build a handler that returns, or none, ends in __fastfail, UCRT abort.cpp);
//  11. THE RED CONTROL for 10: the same with no guard started. Exit code 3 and NO line: the silent end the guard is there for. (In the
//      editor that end is 0xC0000409 and a Windows error report, by reading UCRT abort.cpp. A test never raises a report, so every program
//      here first turns abort's report off, oom::NoErrorReports, and the red control's abort ends with 3, no line.)
//  12. a thread made with CreateThread whose function lets an exception out: the line, and exit 3 (the guard's filter);
//  13-15. a close's note: kept when the exception left its owner (its words in the line, and its path never: the log holds no folder); gone
//      when its owner ended as usual; gone at the next way in when the exception was caught lower down;
//  16. one refusable action inside another: the outer one swaps another level in, the inner one runs out. The inner one lets the bad_alloc
//      go on and the OUTER one decides: its level changed, so the close (the inner one alone would have said "nothing was changed");
//  17. THE RESERVE'S POSITIVE CONTROL: the whole address space taken (reserved, never committed) until Windows refuses even its smallest
//      piece, so a block of 1 MiB can't be had. A refusal gives the reserve back, and then it can (exit 21);
//  18. its RED CONTROL: the same with no guard started, so no reserve: no room after the refusal either (exit 22);
//  19. the filters set in the editor's order, with a stand-in for the game's crash writer set over the guard's at the log's first line: an
//      access violation goes through the stand-in ONCE and on to Windows (exit 41). Red: with the guard's filter set again after the
//      writer's (as OomGuard_LogTo did until 2026-12-12), the two hand it to each other, until the stand-in stops handing it on after 10 (exit 51);
//  20. the same chain with a C++ exception's code: the writer hands it on, and the guard still closes for it;
//  21. a second abort while the first close's box is being made (a hook on the child's thread aborts again when the box's window is made,
//      before it is shown): the close's line, then the second stop's line, and exit 3.
//      Red: with abort's handler not set again, the second abort takes the C runtime's default, and there is no second stop's line (exit 3
//      too: the report is off in every test program, so the default is a plain exit 3, where the editor's would be __fastfail);
//  22. OomGuard_Start turns abort's Windows error report off (exit 25), even when it was on before (red: 26). Nothing aborts in it;
//  23. THE REPLACE UNDER WAY (openinteng/engine/files/put_in_place.h): the close comes while another thread's replace of a file is under way, the old file
//      moved aside and the new one held 2 s before it goes in (a test's replace step, as a slow disk or a virus scanner holds Windows' own).
//      The close waits for it: the file is in place with the new bytes, and the lines say a save was under way and finished. Red (the guard
//      before the mark): the close cuts the replace, and NOTHING is under the file's name;
//  24. a level's replace, marked as level_save.cpp marks it, held for ever: the close waits its bound (10 s), then exits 3 anyway, its line
//      naming the level's ".saving" and ".bak.saving" by file name, no folder. Red: it exits at once, and names nothing;
//  25. the close on the very thread whose replace is under way: it never waits on itself (well under 10 s), and says that save may not have
//      finished. Red: a close that counts its own replace waits the whole 10 s.
// No child shows a box (OomGuard_NobodyWatching; case 21's is stopped before it is shown), and every line is checked for the scratch
// folder's path, which the log must never hold.

#include <stdio.h>
#include <stdlib.h>   // abort, _set_abort_behavior
#include <string.h>

#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <windows.h>

#include "level_file.h"
#include "oom_guard.h"
#include "put_in_place.h"  // the replace under way (cases 23-25)
#include "given_paths.h"   // the scratch folder from the command line, made whole and checked
#include "oom_sweep.h"     // the program's operator new (case 9 refuses every block with it): the one file of this program that includes it

// ---- Stand-ins for the parts of the game the chunk code calls (as level_file_test's)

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

namespace
{
	char const *const kAction = "Rename texture";
	char const *const kWhere = "the guard's test";
	char const *const kNoteWords = "the export folder is half made, so don't use it";
	char const *const kNotePath = "C:\\AvP test\\Half made export";
	char const *const kCloseWords = "the editor closes on purpose with NOTHING SAVED";
	UINT const kChildAskedForMemory = 7;   // case 9: the close asked for a block
	DWORD const kChildMostMs = 60000;      // a child that takes longer is stopped, and fails (a box up would hold it)
	UINT const kRoomAfter = 21;            // case 17: after the refusal, the block could be had
	UINT const kNoRoomAfter = 22;          // not even after it
	UINT const kRoomBefore = 23;           // the block could be had before the refusal: the address space wasn't all taken, so the case can't tell
	SIZE_T const kRoomBytes = 1024 * 1024; // the block asked for: big enough that the heap takes it straight from the address space

	OpenLevelFile *levelHeld = nullptr;    // where the guard reads the level from, as the editor's editedLevel

	// Every piece of the address space taken: reserved, never committed, so it costs no memory, biggest pieces first, until Windows refuses
	// even 64 KiB, the smallest piece it gives. In a 32-bit program that is all of it
	void TakeTheAddressSpace()
	{
		for (SIZE_T piece = (SIZE_T)1 << 30; piece >= 64 * 1024; piece /= 2)
		{
			while (VirtualAlloc(NULL, piece, MEM_RESERVE, PAGE_NOACCESS))
			{
			}
		}
	}

	bool RoomFor(SIZE_T bytes)
	{
		void *const block = HeapAlloc(GetProcessHeap(), 0, bytes);

		if (!block)
		{
			return false;
		}

		HeapFree(GetProcessHeap(), 0, block);
		return true;
	}

	DWORD WINAPI ThreadThatThrows(LPVOID)
	{
		throw std::runtime_error("a thread's exception that nothing catches");
	}

	// Cases 19-20: a stand-in for the game's crash writer (logString.cpp, WriteLogBeforeCrash), chained the way it is: set over the guard's at
	// the log's first line, it counts the crash and hands it on to the filter set before it. Past kMostPasses it hands it on no more, so the
	// red (the guard's filter set again over it, the two handing the crash to each other) ends with a count, not with the stack run out
	int const kMostPasses = 10;
	UINT const kPassesBase = 40;   // case 19's exit code: 40 + how many times the stand-in saw the one crash (41, once: the green)
	DWORD const kCppExceptionCode = 0xE06D7363;   // the code Microsoft's C++ gives every exception it throws, as Windows sees it
	LPTOP_LEVEL_EXCEPTION_FILTER standInBefore = nullptr;
	int standInPasses = 0;

	LONG WINAPI StandInForTheGamesCrashWriter(EXCEPTION_POINTERS *crash)
	{
		standInPasses++;

		if (standInPasses > kMostPasses)
		{
			return EXCEPTION_CONTINUE_SEARCH;
		}

		return standInBefore ? standInBefore(crash) : EXCEPTION_CONTINUE_SEARCH;
	}

	// Case 21: the second abort, made while the first close's box is being made: a hook on this thread sees the box's window made before it
	// is shown (so no box is ever on the screen), and aborts again
	UINT const kNoHook = 24;              // the hook couldn't be set: the case can't run
	UINT const kReportOff = 25;           // case 22: OomGuard_Start turned abort's Windows error report off
	UINT const kReportStillOn = 26;       // it didn't
	char const *const kSecondStopWords = "a second stop came while the editor was closing on purpose";

	LRESULT CALLBACK AbortAgainAtTheBox(int code, WPARAM wParam, LPARAM lParam)
	{
		if (code == HCBT_CREATEWND && host::OomGuard_Closing())
		{
			abort();
		}

		return CallNextHookEx(NULL, code, wParam, lParam);
	}

	// Cases 23-25: THE REPLACE UNDER WAY. A replace step that moves the old file aside, says so, then holds replaceHoldMs before it moves the
	// new one in, as a slow disk or a virus scanner can hold Windows' own
	UINT const kNoReplace = 27;           // the replace never got under way (or the folder wasn't usable): the case can't run
	DWORD const kReplaceStartMs = 20000;  // how long the child waits for its replace to get under way
	DWORD const kReplaceHoldMs = 2000;    // case 23: well under the close's 10-second bound, and long enough that a close that doesn't wait cuts it
	char const *const kLevelName = "Level.rif";
	char const *const kOldBytes = "the level as it was";
	char const *const kNewBytes = "the level as it was saved";
	char const *const kSavingWords = "a save is under way, and the next line says whether it finished";
	char const *const kFinishedWords = "the save that was under way finished before the editor closed";
	char const *const kMayNotWords = "a save was still under way when the editor closed, so it may not have finished";
	HANDLE replaceStarted = NULL;
	std::string replaceTarget;

	BOOL WINAPI HeldReplace(LPCSTR replaced, LPCSTR replacement, LPCSTR, DWORD, LPVOID, LPVOID)
	{
		std::string const aside = std::string(replaced) + ".aside";

		if (!MoveFileExA(replaced, aside.c_str(), MOVEFILE_REPLACE_EXISTING))
		{
			return FALSE;
		}

		SetEvent(replaceStarted);
		Sleep(kReplaceHoldMs);

		if (!MoveFileExA(replacement, replaced, 0))
		{
			return FALSE;
		}

		DeleteFileA(aside.c_str());   // as Windows' replace with no backup name: the old file gone
		return TRUE;
	}

	// Case 23: the file written over as the settings file is, on its own thread
	DWORD WINAPI WritesTheFile(LPVOID)
	{
		std::string why;
		bool filesLeft = false;

		host::PutInPlace_WriteSmallFile(replaceTarget.c_str(), kNewBytes, true, &why, &filesLeft);
		return 0;
	}

	// Case 24: a level's replace, marked as level_save.cpp marks a sitting's first save (the level, its ".saving", its ".bak.saving"), held for ever
	DWORD WINAPI HoldsALevelsMark(LPVOID)
	{
		std::string const saving = replaceTarget + ".saving";
		std::string const aside = replaceTarget + ".bak.saving";
		host::PutInPlace_UnderWay const underWay(replaceTarget.c_str(), saving.c_str(), aside.c_str());

		SetEvent(replaceStarted);
		Sleep(INFINITE);
		return 0;
	}

	// what runs on a thread of its own, and its replace waited for until it is under way: false when it never got there
	bool UnderWayOnAThread(LPTHREAD_START_ROUTINE what)
	{
		replaceStarted = CreateEventA(NULL, TRUE, FALSE, NULL);

		HANDLE const thread = replaceStarted ? CreateThread(NULL, 0, what, NULL, 0, NULL) : NULL;
		bool const underWay = thread && WaitForSingleObject(replaceStarted, kReplaceStartMs) == WAIT_OBJECT_0;

		if (thread)
		{
			CloseHandle(thread);
		}

		return underWay;
	}

	std::string FolderOf(std::string const &path)
	{
		size_t const slash = path.find_last_of("\\/");

		return slash == std::string::npos ? std::string(".") : path.substr(0, slash);
	}

	// The filters set in the editor's order (the guard's at the start, the game's writer at the log's first line, then OomGuard_LogTo), and
	// the one on top called as Windows calls it for a crash with this code. Called here, so no crash is raised, and no report
	// THE CHILD'S LOG: a name of its own in the child's working folder, which the parent makes the scratch folder (RunTheChild): the child is given no path on its command line, only which case to run
	char const *const kChildLogName = "child.log";

	[[noreturn]] void CrashUnderTheGamesWriter(std::string const &logPath, DWORD code)
	{
		SetUnhandledExceptionFilter(nullptr);   // main's NothingCaught taken off: what the chain hands on at its end comes back here
		host::OomGuard_Start();
		standInBefore = SetUnhandledExceptionFilter(StandInForTheGamesCrashWriter);
		host::OomGuard_LogTo(logPath);

		LPTOP_LEVEL_EXCEPTION_FILTER const top = SetUnhandledExceptionFilter(nullptr);
		EXCEPTION_RECORD record = {};
		CONTEXT context = {};
		EXCEPTION_POINTERS crash = {&record, &context};

		SetUnhandledExceptionFilter(top);
		record.ExceptionCode = code;

		if (top)
		{
			top(&crash);
		}

		ExitProcess(kPassesBase + standInPasses);
	}

	// ---- THE CHILD: one case, which ends the program. Exit code 0 means the case didn't end it, which the parent fails
	[[noreturn]] void Child(std::string const &which)
	{
		std::string const logPath = kChildLogName;

		host::OomGuard_NobodyWatching(true);   // (no error report either: main called oom::NoErrorReports first)

		if (which == "filter-chain")
		{
			CrashUnderTheGamesWriter(logPath, EXCEPTION_ACCESS_VIOLATION);
		}

		if (which == "filter-chain-cpp")
		{
			CrashUnderTheGamesWriter(logPath, kCppExceptionCode);
		}

		if (which == "abort-report-off")
		{
			// the report turned back on (main's oom::NoErrorReports turned it off), then the guard started: it must turn it off again. Nothing
			// aborts here, so no report can be raised
			_set_abort_behavior(_CALL_REPORTFAULT, _CALL_REPORTFAULT);
			host::OomGuard_Start();
			ExitProcess((_set_abort_behavior(0, 0) & _CALL_REPORTFAULT) ? kReportStillOn : kReportOff);
		}

		if (which != "thread-no-guard" && which != "reserve-room-no-guard")
		{
			host::OomGuard_Start();
			host::OomGuard_LogTo(logPath);
		}

		OpenLevelFile one;
		OpenLevelFile another;

		levelHeld = &one;

		if (which == "differs-level")
		{
			host::OomGuard_RefusedNow(kAction, &levelHeld, &another, one.Identity().open, one.Identity().swap, one.Changes());
		}
		else if (which == "differs-open")
		{
			host::OomGuard_RefusedNow(kAction, &levelHeld, &one, one.Identity().open + 1, one.Identity().swap, one.Changes());
		}
		else if (which == "differs-swap")
		{
			host::OomGuard_RefusedNow(kAction, &levelHeld, &one, one.Identity().open, one.Identity().swap + 1, one.Changes());
		}
		else if (which == "differs-changes")
		{
			host::OomGuard_RefusedNow(kAction, &levelHeld, &one, one.Identity().open, one.Identity().swap, one.Changes() + 1);
		}
		else if (which == "close-no-memory")
		{
			// a refusal first, which gives the reserve back: the close then has none to give back
			host::OomGuard_Refusable(kAction, &levelHeld, []() { throw std::bad_alloc(); });

			try
			{
				oom::Ready(1, oom::Mode::From);
				oom::Window counted;
				host::OomGuard_Close(host::OomClose::OutOfMemory, kWhere);
			}
			catch (...)
			{
				ExitProcess(kChildAskedForMemory);
			}
		}
		else if (which == "thread" || which == "thread-no-guard")
		{
			std::thread lost([]() { throw std::runtime_error("a thread's exception that nothing catches"); });
			lost.join();
		}
		else if (which == "createthread")
		{
			HANDLE const thread = CreateThread(NULL, 0, ThreadThatThrows, NULL, 0, NULL);

			if (thread)
			{
				WaitForSingleObject(thread, kChildMostMs);
				CloseHandle(thread);
			}
		}
		else if (which == "note-kept")
		{
			try
			{
				host::OomCloseNote note(kNoteWords, kNotePath);
				throw std::bad_alloc();
			}
			catch (std::bad_alloc const &)
			{
				host::OomGuard_Close(host::OomClose::OutOfMemory, kWhere);
			}
		}
		else if (which == "note-ended")
		{
			{
				host::OomCloseNote note(kNoteWords, kNotePath);
			}

			host::OomGuard_Close(host::OomClose::OutOfMemory, kWhere);
		}
		else if (which == "note-caught-below")
		{
			try
			{
				host::OomCloseNote note(kNoteWords, kNotePath);
				throw std::bad_alloc();
			}
			catch (std::bad_alloc const &)
			{
				// caught lower down: the action said no on its own
			}

			host::OomGuard_TakeTheReserveAgain();   // the next way in
			host::OomGuard_Close(host::OomClose::OutOfMemory, kWhere);
		}
		else if (which == "nested")
		{
			host::OomGuard_Refusable("the outer action", &levelHeld, [&]() {
				levelHeld = &another;   // the outer action's change: another level swapped in
				host::OomGuard_Refusable(kAction, &levelHeld, []() { throw std::bad_alloc(); });
			});
		}
		else if (which == "reserve-room" || which == "reserve-room-no-guard")
		{
			TakeTheAddressSpace();

			if (RoomFor(kRoomBytes))
			{
				ExitProcess(kRoomBefore);
			}

			host::OomGuard_Refusable(kAction, &levelHeld, []() { throw std::bad_alloc(); });
			ExitProcess(RoomFor(kRoomBytes) ? kRoomAfter : kNoRoomAfter);
		}
		else if (which == "abort-twice")
		{
			if (!SetWindowsHookExA(WH_CBT, AbortAgainAtTheBox, NULL, GetCurrentThreadId()))
			{
				ExitProcess(kNoHook);
			}

			host::OomGuard_NobodyWatching(false);   // the box is made (and the hook stops it before it is shown)
			abort();
		}
		else if (which == "replace-waited" || which == "replace-stuck" || which == "replace-own-thread")
		{
			std::string folder;

			if (!GivenScratchFolder(FolderOf(logPath).c_str(), &folder))
			{
				ExitProcess(kNoReplace);
			}

			replaceTarget = folder + "\\" + kLevelName;

			if (which == "replace-own-thread")
			{
				std::string const saving = replaceTarget + ".saving";
				std::string const aside = replaceTarget + ".bak.saving";
				host::PutInPlace_UnderWay const underWay(replaceTarget.c_str(), saving.c_str(), aside.c_str());

				host::OomGuard_Close(host::OomClose::OutOfMemory, kWhere);
			}

			host::PutInPlace_TestsStep() = HeldReplace;

			if (!UnderWayOnAThread(which == "replace-waited" ? WritesTheFile : HoldsALevelsMark))
			{
				ExitProcess(kNoReplace);
			}

			host::OomGuard_Close(host::OomClose::OutOfMemory, kWhere);
		}

		ExitProcess(0);
	}

	// ---- THE PARENT'S SIDE: a child run, and what it left
	struct ChildEnd
	{
		bool ran = false;
		bool hung = false;
		DWORD code = 0;
		ULONGLONG ms = 0;   // from its start to its end
		std::string log;
	};

	ChildEnd RunTheChild(std::string const &which, std::string const &scratch)
	{
		ChildEnd end;
		char self[MAX_PATH] = "";
		DWORD const length = GetModuleFileNameA(NULL, self, MAX_PATH);

		if (length == 0 || length >= MAX_PATH)
		{
			return end;
		}

		std::string const logPath = scratch + "\\" + kChildLogName;
		std::string const words = "\"" + std::string(self) + "\" child " + which;
		std::vector<char> commandLine(words.begin(), words.end());
		STARTUPINFOA start = {};
		PROCESS_INFORMATION child = {};

		commandLine.push_back(0);
		start.cb = sizeof(start);
		DeleteFileA(logPath.c_str());

		ULONGLONG const started = GetTickCount64();

		// no console of its own (CREATE_NO_WINDOW): the close's words on stderr go nowhere, and only the log is read
		if (!CreateProcessA(self, commandLine.data(), NULL, NULL, FALSE, CREATE_NO_WINDOW, NULL, scratch.c_str(), &start, &child))   // the child starts IN the scratch folder
		{
			return end;
		}

		end.ran = true;

		if (WaitForSingleObject(child.hProcess, kChildMostMs) != WAIT_OBJECT_0)
		{
			end.hung = true;
			TerminateProcess(child.hProcess, 99);
			WaitForSingleObject(child.hProcess, 5000);
		}

		end.ms = GetTickCount64() - started;
		GetExitCodeProcess(child.hProcess, &end.code);
		CloseHandle(child.hThread);
		CloseHandle(child.hProcess);

		std::vector<char> bytes;

		if (oom::BytesOfFile(logPath, &bytes))
		{
			end.log.assign(bytes.begin(), bytes.end());
		}

		DeleteFileA(logPath.c_str());
		return end;
	}

	bool Holds(std::string const &text, char const *part)
	{
		return text.find(part) != std::string::npos;
	}

	bool There(std::string const &path)
	{
		return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
	}

	// Case 23's file as it was, and nothing an earlier run left beside it
	bool ReadyTheFile(std::string const &file)
	{
		DeleteFileA((file + ".writing").c_str());
		DeleteFileA((file + ".aside").c_str());

		HANDLE const out = CreateFileA(file.c_str(), GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
		DWORD wrote = 0;
		bool const written = out != INVALID_HANDLE_VALUE && WriteFile(out, kOldBytes, (DWORD)strlen(kOldBytes), &wrote, NULL) && wrote == strlen(kOldBytes);

		if (out != INVALID_HANDLE_VALUE)
		{
			CloseHandle(out);
		}

		return written;
	}

	// A child that must close on purpose: exit code 3, the close's line (with mustSay in it, and mustNotSay not), and no folder of the
	// player's in it
	void ExpectClose(char const *title, std::string const &which, std::string const &scratch, char const *mustSay, char const *mustNotSay)
	{
		ChildEnd const end = RunTheChild(which, scratch);
		bool const line = Holds(end.log, kCloseWords);
		bool const says = !mustSay || Holds(end.log, mustSay);
		bool const saysNot = mustNotSay && Holds(end.log, mustNotSay);
		bool const anyPath = Holds(end.log, scratch.c_str()) || Holds(end.log, kNotePath);
		std::string shown = end.log.substr(0, end.log.find('\r'));

		while (!shown.empty() && (shown[0] == '\t' || shown[0] == ' '))
		{
			shown.erase(0, 1);
		}

		oom::Say(end.ran && !end.hung && end.code == 3 && line && says && !saysNot && !anyPath,
			std::string(title) + ": " + (!end.ran ? "the child didn't start" : end.hung ? "the child hung (a box up?)" : "exit code " + std::to_string(end.code)) +
			(line ? ", the line: " + shown : ", NO line in the log") + (says ? "" : std::string(" (it doesn't say \"") + mustSay + "\")") +
			(saysNot ? std::string(" (it says \"") + mustNotSay + "\")" : "") + (anyPath ? " (it holds a folder's path)" : ""));
	}
}

int main(int argc, char **argv)
{
	setvbuf(stdout, NULL, _IONBF, 0);
	oom::NoErrorReports();   // first of all, in the children too: no test raises a Windows error report

	if (argc >= 3 && strcmp(argv[1], "child") == 0)
	{
		Child(argv[2]);
	}

	std::string scratch;

	if (argc < 2 || !GivenScratchFolder(argv[1], &scratch))
	{
		printf("  FAILED  give a scratch folder (a plain folder, made when missing): nothing was tested\n");
		return 1;
	}

	// ---- IN THIS PROGRAM. The guard started as the editor starts it, with nobody at the screen (a close shows no box)
	host::OomGuard_NobodyWatching(true);
	host::OomGuard_Start();

	bool ran = false;
	bool const done = host::OomGuard_Refusable(kAction, &levelHeld, [&]() { ran = true; });

	oom::Say(done && ran && !host::OomGuard_Refusal(), "(1) an action that ends as usual: true, and no words wait");

	std::string const expected = std::string("Not enough memory for ") + kAction + ": nothing was changed. Save your work soon.";
	bool const refused = !host::OomGuard_Refusable(kAction, &levelHeld, []() { throw std::bad_alloc(); });
	char const *const words = host::OomGuard_Refusal();

	oom::Say(refused && words && expected == words && !host::OomGuard_HoldsTheReserve(),
		std::string("(2) out of memory with no level open: refused, the reserve given back, the words: ") + (words ? words : "(none)"));

	bool const stillWaiting = host::OomGuard_Refusal() == words;

	host::OomGuard_RefusalShown();
	oom::Say(stillWaiting && !host::OomGuard_Refusal(), "(2) the words wait until they are shown, then they are gone");

	host::OomGuard_TakeTheReserveAgain();
	oom::Say(host::OomGuard_HoldsTheReserve(), "(3) the reserve is taken again at the next way in");

	OpenLevelFile level;

	levelHeld = &level;

	bool const refusedOpen = !host::OomGuard_Refusable(kAction, &levelHeld, []() { throw std::bad_alloc(); });

	oom::Say(refusedOpen && host::OomGuard_Refusal(), "(4) out of memory with a level open, its counters as they were: refused");
	host::OomGuard_RefusalShown();
	host::OomGuard_TakeTheReserveAgain();

	bool wentOn = false;

	try
	{
		host::OomGuard_Refusable(kAction, &levelHeld, []() { throw std::runtime_error("not a memory shortage"); });
	}
	catch (std::runtime_error const &)
	{
		wentOn = true;
	}

	oom::Say(wentOn && !host::OomGuard_Refusal(), "(5) any other exception goes on out of it, and nothing is said as refused");
	levelHeld = nullptr;

	// ---- IN A CHILD EACH
	char const *const changeWords = "it ran out of memory in the middle of a change (at: Rename texture)";

	ExpectClose("(6) refused with another level object", "differs-level", scratch, changeWords, nullptr);
	ExpectClose("(7) refused with another open of a level in the same object", "differs-open", scratch, changeWords, nullptr);
	ExpectClose("(7b) refused with the level swapped in memory", "differs-swap", scratch, changeWords, nullptr);
	ExpectClose("(8) refused with the level's Changes() moved", "differs-changes", scratch, changeWords, nullptr);
	ExpectClose("(9) the close with no reserve and every block refused", "close-no-memory", scratch, "(at: the guard's test)", nullptr);
	ExpectClose("(10) a std::thread that lets an exception out", "thread", scratch, "(std::terminate or abort)", nullptr);

	ChildEnd const red = RunTheChild("thread-no-guard", scratch);

	oom::Say(red.ran && !red.hung && red.code == 3 && !Holds(red.log, kCloseWords),
		"(11) the red control, the same with no guard: exit code " + std::to_string(red.code) + (Holds(red.log, kCloseWords) ? ", with a line" : ", and no line: a silent end"));

	ExpectClose("(12) a CreateThread thread that lets an exception out", "createthread", scratch, "(at: a thread with no catch of its own)", nullptr);
	ExpectClose("(13) a note kept by the exception that left it", "note-kept", scratch, kNoteWords, nullptr);
	ExpectClose("(14) a note whose owner ended as usual", "note-ended", scratch, nullptr, kNoteWords);
	ExpectClose("(15) a note whose exception was caught lower down, at the next way in", "note-caught-below", scratch, nullptr, kNoteWords);
	ExpectClose("(16) one refusable action inside another: the outer one decides", "nested", scratch, "(at: the outer action)", nullptr);

#if defined(__SANITIZE_ADDRESS__)
	// UNDER THE ADDRESS SANITIZER cases 17 and 18 cannot run: their child takes every address there is (TakeTheAddressSpace), and the sanitizer then has none for its
	// own memory, so it stops the child with "Failed to mmap" (exit 1) before the case can answer (measured 2026-12-29, both children). The plain build runs both, where
	// they stay a gate; here each is said left out, in the words the runner reads and counts (tests/sanitizer-skips.txt names both)
	printf("  SKIPPED UNDER THE SANITIZER (17) the address space all taken: the sanitizer needs addresses of its own (it stops with \"Failed to mmap\"); the plain build runs it\n");
	printf("  SKIPPED UNDER THE SANITIZER (18) its red control, no guard and so no reserve: the same; the plain build runs it\n");
#else
	ChildEnd const room = RunTheChild("reserve-room", scratch);
	ChildEnd const noRoom = RunTheChild("reserve-room-no-guard", scratch);

	oom::Say(room.ran && !room.hung && room.code == kRoomAfter,
		"(17) the address space all taken: no room for 1 MiB, and room once a refusal gave the reserve back: exit code " + std::to_string(room.code) +
		" (21 room after, 22 none, 23 room before: the space wasn't all taken)");
	oom::Say(noRoom.ran && !noRoom.hung && noRoom.code == kNoRoomAfter,
		"(18) its red control, no guard and so no reserve: no room after the refusal either: exit code " + std::to_string(noRoom.code));
#endif

	ChildEnd const chain = RunTheChild("filter-chain", scratch);

	oom::Say(chain.ran && !chain.hung && chain.code == kPassesBase + 1 && !Holds(chain.log, kCloseWords),
		"(19) an access violation under the game's crash writer: through it once, then on to Windows, no close: exit code " +
		std::to_string(chain.code) + " (41: once; 51: the two filters handed it to each other until the stand-in stopped)" +
		(Holds(chain.log, kCloseWords) ? ", and a close's line" : ""));

	ExpectClose("(20) a thread's C++ exception under the game's crash writer: the guard still closes", "filter-chain-cpp", scratch,
		"(at: a thread with no catch of its own)", nullptr);

	ChildEnd const twice = RunTheChild("abort-twice", scratch);
	bool const twiceLine = Holds(twice.log, kCloseWords) && Holds(twice.log, "(std::terminate or abort)");
	bool const twiceSaid = Holds(twice.log, kSecondStopWords);

	oom::Say(twice.ran && !twice.hung && twice.code == 3 && twiceLine && twiceSaid && !Holds(twice.log, scratch.c_str()),
		"(21) a second abort while the close's box is being made: exit code " + std::to_string(twice.code) +
		(twice.code == kNoHook ? " (the hook couldn't be set: nothing was tested)" : "") + (twiceLine ? ", the close's line" : ", NO close's line") +
		(twiceSaid ? ", then the second stop's line: it came back to the guard" :
		", and NO second stop's line: it took the C runtime's default exit (the red), or no box was made at all (no desktop), so it never came"));

	ChildEnd const report = RunTheChild("abort-report-off", scratch);

	oom::Say(report.ran && !report.hung && report.code == kReportOff, "(22) the guard's start turns abort's Windows error report off: exit code " +
		std::to_string(report.code) + " (25 off, 26 still on)");

	// ---- THE REPLACE UNDER WAY
	std::string const file = scratch + "\\" + kLevelName;
	bool const ready = ReadyTheFile(file);
	ChildEnd const waited = RunTheChild("replace-waited", scratch);
	std::vector<char> after;
	bool const inPlace = oom::BytesOfFile(file, &after) && std::string(after.begin(), after.end()) == kNewBytes;
	bool const waitedSaid = Holds(waited.log, kSavingWords) && Holds(waited.log, kFinishedWords);

	oom::Say(ready && waited.ran && !waited.hung && waited.code == 3 && inPlace && waitedSaid && !Holds(waited.log, scratch.c_str()),
		"(23) a close while another thread's replace is under way, held " + std::to_string(kReplaceHoldMs) + " ms: exit code " + std::to_string(waited.code) +
		(!ready ? " (the file couldn't be made: nothing was tested)" : waited.code == kNoReplace ? " (the replace never got under way: nothing was tested)" : "") +
		(inPlace ? ", the file in place with the new bytes" : There(file) ? ", the file there but NOT with the new bytes" :
		", NOTHING under the file's name (the red: the close cut the replace)") +
		(waitedSaid ? ", and the lines say a save was under way and finished" : ", and the lines DON'T say a save was waited for"));
	DeleteFileA(file.c_str());
	DeleteFileA((file + ".writing").c_str());
	DeleteFileA((file + ".aside").c_str());

	ChildEnd const stuck = RunTheChild("replace-stuck", scratch);
	bool const stuckWaited = stuck.ms >= host::kPutInPlace_MostWaitMs && stuck.ms < host::kPutInPlace_MostWaitMs + 20000;
	bool const stuckNamed = Holds(stuck.log, kMayNotWords) && Holds(stuck.log, "\"Level.rif.saving\"") && Holds(stuck.log, "\"Level.rif.bak.saving\"") &&
		Holds(stuck.log, "keep the one you want as \"Level.rif\"");

	oom::Say(stuck.ran && !stuck.hung && stuck.code == 3 && stuckWaited && stuckNamed && !Holds(stuck.log, scratch.c_str()),
		"(24) a close while a level's replace is held for ever: exit code " + std::to_string(stuck.code) + " after " + std::to_string(stuck.ms) +
		" ms (the bound: " + std::to_string(host::kPutInPlace_MostWaitMs) + ")" + (stuck.code == kNoReplace ? " (the replace never got under way: nothing was tested)" : "") +
		(stuckWaited ? ", the bound waited" : ", NOT the bound") +
		(stuckNamed ? ", and the line names the level's .saving and .bak.saving" : ", and the line DOESN'T name them") +
		(Holds(stuck.log, scratch.c_str()) ? " (it holds a folder's path)" : ""));

	ChildEnd const own = RunTheChild("replace-own-thread", scratch);
	bool const ownQuick = own.ms < host::kPutInPlace_MostWaitMs / 2;

	oom::Say(own.ran && !own.hung && own.code == 3 && ownQuick && Holds(own.log, kMayNotWords) && !Holds(own.log, scratch.c_str()),
		"(25) a close on the thread whose own replace is under way: exit code " + std::to_string(own.code) + " after " + std::to_string(own.ms) + " ms" +
		(ownQuick ? ", no wait on itself" : ", it WAITED on itself") + (Holds(own.log, kMayNotWords) ? ", and the line says that save may not have finished" :
		", and the line DOESN'T say that save may not have finished"));

	printf("%d checks, %d failed\n", oom::linesOk + oom::linesFailed, oom::linesFailed);
	return oom::linesFailed == 0 ? 0 : 1;
}
