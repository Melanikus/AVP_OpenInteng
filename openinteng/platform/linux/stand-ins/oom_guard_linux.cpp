// oom_guard_linux.cpp: oom_guard.h on Linux (written 2026-12-19 for the Open Inteng Linux proof of concept; the refusal, the reserve and the wait for a save under way added 2026-12-20). It does what
// the Windows file (platform/windows/oom_guard.cpp) does, with the same words: when memory runs out, an action the editor may refuse (OomGuard_Refusable) is refused when the level is proved untouched
// and the editor goes on; anything else CLOSES ON PURPOSE (exit 3, its line in the log, nothing saved on the way out), after waiting up to 10 seconds for a save's replace under way (put_in_place.h).
//
// WHAT IS DIFFERENT FROM WINDOWS, and why:
//   - abort(): Windows turns it into this close. On Linux the crash record (crash_report_linux.h) takes SIGABRT: it leaves the record and the program ends by the signal, which is worth more to the
//     person reading the report than the same exit code. The record says the program stopped itself, on purpose.
//   - A refusal needs a failed allocation, and on Linux that is rare: with the system's usual settings malloc does not fail, and a program that has used too much is ended by the kernel with SIGKILL,
//     which nothing can catch (no record, no words). A std::bad_alloc comes only when the address space runs out (the 32-bit build, `ulimit -v`, vm.overcommit_memory=2).
//   - No box on the screen: the words go to the log and the error output.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <atomic>
#include <string>

#include "crash_report_linux.h"
#include "level_file.h"
#include "logstring.h"
#include "oom_guard.h"
#include "put_in_place.h"

namespace host
{
	namespace
	{
		// THE RESERVE: memory set aside at the start and given back by a close or a refusal, so that what comes after them (the close's lines, the next frame that draws a refusal's words) has room.
		// 8 MiB, as on Windows (ruled 2026-12-12 there: a frame needs less; the level's own copies are a few MB)
		size_t const kReserveBytes = 8u * 1024u * 1024u;

		std::atomic<void *> reserve(nullptr);
		std::atomic<bool> closing(false);
		int refusableDepth = 0;
		bool nobodyAtTheScreen = false;

		// the words of a refusal: a fixed buffer, so that making them asks for no memory
		char refusalWords[256] = "";
		bool refusalWaiting = false;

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
				free(block);
			}
		}

		// THE SAVES UNDER WAY (put_in_place.h). A replace cut halfway can leave the level, or the settings file, under no name of its own (a level save with a backup name is two moves, and between them
		// the level's name holds no file), so before the program ends a close waits for any replace another thread has under way (never its own: it would wait on itself), at most
		// kPutInPlace_MostWaitMs, then writes a line: that it finished, or that it may not have, with its files' names (promised: the close's line said one comes, so it comes even if the replace ended in
		// between). True when one is still under way, which the end of the program cuts. The line is made on the stack: no memory asked for
		bool WaitForTheSaves(bool promised)
		{
			if (!promised && !PutInPlace_AnyUnderWay())
			{
				return false;
			}

			PutInPlace_WaitForReplaces(kPutInPlace_MostWaitMs);

			bool const cut = PutInPlace_AnyUnderWay();
			char line[2048] = "";

			Add(line, sizeof(line), cut ? "A save was still under way when Open Inteng closed, so it may not have finished, and nothing was deleted: " : "The save that was under way finished before Open Inteng closed.");

			if (cut)
			{
				PutInPlace_AddUnderWayWords(line, sizeof(line) - 2);
			}

			CrashReport_CloseOnPurpose(line);
			return cut;
		}
	}

	// The crash record (crash_report_linux.h): the handlers are set here, first thing, as the Windows guard is, and the log's second descriptor is opened as soon as the log has its name (OomGuard_LogTo).
	void OomGuard_Start()
	{
		CrashReport_Install();

#ifdef OI_BUILD_COMMIT
		CrashReport_SetBuild(OI_BUILD_COMMIT);   // the commit CMake read when it was configured
#endif

		if (!reserve.load())
		{
			reserve = malloc(kReserveBytes);
		}
	}

	// The path comes from the editor, never from outside: it is the game's save folder (GetSaveFolderPath, which the game has judged usable before it makes any log: not a link, a file or
	// a folder it cannot use) and the log's own name (logFilename), put together in editor_main.cpp where this is called. CrashReport_SetLog still opens it only as a plain file of one name.
	void OomGuard_LogTo(std::string const &path)
	{
		char const *why = "";

		if (!CrashReport_SetLog(path.c_str(), &why))
		{
			LogString(std::string("crash record: ") + why);   // one plain line, so a missing record is explained
			return;
		}

		// the log's own thread that writes its waiting lines for the handler (logstring.h): the lines just before a crash come out before the record
		int wake = -1, answer = -1;

		if (LogStartCrashFlush(&wake, &answer))
		{
			CrashReport_SetFlusher(wake, answer);
		}
	}

	void OomGuard_NobodyWatching(bool nobody)
	{
		nobodyAtTheScreen = nobody;
	}

	bool OomGuard_Closing()
	{
		return closing.load();
	}

	void OomGuard_TakeTheReserveAgain()
	{
		if (!reserve.load())
		{
			void *const block = malloc(kReserveBytes);
			void *expected = nullptr;

			if (block && !reserve.compare_exchange_strong(expected, block))
			{
				free(block);
			}
		}
	}

	bool OomGuard_HoldsTheReserve()
	{
		return reserve.load() != nullptr;
	}

	[[noreturn]] void OomGuard_Close(OomClose why, char const *where)
	{
		// a close while a close is under way (a second thread, or a second stop): out once any save under way has finished (or the wait ran out), with one fixed line that says so
		if (closing.exchange(true))
		{
			CrashReport_CloseOnPurpose("A second stop came while Open Inteng was closing on purpose: it ends at once.");
			WaitForTheSaves(false);
			_exit(3);
		}

		GiveBackTheReserve();

		char const *const words = why == OomClose::OutOfMemory ? "out of memory" : (why == OomClose::Aborted ? "stopped by abort" : (why == OomClose::LevelHalfMade ? "an edit could not put the level back as it was" : "something nobody expected"));
		bool const saving = PutInPlace_AnyUnderWay();

		// into the log, after its waiting lines, and onto the error output (crash_report_linux.h); a fixed buffer, because memory may be what has run out
		char line[400];

		snprintf(line, sizeof(line), saving ? "Open Inteng closes on purpose: %s (%s). A save is under way, and the next line says whether it finished."
		                                    : "Open Inteng closes on purpose: %s (%s). Nothing was saved over your level.", words, where ? where : "?");
		CrashReport_CloseOnPurpose(line);

		WaitForTheSaves(saving);   // after the close's own line, so the log has it even if the wait is cut short
		_exit(3);
	}

	void OomGuard_Counters(OpenLevelFile *level, uint64_t *open, uint64_t *swap, unsigned *changes)
	{
		LevelIdentity const identity = level ? level->Identity() : LevelIdentity();

		*open = identity.open;
		*swap = identity.swap;
		*changes = level ? level->Changes() : 0;
	}

	// A bad_alloc came out of an action's body (OomGuard_Refusable, oom_guard.h): when the level watched is the same object with the same three counters, nothing was changed before the throw (every change to
	// its bytes moves one of them), so the action is refused in words and the editor goes on. Otherwise the editor closes on purpose and this never returns
	bool OomGuard_RefusedNow(char const *action, OpenLevelFile *const *watched, OpenLevelFile *levelBefore, uint64_t openBefore, uint64_t swapBefore, unsigned changesBefore)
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

	int OomGuard_RefusableDepth(int change)
	{
		refusableDepth += change;
		return refusableDepth;
	}

	char const *OomGuard_Refusal()
	{
		return refusalWaiting ? refusalWords : nullptr;   // nullptr when none wait: "" would put empty words over the status line
	}

	void OomGuard_RefusalShown()
	{
		refusalWaiting = false;
	}
}
