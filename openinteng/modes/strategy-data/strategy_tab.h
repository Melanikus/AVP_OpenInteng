// strategy_tab.h: the Tab between Object Placement and Strategy Data, and which object goes across it, both ways. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// WHAT INTENG DOES. Tab on Object Placement (its frame FUN_004d9af0, 0x4da711-0x4da835) saves every object of the placement list (each one's +0xc), takes the ID of the current
// object (DAT_008f4f3c, its +0x44) and starts Strategy Data with it (FUN_00524ce0 -> FUN_00522ab0(0, id, 1)). The hub is never shown, so nothing of the hub's leave runs: no file is
// written, and the selection is not let go of. Strategy Data's Tab or Exit, when it was entered so (DAT_0091493c), hands back the ID of the object current there (0x524d88-0x524d9e),
// and Object Placement's frame makes the object of its list with that ID current (0x4d9b6a-0x4d9c88); every other object of the list is let go of.
//
// OURS. Object Placement's current object is one of four kinds of thing (PlacementCurrentKind), and Strategy Data's is an object selected by its ID (selection.h). This unit holds the
// rule for both ways, with no level in it; the caller reads the IDs from the level.
//   - The entry makes current on Strategy Data the object with the ID of Object Placement's current object. An object with no ID makes none current there. A player start is such an
//     object: its chunk holds no ID, and Strategy Data keeps no record of one.
//   - The way back. While the object current on Strategy Data is still the one the entry made current (or none, when the entry made none), Object Placement gets back exactly the object
//     it had, a player start too, as long as it is still one of Object Placement's own (Strategy Data can change the level: a special object is known by its place among its kind,
//     and that place can then name another one); when it is not, the first of them with its ID, else nothing. Otherwise the object current on Strategy Data is made current on
//     Object Placement when it is one of Object Placement's own: the first with that ID, in the order the caller lists them. A module, a virtual object, or nothing current there,
//     makes nothing current.
// NAMED: inteng hands back the ID whatever happened, so an ID two objects share comes back as the first of them; ours gives back the very object while nothing was changed there.
// The unit holds no game header, so a unit test can run every row of it (host_strategy_tab_test).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "special_objects_edit.h"   // host::SpecialKind (no game header)

namespace host
{
	size_t const kStrategyTabIdBytes = 8;   // an object's ID, as selection.h holds it (kSelectionIdBytes)

	// What is current on Object Placement: nothing, a placed object (the selection), a special object (special_mode.h) or a placed hierarchy
	enum class PlacementCurrentKind
	{
		Nothing,
		PlacedObject,
		Special,
		PlacedHierarchy,
	};

	// One thing Object Placement can have current. Only the fields of its kind count
	struct PlacementCurrent
	{
		PlacementCurrentKind kind = PlacementCurrentKind::Nothing;
		uint8_t id[kStrategyTabIdBytes] = { 0, 0, 0, 0, 0, 0, 0, 0 };   // the ID Strategy Data knows it by; all 0: it has none (a player start)
		SpecialKind special = SpecialKind::Generator;                    // Special: which of the five kinds
		size_t number = 0;                                               // Special: its place among the objects of its kind; PlacedHierarchy: its number
	};

	// The Tab's hand-over, kept from the entry to the way back
	struct StrategyTab
	{
		bool active = false;                                                  // Strategy Data was entered by the Tab, and neither way back nor another way out has come since
		PlacementCurrent handed;                                              // what was current on Object Placement at the Tab
		bool shown = false;                                                   // the entry made an object current on Strategy Data
		uint8_t shownId[kStrategyTabIdBytes] = { 0, 0, 0, 0, 0, 0, 0, 0 };   // its ID
	};

	// The Tab's entry: what is current on Object Placement is kept in tab. Gives back true, with the ID in shownId, when Strategy Data makes an object current; false (shownId all 0)
	// when it makes none
	bool StrategyTab_Enter(StrategyTab &tab, PlacementCurrent const &current, uint8_t shownId[kStrategyTabIdBytes]);

	// The way back: nowAny and nowId say what is current on Strategy Data as it is left (an all-0 ID is none), own lists Object Placement's own objects as the level holds them now, each
	// with its ID (a player start with an all-0 one: it is found only as the very object handed). Gives back what Object Placement makes current; nothing when the tab is not active.
	// The tab is over after it
	PlacementCurrent StrategyTab_WayBack(StrategyTab &tab, bool nowAny, uint8_t const *nowId, std::vector<PlacementCurrent> const &own);

	// Strategy Data left by another way than the Tab's way back: the hand-over is let go of
	void StrategyTab_Forget(StrategyTab &tab);
}
