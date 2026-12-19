// export_map_name.h: the name Export map gives a level's tree, the level's OWN name, kept as the game will list it, or refused saying why (the owner,
// 2026-11-28, through Bishop: "The game's rule, never rename"). Written 2026-11-28 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". Pure: no Windows, no editor state.
//
// THE RULE IS THE GAME'S, by its own code: AvPx's custom maps page lists a level in avp_rifs\Custom by its file's name without ".rif", and only when that name
// keeps to custom_map_name.h (CustomMapName_IsSafe): 1 to 39 letters (kCustomMapNameMost), each a letter, a digit, a space, '_', '-', '(' or ')'; no space at
// either end; not a name Windows keeps for a device (CON, PRN, AUX, NUL, COM1 to COM9, LPT1 to LPT9). Export map writes avp_rifs\Custom\<name>.RIF, so a name
// the game would leave out is refused here, saying which part of the rule it breaks, and a name it takes is kept letter for letter.
// (Before 11-28 Export map CUT a name to its first 25 letters and made every other letter '_': "Kens Co-Op v2" shipped as "Kens_Co_Op_v2".)
#pragma once

#include <string>

namespace host
{
	// The level's own name from the file it was opened from ("OpenedByEditor/Kens Co-Op v2", "C:\maps\x.RIF", "Invasion"): its last part, without a ".rif" of
	// any capitals. True, with *name, when the game's custom maps rule takes it; false, with *name empty and *why saying why, when it doesn't
	bool ExportMap_LevelName(std::string const &levelFile, std::string *name, std::string *why);
}
