// weather_screen.h: THE WEATHER SCREEN, "Weather (AvPx)": what a level says about weather and water flow, on a screen of its own. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// - THE ENTRY: the hub's Mode > Weather (AvPx) (ours, after Shape Mode; IntengWork::WeatherEnter, 0x1ff0c). The screen is the stand-in "Weather (AvPx)", the 11th and last of inteng_menus.cpp's
//   stand-ins, so every screen before it keeps its number. With AvPx=0 the row is left out (avpx_switch.h) and so is every item of the screen's bar.
// - THE BAR: Weather (The level's weather..., The level's look and play...), Create (Water Source (AvPx), Water Drain (AvPx)), Object (Edit, Delete: inteng's own commands 0x18 and 0x16) and Mode > Exit, which goes back to the hub as the other modes' Exits do: a
//   level changed since its last save is saved as a copy first (editor_main.cpp ExitTheMode).
// - THE LEVEL'S WEATHER: Weather > The level's weather... opens its form (rain or snow, build-up, density, crystals: avpx_weather.h's parts, written by its Weather_Write on OK). It lives here and nowhere else:
//   Sky Map's window holds the sun's pages alone.
// - THE LEVEL'S LOOK AND PLAY: Weather > The level's look and play... opens its form (what builds up, snow or water, and the eleven settings of how it looks and plays, each the game's own
//   or the level's: avpx_flood.h's parts, written by its Flood_Write on OK). Water builds up only where the level's weather is rain, and the form says so.
// - CREATE'S PLACES (tap_places.h): a new tap stands where the game takes water. A DRAIN is made only on a floor (the face the view's middle meets points up), at that floor's height; it may be raised afterwards.
//   A SOURCE needs a room under it (a real module's box under its footprint, reaching down to it); above a room's top is a place. Without one Create is refused, a drag's release is refused and the tap put
//   back, and a saved source says "no room under it" on its line in the taps field.
//   The rule is the editor's own (tap_places.h says how it differs from the game's): it promises a room's box under the source, not that the game's flood finds ground there.
// - THE NAMED LIMIT, which is no editor rule: the flood carries water on two floors a cell; a source or drain on a floor under two others does nothing yet.
// - THE VIEW: the level, with the camera's keys as on Object Placement (they are the editor's, not a screen's). The water sources and drains (water_tap_gizmo.h) are drawn, picked and moved here and
//   nowhere else: the taps live on this screen only, and Object Placement's Create has no row for them.

#pragma once

#include <stddef.h>
#include <string.h>

#include "inteng_menus.h"

namespace host
{
	// The Weather screen's number: the screen named "Weather (AvPx)" (one of inteng_menus.cpp's stand-in screens), or kIntengScreenCount when the menus have none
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

	// Weather > The level's weather...: the form of the level's weather (avpx_weather.h's parts; weather_screen.cpp). Ours, after the Shape Mode's commands (0x7360 to 0x736d)
	int32_t const kWeatherFormCommand = 0x7370;

	// opens the form on the open level: none, rain or snow on every module, how fast it builds up, how thick it falls and (for snow) the share of single crystals; OK writes the level's AVPXWTHR
	// record when a choice changed. With no level, or a level whose weather this editor may not change, nothing opens and the status line says why
	void WeatherScreen_OpenForm();

	// Weather > The level's look and play...: the form of the level's look and play (avpx_flood.h's parts; weather_screen.cpp), after the level's weather
	int32_t const kFloodFormCommand = 0x7371;

	// opens the form on the open level: snow or water building up, and each of the game's eleven settings of how it looks and plays as the game's own or the level's; OK writes the level's
	// AVPXFLOD record when a choice changed. With no level, or a level whose look and play this editor may not change, nothing opens and the status line says why
	void WeatherScreen_OpenFloodForm();
}
