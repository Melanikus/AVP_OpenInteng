// The test for openinteng/engine/core/camera_speed_step.h: the camera's speed after a press of ] or [, the speed a settings file's number gives, and one frame's step. Written
// 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
//  1. a press gives what the plain sum gave before (speed + 3 or - 3, never under 3) for every speed up to the top, and at the top it stays at the top (the code before had NO top:
//     that is the gap this closes);
//  2. hostile speeds (the smallest and biggest int, 0, negatives, past the top) are brought into the range before a press, and a million presses of ] never leave it;
//  3. the settings file's number: 0, 1, 2 give 3; 3 to 3000 are as they are; 3001 and the biggest number give 3000;
//  4. one frame's step: negatives, zero, not-a-number and infinities, the most and past it, and a fraction (cut, not rounded up).

#include <limits.h>
#include <math.h>
#include <stdio.h>

#include "camera_speed_step.h"

static int checksRun = 0, checksFailed = 0;

static void Check(bool good, const char *what)
{
	checksRun++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what);

	if (!good)
	{
		checksFailed++;
	}
}

// What the code did before, for a speed in the range: no top
static int PlainPress(int now, bool faster)
{
	int const wanted = now + (faster ? 3 : -3);

	return wanted < 3 ? 3 : wanted;
}

int main(int, char **)
{
	int const least = host::kCameraSpeedLeast, most = host::kCameraSpeedMost, by = host::kCameraSpeedStepBy;

	Check(host::kCameraSpeedStart == 6 && least == 3 && by == 3 && most == 3000, "the start is 6, the least 3, a press 3 and the top 3000");
	Check(host::kCameraStepMostMillimetres == 49153, "one frame moves the camera 49,153 mm at the most (3000 x 163.84 x 0.1 s, and a carried fraction)");
	Check(host::kCameraSpeedOneStepAboveLeast == least + by && host::kCameraSpeedOneStepBelowTop == most - by && host::CameraSpeed_Pressed(least, true) == least + by && host::CameraSpeed_Pressed(most, false) == most - by
		&& host::CameraSpeed_Pressed(most - by, true) == most && host::CameraSpeed_Pressed(most - by + 1, true) == most,
		"one step above the least is 6 and one step below the top 2997: a step up from the least gives 6, a step down from the top gives 2997, a step up from 2997 or from 2998 gives the top");

	// 1. a press against the plain sum
	{
		bool sameBelowTheTop = true, heldAtTheTop = true;

		// from 0, not from the least: the FLY speed is a real speed of 2 (editor_main.cpp flySpeedUnits), under the least of 3, and ] and [ reach ChangeTheSpeed while flying, so 0, 1 and 2
		// must press as the plain sum did (2 + 3 = 5, never 6). A range that started at 3 never compared them (review of 2026-12-20, A1).
		for (int now = 0; now <= most; now++)
		{
			sameBelowTheTop = sameBelowTheTop && host::CameraSpeed_Pressed(now, false) == PlainPress(now, false);

			if (now <= most - by)
			{
				sameBelowTheTop = sameBelowTheTop && host::CameraSpeed_Pressed(now, true) == PlainPress(now, true);
			}
			else
			{
				heldAtTheTop = heldAtTheTop && host::CameraSpeed_Pressed(now, true) == most;
			}
		}

		Check(sameBelowTheTop, "every speed from 0 to 3000: a press gives what speed + 3 or - 3 (never under 3) gave before");
		Check(host::CameraSpeed_Pressed(2, true) == 5 && host::CameraSpeed_Pressed(1, true) == 4 && host::CameraSpeed_Pressed(0, true) == 3 && host::CameraSpeed_Pressed(2, false) == 3 && host::CameraSpeed_Pressed(5, true) == 8,
			"the fly speed 2: ] gives 5, as inteng's, then 8 (not 6 and 9); 1 gives 4, 0 gives 3; [ from 2 gives 3");
		Check(heldAtTheTop, "within one press of the top, ] gives the top and never passes it");
	}

	Check(host::CameraSpeed_Pressed(3, false) == 3 && host::CameraSpeed_Pressed(4, false) == 3 && host::CameraSpeed_Pressed(5, false) == 3 && host::CameraSpeed_Pressed(6, false) == 3, "[ at 3, 4, 5 and 6: 3");
	Check(host::CameraSpeed_Pressed(7, false) == 4, "[ at 7: 4");

	// 2. hostile speeds, and a held key
	{
		int const hostile[] = { INT_MIN, INT_MIN + 1, -3000, -1, 0, 1, 2, most + 1, INT_MAX - 1, INT_MAX };
		bool inRange = true;

		for (int now : hostile)
		{
			int const up = host::CameraSpeed_Pressed(now, true), down = host::CameraSpeed_Pressed(now, false);

			inRange = inRange && up >= least && up <= most && down >= least && down <= most;
		}

		Check(inRange, "a speed outside the range (the smallest and biggest int, 0, negatives, the top + 1): a press gives a speed in 3 .. 3000");

		int speed = host::kCameraSpeedStart;

		for (int press = 0; press < 1000000; press++)
		{
			speed = host::CameraSpeed_Pressed(speed, true);
		}

		Check(speed == most, "a million presses of ] end at the top");

		for (int press = 0; press < 1000000; press++)
		{
			speed = host::CameraSpeed_Pressed(speed, false);
		}

		Check(speed == least, "and a million presses of [ end at 3");
	}

	// 3. the settings file's number
	Check(host::CameraSpeed_Held(0) == 3 && host::CameraSpeed_Held(1) == 3 && host::CameraSpeed_Held(2) == 3, "held: 0, 1 and 2 give 3");
	Check(host::CameraSpeed_Held(3) == 3 && host::CameraSpeed_Held(6) == 6 && host::CameraSpeed_Held(3000) == 3000, "held: 3, 6 and 3000 are as they are");
	Check(host::CameraSpeed_Held(3001) == 3000 && host::CameraSpeed_Held(UINT_MAX) == 3000 && host::CameraSpeed_Held((unsigned int)INT_MAX + 1u) == 3000, "held: 3001, the biggest number and one past the biggest int give 3000");

	// 4. one frame's step
	Check(host::CameraStep_Held(-1.0) == 0 && host::CameraStep_Held(0.0) == 0 && host::CameraStep_Held(-1e300) == 0, "the step: a negative number and zero give 0");
	Check(host::CameraStep_Held(nan("")) == 0 && host::CameraStep_Held(-HUGE_VAL) == 0, "the step: not-a-number and minus infinity give 0");
	Check(host::CameraStep_Held(HUGE_VAL) == 49153 && host::CameraStep_Held(1e300) == 49153 && host::CameraStep_Held(49153.0) == 49153 && host::CameraStep_Held(49154.0) == 49153, "the step: the most, past it, and infinity give the most");
	Check(host::CameraStep_Held(983.9) == 983 && host::CameraStep_Held(0.9) == 0 && host::CameraStep_Held(49152.99) == 49152, "the step: a fraction is cut, as the plain cast did");

	// 5. the move along one line, from its two keys
	{
		int const steps[] = { 0, 1, 2, 983, 49152, 49153 };
		bool same = true;

		for (int step : steps)
		{
			for (int keys = 0; keys < 4; keys++)
			{
				bool const plus = (keys & 1) != 0, minus = (keys & 2) != 0;

				same = same && host::CameraStep_Along(plus, minus, step) == (plus ? step : 0) - (minus ? step : 0);
			}
		}

		Check(same, "along a line: for the four key states and steps from 0 to the most, what (plus ? step : 0) - (minus ? step : 0) gave before");
		Check(host::CameraStep_Along(true, false, 49153) == 49153 && host::CameraStep_Along(false, true, 49153) == -49153 && host::CameraStep_Along(true, true, 49153) == 0
			&& host::CameraStep_Along(false, false, 49153) == 0, "along a line at the most: one key the step, the other the step turned round, both or neither 0");
		// the helper holds its own step to 0 .. the most, so turning it round can never wrap, whatever a caller gives it (the smallest number's turned-round is not a number)
		Check(host::CameraStep_Along(true, false, INT_MIN) == 0 && host::CameraStep_Along(false, true, INT_MIN) == 0 && host::CameraStep_Along(true, false, -7) == 0
			&& host::CameraStep_Along(false, true, INT_MAX) == -49153 && host::CameraStep_Along(true, false, INT_MAX) == 49153,
			"a step outside 0 .. 49,153 is held to it first: the smallest number and a minus give 0, the biggest gives the most, and none of them wraps");
	}

	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
