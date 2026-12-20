// view_distance_step.h: the VIEW DISTANCE after one frame of its keys, worked out so that no step can pass either end. Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT IS. The view distance (inteng's DAT_005fd678, in inteng's units: 100 to the game's millimetre) is how far from the camera a module is still drawn. It starts at 1,000,000 (10 m),
// is read from ViewDistance= in the settings file (a file anyone can write: hostile input), and is moved by the keys of five screens: H and J add 500,000 a frame, N and M take 500,000 away
// (inteng: never below 0). Inteng's own keys have no top, so a held key wraps its signed int past 2^31 and every module is hidden; ours stops at kViewDistanceMostUnits, the one top for the keys,
// the settings file and the command line (a FAULT GUARD, the only difference from inteng).
//
// THE RANGE, STATED ONCE: 0 to 2,147,000,000: the largest multiple of the key's step below 2^31, which is 21,470 m of the game's world, far over any level (the one the editor ships with is
// a few hundred metres across). A bigger number would not fit the int the distance is kept in, and no level needs it; a smaller top would stop a person who has a reason for it, so the
// top is the biggest one the int allows.
//
// THE STEP IS CHECKED, NOT ONLY CLAMPED: each step first asks whether it would pass the end (a comparison against the end, in the number's own type), and takes the end instead of passing it,
// so nothing is added or taken away that would not fit. tests/host_view_distance_step_test.cpp checks it against the plain sum clamped, over the whole of the held range's ends.
#ifndef OPENINTENG_VIEW_DISTANCE_STEP_H
#define OPENINTENG_VIEW_DISTANCE_STEP_H

#include <stdint.h>

#include "checked_int.h"   // Int_TakeAway: a take-away that says "no" where the answer would be below 0

namespace host
{
	int32_t const kViewDistanceMostUnits = 2147000000;   // the top: see above
	int32_t const kViewDistanceStepUnits = 500000;       // one frame of a key

	// The highest distance from which one more step still fits under the top (the top less one step). It is written out as a number and the compiler checks it against the two
	// named ones above, so the sum is proved when the editor is built, and the key's test below is a plain comparison with it.
	int32_t const kViewDistanceOneStepBelowTop = 2146500000;
	static_assert(kViewDistanceOneStepBelowTop == kViewDistanceMostUnits - kViewDistanceStepUnits, "one step below the top is the top less one step");

	// A number held to 0 .. the top (a settings file's or a command line's number, or a step's sum worked out in a wider type)
	inline int32_t ViewDistance_Held(int64_t number)
	{
		return number < 0 ? 0 : (number > kViewDistanceMostUnits ? kViewDistanceMostUnits : (int32_t)number);
	}

	// The distance after a frame in which "more" (H, J) and / or "less" (N, M) is held: both held cancel (+500,000 and -500,000); one held moves it by the step, held to the ends. A
	// distance outside the range (it cannot be: every way in holds it) is brought into it first.
	inline int32_t ViewDistance_Stepped(int32_t now, bool more, bool less)
	{
		int32_t const held = ViewDistance_Held(now);

		if (more == less)
		{
			return held;
		}

		if (more)
		{
			if (held > kViewDistanceOneStepBelowTop)
			{
				return kViewDistanceMostUnits;
			}

			return held + kViewDistanceStepUnits;
		}

		// the step down: taken away only when the distance holds a whole step (Int_TakeAway asks, checked_int.h); under one step it stops at 0
		int32_t left = 0;

		if (!Int_TakeAway(held, kViewDistanceStepUnits, &left))
		{
			return 0;
		}

		return left;
	}
}

#endif
