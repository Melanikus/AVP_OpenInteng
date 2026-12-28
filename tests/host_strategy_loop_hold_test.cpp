// host_strategy_loop_hold_test: a loop of Strategy Data holds the open level, and the reopen's words name the innermost (strategy_loop_hold.h). Written 2026-12-28 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <stdio.h>
#include <string.h>

#include <string>

#include "strategy_loop_hold.h"

using namespace host;

static int checks = 0;
static int failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

static bool Says(StrategyLoopFlags const &flags, char const *words)
{
	char const *const said = StrategyLoop_Holds(flags);

	return words ? said != nullptr && strcmp(said, words) == 0 : said == nullptr;
}

int main()
{
	printf("host_strategy_loop_hold_test\n");

	StrategyLoopFlags none;
	Check(Says(none, nullptr), "no loop: nothing holds the level");

	StrategyLoopFlags one;
	one.stability = true;
	Check(Says(one, "Stability flags is open"), "Stability flags holds the level");

	one = StrategyLoopFlags();
	one.flagPage = true;
	Check(Says(one, "Module flags is open"), "the flag page holds the level");

	one = StrategyLoopFlags();
	one.collector = true;
	Check(Says(one, "Copy Strategy is taking its targets"), "Copy Strategy's collector holds the level");

	one = StrategyLoopFlags();
	one.page = true;
	Check(Says(one, "a strategy's page is open"), "a strategy's page (an Edit view) holds the level");

	one = StrategyLoopFlags();
	one.volume = true;
	Check(Says(one, "the volume editor is open"), "the volume editor holds the level");

	one = StrategyLoopFlags();
	one.pickWaiting = true;
	Check(Says(one, "a pick is waiting for its object"), "a pick waiting for its object holds the level");

	// the innermost is named: a pick waits inside a page, the volume editor runs inside one
	StrategyLoopFlags nested;
	nested.page = true;
	nested.pickWaiting = true;
	Check(Says(nested, "a pick is waiting for its object"), "a pick inside a page: the pick is named");

	nested = StrategyLoopFlags();
	nested.page = true;
	nested.volume = true;
	Check(Says(nested, "the volume editor is open"), "the volume editor inside a page: the volume editor is named");

	// a flag left on after the screen was left still holds (the flags are read as they are)
	StrategyLoopFlags all;
	all.pickWaiting = all.volume = all.page = all.stability = all.collector = all.flagPage = true;
	Check(Says(all, "a pick is waiting for its object"), "every flag on: the innermost, the pick");

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
