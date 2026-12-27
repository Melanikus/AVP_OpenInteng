// weather_screen.h: THE WEATHER SCREEN, "Weather (AvPx)": what a level says about weather and water flow, on a screen of its own. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// - THE ENTRY: the hub's Mode > Weather (AvPx) (ours, after Shape Mode; IntengWork::WeatherEnter, 0x1ff0c). The screen is the stand-in "Weather (AvPx)", the 11th and last of inteng_menus.cpp's
//   stand-ins, so every screen before it keeps its number. With AvPx=0 the row is left out (avpx_switch.h) and so is every item of the screen's bar.
// - THE BAR: Create (Water Source (AvPx), Water Drain (AvPx)), Object (Edit, Delete: inteng's own commands 0x18 and 0x16) and Mode > Exit, which goes back to the hub as the other modes' Exits do: a
//   level changed since its last save is saved as a copy first (editor_main.cpp ExitTheMode).
// - THE VIEW: the level, with the camera's keys as on Object Placement (they are the editor's, not a screen's). The water sources and drains (water_tap_gizmo.h) are drawn, picked and moved here and
//   nowhere else: the taps live on this screen only, and Object Placement's Create has no row for them.

#pragma once

#include <stddef.h>
#include <string.h>

#include "inteng_menus.h"

namespace host
{
	// The Weather screen's number: the screen named "Weather (AvPx)" (inteng_menus.cpp's last stand-in), or kIntengScreenCount when the menus have none
	inline size_t WeatherScreen_Number()
	{
		for (size_t s = 0; s < kIntengScreenCount; s++)
		{
			if (strcmp(kIntengScreens[s].name, "Weather (AvPx)") == 0)
			{
				return s;
			}
		}

		return kIntengScreenCount;
	}

	inline bool WeatherScreen_Is(size_t screen)
	{
		return screen < kIntengScreenCount && screen == WeatherScreen_Number();
	}
}
