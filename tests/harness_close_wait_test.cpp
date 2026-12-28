// The test for tests/drive_scenario/close_wait.h, how long close-editor may take. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code". Pure: no editor, no clock; the times are given.

#include <stdio.h>

#include <algorithm>
#include <string>

#include "drive_scenario/close_wait.h"

using namespace close_wait;

static int checks = 0;
static int failed = 0;

static void Check(bool good, char const *what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what);
	checks++;
	failed += good ? 0 : 1;
}

// A SCRIPTED EDITOR for WaitForTheClose: when its process ends (0: never), when its question shows (0: never), whether it answers the state line and how long an answer takes, and the
// clock, which each wait and each ask moves on by the time it took
struct ScriptedClose
{
	uint64_t endsAt = 0;
	uint64_t asksAt = 0;
	bool answers = true;
	uint64_t answerMs = 16;
	uint64_t now = 0;
	int pastLimitCalls = 0;
};

static CloseEnd Run(ScriptedClose &e)
{
	return WaitForTheClose(
		[&e](uint64_t ms)
		{
			if (e.endsAt != 0 && e.endsAt <= e.now + ms)
			{
				e.now = std::max(e.now, e.endsAt);   // a wait on the process returns the moment it ends
				return true;
			}

			e.now += ms;
			return false;
		},
		[&e](uint64_t ms)
		{
			if (!e.answers)
			{
				e.now += ms;   // no line within the ask's time
				return false;
			}

			e.now += std::min(ms, e.answerMs);
			return e.asksAt != 0 && e.asksAt <= e.now;
		},
		[&e]() { return e.now; },
		[&e]() { e.pastLimitCalls++; });
}

int main()
{
	puts("close-editor's time");
	Check(Within(0, kLimitMs), "a close that took no time is within the limit");
	Check(Within(125, kLimitMs), "a close of 125 ms is within it");
	Check(Within(kLimitMs, kLimitMs), "a close that took exactly the limit is within it");
	Check(!Within(kLimitMs + 1, kLimitMs), "a close one millisecond past the limit is NOT within it");
	Check(!Within(kMeasureMostMs, kLimitMs), "a close that took all the time it is measured for is NOT within the limit");
	Check(!Within(UINT64_MAX, kLimitMs), "the largest time is NOT within the limit");
	Check(Within(5000, 6000) && !Within(7000, 6000), "the limit is a number given, not only the constant");
	Check(kLimitMs < kMeasureMostMs, "the limit is under the time a close is waited for to be measured");

	puts("the close's wait: looked at from the start, so it is timed to its end or its question");
	{
		ScriptedClose quiet;
		quiet.endsAt = 90;
		CloseEnd const end = Run(quiet);
		Check(end == CloseEnd::Ended && quiet.now == 90 && quiet.pastLimitCalls == 0, "a close that ends the editor at 90 ms is timed at 90 ms, the moment it ends");
	}
	{
		ScriptedClose asking;
		asking.asksAt = 80;
		CloseEnd const end = Run(asking);
		Check(end == CloseEnd::Asked && Within(asking.now, kLimitMs) && asking.now <= 2 * kSliceMs, "a close that asks at 80 ms is seen asking within two slices, well inside the limit");
		Check(asking.pastLimitCalls == 0, "a close that asks inside the limit says nothing of the limit");
	}
	{
		ScriptedClose late;
		late.asksAt = 3100;
		CloseEnd const end = Run(late);
		Check(end == CloseEnd::Asked && !Within(late.now, kLimitMs) && late.pastLimitCalls == 1, "a close that asks at 3100 ms is seen asking past the limit, and the limit is told once");
	}
	{
		ScriptedClose silent;
		silent.answers = false;
		silent.endsAt = 1000;
		CloseEnd const end = Run(silent);
		Check(end == CloseEnd::Ended && silent.now == 1000 && silent.pastLimitCalls == 0, "an editor that answers no state line and ends at 1000 ms is timed at 1000 ms");
	}
	{
		ScriptedClose slowQuiet;
		slowQuiet.endsAt = 2900;
		CloseEnd const end = Run(slowQuiet);
		Check(end == CloseEnd::Ended && slowQuiet.now == 2900 && Within(slowQuiet.now, kLimitMs), "a close that ends the editor at 2900 ms is within the limit");
	}
	{
		ScriptedClose never;
		CloseEnd const end = Run(never);
		Check(end == CloseEnd::OutOfTime && never.now >= kMeasureMostMs && never.now <= kMeasureMostMs + 2 * kSliceMs && never.pastLimitCalls == 1,
			"a close that neither ends nor asks is given up at the time it is measured for, and the limit is told once");
	}
	{
		ScriptedClose duringAsk;
		duringAsk.answers = false;
		duringAsk.endsAt = 900;
		CloseEnd const end = Run(duringAsk);
		Check(end == CloseEnd::Ended && duringAsk.now >= 900 && duringAsk.now <= 900 + kSliceMs, "an end that comes during an ask (900 ms) is seen at most one slice late");
	}
	Check(2 * kSliceMs < kLimitMs, "two slices, one wait and one ask, fit inside the limit many times over");

	puts("what the line says");
	Check(Words(125, 3000) == " [the close took 125 ms, within the limit of 3000 ms]", "a close within the limit: the time and 'within'");
	Check(Words(12345, 3000) == " [the close took 12345 ms: PAST the limit of 3000 ms]", "a close past the limit: the time and 'PAST'");
	Check(Words(3000, 3000).find("PAST") == std::string::npos, "a close of exactly the limit is not said to be PAST it");
	Check(Words(3001, 3000).find("PAST") != std::string::npos, "a close of one millisecond past the limit is said to be PAST it");

	printf("%d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}
