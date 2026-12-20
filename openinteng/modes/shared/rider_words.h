// rider_words.h: WHY A RIDER'S COPY WAS NOT MADE, in words (card 14, 2026-12-20; level_view.h's riders). Written for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A pure function, so that a test says each sentence without a level or a view: level_view.cpp (LevelView_RiderBegin) gives the reason and the numbers, and the Play Track log line names them.
#pragma once

#include <stddef.h>

#include <string>

namespace host
{
	enum class RiderRefusal
	{
		None,
		NoObject,        // no 8-byte ID given
		TooManyRiders,   // the most riders (kLevelViewMostRiders) are up already
		NoBlock,         // the object has no display block in play (a light, a sound, an object the game did not make)
		Hierarchy,       // a hierarchy (a model with parts) is not drawn as a copy
		NoShape,         // the object has no shape
		NoFreeBlock,     // the game has no free display block for the copy
	};

	// The sentence, with the numbers it names: ridersUp and mostRiders for TooManyRiders; blocksInPlay and blocksMost for NoFreeBlock
	inline std::string RiderRefusal_Words(RiderRefusal why, size_t ridersUp, size_t mostRiders, int blocksInPlay, int blocksMost)
	{
		switch (why)
		{
		case RiderRefusal::None: return "";
		case RiderRefusal::NoObject: return "no object";
		case RiderRefusal::TooManyRiders: return "the most riders are up already (" + std::to_string(ridersUp) + " of " + std::to_string(mostRiders) + ")";
		case RiderRefusal::NoBlock: return "the object has no display block in play";
		case RiderRefusal::Hierarchy: return "the object is a hierarchy";
		case RiderRefusal::NoShape: return "the object has no shape";
		case RiderRefusal::NoFreeBlock: return "the game has no free display block (" + std::to_string(blocksInPlay) + " in play, " + std::to_string(blocksMost) + " at most)";
		}

		return "";
	}
}
