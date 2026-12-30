// weather_screen.h: THE WEATHER AND WATER SCREEN, "Weather and Water (AvPx)": everything AvPx adds for a level's weather and water, on one screen of its own. Written 2026-12-27
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Modified 2026-12-29 for AVP_OpenInteng: the water surfaces, the waterfalls, their
// window and the rain moved here, from Object Placement and Strategy Data's Module flags, each with its gizmo, handles and save as they were.
//
// - THE ENTRY: the hub's Mode > Weather and Water (AvPx) (ours, after Shape Mode; IntengWork::WeatherEnter, 0x1ff0c). The screen is the stand-in of that name, the 11th and last of
//   inteng_menus.cpp's stand-ins, so every screen before it keeps its number; it is found by its name (WeatherScreen_Number). With AvPx=0 the row is left out (avpx_switch.h) and
//   so is every item of the screen's bar.
// - THE BAR: Weather (The level's weather..., The level's look and play...), Create (Water Source, Water Drain, Water Surface, Waterfall, each "(AvPx)"), Water Options (AvPx)
//   (Water Options...), Rain (AvPx) (Rain rooms..., Every room..., Wind on every rain room...), Object (Edit, Delete: inteng's own commands 0x18 and 0x16) and Mode > Exit, which
//   goes back to the hub as the other modes' Exits do (a level changed since its last save is saved as a copy first: editor_main.cpp ExitTheMode), and Mode > Save,
//   Object Placement's Save (SaveCopy), as the water surfaces were saved on Object Placement before they moved here.
// - THE LEVEL'S WEATHER: Weather > The level's weather... opens its form (rain or snow, build-up, density, crystals: avpx_weather.h's parts, written by its Weather_Write on OK).
//   It lives here and nowhere else: Sky Map's window holds the sun's pages alone.
// - THE LEVEL'S LOOK AND PLAY: Weather > The level's look and play... opens its form (what builds up, snow or water, and the eleven settings of how it looks and plays, each the
//   game's own or the level's: avpx_flood.h's parts, written by its Flood_Write on OK). Water builds up only where the level's weather is rain, and the form says so.
// - THE WATER SURFACES AND WATERFALLS: Create > Water Surface (AvPx) and Waterfall (AvPx) make one ahead of the view, sized and moved by their handles (water_gizmo.h,
//   waterfall_gizmo.h; AVPXWATR and AVPXFALL, avpx_water.h, avpx_waterfall.h); Water Options (AvPx) > Water Options... is their window (water_options.h: the selected one's picture
//   and numbers, and every one shown or hidden). They are made, picked and edited here alone; the other screens that draw the level draw them too.
// - THE RAIN: Rain (AvPx) > Rain rooms... shows Strategy Data's Module flags page with the rain's own view on, the rooms that rain drawn orange (F ticks the picked rooms' rain,
//   asking how hard; Shift+F takes it off), and that page's Exit comes back here (WeatherScreen_RainRooms). Every room... asks how hard once and rains in every room, each
//   kept as its own; Wind on every rain room... gives every room that rains one wind. The same commands and records as always (avpx_rain.h, AVPXRAIN): each room's own
//   record, in AvPx's block, never the module's own flags.
// - CREATE'S PLACES (tap_places.h): a new tap stands where the game takes water. A DRAIN is made only on a floor (the face the view's middle meets points up), at that floor's
//   height; it may be raised afterwards. A SOURCE needs a room under it (a real module's box under its footprint, reaching down to it); above a room's top is a place. Without
//   one Create is refused, a drag's release is refused and the tap put back, and a saved source says "no room under it" on its line in the taps field.
//   The rule is the editor's own (tap_places.h says how it differs from the game's): it promises a room's box under the source, not that the game's flood finds ground there.
// - THE NAMED LIMIT, which is no editor rule: the flood carries water on two floors a cell; a source or drain on a floor under two others does nothing yet.
// - THE VIEW: the level, with the camera's keys as on Object Placement (they are the editor's, not a screen's). A click picks only what this screen holds (a water source or
//   drain, a water surface or waterfall): no object of the level is selected here, so none is moved, edited or deleted from this screen.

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
			if (strcmp(kIntengScreens[s].name, "Weather and Water (AvPx)") == 0)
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

	// Rain (AvPx) > Rain rooms...: Strategy Data's Module flags page, entered from here with the rain's own view on (the rooms that rain drawn orange; F ticks the picked
	// rooms' rain, asking how hard, Shift+F takes it off: strategy_screen.cpp), its Exit coming back to this screen. Ours, after the look and play form's command
	int32_t const kRainRoomsCommand = 0x7372;

	// shows the Module flags page with the rain's view on, the way back marked; with no level open, nothing is shown and the status line says why
	void WeatherScreen_RainRooms();

	// true while the Module flags page shown is the one Rain rooms... opened (its Exit then comes back here: editor_main.cpp ExitTheMode), false once the way back
	// is forgotten: when it has been taken, or the Strategy Data screen is left any other way (editor_main.cpp OnScreenChanged)
	bool WeatherScreen_RainRoomsOpen();
	void WeatherScreen_RainRoomsForget();
}
