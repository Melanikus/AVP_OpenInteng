// See strategy_look.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "strategy_look.h"

namespace host
{
	void StrategyLook_EntryPicked(StrategyLook &look, bool noTextures, bool onStrategyNow)
	{
		if (onStrategyNow)
		{
			// no screen change follows a pick of the screen already shown, so the pick's own item is the look
			look.white = noTextures;
			look.asked = false;
			return;
		}

		look.asked = noTextures;
	}

	void StrategyLook_ScreenChanged(StrategyLook &look, bool wasStrategy, bool nowStrategy)
	{
		if (!wasStrategy && nowStrategy)
		{
			look.white = look.asked;   // arriving: the pick's answer, or the textures when no pick came before (Tab)
		}
		else if (wasStrategy && !nowStrategy)
		{
			look.white = false;   // leaving, by any door
		}

		look.asked = false;
	}

	void StrategyLook_PickDone(StrategyLook &look)
	{
		look.asked = false;
	}

	bool StrategyLook_White(StrategyLook const &look)
	{
		return look.white;
	}
}
