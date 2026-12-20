// oom_guard_linux.cpp: oom_guard.h on Linux (written 2026-12-19 for the Open Inteng Linux proof of concept). The Windows file sets aside a reserve of memory, catches abort and the exceptions nobody
// caught, and when memory runs out either refuses one action (the level proved untouched) or closes the editor on purpose with its words in the log. None of that is built on Linux yet. What is here
// is the SAFE half: nothing is ever refused and gone on from; a bad_alloc that reaches OomGuard_RefusedNow closes the editor on purpose (one line on the error output, exit 3), as the Windows guard does
// when it can't prove the level untouched. The reserve, the abort handler and the log line with no memory are what a real Linux side must add; until then an abort ends in the system's own way.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <string>

#include "crash_report_linux.h"
#include "level_file.h"
#include "logstring.h"
#include "oom_guard.h"

namespace host
{
	static int refusableDepth = 0;
	static bool nobodyAtTheScreen = false;

	// The crash record (crash_report_linux.h): the handlers are set here, first thing, as the Windows guard is, and the log's second descriptor is opened as soon as the log has its name (OomGuard_LogTo).
	void OomGuard_Start()
	{
		CrashReport_Install();

#ifdef OI_BUILD_COMMIT
		CrashReport_SetBuild(OI_BUILD_COMMIT);   // the commit CMake read when it was configured
#endif
	}

	// The path comes from the editor, never from outside: it is the game's save folder (GetSaveFolderPath, which the game has judged usable before it makes any log: not a link, a file or
	// a folder it cannot use) and the log's own name (logFilename), put together in editor_main.cpp where this is called. CrashReport_SetLog still opens it only as a plain file of one name.
	void OomGuard_LogTo(std::string const &path)
	{
		char const *why = "";

		if (!CrashReport_SetLog(path.c_str(), &why))
		{
			LogString(std::string("crash record: ") + why);   // one plain line, so a missing record is explained
		}
	}

	void OomGuard_NobodyWatching(bool nobody)
	{
		nobodyAtTheScreen = nobody;
	}

	bool OomGuard_Closing()
	{
		return false;
	}

	void OomGuard_TakeTheReserveAgain()
	{
	}

	bool OomGuard_HoldsTheReserve()
	{
		return false;   // no reserve is set aside on Linux yet
	}

	[[noreturn]] void OomGuard_Close(OomClose why, char const *where)
	{
		char const *const words = why == OomClose::OutOfMemory ? "out of memory" : (why == OomClose::Aborted ? "stopped by abort" : (why == OomClose::LevelHalfMade ? "an edit could not put the level back as it was" : "something nobody expected"));

		// into the log, after its waiting lines, and onto the error output (crash_report_linux.h); a fixed buffer, because memory may be what has run out
		char line[400];

		snprintf(line, sizeof(line), "Open Inteng closes on purpose: %s (%s). Nothing was saved over your level.", words, where ? where : "?");
		CrashReport_CloseOnPurpose(line);
		_exit(3);
	}

	void OomGuard_Counters(OpenLevelFile *level, unsigned *generation, unsigned *changes)
	{
		*generation = level ? level->Generation() : 0;
		*changes = level ? level->Changes() : 0;
	}

	bool OomGuard_RefusedNow(char const *action, OpenLevelFile *const *, OpenLevelFile *, unsigned, unsigned)
	{
		OomGuard_Close(OomClose::OutOfMemory, action);   // no refusal is made without a guard that can prove the level untouched: the editor closes
	}

	int OomGuard_RefusableDepth(int change)
	{
		refusableDepth += change;
		return refusableDepth;
	}

	char const *OomGuard_Refusal()
	{
		return nullptr;   // no refusal is ever waiting (nothing is refused here): nullptr says so, as the Windows guard does; "" would put empty words over the status line
	}

	void OomGuard_RefusalShown()
	{
	}
}
