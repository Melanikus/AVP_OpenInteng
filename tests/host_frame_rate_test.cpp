// The test for -fps, -nocap and -fpsorbit (frame_rate.h): the frame cap waits to 40 ms and is not waited for with -nocap, the seconds of -fpsorbit are read as hostile text, the
// camera's turn follows the clock, and the log's two lines have the words a reader of the results looks for. Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// It runs none of the editor. Each check's words say what it proves. The program gives back a non-zero result if any check failed.

#include <math.h>
#include <stdio.h>

#include <string>

#include "frame_rate.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("%s %s\n", good ? "  ok" : "FAIL", what.c_str());
	checksFailed += good ? 0 : 1;
}

int main()
{
	// THE CAP: a frame that came 10 ms after the last waits 30 more; one that came at 40 or later waits for nothing; -nocap never waits (the cap itself is 40 ms: 25 a second)
	Check(kFrameCapMs == 40, "the cap is 40 ms: at most 25 frames a second");
	Check(FrameRate_CapWaitMs(10, false) == 30 && FrameRate_CapWaitMs(0, false) == 40 && FrameRate_CapWaitMs(39, false) == 1, "with the cap, a frame 10 ms after the last waits 30, 0 waits 40, 39 waits 1");
	Check(FrameRate_CapWaitMs(40, false) == 0 && FrameRate_CapWaitMs(41, false) == 0 && FrameRate_CapWaitMs(100000, false) == 0, "a frame 40 ms or more after the last waits for nothing");
	Check(FrameRate_CapWaitMs(0, true) == 0 && FrameRate_CapWaitMs(10, true) == 0 && FrameRate_CapWaitMs(39, true) == 0, "with -nocap the cap is not waited for: a frame 0, 10 or 39 ms after the last waits for nothing");

	// -fpsorbit's seconds: digits only, 1 to 600
	long seconds = 0;

	Check(FrameRate_ParseSeconds(L"20", &seconds) && seconds == 20, "-fpsorbit 20 is 20 seconds");
	Check(FrameRate_ParseSeconds(L"1", &seconds) && seconds == 1 && FrameRate_ParseSeconds(L"600", &seconds) && seconds == 600, "1 and 600 are the least and the most");
	char const *const refusedNames[] = { "empty", "0", "601", "a letter", "a sign", "a space", "four digits", "a decimal point", "a very long number" };
	wchar_t const *const refused[] = { L"", L"0", L"601", L"2x", L"-5", L" 5", L"0020", L"2.5", L"99999999999999999999" };

	for (size_t i = 0; i < sizeof(refused) / sizeof(refused[0]); i++)
	{
		long untouched = 77;

		Check(!FrameRate_ParseSeconds(refused[i], &untouched) && untouched == 77, std::string("refused, and nothing set: ") + refusedNames[i]);
	}

	Check(!FrameRate_ParseSeconds(nullptr, &seconds), "refused: no text at all");

	// the turn follows the wall clock: a whole turn in `seconds`, from where it was
	Check(fabs(FrameRate_AroundAt(45.0, 0.0, 20) - 45.0) < 1e-9, "at second 0 the camera is where the last stop left it");
	Check(fabs(FrameRate_AroundAt(45.0, 5.0, 20) - 135.0) < 1e-9 && fabs(FrameRate_AroundAt(45.0, 10.0, 20) - 225.0) < 1e-9, "a quarter of the time is a quarter of the turn (45 to 135 to 225)");
	Check(fabs(FrameRate_AroundAt(270.0, 10.0, 20) - 90.0) < 1e-9 && FrameRate_AroundAt(270.0, 19.999, 20) < 360.0, "the round stays below 360, and wraps past it");
	Check(fabs(FrameRate_AroundAt(0.0, 3.0, 3) - 0.0) < 1e-9, "at the last second the turn is whole again");

	// the log's lines
	Check(FrameRate_SecondLine(25, 1.0) == "fps: 25 frames in 1.000 s, 25.0 a second", "the second's line: " + FrameRate_SecondLine(25, 1.0));
	Check(FrameRate_SecondLine(493, 1.002) == "fps: 493 frames in 1.002 s, 492.0 a second", "the second's line, 493 frames in 1.002 s: " + FrameRate_SecondLine(493, 1.002));
	Check(FrameRate_OrbitLine(125, 5.020, false, false) == "fps orbit: 125 frames in 5.020 s, 24.90 a second (round, the frame cap on)", "the orbit's end line: " + FrameRate_OrbitLine(125, 5.020, false, false));
	Check(FrameRate_OrbitLine(64, 4.0, true, true) == "fps orbit: 64 frames in 4.000 s, 16.00 a second (still, the frame cap off)", "the orbit's end line for a view held still, no cap: " + FrameRate_OrbitLine(64, 4.0, true, true));
	Check(FrameRate_SecondLine(5, 0.0) == "fps: 5 frames in 0.000 s, 0.0 a second", "no seconds gone: the rate reads 0, never a division by nought");

	printf(checksFailed ? "frame_rate: %d checks FAILED\n" : "frame_rate: every check passed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
