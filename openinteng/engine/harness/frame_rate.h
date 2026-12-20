// frame_rate.h: the sums and words behind -fps, -nocap and -fpsorbit, a measure of the frame rate on a graphics card. Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// -fps         the log says which renderer draws, then the frames drawn every second.
// -nocap       the frame cap (the editor waits to 40 ms a frame: 25 frames a second at most, as inteng did) is not waited for. Without it the cap does not change.
// -fpsorbit N  when a -keys script has ended the camera goes once round the script's last orbit in N seconds by the wall clock (a script with no orbit is measured still), then the
//              log says the frames drawn and the seconds, and the run ends.
// Everything here is a plain sum or a line of words, so it is tested on its own (tests/host_frame_rate_test.cpp); the editor's main loop only calls it.
#pragma once

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <wchar.h>

#include <string>

namespace host
{
	long const kFrameCapMs = 40;         // the cap: 40 ms between two frames (inteng's, WinMain 0x58d012-0x58d02e)
	long const kFpsOrbitMostSeconds = 600;

	// How many milliseconds the main loop waits after a frame that came sinceLastMs after the one before: to the cap's 40 ms, never more, and none at all with -nocap
	inline long FrameRate_CapWaitMs(unsigned long sinceLastMs, bool capOff)
	{
		return capOff || sinceLastMs >= (unsigned long)kFrameCapMs ? 0 : kFrameCapMs - (long)sinceLastMs;
	}

	// -fpsorbit's seconds: digits only, 1 to 600 (the text is hostile like every other switch's). False for anything else
	inline bool FrameRate_ParseSeconds(wchar_t const *text, long *seconds)
	{
		if (!text || !text[0])
		{
			return false;
		}

		long value = 0;
		size_t length = 0;

		for (; text[length] != L'\0'; length++)
		{
			if (length >= 3 || text[length] < L'0' || text[length] > L'9')
			{
				return false;
			}

			value = value * 10 + (long)(text[length] - L'0');
		}

		if (value < 1 || value > kFpsOrbitMostSeconds)
		{
			return false;
		}

		*seconds = value;
		return true;
	}

	// The camera's degrees round at `gone` seconds into a turn that takes `seconds`, from `around0`: one whole turn, by the clock
	inline double FrameRate_AroundAt(double around0, double gone, long seconds)
	{
		return fmod(around0 + 360.0 * gone / (double)seconds, 360.0);
	}

	// The line the log carries every second of -fps
	inline std::string FrameRate_SecondLine(long frames, double seconds)
	{
		char line[120];

		snprintf(line, sizeof(line), "fps: %ld frames in %.3f s, %.1f a second", frames, seconds, seconds > 0.0 ? (double)frames / seconds : 0.0);
		return line;
	}

	// The line the log carries when -fpsorbit's turn is over: round (a turn), or still (no orbit in the script), and whether the cap was waited for
	inline std::string FrameRate_OrbitLine(long frames, double seconds, bool still, bool capOff)
	{
		char line[160];

		snprintf(line, sizeof(line), "fps orbit: %ld frames in %.3f s, %.2f a second (%s, the frame cap %s)", frames, seconds, seconds > 0.0 ? (double)frames / seconds : 0.0, still ? "still" : "round",
			capOff ? "off" : "on");
		return line;
	}
}
