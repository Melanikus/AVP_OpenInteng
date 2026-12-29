// star_clock_ask_depth.h: HOW MANY STAR CLOCK ASKS STAND (SK-5). Written 2026-12-28 for AVP_OpenInteng. Pure: nothing of the game.
//
// LevelView_StarClockAsk (level_view.h) asks the game to keep the star system's clock across one load, and takes the ask back when it goes out of scope. Two of them one inside the other would make the
// inner one's take-back drop what the outer one's unload found, and the clock would restart without a word. So only the OUTERMOST one asks and takes back: this counts them. Enter says whether the
// one being made is the outermost (true: it asks); Leave says whether the one going is (true: it takes the ask back).
#pragma once

namespace host
{
	struct StarClockAskDepth
	{
		int depth = 0;

		bool Enter()
		{
			return depth++ == 0;
		}

		bool Leave()
		{
			depth = depth > 0 ? depth - 1 : 0;
			return depth == 0;
		}
	};
}
