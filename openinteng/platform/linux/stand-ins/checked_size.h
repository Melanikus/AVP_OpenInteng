// checked_size.h: sums and differences of sizes and places that say "no" where a plain + or - would wrap round. Written 2026-12-20 for the Open Inteng Linux stand-ins.
//
// WHY. A size or a place in a file (how long a line is, how far into a buffer a copy has got) is worked out from what a file holds, and a file is hostile input. In unsigned
// arithmetic, 3 - 5 is not -2: it is a number near 18 quintillion, and a copy of that many bytes, or a step that far into a buffer, is memory the program does not own. So
// each step that works out a size or a place from file data goes through one of these two, and the caller refuses when the answer is "no" (false), where a bare + or - would have gone on.
//
// SizeSub(a, b, &answer): a - b, only when b is not more than a. SizeAdd(a, b, &answer): a + b, only when the sum fits a size_t.
// They write *answer only when they say yes (true). tests/linux/checked_size_test.cpp feeds both the edges (0 - 1, the biggest size + 1, INT_MAX, the same number twice).
#ifndef OPENINTENG_CHECKED_SIZE_H
#define OPENINTENG_CHECKED_SIZE_H

#include <stddef.h>

// a - b, when b is not more than a; false (and *answer untouched) when the answer would be below 0
inline bool SizeSub(size_t a, size_t b, size_t *answer)
{
	if (b > a)
	{
		return false;
	}

	*answer = a - b;
	return true;
}

// a + b, when the sum fits in a size_t; false (and *answer untouched) when it would wrap round
inline bool SizeAdd(size_t a, size_t b, size_t *answer)
{
	size_t const most = ~(size_t)0;

	if (b > most - a)
	{
		return false;
	}

	*answer = a + b;
	return true;
}

#endif
