// level_holders.cpp: see level_holders.h. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// (The rows first: no body yet. Every function gives back nothing.)

#include "level_holders.h"

namespace host
{
	std::vector<LevelHeld> LevelHolders_Unwritten(std::vector<LevelHolder> const &)
	{
		return std::vector<LevelHeld>();
	}

	bool LevelHolders_First(std::vector<LevelHolder> const &, std::string *, std::string *)
	{
		return false;
	}

	std::string LevelHolders_Words(std::vector<LevelHeld> const &, bool, std::string const &plain, std::string const &)
	{
		return plain;
	}

	void LevelHolders_WriteAll(std::vector<LevelHolder> const &, std::vector<LevelHeld> const &, LevelHolderDone const &)
	{
	}
}
