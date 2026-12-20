// film_grid.h: WHEN THE NEXT PICTURE OF A FILM IS DUE (-frames, a test run's film of the editor's own pictures). Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A film saves a picture every so many milliseconds of the script's clock. The spacing comes from the command line (-frames <ms>: hostile input) and the count grows by one a
// picture, so the time the next one is due at is count x spacing. THE RANGES, STATED ONCE: the spacing is 16 to 5000 milliseconds (one script frame to five seconds) and a run saves
// 4000 pictures at the most, so the product is 20,000,000 at the most and fits the number it is kept in on every system. Film_DueAtMs holds both to their ranges before it
// multiplies, so the answer is in range whatever it is given. tests/host_film_grid_test.cpp checks it against the plain product and with hostile numbers.
#ifndef OPENINTENG_FILM_GRID_H
#define OPENINTENG_FILM_GRID_H

#include "checked_int.h"   // Long_Product: a product that says "no" where the answer would be over the most

namespace host
{
	long const kFilmLeastMs = 16;        // one script frame
	long const kFilmMostMs = 5000;       // five seconds
	long const kFilmMostFrames = 4000;   // the most pictures one run saves
	long const kFilmMostDueMs = 20000000;   // the latest a picture can be due: 4000 pictures, 5000 ms apart
	static_assert(kFilmMostDueMs == kFilmMostFrames * kFilmMostMs, "the latest due time is the most pictures times the longest spacing");

	// True for a spacing the command line may give
	inline bool Film_SpacingIsGood(long everyMs)
	{
		return everyMs >= kFilmLeastMs && everyMs <= kFilmMostMs;
	}

	// The script time, in milliseconds, at which picture number `count` is due: count x everyMs, each held to its range first
	inline long Film_DueAtMs(long count, long everyMs)
	{
		if (count <= 0)
		{
			return 0;   // picture 0, or a count that is no count: due at once
		}

		if (count > kFilmMostFrames)
		{
			count = kFilmMostFrames;
		}

		if (everyMs < kFilmLeastMs)
		{
			everyMs = kFilmLeastMs;
		}

		if (everyMs > kFilmMostMs)
		{
			everyMs = kFilmMostMs;
		}

		// 1 to 4000 times 16 to 5000: multiplied only when the product is not over the latest a picture can be due (Long_Product asks, checked_int.h). Both are held above, so
		// it always says yes; were it ever to say no, the picture is due at once.
		long due = 0;

		if (!Long_Product(count, everyMs, kFilmMostDueMs, &due))
		{
			return 0;
		}

		return due;
	}
}

#endif
