// strategy_tab.cpp: the Tab's hand-over between Object Placement and Strategy Data (strategy_tab.h says the rule). Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".

#include "strategy_tab.h"

#include <string.h>

namespace host
{
	namespace
	{
		// An ID of all 0 is none: the game's own "no name" (NAME_ISNULL), which the selection refuses too (selection.h)
		bool IsAnId(uint8_t const *id)
		{
			if (!id)
			{
				return false;
			}

			for (size_t i = 0; i < kStrategyTabIdBytes; i++)
			{
				if (id[i] != 0)
				{
					return true;
				}
			}

			return false;
		}

		// The very thing: of one kind, with one ID, and for a special object or a placed hierarchy at one place in its list
		bool SameThing(PlacementCurrent const &a, PlacementCurrent const &b)
		{
			if (a.kind != b.kind || memcmp(a.id, b.id, kStrategyTabIdBytes) != 0)
			{
				return false;
			}

			switch (a.kind)
			{
			case PlacementCurrentKind::Special:
				return a.special == b.special && a.number == b.number;
			case PlacementCurrentKind::PlacedHierarchy:
				return a.number == b.number;
			default:
				return true;
			}
		}
	}

	bool StrategyTab_Enter(StrategyTab &tab, PlacementCurrent const &current, uint8_t shownId[kStrategyTabIdBytes])
	{
		tab = StrategyTab();
		tab.active = true;
		tab.handed = current;

		// nothing current, or a thing with no ID (a player start): Strategy Data makes nothing current
		tab.shown = current.kind != PlacementCurrentKind::Nothing && IsAnId(current.id);

		if (tab.shown)
		{
			memcpy(tab.shownId, current.id, kStrategyTabIdBytes);
		}

		memcpy(shownId, tab.shownId, kStrategyTabIdBytes);
		return tab.shown;
	}

	PlacementCurrent StrategyTab_WayBack(StrategyTab &tab, bool nowAny, uint8_t const *nowId, std::vector<PlacementCurrent> const &own)
	{
		StrategyTab const was = tab;

		tab = StrategyTab();

		if (!was.active)
		{
			return PlacementCurrent();
		}

		bool const now = nowAny && IsAnId(nowId);
		uint8_t wanted[kStrategyTabIdBytes];

		memcpy(wanted, now ? nowId : was.handed.id, kStrategyTabIdBytes);

		// nothing changed there: the very object Object Placement had (a player start too, and the one of two objects sharing an ID that was current), while it is still its own;
		// gone, the first with its ID (below)
		if (now == was.shown && (!now || memcmp(nowId, was.shownId, kStrategyTabIdBytes) == 0))
		{
			if (was.handed.kind == PlacementCurrentKind::Nothing)
			{
				return PlacementCurrent();
			}

			for (PlacementCurrent const &one : own)
			{
				if (SameThing(one, was.handed))
				{
					return one;
				}
			}
		}
		else if (!now)
		{
			return PlacementCurrent();
		}

		if (!IsAnId(wanted))
		{
			return PlacementCurrent();
		}

		// another object made current there: the first of Object Placement's own with its ID, or nothing (a module, a virtual object)
		for (PlacementCurrent const &one : own)
		{
			if (one.kind != PlacementCurrentKind::Nothing && memcmp(one.id, wanted, kStrategyTabIdBytes) == 0)
			{
				return one;
			}
		}

		return PlacementCurrent();
	}

	void StrategyTab_Forget(StrategyTab &tab)
	{
		tab = StrategyTab();
	}
}
