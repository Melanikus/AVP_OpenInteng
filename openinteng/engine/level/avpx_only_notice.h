// avpx_only_notice.h: THE AVPX-ONLY NOTICE (#161): some of Open Inteng's tools write data that only AvPx uses, and a map maker can't tell from the editor
// what a player of Steam's AvP will see. So the first time one of those tools is picked in an editor run, a short notice says so, in the words asked for on
// 2026-12-09 (approved exactly: "Shorter, two lines each"), and the tool then goes on as it always did; it is never shown again in that run. Written
// 2026-12-09 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE TOOLS, one notice each (what Steam's AvP shows instead was read at 8674a888, the community's copy of the 1999 code: the team's draft
// notice-161-draft-20261209.md): Sky Map (Mode > Sky Map, and its Sky > Sun, air and day (AvPx)...), Rain (Strategy Data's Module flags rain items; Sky Map
// had a Rain menu too, 2026-12-08 to 2026-12-12), Water Surface (Object Placement's Create > Water Surface (AvPx), and Water Options (AvPx) > Water Options...), Waterfall (Create >
// Waterfall (AvPx)), Carries riders (Track Properties' "Carries riders (AvPx)" box, at the window's Ok with it ticked), Set Parent (a placed object's or a
// placed sound's right-click pop-up: its Set Parent (AvPx)... and Clear Parent (AvPx) rows).
//
// HOW IT IS SHOWN: a window with the title "AvPx only: <tool>", its line or two below, and Ok; Ok or Escape closes it, and the tool then runs.
//
// NOBODY WATCHING: a run with -picture (a scene's) has nobody at the screen to read a notice, so it shows none, as if each were shown already, unless its
// command line asks for them with -avpxnotices (the scene that proves them). Otherwise every scene that picks one of these tools would meet a window it
// never asked for.
#pragma once

#include <stdint.h>

#include <functional>

#include "inteng_menus.h"   // IntengWork

namespace host
{
	enum class AvpxOnlyTool
	{
		SkyMap,
		Rain,
		WaterSurface,
		Waterfall,
		CarriesRiders,
		SetParent,
		Weather,
		Count,   // not one of them
	};

	// The notice's words, exactly as asked for: its title and its lines (the second empty when there is one)
	struct AvpxOnlyWords
	{
		char const *title;
		char const *lines[2];
	};

	AvpxOnlyWords const &AvpxOnlyNotice_Words(AvpxOnlyTool tool);

	// The tool a menu item picks, by its work and its command; Count for an item of no AvPx-only tool
	AvpxOnlyTool AvpxOnlyNotice_ToolOf(IntengWork work, int32_t command);

	// Whether the tool's notice is still to be shown in this run: not when it has been, nor with nobody watching (unless -avpxnotices asked for them)
	bool AvpxOnlyNotice_Due(AvpxOnlyTool tool);

	// The tool picked: its notice shown the first time in this run, and then run when the notice is closed (Ok or Escape alike); any other time, then
	// at once
	void AvpxOnlyNotice_Then(AvpxOnlyTool tool, std::function<void()> const &then);

	// -avpxnotices on the command line: the notices shown even with nobody watching
	void AvpxOnlyNotice_ShowWithNobodyWatching();
}
