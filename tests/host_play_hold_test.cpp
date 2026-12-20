// The test of Shape Mode's Play hold (modes/shape-mode/play_hold.h): Play shows the object standing whole in its room for about half a second, and only then breaks it. The hold
// is counted in the frame clock's seconds (15 frames at 30 a second, 30 at 60), never more than a tenth of a second for one frame (a long frame, such as the one that loads the
// level again, cannot eat the whole hold), waits on for the object's first drawing, and always ends: a clock that gives nonsense seconds, or an object that never shows, is
// stopped by a count of frames. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". The program gives back a non-zero result if any check failed.

#include <stdint.h>
#include <stdio.h>

#include <limits>
#include <string>

#include "play_hold.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// the frames that hold, with the clock giving `seconds` a frame and the object shown from frame `shownFrom` (1 = at once), until the frame that begins the break (counted from 1); 0 when it never begins in `most`
static int FramesHeld(double seconds, int shownFrom, int most)
{
	host::PlayHold hold;
	host::PlayHold_Start(&hold);

	for (int frame = 1; frame <= most; frame++)
	{
		if (host::PlayHold_Step(&hold, seconds, frame >= shownFrom) == host::PlayHoldStep::Begin)
		{
			return frame - 1;
		}
	}

	return 0;
}

int main()
{
	printf("Play's hold, the object whole before the break:\n");

	// the pick of 2026-12-20: about half a second, 15 frames at 30 a second
	Check(FramesHeld(1.0 / 30.0, 1, 1000) == 15, "30 frames a second: 15 frames hold, the break begins on the 16th");
	Check(FramesHeld(1.0 / 60.0, 1, 1000) == 30, "60 frames a second: 30 frames hold (the same half second)");
	Check(FramesHeld(1.0 / 15.0, 1, 1000) == 8 || FramesHeld(1.0 / 15.0, 1, 1000) == 7, "15 frames a second: 7 or 8 frames hold (still half a second, within a frame)");

	// a long frame (the level loading again) counts as a tenth of a second at the most: the object is still seen for at least 5 frames
	Check(FramesHeld(2.0, 1, 1000) == 5, "a frame of 2 seconds counts as 0.1: 5 frames hold, not 1");
	Check(FramesHeld(0.5, 1, 1000) == 5, "a frame of half a second counts as 0.1: 5 frames hold");

	// the object's first drawing: the break waits for it, within a limit
	Check(FramesHeld(1.0 / 30.0, 40, 1000) == 39, "the object first shown on frame 40: the hold goes on till it shows, the break begins on frame 40");
	int const never = FramesHeld(1.0 / 30.0, 1000000, 1000);
	Check(never > 15 && never <= 15 + host::kPlayHoldMostExtraFrames, "an object that never shows: the break begins anyway, after the extra frames (the caller says why it cannot)");

	// a clock that gives nonsense never holds for ever
	Check(FramesHeld(std::numeric_limits<double>::quiet_NaN(), 1, 1000) > 0 && FramesHeld(std::numeric_limits<double>::quiet_NaN(), 1, 1000) <= host::kPlayHoldMostFrames, "seconds that are not a number: the hold ends by the count of frames");
	Check(FramesHeld(-1.0, 1, 1000) > 0 && FramesHeld(-1.0, 1, 1000) <= host::kPlayHoldMostFrames, "negative seconds: the hold ends by the count of frames");
	Check(FramesHeld(0.0, 1, 1000) > 0 && FramesHeld(0.0, 1, 1000) <= host::kPlayHoldMostFrames, "a frame of 0 seconds, always: the hold ends by the count of frames");
	Check(FramesHeld(std::numeric_limits<double>::infinity(), 1, 1000) == 5, "infinite seconds count as a tenth: 5 frames hold");

	// once begun it says so and does not begin again
	{
		host::PlayHold hold;
		host::PlayHold_Start(&hold);
		int begun = 0;

		for (int frame = 0; frame < 100; frame++)
		{
			if (host::PlayHold_Step(&hold, 1.0 / 30.0, true) == host::PlayHoldStep::Begin)
			{
				begun++;
			}
		}

		Check(begun == 1, "the break begins once, however many frames follow");
	}

	// Start again makes a new hold (a second Play)
	{
		host::PlayHold hold;
		host::PlayHold_Start(&hold);

		for (int frame = 0; frame < 40; frame++)
		{
			host::PlayHold_Step(&hold, 1.0 / 30.0, true);
		}

		host::PlayHold_Start(&hold);
		int held = 0;

		while (held < 100 && host::PlayHold_Step(&hold, 1.0 / 30.0, true) == host::PlayHoldStep::Hold)
		{
			held++;
		}

		Check(held == 15, "a second Play holds again: 15 frames");
	}

	printf(checksFailed ? "%d check(s) FAILED\n" : "all checks ok\n", checksFailed);
	return checksFailed ? 1 : 0;
}
