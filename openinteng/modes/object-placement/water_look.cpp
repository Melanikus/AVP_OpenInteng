// See water_look.h. Written 2026-12-01 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <windows.h>

#include <math.h>
#include <stdint.h>
#include <stdlib.h>

#include <string>

#include "avpx_data.h"         // AvpxData_Read: the level's AVPXDATA records, as the editor holds them
#include "avpx_switch.h"       // AvPx_Shown: AvPx=0 draws none of AvPx's water or sky (added 2026-12-18)
#include "avpx_water.h"        // WaterSurfaces_Read: the level's water, for watersame
#include "level_file.h"
#include "level_objects.h"     // LevelObjects_OpenForEdit
#include "level_view.h"        // LevelView_SetAvPxWater: AvPx's water drawn this frame or not
#include "ship_record.h"       // ShipRecord::kRecordName: a ship's record, AVPXSHIP (avpx/avpx)
#include "pick_game.h"         // PickGame_Camera: the camera the frame was drawn with, for the press's line
#include "state_line.h"
#include "sun_settings.h"      // SunSettings::kRecordName: the level's own sun's record, AVPXSUNS (avpx/avpx)
#include "text_scale.h"
#include "water_surface_gizmo.h"   // WaterGizmo_OnPlane: where the mouse's line meets a flat plane
#include "water_look.h"
#include "water_look_game.h"
#include "editor_window.h"      // EditorWindow_DragRule

// THE STAR SYSTEM'S CLOCK IS KEPT ACROSS THE SKY'S READ AGAIN (SK-5): the game takes the level's sun and star system off and puts them on again from the records the editor hands it, and the put-on starts the
// clock from the system's start, running. The ask lasts exactly this call (level_view.h LevelView_StarClockAsk): the clock is kept when the system put on is the same one that was on, and not otherwise
static bool ReadSkyAgainKeepingTheClock(std::vector<char> const &records)
{
	LevelView_StarClockAsk const askedOfTheClock;

	return host::WaterLookGame_ReadSkyAgain(records);
}

namespace
{
	// THE GAME'S OWN RIPPLE: every ripple the game makes is this high, a splash (a particle landing in water) and something moving through water alike
	// (particle.cpp: AddRipple(..., 100) where a drop of HandleRainShaft lands, and in CheckForObjectsInWater; d3d_render.cpp's waterfall foot too)
	int32_t const kRippleHeight = 100;

	bool shown = true;   // every AvPx water surface and waterfall; shown each time the editor starts, nothing saves it
	bool drawn = false;  // drawn this frame: shown, and on a screen it is drawn on (WaterLook_Frame)
	int32_t viewWidth = 0, viewHeight = 0;   // the 3D view's size this frame, the pixels a press is in

	// THE LEFT BUTTON, held since a press in the view (water_look.h: WaterLook_Press only watches it)
	bool held = false;
	bool dragging = false;                // the pointer left Windows' drag box round the press: from then on a ripple each frame it moved over water
	int32_t pressX = 0, pressY = 0;       // the press, in the editor's own pixels
	int32_t pointerX = 0, pointerY = 0;   // the pointer now
	int32_t rippledX = 0, rippledY = 0;   // the pointer at the drag's last look for water (at first: the press)
	int32_t dragRipples = 0;              // the ripples this drag made

	std::string made = "none";   // waterrippled: the last ripple, or ripples, the editor made

	// WHAT AvPx DRAWS, MEASURED (added 2026-12-04 for the AvP port: the four of Water Options were written and read again, and nothing was seen to change; the
	// state line now says how the drawn water itself goes, so a check sees the view change, not only the record):
	// - THE LAST DIP'S RING: where it is, and the game's own time it has been moved by since it was made (each frame's NormalFrameTime, added as the game's
	//   HandleRipples moves it: 65536 is a second), so how fast it spreads and fades comes out of the ring itself at any frame rate;
	int32_t const kRingStartRadius = 200;   // particle.cpp AddRippleAt: every ring starts this wide
	bool dipFollowed = false;
	int32_t dipX = 0, dipZ = 0;
	long long dipTime = 0;
	std::string dipLastSeen;   // the ring's pace the last frame it was seen ("; last seen after T ms, spreads S a second, fades F a second"), said once it's gone
	// - THE WAVES' CLOCK, read at least a second of the wall clock apart: the last such stretch, from which each surface's waves are worked out at its own pace
	//   as AvPx draws them (SwellPhase), in steps a second
	bool clockSampled = false, clockStretch = false;
	ULONGLONG sampleMs = 0, stretchMs = 0;
	int32_t sampleClock = 0, stretchFrom = 0, stretchTo = 0;

	// AVPX'S WATER FOLLOWS THE EDITS (the order, 2026-12-01, from the proof: a surface made by Create drew 0 tiles until a mode change). AvPx reads
	// a level's water surfaces and waterfalls when the level is loaded; the editor changes them in its own copy (Create, a drag, a picture, Ctrl+Z), and
	// loads the level again only at a mode change. So once a change of the open level is seen (another level, a swap, or any edit: its Changes()), its
	// AVPXDATA records are handed to AvPx to read again (AvPxData_ReadWaterAgain), only when the water's own (AVPXWATR, AVPXFALL) differ from the last
	// handed: an edit of anything else reads nothing (all the records were compared until 2026-12-14, so a change of a star read the water again).
	// Not when the level's block is damaged or doubled: the editor can't change the water then, so AvPx keeps what the load read
	LevelAsItWas seenLevel;   // the level as it stood when the look was last read from it (level_file.h); nothing kept: read again
	std::vector<char> handedWater;   // the water and waterfall records AvPx last read (empty: none yet, or a level with no water)
	// THE LEVEL'S OWN SUN FOLLOWS TOO (added 2026-12-06 for the AvP port; avpx_sun.h): when the level's AVPXSUNS records change, every record is handed
	// to AvPx's sun to read again (AvPxData_ReadSkyAgain), so a sun chosen in Environment Settings shows at once. Only then: an edit of the water, or
	// of anything else, leaves the sun as it is, its day running on
	std::vector<char> handedSun;   // the AVPXSUNS records the sun last read again from (empty: none yet, or a level with no sun of its own)
	// THE LEVEL'S SHIPS FOLLOW TOO (added 2026-12-14 for the AvP port): a ship added, turned, sized or taken out on Sky Map changes only its
	// AVPXSHIP record, and the game drew the ships the load read until the level was loaded again. So when those records change, they are
	// handed to AvPx to read again (AvPxData_ReadShipsAgain), the sky left running; a read again of the sun reads them too
	std::vector<char> handedShips;   // the AVPXSHIP records the ships were last read from (empty: none yet, or a level with no ship)

	// The open level's AVPXDATA records, every one in the file's order (records), its AVPXSUNS ones alone (sun), its AVPXSHIP ones alone
	// (ships) and its water's and waterfalls' alone (water); false when its block is damaged or doubled
	bool HeldRecords(OpenLevelFile *open, std::vector<char> *records, std::vector<char> *sun, std::vector<char> *ships, std::vector<char> *water)
	{
		host::AvpxBlock block;

		if (host::AvpxData_Read(open, &block) != host::AvpxDataResult::Done || block.damaged || block.containers > 1)
		{
			return false;
		}

		for (host::AvpxRecord const &record : block.records)
		{
			records->insert(records->end(), record.bytes.begin(), record.bytes.end());

			if (record.kind == SunSettings::kRecordName)
			{
				sun->insert(sun->end(), record.bytes.begin(), record.bytes.end());
			}

			if (record.kind == ShipRecord::kRecordName)
			{
				ships->insert(ships->end(), record.bytes.begin(), record.bytes.end());
			}

			if (record.kind == "AVPXWATR" || record.kind == "AVPXFALL")
			{
				water->insert(water->end(), record.bytes.begin(), record.bytes.end());
			}
		}

		return true;
	}

	void FollowTheEdits()
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || !open->Level())
		{
			seenLevel.Forget();
			return;
		}

		if (seenLevel.Still(open))
		{
			return;
		}

		seenLevel.Take(open);

		std::vector<char> records;
		std::vector<char> sun;
		std::vector<char> ships;
		std::vector<char> water;

		if (!HeldRecords(open, &records, &sun, &ships, &water))
		{
			return;
		}

		if (sun != handedSun && ReadSkyAgainKeepingTheClock(records))
		{
			handedSun = sun;
			handedShips = ships;
		}

		if (ships != handedShips && host::WaterLookGame_ReadShipsAgain(records))
		{
			handedShips = ships;
		}

		if (water != handedWater && host::WaterLookGame_ReadAgain(records))
		{
			handedWater = water;
		}
	}

	// The system's own drag box (on Windows, Control Panel's mouse settings), in the editor's own pixels as the pointer is: a press that moves no further
	// is a click. across: the box's width, else its height
	int32_t DragPixels(bool across)
	{
		int width = 0, height = 0;

		EditorWindow_DragRule(&width, &height);
		return host::TextScale_ToOwn((int32_t)(across ? width : height));
	}

	// WHERE A PRESS AT (x, y) MEETS THE WATER: the line from the camera the frame was drawn with (PickGame_Camera) through that pixel, met with each water
	// surface AvPx holds (what is drawn, as it draws it: WaterLookGame_Held), at its height; the nearest meeting inside a surface's box, its edges included.
	// False when no water is drawn now, the line meets none, or it meets one only nearly flat, behind the eye or past the farthest place (WaterGizmo_OnPlane)
	// spread, fade: that surface's own, in percent of stock's (added 2026-12-04 for the AvP port), so the ripple spreads and fades as the game's own there
	bool WaterAt(int32_t x, int32_t y, int32_t *worldX, int32_t *worldZ, int32_t *spread, int32_t *fade)
	{
		host::PickCamera camera;

		if (!drawn || viewWidth <= 0 || viewHeight <= 0 || !PickGame_Camera(viewWidth, viewHeight, &camera))
		{
			return false;
		}

		std::vector<host::WaterLookGameSurface> surfaces;
		int32_t falls = 0;
		double nearest = -1.0;

		host::WaterLookGame_Held(&surfaces, &falls);

		for (host::WaterLookGameSurface const &s : surfaces)
		{
			double at[3];

			if (!host::WaterGizmo_OnPlane(camera, (double)s.y, x, y, at) || !(at[0] >= (double)s.xMin && at[0] <= (double)s.xMax &&
				at[2] >= (double)s.zMin && at[2] <= (double)s.zMax))
			{
				continue;
			}

			double const dx = at[0] - camera.place[0], dy = at[1] - camera.place[1], dz = at[2] - camera.place[2];
			double const away = dx * dx + dy * dy + dz * dz;

			if (nearest < 0.0 || away < nearest)
			{
				nearest = away;
				*worldX = (int32_t)floor(at[0]);   // inside the surface's box, so between two of its own whole numbers
				*worldZ = (int32_t)floor(at[2]);
				*spread = s.rippleSpread;
				*fade = s.rippleFade;
			}
		}

		return nearest >= 0.0;
	}
}

void host::WaterLook_SetShown(bool on)
{
	shown = on;
}

bool host::WaterLook_Shown()
{
	return shown && host::AvPx_Shown();
}

void host::WaterLook_TakeTheAvPxLookOff()
{
	std::vector<char> const none;

	host::WaterLookGame_ReadAgain(none);
	host::WaterLookGame_ReadSkyAgain(none);
	host::WaterLookGame_ReadShipsAgain(none);
	handedWater.clear();
	handedSun.clear();
	handedShips.clear();
	seenLevel.Forget();
}

void host::WaterLook_Frame(bool waterScreen, int32_t width, int32_t height)
{
	// AvPx=0 (avpx_switch.h): none of AvPx's water is drawn or handed, and the level's AvPx data is never handed to the game again after the open took it off
	if (!host::AvPx_Shown())
	{
		drawn = false;
		viewWidth = width;
		viewHeight = height;
		LevelView_SetAvPxWater(false);
		WaterLookGame_Give(false, true);
		WaterLookGame_LookUnder(false);
		return;
	}

	drawn = shown && waterScreen;
	viewWidth = width;
	viewHeight = height;
	LevelView_SetAvPxWater(drawn);   // Object Placement, Track Editing and Strategy Data only: the hub and every other mode draw none of it (his words, 2026-12-01; Track Editing since OI #169)
	FollowTheEdits();                  // AvPx's water as the level now holds it, before it is drawn
	WaterLookGame_Give(shown, true);   // flat, always, in the editor (water_look.h)
	WaterLookGame_LookUnder(drawn);    // the look under the water only where the water is drawn (water_look.h; added 2026-12-08 for the AvP port)

	// A DRAG ACROSS THE WATER: one ripple this frame where the pointer is, when it moved since the last (the game's rule for something moving through water: one
	// ripple each frame it moved), and only while the pointer is over a drawn surface. A gizmo's drag never reaches here: its moves are its own (editor_main.cpp)
	if (held && dragging && (pointerX != rippledX || pointerY != rippledY))
	{
		int32_t worldX = 0, worldZ = 0, spread = 0, fade = 0;

		if (WaterAt(pointerX, pointerY, &worldX, &worldZ, &spread, &fade))
		{
			WaterLookGame_Ripple(worldX, worldZ, kRippleHeight, spread, fade);
			dragRipples++;
			made = "drag " + std::to_string((long long)dragRipples);
		}

		rippledX = pointerX;
		rippledY = pointerY;
	}

	WaterLookGame_MoveRipples();   // the game's own frame does it (HandleParticleSystem); the editor's runs none of the game's HUD, so it is done here

	// the time the rings have just been moved by, for the last dip's (waterdip); and the waves' clock, a stretch of at least a second at a time (waterswell)
	if (dipFollowed)
	{
		dipTime += WaterLookGame_FrameTime();
	}

	ULONGLONG const nowMs = GetTickCount64();
	int32_t const clock = WaterLookGame_WaveClock();

	if (!clockSampled)
	{
		clockSampled = true;
		sampleMs = nowMs;
		sampleClock = clock;
	}
	else if (nowMs - sampleMs >= 1000)
	{
		clockStretch = true;
		stretchMs = nowMs - sampleMs;
		stretchFrom = sampleClock;
		stretchTo = clock;
		sampleMs = nowMs;
		sampleClock = clock;
	}
}

void host::WaterLook_FollowNow()
{
	FollowTheEdits();
}

bool host::WaterLook_ReadTheSkyAgain()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	std::vector<char> records;
	std::vector<char> sun;
	std::vector<char> ships;
	std::vector<char> water;

	if (!open || !open->Level() || !HeldRecords(open, &records, &sun, &ships, &water) || !ReadSkyAgainKeepingTheClock(records))
	{
		return false;
	}

	handedSun = sun;
	handedShips = ships;

	if (water != handedWater && host::WaterLookGame_ReadAgain(records))
	{
		handedWater = water;
	}

	// what was read is this level as it is now, so the next frame's follow has nothing to do
	seenLevel.Take(open);
	return true;
}

void host::WaterLook_Press(int32_t x, int32_t y)
{
	int32_t worldX = 0, worldZ = 0, spread = 0, fade = 0;

	held = true;
	dragging = false;
	pressX = pointerX = rippledX = x;
	pressY = pointerY = rippledY = y;
	dragRipples = 0;

	// THE DIP: the game's own ripple, as when something lands in the water. Only watched: the press goes on as it always did (it picks, it starts a drag)
	if (WaterAt(x, y, &worldX, &worldZ, &spread, &fade))
	{
		WaterLookGame_Ripple(worldX, worldZ, kRippleHeight, spread, fade);
		made = "dip " + std::to_string((long long)worldX) + " " + std::to_string((long long)worldZ);
		dipFollowed = true;
		dipX = worldX;
		dipZ = worldZ;
		dipTime = 0;
		dipLastSeen.clear();
	}
}

void host::WaterLook_Pointer(int32_t x, int32_t y)
{
	if (!held)
	{
		return;
	}

	pointerX = x;
	pointerY = y;

	// Past Windows' drag box (its size on either side of the press): a drag
	if (!dragging && (abs(x - pressX) > DragPixels(true) || abs(y - pressY) > DragPixels(false)))
	{
		dragging = true;

		if (drawn)
		{
			made = "drag 0";   // the editor's last: this drag over the drawn water, its ripples counted as they are made (WaterLook_Frame)
		}
	}
}

void host::WaterLook_Release()
{
	held = false;
	dragging = false;
}

void host::WaterLook_StateLine()
{
	int32_t tiles = 0, sheets = 0;

	WaterLookGame_Drawn(&tiles, &sheets);
	StateLine_Add("waterlook", shown ? "shown" : "hidden");
	StateLine_Add("underwater", drawn ? "on" : "off");   // the look under the water allowed this frame, as WaterLook_Frame gave it (added 2026-12-08 for the AvP port)
	StateLine_Add("watertiles", "tiles " + std::to_string((long long)tiles) + " sheets " + std::to_string((long long)sheets));   // what AvPx drew, counted by its draws themselves

	// waterwire (added 2026-12-05 for the AvP port): the water's own squares AvPx drew again as lines (WaterLookGame_Wire, asked for while Water Options is
	// open), counted by its draws themselves: "surface N" (AvPx's own number, as watergame lists them) or "all", then "tiles T draws D squares S"; "off"
	// when none is asked for
	int32_t const wire = WaterLookGame_WireAsked();
	int32_t wireTiles = 0, wireDraws = 0, wireSquares = 0;

	WaterLookGame_WireDrawn(&wireTiles, &wireDraws, &wireSquares);
	StateLine_Add("waterwire", wire == kWaterWireNone ? std::string("off") :
		(wire == kWaterWireEvery ? std::string("all") : "surface " + std::to_string((long long)wire + 1)) + " tiles " + std::to_string((long long)wireTiles) +
		" draws " + std::to_string((long long)wireDraws) + " squares " + std::to_string((long long)wireSquares));
	StateLine_Add("waterripples", "moving " + std::to_string((long long)WaterLookGame_RipplesMoving()));
	StateLine_Add("waterrippled", made);

	// watergame: what AvPx holds, as the "water" field gives the level's ("<n> | x0 z0 x1 z1 y | ..."), then its waterfalls; watersame: "yes" when AvPx
	// holds the level's water surfaces, each with the same numbers in the same order, else "no" and the two counts (AvPx leaves out a surface its rules
	// refuse: no module under it, a picture the level hasn't got)
	std::vector<WaterLookGameSurface> held;
	int32_t falls = 0;

	WaterLookGame_Held(&held, &falls);

	std::string game = std::to_string((long long)held.size());

	for (WaterLookGameSurface const &s : held)
	{
		game += " | " + std::to_string((long long)s.xMin) + " " + std::to_string((long long)s.zMin) + " " + std::to_string((long long)s.xMax) + " " +
			std::to_string((long long)s.zMax) + " " + std::to_string((long long)s.y);
	}

	StateLine_Add("watergame", game + "; falls " + std::to_string((long long)falls));

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::WaterRead read;
	bool same = false;

	if (open && host::WaterSurfaces_Read(open, &read) == host::WaterResult::Done && read.surfaces.size() == held.size())
	{
		same = true;

		for (size_t i = 0; i < held.size() && same; i++)
		{
			host::WaterSurface const &a = read.surfaces[i];
			WaterLookGameSurface const &b = held[i];

			same = a.xMin == b.xMin && a.zMin == b.zMin && a.xMax == b.xMax && a.zMax == b.zMax && a.y == b.y;
		}
	}

	StateLine_Add("watersame", same ? std::string("yes") : "no (the level " + std::to_string((long long)read.surfaces.size()) + ", AvPx " +
		std::to_string((long long)held.size()) + ")");

	// WHAT AvPx DRAWS, MEASURED (added 2026-12-04 for the AvP port). waterheld: each surface AvPx holds, in its order, as it draws it ("<n> | square S tiles X
	// by Z swell W spread P fade F | ...": its squares, its tiles on the card, its waves' and its rings' pace in percent of stock's)
	std::string drawnAs = std::to_string((long long)held.size());

	for (WaterLookGameSurface const &s : held)
	{
		drawnAs += " | square " + std::to_string((long long)s.square) + " tiles " + std::to_string((long long)s.tilesX) + " by " + std::to_string((long long)s.tilesZ) +
			" swell " + std::to_string((long long)s.swellSpeed) + " spread " + std::to_string((long long)s.rippleSpread) + " fade " + std::to_string((long long)s.rippleFade);
	}

	StateLine_Add("waterheld", drawnAs);

	// watersix (added 2026-12-05 for the AvP port): AVPXWATR layout 6 as AvPx holds it for each surface, in its order, so a scenario sees what the game itself
	// read of what the editor wrote: "<n> | wind T S Z colour P B C tint R G B at A view V | ..." (its wind toward T at strength S, its sea's size Z; 1 or 0
	// for its picture, what is behind it and the tint; the tint and its amount in percent; the view distance in millimetres)
	std::string six = std::to_string((long long)held.size());

	for (WaterLookGameSurface const &s : held)
	{
		six += " | wind " + std::to_string((long long)s.windDirection) + " " + std::to_string((long long)s.windStrength) + " " + std::to_string((long long)s.windSize) +
			" colour " + (s.colourFromPicture ? "1" : "0") + " " + (s.colourFromBehind ? "1" : "0") + " " + (s.colourFromTint ? "1" : "0") + " tint " +
			std::to_string((long long)s.tintRed) + " " + std::to_string((long long)s.tintGreen) + " " + std::to_string((long long)s.tintBlue) + " at " +
			std::to_string((long long)s.tintAmount) + " view " + std::to_string((long long)s.viewDistance);
	}

	StateLine_Add("watersix", six);

	// waterswell: the waves' clock over the last stretch of at least a second ("clock C a second", 2048 as the game moves it), then each surface's waves over
	// that same stretch, at its own pace as AvPx draws them ("| 1: S a second | ..."); "not yet" before the first stretch
	std::string swell = "not yet";

	if (clockStretch && stretchMs > 0)
	{
		swell = "clock " + std::to_string(((long long)stretchTo - stretchFrom) * 1000 / (long long)stretchMs) + " a second";

		for (size_t i = 0; i < held.size(); i++)
		{
			long long const steps = WaterLookGame_SwellPhase(stretchTo, held[i].swellSpeed) - WaterLookGame_SwellPhase(stretchFrom, held[i].swellSpeed);

			swell += " | " + std::to_string((long long)i + 1) + ": " + std::to_string(steps * 1000 / (long long)stretchMs) + " a second";
		}
	}

	StateLine_Add("waterswell", swell);

	// waterdip: the last dip's ring, by the game's own time it has been moved by ("after T ms: radius R height H, spreads S a second, fades F a second"), "gone
	// after T ms" once it has faded (or its place in the pool was taken), with its pace the last frame it was seen (a stock ring lives 2 s: a check that
	// comes later still reads it), "none" before the first dip
	std::string dip = "none";

	if (dipFollowed)
	{
		int32_t radius = 0, height = 0;
		long long const ms = dipTime * 1000 / 65536;

		if (!WaterLookGame_RingAt(dipX, dipZ, &radius, &height))
		{
			dip = "gone after " + std::to_string(ms) + " ms" + dipLastSeen;
		}
		else
		{
			dip = "after " + std::to_string(ms) + " ms: radius " + std::to_string((long long)radius) + " height " + std::to_string((long long)height);

			if (dipTime > 0)
			{
				std::string const pace = ", spreads " + std::to_string(((long long)radius - kRingStartRadius) * 65536 / dipTime) + " a second, fades " +
					std::to_string(((long long)kRippleHeight - height) * 65536 / dipTime) + " a second";

				dip += pace;
				dipLastSeen = "; last seen after " + std::to_string(ms) + " ms" + pace;
			}
		}
	}

	StateLine_Add("waterdip", dip);
}
