// camera_speed_step.h: THE CAMERA'S SPEED and the distance it moves in one frame, each held to a range stated here once. Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT IS. The camera's speed (inteng's DAT_005f071c; the screen shows it divided by 3) is 6 at the start. The ] key adds 3 a press and the [ key takes 3 away, never below 3. The
// speed is also read from CameraSpeed= in the settings file, a file anyone can write: hostile input. Each frame the camera moves speed x 163.84 millimetres for each second of the
// frame, and a frame counts for a tenth of a second at the most.
//
// THE RANGE, STATED ONCE: the speed is 3 to 3000 (the FLY camera's own speed, 2, is under it: CameraSpeed_Pressed). Inteng's ] key has no top; ours stops at 3000, the same top the settings file's number has had since 2026-11-16, so a held key can
// never run the number up until it wraps (a FAULT GUARD, the only difference from inteng). At 3000 the camera moves 491 metres a second, far over what any level needs.
// THE STEP'S RANGE follows from it: 3000 x 163.84 x 0.1 s = 49,152 millimetres a frame, and a carried fraction under one millimetre, so 0 to 49,153. Everything that uses the step
// (the move keys add and take away one step along each axis: CameraStep_Along) can rely on that range.
//
// EACH CHANGE IS CHECKED, NOT ONLY CLAMPED: a press first asks whether it would pass an end (a comparison against the end) and takes the end instead of passing it.
// tests/host_camera_speed_step_test.cpp checks every speed and both keys against the plain sum, and the hostile numbers.
#ifndef OPENINTENG_CAMERA_SPEED_STEP_H
#define OPENINTENG_CAMERA_SPEED_STEP_H

#include <stdint.h>

#include "checked_int.h"   // Int_TakeAway: a take-away that says "no" where the answer would be below 0

namespace host
{
	int const kCameraSpeedStart = 6;       // inteng's start (.data)
	int const kCameraSpeedLeast = 3;       // inteng's least
	int const kCameraSpeedMost = 3000;     // our top: see above
	int const kCameraSpeedStepBy = 3;      // one press of ] or [
	int const kCameraStepMostMillimetres = 49153;   // the most one frame moves the camera: see above

	// The speed one step over the least, and the speed one step under the top. Each is written out as a number and the compiler checks it against the named ones above, so the
	// sums are proved when the editor is built, and the key's tests below are plain comparisons with them.
	int const kCameraSpeedOneStepAboveLeast = 6;
	int const kCameraSpeedOneStepBelowTop = 2997;
	static_assert(kCameraSpeedOneStepAboveLeast == kCameraSpeedLeast + kCameraSpeedStepBy, "one step above the least is the least plus a step");
	static_assert(kCameraSpeedOneStepBelowTop == kCameraSpeedMost - kCameraSpeedStepBy, "one step below the top is the top less a step");

	// The speed a number from outside gives (the settings file's CameraSpeed=): held to the range
	inline int CameraSpeed_Held(unsigned int number)
	{
		return number < (unsigned int)kCameraSpeedLeast ? kCameraSpeedLeast : (number > (unsigned int)kCameraSpeedMost ? kCameraSpeedMost : (int)number);
	}

	// The speed after one press: faster (]) or slower ([). The speed given may be UNDER the range's least: the fly camera runs at a real speed of 2 (editor_main.cpp flySpeedUnits), and ]
	// and [ reach this while flying. A press from there is what it always was (inteng's ChangeTheSpeed): ] adds 3 (2 gives 5, 1 gives 4, 0 gives 3), [ takes 3 away and stops at 3. The
	// only difference from inteng is the top: ] stops at 3000. A speed over the top is brought to it.
	inline int CameraSpeed_Pressed(int now, bool faster)
	{
		if (now >= kCameraSpeedMost)
		{
			return faster ? kCameraSpeedMost : kCameraSpeedOneStepBelowTop;   // at the top, or over it: brought to the top first
		}

		if (faster)
		{
			if (now > kCameraSpeedOneStepBelowTop)
			{
				return kCameraSpeedMost;   // a press would pass the top: the top
			}

			// the sum fits: the speed is under the top less a step here. Never under the least (a speed under 0 cannot be reached by a key, only brought in as hostile)
			int const sum = now + kCameraSpeedStepBy;

			return sum < kCameraSpeedLeast ? kCameraSpeedLeast : sum;
		}

		// slower: the step is taken away only when the speed holds it (Int_TakeAway asks, checked_int.h), and what is left is never under the least
		int32_t left = 0;

		if (!Int_TakeAway(now, kCameraSpeedStepBy, &left) || left < kCameraSpeedLeast)
		{
			return kCameraSpeedLeast;
		}

		return left;
	}

	// One frame's distance in whole millimetres, from the number the frame's time gave: held to 0 .. the most (a number that is not a number at all gives 0)
	inline int CameraStep_Held(double millimetres)
	{
		if (!(millimetres > 0.0))
		{
			return 0;
		}

		return millimetres >= (double)kCameraStepMostMillimetres ? kCameraStepMostMillimetres : (int)millimetres;
	}

	// The camera's move along one line this frame, from that line's two keys (forward and back, right and left, down and up): one key held gives the step, the other the step
	// turned round, and both held or neither give 0. It is what (plus ? step : 0) - (minus ? step : 0) gave, written without a take-away. The step is meant to be 0 .. the most
	// (CameraStep_Held), and is HELD to that here too, so that turning it round can never wrap whatever a caller gives (minus the smallest number is not a number).
	inline int CameraStep_Along(bool plus, bool minus, int step)
	{
		if (plus == minus)
		{
			return 0;
		}

		int const held = step < 0 ? 0 : (step > kCameraStepMostMillimetres ? kCameraStepMostMillimetres : step);

		return plus ? held : -held;
	}
}

#endif
