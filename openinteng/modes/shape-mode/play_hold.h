// play_hold.h: Shape Mode's Play shows the object standing WHOLE in its room for about half a second, and only then breaks it. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// Before this, Play broke the object on its first frame: the person never saw it whole, and the frames that waited for the level to load again showed the room from its origin, a jump
// that was not the object's. Now the camera is put round the object where it stands as Play starts, the room and the real object are shown, and this hold counts the half second (15 frames
// at 30 a second, 30 at 60: counted in the frame clock's seconds, so a slow machine still shows half a second of clock). Then the break begins.
//
// Three safeguards, because the clock and the view are not ours to trust:
//   - one frame counts as a tenth of a second at the most: the frame that loads the level again can take a second, and must not use up the whole hold;
//   - the break waits for the object's first drawing (the view shows an object only after it has been drawn once), for at most kPlayHoldMostExtraFrames frames more; after that it begins
//     anyway and the caller says why it cannot (BeginPlayNow's own words);
//   - the hold ends by a count of frames (kPlayHoldMostFrames) whatever the seconds say: a clock that gives 0, a negative number or "not a number" cannot hold for ever.

#pragma once

namespace host
{
	double const kPlayHoldSeconds = 0.5;               // the object stands whole for this long (the pick of 2026-12-20: "about half a second whole")
	double const kPlayHoldMostFrameSeconds = 0.1;      // one frame counts for no more than this
	int const kPlayHoldMostExtraFrames = 60;           // frames more to wait for the object's first drawing
	int const kPlayHoldMostFrames = 150;               // the hold's own end by count, whatever the clock says (5 seconds at 30 a second)

	enum class PlayHoldStep
	{
		Hold,    // the object is still shown whole
		Begin,   // begin the break now (said once)
		Begun,   // the break began before: nothing to do
	};

	struct PlayHold
	{
		double left = kPlayHoldSeconds;
		int frames = 0;
		int extra = 0;
		bool begun = false;
	};

	inline void PlayHold_Start(PlayHold *hold)
	{
		*hold = PlayHold();
	}

	// One frame. `seconds` is the frame's clock time; `objectShown` is whether the view holds the object yet. The check comes before the count, so the 15th frame still holds and the 16th begins.
	inline PlayHoldStep PlayHold_Step(PlayHold *hold, double seconds, bool objectShown)
	{
		if (hold->begun)
		{
			return PlayHoldStep::Begun;
		}

		hold->frames++;

		// a number that is not one (a NaN fails both tests), a negative one or 0 counts for nothing; the frame count ends the hold
		double const counted = seconds > 0.0 ? (seconds < kPlayHoldMostFrameSeconds ? seconds : kPlayHoldMostFrameSeconds) : 0.0;
		bool const timeIsUp = hold->left <= 1e-6;

		if (hold->frames > kPlayHoldMostFrames)
		{
			hold->begun = true;
			return PlayHoldStep::Begin;
		}

		if (!timeIsUp)
		{
			hold->left -= counted;
			return PlayHoldStep::Hold;
		}

		if (!objectShown && hold->extra < kPlayHoldMostExtraFrames)
		{
			hold->extra++;
			return PlayHoldStep::Hold;
		}

		hold->begun = true;
		return PlayHoldStep::Begin;
	}
}
