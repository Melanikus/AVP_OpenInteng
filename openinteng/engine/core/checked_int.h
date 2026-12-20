// checked_int.h: a take-away and a product of whole numbers that say "no" where a plain - or * could wrap round. Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. A number the editor steps or multiplies (the view distance, the camera's speed, a film's clock) can come from the settings file or the command line, and both are hostile
// input. A whole number that is pushed past the end of its type wraps round to a number that has nothing to do with the sum that was meant. Each helper here asks its question
// with the two numbers it is about to work with, in the line before it works with them, and says "no" (false) in place of an answer that would not be the true one. The caller
// decides what "no" means (the view distance stops at 0, a film's picture is due at once).
//
// Int_TakeAway(from, amount, &left): from - amount, only when amount is 0 or more and not more than from. The answer is then 0 .. from, so it cannot wrap.
// Long_Product(a, b, most, &answer): a x b, only when a is 0 or more, b is above 0, and the product is not over "most" (asked as a > most / b, which cannot wrap itself).
// Each writes its answer only when it says yes (true).
//
// The same idea for sizes is openinteng/platform/linux/stand-ins/checked_size.h (SizeSub, SizeAdd). tests/host_view_distance_step_test.cpp and tests/host_film_grid_test.cpp feed
// them their edges (0 - 1, the same number twice, the biggest and the smallest number, a product one over the most).
#ifndef OPENINTENG_CHECKED_INT_H
#define OPENINTENG_CHECKED_INT_H

#include <stdint.h>

namespace host
{
	// from - amount, when amount is 0 or more and not more than from; false (and *left untouched) when the answer would be below 0, or amount is itself below 0
	inline bool Int_TakeAway(int32_t from, int32_t amount, int32_t *left)
	{
		if (amount < 0)
		{
			return false;
		}

		if (amount > from)
		{
			return false;
		}

		*left = from - amount;
		return true;
	}

	// a x b, when a is 0 or more, b is above 0 and the product is not over most; false (and *answer untouched) otherwise
	inline bool Long_Product(long a, long b, long most, long *answer)
	{
		if (a < 0 || b <= 0 || most < 0)
		{
			return false;
		}

		if (a > most / b)
		{
			return false;
		}

		*answer = a * b;
		return true;
	}
}

#endif
