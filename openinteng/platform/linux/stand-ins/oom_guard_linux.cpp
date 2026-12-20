// oom_guard_linux.cpp: oom_guard.h on Linux (written 2026-12-19 for the Open Inteng Linux proof of concept). The Windows file sets aside a reserve of memory, catches abort and the exceptions nobody
// caught, and when memory runs out either refuses one action (the level proved untouched) or closes the editor on purpose with its words in the log. None of that is built on Linux yet. What is here
// is the SAFE half: nothing is ever refused and gone on from; a bad_alloc that reaches OomGuard_RefusedNow closes the editor on purpose (one line on the error output, exit 3), as the Windows guard does
// when it can't prove the level untouched. The reserve, the abort handler and the log line with no memory are what a real Linux side must add; until then an abort ends in the system's own way.
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include <string>

#include "oom_guard.h"
#include "level_file.h"

namespace host
{
	static int refusableDepth = 0;
	static bool nobodyAtTheScreen = false;

	void OomGuard_Start()
	{
	}

	void OomGuard_LogTo(std::string const &)
	{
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

		fprintf(stderr, "Open Inteng closes on purpose: %s (%s). Nothing was saved over your level.\n", words, where ? where : "?");
		fflush(stderr);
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
