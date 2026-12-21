// close_hooks.h: THE LIST OF FUNCTIONS A LEVEL'S CLOSE CALLS FIRST, and the one rule for giving a function to it (2026-12-21; level_view.h's LevelView_OnClose). Written for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A pure function over an array of slots, so a test can fill the list and see the refusal without a level or a view. The rule: a function that is there already is given again without
// taking a second slot, a free slot takes a new one, and a full list refuses. An empty function (nullptr) is refused too: it would be "given" to an empty slot and never called.
// The caller must read the answer: a refused hook means the screen has nothing that stops its play when the level goes.
#pragma once

#include <stddef.h>

namespace host
{
	template <typename Hook, size_t Most> bool CloseHooks_Give(Hook (&slots)[Most], Hook hook)
	{
		if (!hook)
		{
			return false;
		}

		for (size_t i = 0; i < Most; i++)
		{
			if (slots[i] == hook)
			{
				return true;   // already given
			}
		}

		for (size_t i = 0; i < Most; i++)
		{
			if (!slots[i])
			{
				slots[i] = hook;
				return true;
			}
		}

		return false;
	}
}
