// sky_map_screen.h: THE SKY MAP MODE, ITS SCREEN AND ITS SKY WINDOW. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// WHY (the rulings of 2026-12-08): a level's own sky gets a mode of its own. Strategy Data keeps the stock AvP things a map can change (its
// Environment window: the sky colour, the stars, the Predator's kit, the jetpack, the spears), its Generator window and its strategies; the level's
// AvPx sky moves here: its sun, its air and its day (the AVPXSUNS record), with the three Lighting looks to see it by. The level's star
// system followed. RAIN is not here (it had a Rain menu here from 2026-12-08 to 12-12, then Strategy Data's Module flags until 12-29): the rooms
// that rain are set on Weather and Water (weather_screen.h), with every other AvPx weather and water thing. The sun, its air and its day stay here.
// - THE ENTRY: the hub's Mode > Sky Map (ours, after Video; IntengWork::SkyMapEnter); the screen is the stand-in "Sky Map", the last of
//   inteng_menus.cpp's screens, so every screen before it keeps its number. Its Mode > Exit goes back to the hub the way inteng's modes do: a level
//   changed since its last save is saved as a copy first (editor_main.cpp ExitTheMode).
// - THE VIEW: the level, textured and lit as Strategy Data shows it (a screen that doesn't start as wire), the sun's light on it when AvPx lighting
//   is picked; L steps through the three looks, as on Strategy Data.
// - THE SKY BAR (IntengWork::SkyMap, each item's command): "Sun, air and day (AvPx)..." opens the SKY WINDOW: the game's three pages of the level's
//   own sun, STAR, AIR and DAY (avpx_sun.h), as tabs, with one OK. It is the Environment window's sun tabs as they were, moved, nothing of their
//   rules changed: the same parts (SunForm_Add), the same reading of them (SunForm_Read: a box that can't be read is said, and the window shown again
//   as left), the same writer (Sun_Write, through the game's own loader, the level swapped in whole, so every Chunk * held before is let go:
//   LoadTheObjectListAgain), and nothing written when nothing changed. The three Lighting items are Strategy Data's own, the same commands
//   (view_toggles.h kLightingAsBeforeCommand...), so a look picked on one screen is the look on the other.

#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "inteng_menus.h"

namespace host
{
	// Sky > Sun, air and day (AvPx)...: the sky window. Ours, after Strategy Data's level commands 0x7340 to 0x7349 (docs/inteng/menu-status.json's extras)
	int32_t const kSkyMapSunCommand = 0x734a;

	// The Sky Map screen's number: the screen named "Sky Map" (one of inteng_menus.cpp's stand-in screens), or kIntengScreenCount when the menus have none
	inline size_t SkyMapScreen_Number()
	{
		for (size_t s = 0; s < kIntengScreenCount; s++)
		{
			if (strcmp(kIntengScreens[s].name, "Sky Map") == 0)
			{
				return s;
			}
		}

		return kIntengScreenCount;
	}

	inline bool SkyMapScreen_Is(size_t screen)
	{
		return screen < kIntengScreenCount && screen == SkyMapScreen_Number();
	}

	// SKY MAP'S MAIN VIEW (2026-12-08, the one Sky Map): the orbits (true, the default) or the level (false); W swaps it, and the Sky menu's "Show the
	// orbits" goes back to the orbits (star_proof_view.cpp keeps it). Its "Show the level" (0x734b) is gone (the word of 2026-12-08: "We don't need show
	// level if we have the little right window"). The ground view's inset reads it
	bool SkyMap_MainShowsOrbits();
	int32_t const kSkyMapShowOrbitsCommand = 0x734c;   // Sky > Show the orbits (ours)
	int32_t const kSkyMapSetHomeCommand = 0x734d;      // Sky > Set home here (ours; star_home.h)
	int32_t const kSkyMapWhereOnHomeCommand = 0x734e;  // Sky > Where on home... (ours; star_home.h)
	int32_t const kSkyMapClockStartCommand = 0x7350;   // Sky > Start the level's clock here (ours, 2026-12-12; star_home.h StarClock_SetStart)
	int32_t const kSkyMapPaceCommand = 0x7351;         // Sky > Pace of the system... (ours, 2026-12-14; star_home.h StarPace_Set)

	// The sky window, on the open level (above). With no level held, or a level whose sun this editor may not change, nothing opens and the status
	// line (and a message) says why
	void SkyMapSky_Open();
}
