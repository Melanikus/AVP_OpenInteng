// avpx_switch.h: THE AVPX SWITCH, AvPx= under [Editor] in AVP_OpenInteng.ini (asked 2026-12-18: "open inteng's ini will have an AvPx=0/1 flag and it'll hide
// everything that's "AvPx only" any functionality like sky map, parent set, water, etc dissappears, the player loads and sees the map with all the modes
// (Gourand, polyline, filled polyline) but not AvPx renderer (shadows, water, etc)"). Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// WITH AvPx=0 the editor is a plain AvP editor, as a mapper for Steam's AvP sees a map:
// - NOT ON THE BAR OR IN A POP-UP, and their commands do nothing: every tool that makes or changes data only AvPx reads (AvPx_ItemHidden below):
//   Construction's Mode > Sky Map (and Sky Map's own bar), every "AvPx Sky Map > Play the sky...", Weather and Water's whole bar (its Create > Water Surface (AvPx),
//   Waterfall (AvPx), Water Source and Drain, Water Options (AvPx) and the Rain (AvPx) items among them), Object Placement's Create > Predator Pick-up (AvPx)... and
//   Strategy Data's three Lighting looks. A menu left with no item is not on the bar either (editor_bar.cpp, as for AutoPlot).
// - Built in code, and gone too (editor_main.cpp, track_editor.cpp): Set Parent (AvPx)... and Clear Parent (AvPx) on a placed object's right click,
//   Track Properties' fifth box "Carries riders (AvPx)", the L key's lighting looks, and the info panel's riders lines.
// - NOT DRAWN (the AvPx renderer): the per-pixel light and its shadows (the lit look stays "as before"), the level's water and waterfalls, the level's
//   own sun, star system and ships (handed to the game as none at every open, water_look.cpp), and the sky behind the editing views. The level is drawn
//   as before AvPx: Polygon (Filled), Polyline, Filled Polyline, the Gouraud switch, the textures.
// - KEPT: everything of the level's file. A save writes the file's AVPXDATA as it was read (nothing at a save rewrites it), and Set Parent's storage cube is
//   still put in at every save and taken out at every open, so a Steam player never sees an object that follows a track object out of its place.
// - STAYS SHOWN, as not AvPx only: Shape Mode (said 2026-12-18: "it's not an AvPx mode it's stock game too"; its pieces are stock pieces, and a
//   right click, with a placed object selected, opens the screen's own pop-up, with Shape Mode in it), Fast Files (it unpacks the game's own textures), Video, Export map, Load sound, the text sizes, Environment Settings and
//   Generator Properties (stock AvP's own), the texture import.
//
// OURS, NAMED (added with the switch, 2026-12-18, to be overruled): (1) a settings file with no AvPx= line reads as 1, so nothing changes until the line says 0; (2) with AvPx=0
// a save keeps the file's AVPXDATA byte for byte; (3) the value is input (Tao 3): anything but exactly 0 or 1 is refused by name in the log and read as 1.
#pragma once

#include <stdint.h>

#include <string>

#include "inteng_menus.h"   // IntengWork

namespace host
{
	// The switch, read once at start-up from the ini (editor_main.cpp): on unless AvPx=0
	inline bool &AvpxShownFlag()
	{
		static bool shown = true;
		return shown;
	}

	inline void AvPx_SetShown(bool shown)
	{
		AvpxShownFlag() = shown;
	}

	inline bool AvPx_Shown()
	{
		return AvpxShownFlag();
	}

	// The value as the ini gives it, read as text (GetPrivateProfileStringA): "0" is off, "1" is on, `absent` (no AvPx= line) is on. Anything else, an empty
	// value too, is refused: on, and *why says so in words for the log
	inline bool AvPx_FromText(char const *text, bool absent, std::string *why)
	{
		if (why)
		{
			why->clear();
		}

		if (absent || !text)
		{
			return true;
		}

		if (text[0] == '0' && text[1] == '\0')
		{
			return false;
		}

		if (text[0] == '1' && text[1] == '\0')
		{
			return true;
		}

		if (why)
		{
			std::string shown;

			for (size_t i = 0; text[i] && i < 24; i++)
			{
				unsigned char const c = (unsigned char)text[i];

				shown += (c >= 0x20 && c < 0x7f) ? (char)c : '?';   // a letter the log can't show is a ?
			}

			*why = "AvPx= under [Editor] in AVP_OpenInteng.ini is '" + shown + (text[shown.size()] ? "...'" : "'") +
				": it takes 0 (AvPx's tools and look hidden) or 1 (shown), so it is read as 1";
		}

		return true;
	}

	// The rule, a plain sum: an item of inteng's tables (its work and its command number, IntengItem) is left out while the switch is off when it makes or
	// changes data only AvPx reads, or opens Sky Map. The Strategy commands' numbers are ours (docs/inteng/menu-status.json "extras"): 0x7342 to 0x7346 the
	// rain's five (avpx_rain.h kRainAddCommand to kRainWindEveryRoomCommand), 0x7347 to 0x7349 the lighting looks (view_toggles.h kLightingAsBeforeCommand)
	inline bool AvPx_ItemHidden(IntengWork work, int32_t command, bool shown)
	{
		if (shown)
		{
			return false;
		}

		switch (work)
		{
			case IntengWork::SkyMapEnter:
			case IntengWork::WeatherEnter:
			case IntengWork::Weather:
			case IntengWork::SkyMap:
			case IntengWork::SkyClock:
			case IntengWork::WaterSurface:
			case IntengWork::Waterfall:
			case IntengWork::WaterSource:
			case IntengWork::WaterDrain:
			case IntengWork::WaterOptions:
			case IntengWork::PredatorPickup:
				return true;
			case IntengWork::Strategy:
				return command >= 0x7342 && command <= 0x7349;
			default:
				return false;
		}
	}
}
