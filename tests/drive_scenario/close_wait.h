// close_wait.h: HOW LONG THE SCENARIO HARNESS'S close-editor MAY TAKE, and what its line says about it. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHY: a close is TIMED, never waited out. From the moment the close is sent, the editor's process is waited on for one slice and its state line asked for one, again and again
// (WaitForTheClose), so a close is timed to what it came to: the editor ended, or its question shown. A close that ends is timed to its end; one that asks, to the look that saw the
// question, within a slice and an ask of its showing (one shown at 80 ms reads 250 to 500 ms), so the number is not the question's own time. The time is printed on the step's line, ok or FAILED, and a close that took
// longer than kLimitMs is FAILED however it ended. The driver goes on looking past the limit only TO MEASURE, never to pass: a harness that waited 30 s and called it ok would hide a slow
// close, and finding a slow close is the point.
// THE LIMIT is the old wait, 3000 ms. MEASURED 2026-12-28 (acceptance-weather-screen-ways, step 39, close-editor quiet, with the driver printing the time): 11 closes on two builds (the main
// build and the bundle build of the weather screen), 4 of them started together and 6 of them started together, on a machine that had two scene runs, a family run and builds going besides: 62 to 125 ms, none
// slower. A close that is not slow takes about a tenth of a second, so 3000 ms is 24 times that: it is kept, not tightened (a tighter limit would only fail on a busy frame), and a close
// slower than it FAILS with its time printed, which is how a slow close is found. If a loaded run ever prints a close past it, that time is the data to set the limit from, written here.
// kMeasureMostMs is how long a close is waited for, to be measured at all. kSliceMs is how long one look takes at most: a question is seen within a slice or two of being shown.
// These are the pure parts (no Windows), so tests/harness_close_wait_test.cpp can check them; drive_scenario.cpp asks the editor and the clock.
#pragma once

#include <stdint.h>

#include <string>

namespace close_wait
{
	uint64_t const kLimitMs = 3000;           // a close that takes longer than this FAILS (the old fixed wait, kept until the measured closes set it)
	uint64_t const kMeasureMostMs = 30000;    // a close is waited for this long in all, to be measured; past it the step FAILS with no end to report
	uint64_t const kSliceMs = 250;            // the longest one wait on the process, and the longest one ask of the state line, between two looks

	enum class CloseEnd { Ended, Asked, OutOfTime };   // what the close came to

	// THE CLOSE'S WAIT, from the moment the close is sent: the editor's process is waited on for kSliceMs (a close that ends the editor is seen the moment it ends: the wait returns then),
	// then the state line is asked for, for up to kSliceMs, to see whether the question shows; again, until the editor has ended, its question shows, or kMeasureMostMs has passed. The first
	// look past kLimitMs calls pastLimit, once, so the step's line can say what the editor was doing just past the limit (up to a slice and an ask after it). drive_scenario.cpp gives it the process, the state line and the clock;
	// tests/harness_close_wait_test.cpp gives it a scripted editor and clock. An end that comes while the state is being asked is seen when the ask returns, at most one slice late; a close
	// that ends within the first slice (the closes measured above all do) is timed to its end exactly.
	// ended(ms): waits up to ms for the process to end, true if it has; asks(ms): asks the state for up to ms, true if the question shows; sinceMs(): the time since the close was sent
	// (Its type parameters are named ...Fn on purpose: one named Ended, as the enumerator CloseEnd::Ended it returns, makes Snyk Code skip this whole file, and a file the scanner
	// can't read fails the gate.)
	template <class EndedFn, class AsksFn, class SinceFn, class PastLimitFn>
	CloseEnd WaitForTheClose(EndedFn ended, AsksFn asks, SinceFn sinceMs, PastLimitFn pastLimit)
	{
		bool told = false;

		for (;;)
		{
			if (ended(kSliceMs))
			{
				return CloseEnd::Ended;
			}

			bool const shows = asks(kSliceMs);
			uint64_t const since = sinceMs();

			if (!told && since > kLimitMs)
			{
				told = true;
				pastLimit();
			}

			if (shows)
			{
				return CloseEnd::Asked;
			}

			if (since >= kMeasureMostMs)
			{
				return CloseEnd::OutOfTime;
			}
		}
	}

	// Whether a close that took this long is within the limit (the limit itself is within)
	inline bool Within(uint64_t tookMs, uint64_t limitMs)
	{
		return tookMs <= limitMs;
	}

	// What the step's line says of the close, ok or FAILED alike
	inline std::string Words(uint64_t tookMs, uint64_t limitMs)
	{
		return " [the close took " + std::to_string((unsigned long long)tookMs) + " ms" + (Within(tookMs, limitMs) ? ", within" : ": PAST") + " the limit of " + std::to_string((unsigned long long)limitMs) + " ms]";
	}
}
