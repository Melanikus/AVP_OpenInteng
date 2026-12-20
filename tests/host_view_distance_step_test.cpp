// The test for openinteng/engine/core/view_distance_step.h: the view distance after a frame of its keys. Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The step is worked out with a comparison against each end, in the distance's own type. It must give what the plain sum, worked out in 64 bits and held to the range, gives (the code before it):
//  1. the same answer for every distance in the held range's ends and middle, for every one of the four key states (none, more, less, both), 200,000 distances each side of each end and a sweep of the rest;
//  2. the ends: the top is never passed (a distance 1 under the step from the top, at it, 1 over: held at the top), 0 is never passed (1 under the step, at 0, 1 over);
//  3. a distance outside the range (INT32_MIN, INT32_MAX, -1, the top + 1) is brought in before it is moved, and every answer is in 0 .. the top;
//  4. the number held (the settings file's, the command line's): negatives and past-the-top numbers of 64 bits, and the biggest and smallest 64-bit numbers.

#include <stdint.h>
#include <stdio.h>

#include "view_distance_step.h"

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

// What the code did before: the sum in 64 bits, held to the range
static int32_t Plain(int32_t now, bool more, bool less)
{
	int64_t const next = (int64_t)now + (more ? 500000 : 0) - (less ? 500000 : 0);

	return next < 0 ? 0 : (next > 2147000000LL ? 2147000000 : (int32_t)next);
}

int main(int, char **)
{
	int32_t const top = host::kViewDistanceMostUnits;
	int32_t const step = host::kViewDistanceStepUnits;

	Check(top == 2147000000 && step == 500000, "the top is 2,147,000,000 and the step 500,000 (the numbers of the code before)");
	Check(host::kViewDistanceOneStepBelowTop == top - step && host::ViewDistance_Stepped(top - step, true, false) == top && host::ViewDistance_Stepped(top - step + 1, true, false) == top && host::ViewDistance_Stepped(top - step - 1, true, false) == top - 1,
		"one step below the top is the top less a step: from there a step up reaches the top, from one over it a step up stops at the top, from one under it a step up stops one short");

	// 1. the same answers as the plain sum, over the range
	{
		bool same = true;
		long compared = 0;

		auto compareAt = [&](int32_t now)
		{
			for (int keys = 0; keys < 4; keys++)
			{
				bool const more = (keys & 1) != 0, less = (keys & 2) != 0;

				same = same && host::ViewDistance_Stepped(now, more, less) == Plain(now, more, less);
				compared++;
			}
		};

		for (int32_t now = 0; now <= 1000000; now++)
		{
			compareAt(now);
		}

		for (int32_t now = top - 1000000; now <= top; now++)
		{
			compareAt(now);
		}

		for (int64_t now = 1000001; now < top - 1000000; now += 99991)
		{
			compareAt((int32_t)now);
		}

		Check(same && compared > 8000000, "the range: the same answer as the plain sum, for all four key states, at both ends (a million each) and across the middle");
	}

	// 2. the ends
	Check(host::ViewDistance_Stepped(top - step + 1, true, false) == top, "more, 1 over the step from the top: held at the top");
	Check(host::ViewDistance_Stepped(top - step, true, false) == top, "more, exactly the step from the top: the top");
	Check(host::ViewDistance_Stepped(top - step - 1, true, false) == top - 1, "more, 1 under the step from the top: 1 under the top");
	Check(host::ViewDistance_Stepped(top, true, false) == top, "more, at the top: held at the top");
	Check(host::ViewDistance_Stepped(step - 1, false, true) == 0, "less, 1 under the step: 0");
	Check(host::ViewDistance_Stepped(step, false, true) == 0, "less, exactly the step: 0");
	Check(host::ViewDistance_Stepped(step + 1, false, true) == 1, "less, 1 over the step: 1");
	Check(host::ViewDistance_Stepped(0, false, true) == 0, "less, at 0: held at 0");
	Check(host::ViewDistance_Stepped(top, true, true) == top && host::ViewDistance_Stepped(0, true, true) == 0 && host::ViewDistance_Stepped(777, true, true) == 777, "both held: no change");
	Check(host::ViewDistance_Stepped(777, false, false) == 777, "none held: no change");

	// 3. a distance outside the range
	{
		int32_t const outside[] = { INT32_MIN, INT32_MIN + 1, -1000000, -1, top + 1, INT32_MAX - 1, INT32_MAX };
		bool inRange = true, brought = true;

		for (int32_t now : outside)
		{
			for (int keys = 0; keys < 4; keys++)
			{
				bool const more = (keys & 1) != 0, less = (keys & 2) != 0;
				int32_t const answer = host::ViewDistance_Stepped(now, more, less);

				inRange = inRange && answer >= 0 && answer <= top;
				brought = brought && answer == Plain(now < 0 ? 0 : (now > top ? top : now), more, less);
			}
		}

		Check(inRange, "a distance outside the range (the smallest and biggest int, -1, the top + 1): every answer is in 0 .. the top");
		Check(brought, "a distance outside the range is brought into it first, then moved");
	}

	// 4. the number held
	Check(host::ViewDistance_Held(-1) == 0 && host::ViewDistance_Held(INT64_MIN) == 0, "held: a negative number, and the smallest 64-bit one: 0");
	Check(host::ViewDistance_Held((int64_t)top + 1) == top && host::ViewDistance_Held(INT64_MAX) == top, "held: the top + 1 and the biggest 64-bit number: the top");
	Check(host::ViewDistance_Held(0) == 0 && host::ViewDistance_Held(top) == top && host::ViewDistance_Held(86500000) == 86500000, "held: 0, the top and a distance of 86,500,000 are as they are");

	// 5. the checked take-away the step down is worked out with (checked_int.h)
	{
		int32_t left = -7;

		Check(host::Int_TakeAway(5, 3, &left) && left == 2 && host::Int_TakeAway(3, 3, &left) && left == 0 && host::Int_TakeAway(INT32_MAX, INT32_MAX, &left) && left == 0
			&& host::Int_TakeAway(INT32_MAX, 0, &left) && left == INT32_MAX, "a take-away that fits: 5 - 3, the same number twice, the biggest number less itself and less 0");

		left = -7;

		Check(!host::Int_TakeAway(0, 1, &left) && !host::Int_TakeAway(2, 3, &left) && !host::Int_TakeAway(INT32_MIN, 1, &left) && !host::Int_TakeAway(-1, 0, &left)
			&& !host::Int_TakeAway(5, -1, &left) && !host::Int_TakeAway(INT32_MAX, INT32_MIN, &left) && left == -7,
			"a take-away that would go below 0 (0 - 1, 2 - 3, the smallest number less 1, -1 less 0), or of a negative amount: no, and the answer is left alone");
	}

	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
