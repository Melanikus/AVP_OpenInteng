// See game_pictures.h. Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <algorithm>
#include <set>

#include "game_pictures.h"
#include "level_file_name.h"   // the game's rule for a name from a level: a picked picture's name is written into the level's list

namespace
{
	// A name to compare by: small letters, `\` between folders (the game compares picture names in any capitals, and the fast files spell them small, with `/`)
	std::string Key(std::string const &name)
	{
		std::string key = name;

		for (char &c : key)
		{
			c = c == '/' ? '\\' : (c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c);
		}

		return key;
	}

	bool StartsWith(std::string const &text, char const *start)
	{
		return text.compare(0, std::char_traits<char>::length(start), start) == 0;
	}

	bool EndsWith(std::string const &text, char const *end)
	{
		size_t const length = std::char_traits<char>::length(end);

		return text.size() >= length && text.compare(text.size() - length, length, end) == 0;
	}
}

bool model::GamePictures_Offered(std::string const &path, std::string *name)
{
	std::string const key = Key(path);
	char const *const top = "graphics\\";

	if (!StartsWith(key, top))
	{
		return false;
	}

	std::string const below = path.substr(std::char_traits<char>::length(top));
	std::string const belowKey = key.substr(std::char_traits<char>::length(top));

	// the pictures made to cover walls and floors: an environment's, Mission Pack's environments', and the custom ones levels imported (the owner: environments only)
	bool const kind = StartsWith(belowKey, "envrnmts\\") || StartsWith(belowKey, "mission pack\\envrnmts\\") || StartsWith(belowKey, "custom\\");

	// a .rim, and not one of a picture's relief maps (the game's own name for them: textureRelief, "<name>_depth.rim" and "<name>_normal.rim")
	bool const picture = EndsWith(belowKey, ".rim") && !EndsWith(belowKey, "_depth.rim") && !EndsWith(belowKey, "_normal.rim");

	if (!kind || !picture || LevelFileName_WhyRefused(below.c_str()))
	{
		return false;
	}

	*name = below;

	for (char &c : *name)
	{
		c = c == '/' ? '\\' : c;
	}

	return true;
}

std::vector<model::GamePicture> model::GamePictures_List(std::vector<std::string> const &gamePaths, std::vector<std::string> const &levelOwn,
	std::vector<std::string> const &stockWater)
{
	std::vector<GamePicture> list;
	std::set<std::string> taken;   // every name offered so far, as Key gives it

	// 1. AvPx's stock waters, by their numbers (the water and waterfall pickers)
	for (size_t i = 0; i < stockWater.size() && list.size() < kGamePicturesMost; i++)
	{
		GamePicture one;

		if (GamePictures_Offered(stockWater[i], &one.name) && taken.insert(Key(one.name)).second)
		{
			one.group = GamePictureGroup::Water;
			one.stock = (int32_t)i + 1;
			list.push_back(one);
		}
	}

	// 2. this level's own list, in its order and spelling: every name it holds is one a polygon or a record can name, whatever its kind, but only a name the game's
	// own rule takes (the list is the level's, so hostile: Tao 3; Dietrich's SHOULD 1 on 556339d0), as the game's own names are held to it
	for (std::string const &name : levelOwn)
	{
		if (list.size() >= kGamePicturesMost)
		{
			break;
		}

		if (!name.empty() && !LevelFileName_WhyRefused(name.c_str()) && taken.insert(Key(name)).second)
		{
			GamePicture one;

			one.name = name;
			one.group = GamePictureGroup::ThisLevel;
			list.push_back(one);
		}
	}

	// 3. every other picture of the game's, by name, so each folder's come together
	std::vector<GamePicture> rest;

	for (std::string const &path : gamePaths)
	{
		GamePicture one;

		if (GamePictures_Offered(path, &one.name) && taken.insert(Key(one.name)).second)
		{
			rest.push_back(one);
		}
	}

	std::sort(rest.begin(), rest.end(), [](GamePicture const &a, GamePicture const &b) { return Key(a.name) < Key(b.name); });

	for (GamePicture const &one : rest)
	{
		if (list.size() >= kGamePicturesMost)
		{
			break;
		}

		list.push_back(one);
	}

	return list;
}
