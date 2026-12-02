// game_pictures.h: EVERY PICTURE A TEXTURE PICKER OFFERS, and in what order (the owner, 2026-12-01, through Bishop: "Every texture picker on open inteng
// should show every texture we have availible"; "One long scroll grid, for water, starting with all water texture, for other texture pickers, starting with
// map textures followed by the rest"; all three sources; environments only). The plan: AvP-docs director/plan-texture-pickers-every-texture-vasquez.md.
// Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no Windows, no
// files, no game.
//
// WHERE THE NAMES COME FROM: the game's own fast files' index, which the game reads once at its start (avpx FastFile.cpp), a listing of the game folder's
// loose `graphics\` files, and the open level's own list (a level's text: hostile, Tao 3, so only a name the game's rule for a name from a level takes is
// offered, level_file_name.h LevelFileName_WhyRefused, and its picture is shown only when the level's load has loaded it already: no file is ever opened by a
// name a level gives). A game picture is loaded only to be shown, by the game's own loader, as a level's picture is (graphics\ + its name).
// WHAT IS OFFERED: the pictures made to cover walls and floors: those in an environment's folder (`envrnmts\`, `mission pack\envrnmts\`) and the custom
// pictures levels have imported (`custom\`), each a `.rim`, but not a picture's relief maps (`_depth.rim`, `_normal.rim`), and only a name the game's own
// rule for a name from a level takes (level_file_name.h), since a picked one is written into the level's list. HUD, weapon and character pictures aren't.
// THE ORDER: the water and waterfall pickers start with AvPx's five stock waters; every other picker with this level's own pictures. Then, in both, this
// level's other pictures (the water pickers) and every other picture of the game, by name, so each folder's pictures come together.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace model
{
	enum class GamePictureGroup
	{
		Water,       // one of AvPx's stock water pictures (`stock` says which)
		ThisLevel,   // a picture the level's own list names already
		Game,        // any other picture of the game's: picking it adds it to the level's list
	};

	struct GamePicture
	{
		std::string name;                              // as a level's list names it: its path below `graphics\`, `\` between folders
		GamePictureGroup group = GamePictureGroup::Game;
		int32_t stock = 0;                             // Water: AvPx's stock water number, 1 to the count given; else 0
	};

	size_t const kGamePicturesMost = 8192;   // the most the list holds: the game has 1,028 packed pictures (2026-12-01), most of them a level's to pick

	// Whether a picture of the game's is one to offer, and its name as a level's list spells it (*name). path: as the fast files name it
	// ("graphics/envrnmts/fall/grid.rim") or a loose file's path from the game folder ("graphics\Custom\MyLevel\Wall.RIM"), `/` or `\`, any capitals
	bool GamePictures_Offered(std::string const &path, std::string *name);

	// The list a picker shows, in its order. gamePaths: every picture the game has (as GamePictures_Offered takes them; the ones it doesn't offer are left
	// out, and a name met twice is offered once). levelOwn: the level's own list, as it spells its names (a name the game's rule refuses is left out). stockWater: AvPx's stock water pictures' paths, in
	// their numbers' order (1 first); empty for a picker that isn't a water's. With them, the list starts with them (Water), then this level's own, then the
	// rest, and a game picture that is one of them isn't offered again among the rest. Without them, this level's own first, then the rest. At most
	// kGamePicturesMost, the level's own and the stock ones first.
	std::vector<GamePicture> GamePictures_List(std::vector<std::string> const &gamePaths, std::vector<std::string> const &levelOwn,
		std::vector<std::string> const &stockWater);
}
