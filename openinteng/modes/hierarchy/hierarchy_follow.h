// hierarchy_follow.h: when the Hierarchy screen must apply the editor's rule after the level was swapped in memory. Written 2026-12-31 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT IS FOR (GitHub #289). Hierarchy mode works on the level the editor holds, and each of its edits puts that level together again (OpenLevelFile::ReplaceLevel), which leaves
// no chunk of the old level alive. The editor's rule after every such swap is to read the object list again and to let go of the field panel's record, whose parts keep
// pointers to chunks (editor_main.cpp, LoadTheObjectListAgain): a field typed into a record of the old level is refused, or could land in a chunk of the new level that took
// the old address. Every other mode applies the rule after each of its edits. The Hierarchy screen has many edit paths (the menu's commands, typed answers, the keys, the sound
// window, the box the view writes), so it does not repeat the rule on each: it FOLLOWS the level, and asks here, in one place, whether the level has moved since it last looked.
// Here on its own, so a test can ask it with a real level and real edits (tests/host_hierarchy_save_test.cpp).
#pragma once

#include "level_file.h"

namespace host
{
	// The level as the Hierarchy screen last saw it (which open, which swap: level_file.h, LevelIdentity)
	struct HierarchyLevelFollow
	{
		LevelIdentity seen;
	};

	// The screen starts to follow from the level held now (the mode is entered, or takes the level as its file): what happened before is not the screen's to answer for
	inline void HierarchyFollow_Start(HierarchyLevelFollow *follow, LevelIdentity const &now)
	{
		follow->seen = now;
	}

	// Asked after every edit path and once a frame. True: the rule is due NOW, once, because the level held is not the one last seen (it was swapped, or it is another open)
	// and the mode works on it. worksOnTheLevel: the mode's file is the level the editor holds; false for a model opened beside the level, whose edits never swap the level,
	// and while another screen is up. No level held: nothing to read again (the close of a level lets go of everything itself). Whatever the answer, the level held now is
	// the one followed from here on, so one swap asks for one reload.
	inline bool HierarchyFollow_ReloadWanted(HierarchyLevelFollow *follow, bool worksOnTheLevel, LevelIdentity const &now)
	{
		bool const moved = LevelMoved(follow->seen, now);

		follow->seen = now;
		return moved && worksOnTheLevel && now.open != 0;
	}
}
