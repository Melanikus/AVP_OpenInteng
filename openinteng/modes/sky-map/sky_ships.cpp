// See sky_ships.h. Written 2026-12-14 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "sky_ships.h"

#include "3dc.h"
#include "inline.h"
#include "module.h"
#include "../../../avpx/avpx/game/levels/avpx_data.h"   // AvPxData_Ships: the game's own reading (by its folder: openinteng/engine/level has an avpx_data.h of its own, the editor's)

#include <string>

#include "state_line.h"

void host::SkyShips_StateLine()
{
	std::vector<ShipRecord::Ship> const &ships = AvPxData_Ships();
	std::string said = std::to_string((long long)ships.size());

	for (ShipRecord::Ship const &ship : ships)
	{
		std::string one = std::string(" ") + ship.name + " round " + ship.parentName;

		// the names are printable ASCII (the record's reader), but a quote or a ";" in one would read as the state line's own
		for (char &letter : one)
		{
			letter = (letter == '"' || letter == ';') ? '_' : letter;
		}

		said += one;
	}

	StateLine_Add("skyships", said);
}
