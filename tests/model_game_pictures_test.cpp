// The test for every picture a texture picker offers, and its order (openinteng/engine/model/game_pictures.h; the owner, 2026-12-01: "Every texture picker on open inteng
// should show every texture we have availible"). Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//   (1) offered: an environment's picture as the fast files name it; Mission Pack's; a custom import, loose, in its own capitals; `\` or `/`
//   (2) not offered: HUD, character, common and common-objects pictures; a relief map (_depth, _normal); not a .rim; not below graphics\; a folder alone;
//       a name going up a folder; a character the game's rule refuses; an empty name; a name past the game's 200
//   (3) the water pickers' list: the 5 stock waters first, numbered 1 to 5; this level's own next, in its list's order and spelling; then every other
//       picture, by name; a stock water and a picture of the level's aren't offered twice
//   (4) every other picker's list: this level's own first, then every other picture by name, the stock waters among them
//   (5) one picture met twice (packed, and loose in other capitals) is offered once, the first spelling kept
//   (6) a level's own picture that isn't an environment's (its HUD's) is still offered, as the level's own
//   (7) at most kGamePicturesMost: 9,000 pictures give 8,192, the stock and the level's own first
//   (8) a level's own name the game's rule refuses (Dietrich's SHOULD 1 on 556339d0, Tao 3: the level's list is the level's, hostile) isn't offered: one going
//       up a folder, one starting at the top, one with a character the rule refuses
// RED FIRST: on a stand-in that offers nothing, every check of (1) and (3) to (7) fails.

#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "game_pictures.h"

using namespace model;

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;
	checksFailed += ok ? 0 : 1;
	printf("  %s  %s\n", ok ? "ok    " : "FAILED", what.c_str());
}

static std::string Offered(std::string const &path)
{
	std::string name = "(unset)";

	return GamePictures_Offered(path, &name) ? name : std::string("(not offered)");
}

static std::vector<std::string> const kStock = {
	"graphics/Envrnmts/fall/stream_water.RIM",
	"graphics/Envrnmts/Invasion/water2.RIM",
	"graphics/Envrnmts/Invasion/water-shaft.RIM",
	"graphics/Envrnmts/Derelict/water.RIM",
	"graphics/Envrnmts/GenShd1/colonywater.RIM",
};

// A list's names and groups in one line, to compare with what it should be
static std::string Words(std::vector<GamePicture> const &list)
{
	std::string words;

	for (GamePicture const &p : list)
	{
		char const *const group = p.group == GamePictureGroup::Water ? "W" : (p.group == GamePictureGroup::ThisLevel ? "L" : "G");

		words += (words.empty() ? "" : " | ") + std::string(group) + (p.stock ? std::to_string((long long)p.stock) : std::string()) + " " + p.name;
	}

	return words;
}

int main()
{
	printf("(1) offered\n");
	Check(Offered("graphics/envrnmts/fall/grid.rim") == "envrnmts\\fall\\grid.rim", "an environment's picture, as the fast files name it: " + Offered("graphics/envrnmts/fall/grid.rim"));
	Check(Offered("graphics/mission pack/envrnmts/office/desk.rim") == "mission pack\\envrnmts\\office\\desk.rim", "Mission Pack's: " +
		Offered("graphics/mission pack/envrnmts/office/desk.rim"));
	Check(Offered("graphics\\Custom\\MyLevel\\Wall.RIM") == "Custom\\MyLevel\\Wall.RIM", "a custom import, loose, in its own capitals: " +
		Offered("graphics\\Custom\\MyLevel\\Wall.RIM"));
	Check(Offered("GRAPHICS/Envrnmts/Derelict/water.RIM") == "Envrnmts\\Derelict\\water.RIM", "graphics\\ in any capitals: " + Offered("GRAPHICS/Envrnmts/Derelict/water.RIM"));

	printf("(2) not offered\n");
	char const *const refused[] = {
		"graphics/huds/marine/marinehud.rim", "graphics/npcs/alien/chest.rim", "graphics/common/burn.rim", "graphics/common objects/crate.rim",
		"graphics/menus/title.rim", "graphics/envrnmts/derelict/hive01_depth.rim", "graphics/Envrnmts/Derelict/Hive01_Normal.rim",
		"graphics/envrnmts/fall/grid.bmp", "envrnmts/fall/grid.rim", "graphics/envrnmts/fall/", "graphics/envrnmts/../huds/x.rim",
		"graphics/envrnmts/fall/gr*d.rim", "", "graphics/envrnmts/fall/grid.rim.wav", "sound/env/fall/waterfl1.wav",
	};

	for (char const *path : refused)
	{
		Check(Offered(path) == "(not offered)", std::string("\"") + path + "\": " + Offered(path));
	}

	Check(Offered("graphics/envrnmts/" + std::string(200, 'a') + ".rim") == "(not offered)", "a name past the game's 200 letters");

	std::vector<std::string> const game = {
		"graphics/envrnmts/invasion/water2.rim", "graphics/envrnmts/fall/grid.rim", "graphics/huds/marine/marinehud.rim",
		"graphics/envrnmts/fall/stream_water.rim", "graphics/envrnmts/derelict/water.rim", "graphics/envrnmts/derelict/hive01_depth.rim",
		"graphics/envrnmts/area52/floor.rim", "graphics/mission pack/envrnmts/office/desk.rim", "graphics/envrnmts/genshd1/colonywater.rim",
		"graphics/envrnmts/invasion/water-shaft.rim", "graphics\\Custom\\MyLevel\\Wall.RIM",
	};
	std::vector<std::string> const level = { "Envrnmts\\Fall\\Grid.RIM", "Custom\\MyLevel\\Wall.RIM", "HUDs\\Marine\\MarineHUD.RIM" };

	printf("(3) the water pickers' list\n");
	{
		std::string const got = Words(GamePictures_List(game, level, kStock));
		std::string const want = "W1 Envrnmts\\fall\\stream_water.RIM | W2 Envrnmts\\Invasion\\water2.RIM | W3 Envrnmts\\Invasion\\water-shaft.RIM | "
			"W4 Envrnmts\\Derelict\\water.RIM | W5 Envrnmts\\GenShd1\\colonywater.RIM | L Envrnmts\\Fall\\Grid.RIM | L Custom\\MyLevel\\Wall.RIM | "
			"L HUDs\\Marine\\MarineHUD.RIM | G envrnmts\\area52\\floor.rim | G mission pack\\envrnmts\\office\\desk.rim";
		Check(got == want, "stock first, then the level's own, then the rest by name\n      got:  " + got + "\n      want: " + want);
	}

	printf("(4) every other picker's list\n");
	{
		std::string const got = Words(GamePictures_List(game, level, std::vector<std::string>()));
		std::string const want = "L Envrnmts\\Fall\\Grid.RIM | L Custom\\MyLevel\\Wall.RIM | L HUDs\\Marine\\MarineHUD.RIM | G envrnmts\\area52\\floor.rim | "
			"G envrnmts\\derelict\\water.rim | G envrnmts\\fall\\stream_water.rim | G envrnmts\\genshd1\\colonywater.rim | G envrnmts\\invasion\\water-shaft.rim | "
			"G envrnmts\\invasion\\water2.rim | G mission pack\\envrnmts\\office\\desk.rim";
		Check(got == want, "the level's own first, then the rest by name, the stock waters among them\n      got:  " + got + "\n      want: " + want);
	}

	printf("(5) one picture met twice\n");
	{
		std::vector<std::string> const twice = { "graphics/envrnmts/a/b.rim", "graphics\\Envrnmts\\A\\B.RIM", "graphics/envrnmts/a/c.rim" };
		std::string const got = Words(GamePictures_List(twice, std::vector<std::string>(), std::vector<std::string>()));
		Check(got == "G envrnmts\\a\\b.rim | G envrnmts\\a\\c.rim", "offered once, the first spelling kept: " + got);
	}

	printf("(6) a level's own picture that isn't an environment's\n");
	{
		std::vector<GamePicture> const list = GamePictures_List(std::vector<std::string>(), std::vector<std::string>(1, "HUDs\\Marine\\MarineHUD.RIM"),
			std::vector<std::string>());
		Check(list.size() == 1 && list[0].group == GamePictureGroup::ThisLevel && list[0].name == "HUDs\\Marine\\MarineHUD.RIM", "offered, as the level's own: " +
			Words(list));
	}

	printf("(7) at most kGamePicturesMost\n");
	{
		std::vector<std::string> many;

		for (int i = 0; i < 9000; i++)
		{
			many.push_back("graphics/envrnmts/many/p" + std::to_string((long long)(100000 + i)) + ".rim");
		}

		std::vector<GamePicture> const list = GamePictures_List(many, level, kStock);
		bool const firstOnes = list.size() > 8 && list[0].group == GamePictureGroup::Water && list[4].stock == 5 && list[5].group == GamePictureGroup::ThisLevel &&
			list[7].group == GamePictureGroup::ThisLevel && list[8].group == GamePictureGroup::Game;
		Check(list.size() == kGamePicturesMost && firstOnes, "9,000 give " + std::to_string((long long)list.size()) + ", the stock and the level's own first");
	}

	printf("(8) a level's own name the game's rule refuses\n");
	{
		std::vector<std::string> const hostile = { "Envrnmts\\..\\..\\x.RIM", "\\Envrnmts\\x.RIM", "Envrnmts\\x*y.RIM", "Envrnmts\\Fall\\Grid.RIM" };
		std::string const got = Words(GamePictures_List(std::vector<std::string>(), hostile, std::vector<std::string>()));
		Check(got == "L Envrnmts\\Fall\\Grid.RIM", "only the name the rule takes is offered: " + got);
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
