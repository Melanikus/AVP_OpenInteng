// The test for tests/drive_scenario/close_wait.h, how long close-editor may take. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code". Pure: no editor, no clock; the times are given.

#include <stdio.h>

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

	puts("what the line says");
	Check(Words(125, 3000) == " [the close took 125 ms, within the limit of 3000 ms]", "a close within the limit: the time and 'within'");
	Check(Words(12345, 3000) == " [the close took 12345 ms: PAST the limit of 3000 ms]", "a close past the limit: the time and 'PAST'");
	Check(Words(3000, 3000).find("PAST") == std::string::npos, "a close of exactly the limit is not said to be PAST it");
	Check(Words(3001, 3000).find("PAST") != std::string::npos, "a close of one millisecond past the limit is said to be PAST it");

	printf("%d checks, %d failed\n", checks, failed);
	return failed ? 1 : 0;
}
