// close_wait.h: HOW LONG THE SCENARIO HARNESS'S close-editor MAY TAKE, and what its line says about it. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHY: close-editor waited a guessed 3000 ms for the editor to end or to ask its question, and a close that took longer, on a machine under load, was a FAILED step that said nothing of the
// time. Now the step waits past the limit TO MEASURE, never to pass: the time is printed on the step's line, ok or FAILED, and a close that took longer than kLimitMs is FAILED however it ended.
// A harness that waited 30 s and called it ok would hide a slow close, and finding a slow close is the point.
// THE LIMIT is the old wait, 3000 ms. MEASURED 2026-12-28 (acceptance-weather-screen-ways, step 39, close-editor quiet, with the driver printing the time): 11 closes on two builds (the main
// build and the bundle build of the weather screen), 4 of them started together and 6 of them started together, on a machine that had two scene runs, a family run and builds going besides: 62 to 125 ms, none
// slower. A close that is not slow takes about a tenth of a second, so 3000 ms is 24 times that: it is kept, not tightened (a tighter limit would only fail on a busy frame), and a close
// slower than it FAILS with its time printed, which is how a slow close is found. If a loaded run ever prints a close past it, that time is the data to set the limit from, written here.
// kMeasureMostMs is how long a close is waited for, to be measured at all.
// These are the pure parts (no Windows), so tests/harness_close_wait_test.cpp can check them; drive_scenario.cpp asks the editor and the clock.
#pragma once

#include <stdint.h>

#include <string>

namespace close_wait
{
	uint64_t const kLimitMs = 3000;           // a close that takes longer than this FAILS (the old fixed wait, kept until the measured closes set it)
	uint64_t const kMeasureMostMs = 30000;    // a close is waited for this long in all, to be measured; past it the step FAILS with no end to report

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
