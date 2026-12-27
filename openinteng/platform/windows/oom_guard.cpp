// oom_guard.cpp: see oom_guard.h. Written 2026-12-12 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "oom_guard.h"

#include <windows.h>
#include <signal.h>
#include <stdlib.h>   // _set_abort_behavior
#include <string.h>

#include <atomic>
#include <exception>

#include "level_file.h"
#include "log_files.h"      // LogFiles_OpenToAdd: the log opened the way the game's own writer opens it
#include "put_in_place.h"   // PutInPlace_WaitForReplaces: a close waits for a save's replace under way

namespace host
{
	namespace
	{
		// THE RESERVE: memory set aside at the start and given back by a close or a refusal, so that what comes after them (the close's box, the
		// next frame that draws a refusal's words) has room. 8 MiB: ruled 2026-12-12 (a frame needs less; the level's own copies are a few MB)
		size_t const kReserveBytes = 8u * 1024u * 1024u;

		// The exit code of a close on purpose: not 0 (a close by the user) nor 1 (a start that failed). The same as the level-half-made close it
		// replaces (dc9c0b7d), so the team's tools read a 3 as "closed on purpose"
		UINT const kExitClosedOnPurpose = 3;

		// The line a second stop writes while a close is under way (the first close's line is already in the log)
		char const *const kSecondStopLine = "\tError: a second stop came while the editor was closing on purpose: it ends at once\r\n";

		// The code Microsoft's C++ gives every exception it throws, as Windows sees it ("msc" in its last three letters)
		DWORD const kCppExceptionCode = 0xE06D7363;

		std::atomic<void *> reserve(nullptr);
		std::atomic<bool> closing(false);
		HANDLE logFile = INVALID_HANDLE_VALUE;
		bool nobodyWatching = false;
		int refusableDepth = 0;
		LPTOP_LEVEL_EXCEPTION_FILTER crashFilterBefore = nullptr;   // the filter set before the guard's (the game's crash writer): every crash that isn't ours goes on to it

		// THE NOTE (OomCloseNote) and the words a close and a refusal make: fixed buffers, so neither asks for memory
		char noteWords[192] = "";
		char notePath[MAX_PATH + 1] = "";
		bool noteAlive = false;
		char refusalWords[256] = "";
		bool refusalWaiting = false;
		char closeLine[1024] = "";
		char closeScreen[1536] = "";

		// text put on the end of a buffer, cut where the buffer ends: no memory asked for
		void Add(char *buffer, size_t size, char const *text)
		{
			size_t used = strnlen(buffer, size);

			for (size_t i = 0; text && text[i] && used + 1 < size; i++)
			{
				buffer[used++] = text[i];
			}

			buffer[used < size ? used : size - 1] = 0;
		}

		void GiveBackTheReserve()
		{
			void *const block = reserve.exchange(nullptr);

			if (block)
			{
				HeapFree(GetProcessHeap(), 0, block);
			}
		}

		void WriteLine(HANDLE to, char const *text)
		{
			if (to != INVALID_HANDLE_VALUE && to != NULL)
			{
				DWORD written = 0;

				WriteFile(to, text, (DWORD)strlen(text), &written, NULL);
			}
		}

		// THE SAVES UNDER WAY (put_in_place.h). A replace cut halfway leaves the level, or the settings file, under no name of its own, so before
		// the program ends a close waits for any replace another thread has under way (never its own: it would wait on itself), at most
		// kPutInPlace_MostWaitMs, then writes a line: that it finished, or that it may not have, with its files' names (promised: the close's
		// line said one comes, so it comes even if the replace ended in between). True when one is still under way, which the end of the
		// program cuts. The line is made on the stack: no memory asked for
		bool WaitForTheSaves(bool promised)
		{
			if (!promised && !PutInPlace_AnyUnderWay())
			{
				return false;
			}

			PutInPlace_WaitForReplaces(kPutInPlace_MostWaitMs);

			bool const cut = PutInPlace_AnyUnderWay();
			char line[2048] = "";

			Add(line, sizeof(line), cut ? "\tError: a save was still under way when the editor closed, so it may not have finished, and nothing was deleted: " :
			                              "\tError: the save that was under way finished before the editor closed");

			if (cut)
			{
				PutInPlace_AddUnderWayWords(line, sizeof(line) - 2);
			}

			Add(line, sizeof(line), "\r\n");
			WriteLine(logFile, line);

			if (logFile != INVALID_HANDLE_VALUE)
			{
				FlushFileBuffers(logFile);
			}

			WriteLine(GetStdHandle(STD_ERROR_HANDLE), line);
			return cut;
		}

		// abort's signal is the whole process's (MSVC keeps one handler for SIGABRT, not one per thread), and std::terminate calls abort: so a
		// std::thread whose function lets an exception out, on any thread, the game's included, ends here, with the line, and not silently.
		// The C runtime sets abort's handler back to its default just before calling it (UCRT raise), so the first thing done here is to set
		// it again: a second abort while the first is closing (its box's messages, or another thread) comes back here, and the close's own
		// guard against a second close ends it at once with exit 3. Without this, that second abort took the default: __fastfail
		void __cdecl Aborted(int)
		{
			signal(SIGABRT, Aborted);
			OomGuard_Close(OomClose::Aborted, "std::terminate or abort");
		}

		// A C++ exception that leaves a thread made with CreateThread or _beginthreadex ends here, not in std::terminate: Windows finds no
		// handler for it. Only those are closed on purpose; any other (an access violation) goes on to the filter that was set before the
		// guard's, as before. The game's crash writer (logString.cpp) is set AFTER the guard's, at the log's first line: it writes what waits
		// and the crash's words, then hands every crash on to this one (its filterBeforeOurs), so a thread's C++ exception still ends here
		LONG WINAPI Unhandled(EXCEPTION_POINTERS *info)
		{
			if (info && info->ExceptionRecord && info->ExceptionRecord->ExceptionCode == kCppExceptionCode)
			{
				OomGuard_Close(OomClose::Unexpected, "a thread with no catch of its own");
			}

			return crashFilterBefore ? crashFilterBefore(info) : EXCEPTION_CONTINUE_SEARCH;
		}

		// The guard's filter set over whatever is set now, which is kept to pass the rest on to (never the guard's own: that would call itself)
		void SetTheCrashFilter()
		{
			LPTOP_LEVEL_EXCEPTION_FILTER const before = SetUnhandledExceptionFilter(Unhandled);

			if (before != Unhandled)
			{
				crashFilterBefore = before;
			}
		}
	}

	void OomGuard_Start()
	{
		if (!reserve.load())
		{
			reserve = HeapAlloc(GetProcessHeap(), 0, kReserveBytes);
		}

		// abort's Windows error report off: an abort that comes in the moment before Aborted has set itself again takes the default, which is
		// then a plain exit 3, never __fastfail and a report (a report can carry the player's folders off their machine)
		_set_abort_behavior(0, _CALL_REPORTFAULT | _WRITE_ABORT_MSG);
		signal(SIGABRT, Aborted);
		SetTheCrashFilter();
	}

	void OomGuard_LogTo(std::string const &logPath)
	{
		if (logFile == INVALID_HANDLE_VALUE && !logPath.empty())
		{
			logFile = LogFiles_OpenToAdd(logPath);
		}

		// The crash filter is NOT set again here (it was until 2026-12-12): the game's crash writer, set at the log's first line, already
		// hands every crash on to the guard's. Set over it, the guard's would hand the crashes back to it, and an access violation would go
		// round the two for ever, writing the crash's words each time, until the stack ran out
	}

	void OomGuard_NobodyWatching(bool nobody)
	{
		nobodyWatching = nobody;
	}

	bool OomGuard_Closing()
	{
		return closing.load();
	}

	void OomGuard_TakeTheReserveAgain()
	{
		if (!reserve.load())
		{
			void *const block = HeapAlloc(GetProcessHeap(), 0, kReserveBytes);
			void *expected = nullptr;

			if (block && !reserve.compare_exchange_strong(expected, block))
			{
				HeapFree(GetProcessHeap(), 0, block);
			}
		}

		// a note whose owner has gone (its edit ended, or the exception it noted was caught below the top) is no longer the close's
		if (!noteAlive)
		{
			noteWords[0] = 0;
			notePath[0] = 0;
		}
	}

	bool OomGuard_HoldsTheReserve()
	{
		return reserve.load() != nullptr;
	}

	[[noreturn]] void OomGuard_Close(OomClose why, char const *where)
	{
		// a close while a close is under way (the box's own messages, a second abort, or a second thread): out once any save under way has
		// finished (or the wait ran out), with one fixed line that says so (it asks for no memory) and no second box
		if (closing.exchange(true))
		{
			WriteLine(logFile, kSecondStopLine);
			WriteLine(GetStdHandle(STD_ERROR_HANDLE), kSecondStopLine);
			WaitForTheSaves(false);
			ExitProcess(kExitClosedOnPurpose);
		}

		GiveBackTheReserve();

		char const *const reason = why == OomClose::OutOfMemory ? "it ran out of memory in the middle of a change" :
			why == OomClose::Unexpected ? "something went wrong that nothing expected (an exception nobody caught)" :
			why == OomClose::Aborted ? "it was stopped (std::terminate or abort)" :
			"it ran out of memory in the middle of an edit, and couldn't put the level back as it was";

		// the line: no path in it, ever (the log holds none of the player's folders: log_files.h)
		closeLine[0] = 0;
		Add(closeLine, sizeof(closeLine), "\tError: the editor closes on purpose with NOTHING SAVED: ");
		Add(closeLine, sizeof(closeLine), reason);
		Add(closeLine, sizeof(closeLine), " (at: ");
		Add(closeLine, sizeof(closeLine), where ? where : "a place with no name");
		Add(closeLine, sizeof(closeLine), ")");

		if (noteWords[0])
		{
			Add(closeLine, sizeof(closeLine), "; ");
			Add(closeLine, sizeof(closeLine), noteWords);
			Add(closeLine, sizeof(closeLine), notePath[0] ? " (named on the screen)" : "");
		}

		bool const saving = PutInPlace_AnyUnderWay();

		Add(closeLine, sizeof(closeLine), saving ? "; a save is under way, and the next line says whether it finished\r\n" :
		                                           "; the level file on the disk is as it was last saved\r\n");
		WriteLine(logFile, closeLine);

		if (logFile != INVALID_HANDLE_VALUE)
		{
			FlushFileBuffers(logFile);
		}

		WriteLine(GetStdHandle(STD_ERROR_HANDLE), closeLine);

		bool const cut = WaitForTheSaves(saving);   // after the close's own line, so the log has it even if the wait is cut short

		if (!nobodyWatching)
		{
			closeScreen[0] = 0;
			Add(closeScreen, sizeof(closeScreen), "The editor closes now: ");
			Add(closeScreen, sizeof(closeScreen), reason);
			Add(closeScreen, sizeof(closeScreen), cut ? ".\n\nNothing was saved. A save was under way, and may not have finished: " :
			                                            ".\n\nNothing was saved. Your level file is as you last saved it.");

			if (cut)
			{
				PutInPlace_AddUnderWayWords(closeScreen, sizeof(closeScreen));
			}

			if (noteWords[0])
			{
				Add(closeScreen, sizeof(closeScreen), "\n\n");
				Add(closeScreen, sizeof(closeScreen), noteWords);

				if (notePath[0])
				{
					Add(closeScreen, sizeof(closeScreen), ":\n");
					Add(closeScreen, sizeof(closeScreen), notePath);
				}
			}

			MessageBoxA(NULL, closeScreen, "AVP_OpenInteng", MB_OK | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND | MB_TASKMODAL);

			// the box may have been up a long while: a replace begun meanwhile (one that didn't ask PutInPlace_RefuseWhile) is waited for too
			if (!cut)
			{
				WaitForTheSaves(false);
			}
		}

		ExitProcess(kExitClosedOnPurpose);
	}

	OomCloseNote::OomCloseNote(char const *words, char const *path)
		: unwindingAtStart(std::uncaught_exceptions())
	{
		noteWords[0] = 0;
		notePath[0] = 0;
		Add(noteWords, sizeof(noteWords), words);
		Add(notePath, sizeof(notePath), path);
		noteAlive = true;
	}

	OomCloseNote::~OomCloseNote()
	{
		noteAlive = false;

		// ended as usual: the note goes. Left by an exception: the note stays for the close that is coming (or until the next way in, when
		// the exception was caught below the top)
		if (std::uncaught_exceptions() <= unwindingAtStart)
		{
			noteWords[0] = 0;
			notePath[0] = 0;
		}
	}

	int OomGuard_RefusableDepth(int change)
	{
		refusableDepth += change;
		return refusableDepth;
	}

	void OomGuard_Counters(OpenLevelFile *level, uint64_t *open, uint64_t *swap, unsigned *changes)
	{
		LevelIdentity const identity = level ? level->Identity() : LevelIdentity();

		*open = identity.open;
		*swap = identity.swap;
		*changes = level ? level->Changes() : 0;
	}

	bool OomGuard_RefusedNow(char const *action, OpenLevelFile *const *watched, OpenLevelFile *levelBefore, uint64_t openBefore, uint64_t swapBefore,
	                         unsigned changesBefore)
	{
		OpenLevelFile *const levelNow = watched ? *watched : nullptr;
		uint64_t open = 0, swap = 0;
		unsigned changes = 0;

		OomGuard_Counters(levelNow, &open, &swap, &changes);

		// not proven at run time: another level, or this one changed (a step of the edit was made before the throw). Never go on with it
		if (levelNow != levelBefore || open != openBefore || swap != swapBefore || changes != changesBefore)
		{
			OomGuard_Close(OomClose::OutOfMemory, action);
		}

		GiveBackTheReserve();
		refusalWords[0] = 0;
		Add(refusalWords, sizeof(refusalWords), "Not enough memory for ");
		Add(refusalWords, sizeof(refusalWords), action ? action : "that");
		Add(refusalWords, sizeof(refusalWords), ": nothing was changed. Save your work soon.");
		refusalWaiting = true;
		return false;
	}

	char const *OomGuard_Refusal()
	{
		return refusalWaiting ? refusalWords : nullptr;
	}

	void OomGuard_RefusalShown()
	{
		refusalWaiting = false;
	}
}
