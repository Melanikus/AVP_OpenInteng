// strategy_loop_hold.h: WHETHER A LOOP OF STRATEGY DATA HOLDS THE OPEN LEVEL, and its words, for the holders' table (level_holders.h) that every reopen asks. Written 2026-12-28 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. Strategy Data runs loops of its own over the current object or a list of them: Stability flags, Module flags (the flag page), Copy Strategy's collector, a strategy's page
// (a kind's Edit view), the volume editor and a pick waiting for its object. The level's reopen (the first shapes search's, the harness's) used to run under any of them: the level
// went, and the loop went on over the next open with numbers of the old one. Each loop holds the level instead, so the reopen waits until it ends and says which.
// The flags are read as they are, not through "is Strategy Data shown": leaving the screen clears only some of them, so a flag left on holds the level too.
// The innermost loop is named first: a pick waits inside a page, and the volume editor runs inside one.
// Plain flags, nothing of the editor: tests/host_strategy_loop_hold_test.cpp runs every row.
#pragma once

namespace host
{
	// Strategy Data's loops, as the editor's flags hold them
	struct StrategyLoopFlags
	{
		bool pickWaiting = false;   // a page's object pick waits for its click (strategyPickField not empty)
		bool volume = false;        // the volume editor is open (volume.on)
		bool page = false;          // a strategy's page, a kind's Edit view, is open (strategyEditFan)
		bool stability = false;     // Stability flags is open (stabilityActive)
		bool collector = false;     // Copy Strategy's collector is taking its targets (copyCollecting)
		bool flagPage = false;      // Module flags, the flag page, is open (strategyFlagPage)
	};

	// The words of the loop that holds the level, the innermost first; null when none does
	inline char const *StrategyLoop_Holds(StrategyLoopFlags const &flags)
	{
		return flags.pickWaiting ? "a pick is waiting for its object" : flags.volume ? "the volume editor is open" : flags.page ? "a strategy's page is open" :
			flags.stability ? "Stability flags is open" : flags.collector ? "Copy Strategy is taking its targets" : flags.flagPage ? "Module flags is open" : nullptr;
	}
}
