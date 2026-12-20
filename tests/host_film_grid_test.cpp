// The test for openinteng/engine/core/film_grid.h: when the next picture of a -frames film is due. Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
//  1. inside the ranges (a count of 0 to 4000, a spacing of 16 to 5000) the answer is the plain product, every pair;
//  2. the biggest answer is 20,000,000;
//  3. hostile numbers (negative, the biggest and smallest long, past each top) are held first, so every answer is in 0 .. 20,000,000;
//  4. which spacings the command line may give.

#include <limits.h>
#include <stdio.h>

#include "film_grid.h"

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

int main(int, char **)
{
	Check(host::kFilmLeastMs == 16 && host::kFilmMostMs == 5000 && host::kFilmMostFrames == 4000, "a spacing is 16 to 5000 ms and a run saves 4000 pictures at the most");

	{
		bool same = true;

		for (long count = 0; count <= host::kFilmMostFrames; count++)
		{
			for (long everyMs = host::kFilmLeastMs; everyMs <= host::kFilmMostMs; everyMs++)
			{
				same = same && host::Film_DueAtMs(count, everyMs) == count * everyMs;
			}
		}

		Check(same, "inside the ranges: the plain product, for every count and every spacing");
	}

	Check(host::Film_DueAtMs(host::kFilmMostFrames, host::kFilmMostMs) == 20000000L, "the biggest answer is 20,000,000");
	Check(host::Film_DueAtMs(0, 250) == 0 && host::Film_DueAtMs(1, 250) == 250 && host::Film_DueAtMs(7, 32) == 224, "picture 0 is due at 0, picture 1 at one spacing, picture 7 at seven");

	{
		long const hostile[] = { LONG_MIN, LONG_MIN + 1, -1, 0, 1, 15, 5001, 4001, LONG_MAX - 1, LONG_MAX };
		bool inRange = true;

		for (long count : hostile)
		{
			for (long everyMs : hostile)
			{
				long const due = host::Film_DueAtMs(count, everyMs);

				inRange = inRange && due >= 0 && due <= 20000000L;
			}
		}

		Check(inRange, "hostile counts and spacings (negative, the smallest and biggest long, past each top): every answer is in 0 .. 20,000,000");
	}

	Check(host::Film_DueAtMs(5000, 5000) == 20000000L && host::Film_DueAtMs(-5, 250) == 0 && host::Film_DueAtMs(10, 1) == 160 && host::Film_DueAtMs(10, 6000) == 50000, "past a top the top is used, under a least the least");
	Check(!host::Film_SpacingIsGood(15) && host::Film_SpacingIsGood(16) && host::Film_SpacingIsGood(5000) && !host::Film_SpacingIsGood(5001) && !host::Film_SpacingIsGood(0) && !host::Film_SpacingIsGood(-250) && !host::Film_SpacingIsGood(LONG_MAX), "the command line may give 16 to 5000, nothing else");

	// 5. the checked product the due time is worked out with (checked_int.h)
	{
		long answer = -7;

		Check(host::kFilmMostDueMs == host::kFilmMostFrames * host::kFilmMostMs, "the latest a picture can be due is the most pictures times the longest spacing");
		Check(host::Long_Product(4000, 5000, 20000000L, &answer) && answer == 20000000L && host::Long_Product(0, 5000, 20000000L, &answer) && answer == 0
			&& host::Long_Product(7, 32, 224, &answer) && answer == 224, "a product that fits: the most itself, 0 times a number, and one exactly at its most");

		answer = -7;

		Check(!host::Long_Product(4001, 5000, 20000000L, &answer) && !host::Long_Product(7, 32, 223, &answer) && !host::Long_Product(LONG_MAX, LONG_MAX, LONG_MAX, &answer)
			&& !host::Long_Product(LONG_MAX, 2, LONG_MAX, &answer) && !host::Long_Product(-1, 5, 100, &answer) && !host::Long_Product(5, 0, 100, &answer)
			&& !host::Long_Product(5, -1, 100, &answer) && !host::Long_Product(LONG_MIN, LONG_MIN, 100, &answer) && !host::Long_Product(1, 1, -1, &answer) && answer == -7,
			"a product over its most (one over, the biggest numbers), of a negative number, or by 0 or less: no, and the answer is left alone");
	}

	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
