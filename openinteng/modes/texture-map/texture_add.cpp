// See texture_add.h. Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <ctype.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "bitmap_add.h"
#include "level_file.h"
#include "level_view.h"        // LevelView_AddImportedPicture: the view offers it, before any reload
#include "texture_add.h"
#include "water_look_game.h"   // WaterLookGame_KeepPicture: AvPx's water knows it, before any reload

host::TextureAddResult host::TextureAdd_GamePicture(OpenLevelFile *open, std::string const &name, uint32_t width, uint32_t height, int32_t texture,
	std::string *why)
{
	std::vector<char> image, withEntry;
	int32_t index = -1;
	std::string stepWhy;

	if (!open || !open->Level() || !open->BuildLevel(image))
	{
		if (why)
		{
			*why = "no level's bytes to add it to";
		}

		return TextureAddResult::NoLevel;
	}

	model::BitmapAddResult const added = model::BitmapAdd_ToImage(image, name, width, height, &withEntry, &index, &stepWhy);

	if (added == model::BitmapAddResult::NameInList)
	{
		// THE LIST HAS IT ALREADY, perhaps with no polygon using it yet (then the view doesn't offer it, and Texture Map doesn't know its number): offered under
		// that entry's index, so it can be put on a polygon at once. Its name is matched as the add matched it: any capitals, '\\' or '/'
		std::vector<model::BitmapListEntry> entries;
		auto const same = [](std::string const &a, std::string const &b)
		{
			if (a.size() != b.size())
			{
				return false;
			}

			for (size_t i = 0; i < a.size(); i++)
			{
				char const x = a[i] == '/' ? '\\' : (char)tolower((unsigned char)a[i]), y = b[i] == '/' ? '\\' : (char)tolower((unsigned char)b[i]);

				if (x != y)
				{
					return false;
				}
			}

			return true;
		};

		for (size_t i = 0; texture >= 0 && model::BitmapList_Entries(image, &entries) && i < entries.size(); i++)
		{
			if (same(entries[i].name, name))
			{
				LevelView_AddImportedPicture(texture, entries[i].index);
				break;
			}
		}

		return TextureAddResult::InListAlready;
	}

	if (added != model::BitmapAddResult::Added)
	{
		if (why)
		{
			*why = std::string(model::BitmapAddResultWords(added)) + (stepWhy.empty() ? "" : ": " + stepWhy);
		}

		return TextureAddResult::Refused;
	}

	if (open->ReplaceLevel(withEntry) != LevelOpenResult::Opened)
	{
		if (why)
		{
			*why = "the game's own loader wouldn't take the level with it";
		}

		return TextureAddResult::LevelRefused;
	}

	if (texture >= 0)
	{
		LevelView_AddImportedPicture(texture, index);
		WaterLookGame_KeepPicture(name, texture);
	}

	return TextureAddResult::Added;
}
