// loose_pictures.h: THE LOOSE PICTURE FILES BELOW A FOLDER (the game folder's graphics\: pictures lying beside the game's packed ones), by their paths, for
// the pickers that offer every picture of the game's (water_picture_grid.h; model/game_pictures.h keeps the ones to offer). Written 2026-12-01 by Melanikus
// (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A FILE'S NAME IS HOSTILE (Tao 3: anyone can drop a file there). Each name is read as Windows gives it (wide) and turned here into the code page the game
// opens files in (CP_ACP), letter for letter: a name with a letter that code page hasn't got is LEFT OUT. It is never guessed at (no "best fit": a letter is
// never turned into another one, such as a '\' or a '.'), and never thrown over: the library's own narrow form (path::generic_string) throws on such a
// name, and nothing caught it, so the editor ended when a water picker opened (Dietrich's MUST 1 on 64e91478). Links are passed over, a folder that can't be
// read is skipped, and the walk stops after `most` entries.
#pragma once

#include <stddef.h>

#include <string>
#include <vector>

namespace host
{
	// Every file below `folder` (in its folders too), each as `folder` + "/" + its path below it, with '/' between the parts, in the game's code page. A
	// folder that isn't there gives none. At most `most` entries (files and folders) are looked at
	std::vector<std::string> LoosePictures_Below(std::wstring const &folder, size_t most);
}
