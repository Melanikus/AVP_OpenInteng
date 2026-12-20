// level_own_name.h: the rule for THE LEVEL'S OWN NAME, the name of the level the editor opens, apart from the names a level holds. Written 2026-11-29 by
// Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY TWO RULES (the owner, 2026-11-28: "Let Open Inteng open ( )"; Bishop's ruling under Tao 1, so the game is not changed):
// - A name FROM a level (a texture, a sound, a film's folder) keeps the game's measured rule, avpx avpx/engine/files/level_file_name.h: only the letters the game's own
//   2,938 such names use. The game opens every one of them, so widening that rule would widen what a hostile level can name in the game every player runs.
// - THE LEVEL'S OWN NAME is a custom map's name, and the game has its own rule for that, avpx avpx/game/levels/custom_map_name.h: the names it lists, loads and lets -n
//   name (level_switch.h): 1 to 39 letters, digits, spaces, _ - ( ), no space at either end, no device name. So the editor opens what the game plays:
//   base(night) and "Kens Co-Op (v2)" open, as Export map already keeps them (export_map_name.cpp).
// A name passes when the game's rule for a name from a level passes it whole (every name the editor opened before: a stock level, OpenedByEditor/<name>),
// or when it is one of the two folders the editor itself opens a level from, "OpenedByEditor/" (a double-clicked level, open_with.cpp) or
// "OpenedByEditor/View/" (the view's own copy, editor_screen_keys.cpp), followed by a name the custom-map rule takes. Nothing else: no other folder, and the
// custom-map rule takes no '/', '\', ':' or '.', so what follows the folder can never reach out of it.
// What the level then NAMES stays held to level_file_name.h: a level named with ( ) can't carry textures or sounds of its own (rim_save.cpp writes them as
// Custom\<level>\..., sound_import.cpp gives it the folder Custom\<level>), and the editor refuses those in words (the owner, 2026-11-28: "Not now").

#pragma once

#include <stddef.h>
#include <string.h>

#include "custom_map_name.h"   // avpx/avpx: the game's own rule for a custom map's name (CustomMapName_IsSafe)
#include "level_file_name.h"   // avpx/avpx: the game's rule for a name from a level (LevelFileName_WhyRefused)

// Why the level's own name can't be opened, in level_file_name.h's words (the rule every other name is held to), or nullptr when it may be
inline const char *LevelOwnName_WhyRefused(const char *levelName)
{
	const char *const refused = LevelFileName_WhyRefused(levelName);

	if (!refused || !levelName)
	{
		return refused;
	}

	// the longer first: "OpenedByEditor/View/x" also starts with "OpenedByEditor/", and what follows that ("View/x") is no map's name
	static const char *const kOwnFolders[] = { "OpenedByEditor/View/", "OpenedByEditor/" };

	for (const char *const folder : kOwnFolders)
	{
		size_t const letters = strlen(folder);

		if (strncmp(levelName, folder, letters) == 0)
		{
			// the custom-map rule looks no further than its longest name and the end marker, so a long hostile name is read only that far
			return CustomMapName_IsSafe(levelName + letters, kCustomMapNameMost + 1) ? nullptr : refused;
		}
	}

	return refused;
}
