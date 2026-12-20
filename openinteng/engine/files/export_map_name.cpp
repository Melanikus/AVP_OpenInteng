// export_map_name.cpp: see export_map_name.h. Written 2026-11-28 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
#include "export_map_name.h"

#include <string.h>

#include "custom_map_name.h"   // avpx/avpx: the game's own rule for a custom map's name (CustomMapName_IsSafe and its parts)

namespace host
{
	bool ExportMap_LevelName(std::string const &levelFile, std::string *name, std::string *why)
	{
		std::string notSaid;
		std::string mine;

		why = why ? why : &notSaid;
		name = name ? name : &mine;
		name->clear();
		why->clear();

		size_t const slash = levelFile.find_last_of("\\/");
		std::string level = slash == std::string::npos ? levelFile : levelFile.substr(slash + 1);

		if (level.size() >= 4 && _stricmp(level.c_str() + level.size() - 4, ".rif") == 0)
		{
			level.resize(level.size() - 4);
		}

		// THE GAME'S OWN DECISION (custom_map_name.h): the name is kept only when it says yes. The words below only say which part of its rule said no,
		// asked of the same parts in the same order
		if (level.find('\0') == std::string::npos && CustomMapName_IsSafe(level.c_str(), level.size() + 1))
		{
			*name = level;
			return true;
		}

		// the name between commas, which a name can't hold: never a '"', which ends the words where the status line is quoted (the harness's state line)
		std::string const said = ", " + level + ",";

		if (level.empty())
		{
			*why = "the level's file name leaves no name for it";
		}
		else if (level.size() > kCustomMapNameMost)
		{
			*why = "the level's name" + said + " is " + std::to_string((unsigned long long)level.size()) + " letters, more than the " +
				std::to_string((unsigned long long)kCustomMapNameMost) + " the game's custom maps take: rename the file, then export";
		}
		else if (level[0] == ' ' || level.back() == ' ')
		{
			*why = "the level's name" + said + " starts or ends with a space, which the game's custom maps don't take (Windows would take it off): rename the file";
		}
		else if (CustomMapName_IsADevice(level.c_str(), level.size()))
		{
			*why = "the level's name" + said + " is one Windows keeps for a device, so the game would open the device, not the map: rename the file";
		}
		else
		{
			char refused = '?';

			for (char const c : level)
			{
				if (!CustomMapName_LetterIsAllowed(c))
				{
					refused = c;
					break;
				}
			}

			std::string const letter = (unsigned char)refused >= 32 && (unsigned char)refused <= 126 ? std::string("'") + refused + "'" :
				"a letter " + std::to_string((unsigned)(unsigned char)refused);

			*why = "the level's name" + said + " holds " + letter + ": the game's custom maps take only letters, digits, spaces, _ - ( ) in a name: rename the file";
		}

		return false;
	}
}
