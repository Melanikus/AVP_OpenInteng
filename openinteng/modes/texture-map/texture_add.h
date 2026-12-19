// texture_add.h: ONE OF THE GAME'S OWN PICTURES ADDED TO THE OPEN LEVEL'S LIST, the way Texture Map's import adds one (texture_import.h), with no file made: the
// picture is the game's already, in its fast files or its graphics\ folder (the owner, 2026-12-01: "Every texture picker on open inteng should show every
// texture we have availible": a picked picture the level hasn't got has to be in its list, as AvPx's rule and the game's ask). Written 2026-12-01 by Melanikus
// (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE STEPS, the import's own (texture_import.h steps 6 and 8):
//   1. the level's bytes made with one entry more in BMPNAMES (model/bitmap_add.h BitmapAdd_ToImage: the name the game's rule takes, the picture's size, the
//      next index), BEFORE anything is swapped;
//   2. the level swapped for the new bytes, read first by the game's own loader (OpenLevelFile::ReplaceLevel): refused, nothing changed;
//   3. the picture offered by the level view and known to AvPx's water, both from now on (LevelView_AddImportedPicture; water_look_game.h
//      WaterLookGame_KeepPicture), so it is drawn at once, with no reload.
// Nothing is saved here: the editor's own Save writes it, as every other edit. The level file grows by the one entry.
#pragma once

#include <stdint.h>

#include <string>

class OpenLevelFile;

namespace host
{
	enum class TextureAddResult
	{
		Added,
		InListAlready,   // the level's list names it already (in any capitals): the level unchanged; the picture is offered under that entry (LevelView_AddImportedPicture)
		NoLevel,         // no level is open, or its bytes can't be made
		Refused,         // the list can't take it (bitmap_add.h's words: a name the rule refuses, a full list, an unusual one)
		LevelRefused,    // the game's own loader wouldn't take the new level: nothing changed
	};

	// name: the picture as a level's list names it (its path below graphics\). width, height: its size. texture: the game's texture number it was loaded as.
	// *why: the words when it isn't Added or InListAlready
	TextureAddResult TextureAdd_GamePicture(OpenLevelFile *open, std::string const &name, uint32_t width, uint32_t height, int32_t texture, std::string *why);
}
