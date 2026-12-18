// water_look.h: THE LEVEL EDITOR'S WATER, AS IT LOOKS AND AS IT MOVES (the owner, 2026-12-01, through Bishop: "how hard is it to toggle water visibility in object
// mode? We don't want deformable water, just animated smoothly, same for waterfall"; "make it so the water is not deformable by map, but double clicking anywhere in
// the water surface in inteng makes a dip/starts ripples like a marine had jumped into the water"; "And if you drag it should deform too"; "Anywhere in the volume,
// when it's selected, right, not all the time"). Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// - ON OBJECT PLACEMENT, TRACK EDITING AND STRATEGY DATA ONLY, AND SHOWN OR HIDDEN THERE: AvPx's water surfaces and waterfalls (their sheets, spray and foot ripples) are
//   drawn only on Object Placement's screen, on Track Editing's (added 2026-12-17, OI #169; his words there, as relayed that day: "Water doesn't show, seems to be its own rendering mode", while he edited tracked
//   objects; his pick: "Track Editing only") and on Strategy Data's, never on the hub or in any other mode (his words, 2026-12-01: "water only draws in
//   object mode right? =)", then "Water should also be visible in strategy mode"), and there only while they're shown. Shown starts true each time the editor starts, and nothing saves it. Frost's Water Options (AvPx) window ticks and unticks it
//   (WaterLook_SetShown).
// - THE LOOK UNDER THE WATER GOES WITH IT (added 2026-12-08 for the AvP port, asked: it showed on the hub, and is to show only "in Object Placement mode, or
//   in Strategy mode with water turned on", "follow the water"): AvPx's look when the eye is under a water's surface (avpx's underwater_view.h, the tint and
//   the wobble) is allowed on a frame only when the water itself is drawn on it. So never on the hub or in any other mode, and not with the water hidden.
// - FLAT, ALWAYS, IN THE EDITOR: a water surface's corners stay at its height; neither the waves nor anything in the level ripple it, and its picture still moves
//   with the waves as it does in the game (AvPx's R_SetEditorWater and water.vsh).
// - THE DIP AND THE RIPPLES, FROM ANY CLICK ON THE WATER (the owner, 2026-12-01: "let's make the water effect work without it water being selected (but only if
//   visible, visibility in water options) any click that falls within water plane deforms it"): a left press in the 3D view whose line meets a drawn water
//   surface, inside its box, starts a dip there (the nearest surface along the line): the game's own ripple when something lands in water (AddRipple, 100).
//   Since 2026-12-04 (for the AvP port) a ripple spreads and fades at its surface's own percents (AVPXWATR version 2's), as the game's own on that
//   surface does (AddRippleAt; 100 percent when the surface sets none).
//   Holding the button and moving (past Windows' drag box) makes one ripple a frame where the pointer is over the water, while it moves: the game's own rule
//   for something moving through water (CheckForObjectsInWater: one ripple of 100 each frame it moved). No selection is needed, and nothing is taken: the press
//   goes on exactly as it always did (it picks, a handle starts its drag), and a gizmo's drag makes no ripples along its way (its moves are its own). Where the
//   water isn't drawn (hidden, or another screen), no dip and no ripple. No dip from a press on a panel, a menu, a dialog, the picture grid, Strategy Data's
//   Edit view or the split screen's views (editor_main.cpp: they aren't the 3D view, or not its camera).
// - THE GAME'S RIPPLES MOVE ON each frame (HandleRipples: wider and lower until they are gone, about two seconds), as the game's own frame does.
// - AVPX'S WATER FOLLOWS THE EDITS: AvPx reads a level's water surfaces and waterfalls when it loads it; after each edit of the open level (Create, a
//   drag, a picture, Ctrl+Z, anything) its AVPXDATA records are handed to AvPx to read again when they changed (AvPxData_ReadWaterAgain), so what is
//   drawn is the level as it is now, with no mode change (Bishop's order, 2026-12-01, from Frost's proof: a surface made by Create drew 0 tiles).
//
// The pointer is in the editor's own pixels from the view's top left (text_scale.h ToOwn), as the pick takes it.

#pragma once

#include <stdint.h>

namespace host
{
	void WaterLook_SetShown(bool shown);   // every AvPx water surface and waterfall shown (true) or hidden (false) where it is drawn (Frost's Water Options window)
	bool WaterLook_Shown();                // what the window shows ticked; false with AvPx=0 (avpx_switch.h)
	// THE AVPX SWITCH'S PLAIN LOOK (added 2026-12-18, avpx_switch.h): with AvPx=0, after every open of a level (LevelView_SetAfterOpen), the game is handed the
	// level's AVPXDATA as none: no water surface, no waterfall, no sun or star system of the level's own and no ship, as Steam's AvP, which never reads the
	// block. The level's file keeps every record; only what the game draws changes. With AvPx=0 the edits are never handed after it (WaterLook_Frame)
	void WaterLook_TakeTheAvPxLookOff();

	// Each frame, BEFORE the level view draws (editor_main.cpp, before LevelView_Draw): the look given to AvPx (shown or hidden, and flat), a drag's ripple for this
	// frame, and the game's ripples moved on. waterScreen: the screen is one the water is drawn on (Object Placement's, Track Editing's or Strategy Data's): the level view is told
	// whether to draw it this frame (LevelView_SetAvPxWater: on such a screen and shown), and AvPx's look under the water is allowed or not with it (added
	// 2026-12-08 for the AvP port). width, height: the 3D view's size, the pixels a press is in
	void WaterLook_Frame(bool waterScreen, int32_t width, int32_t height);

	// AvPx's water read again NOW from the open level, when its records changed, as each frame does before drawing: for Water Options' Apply, so the window
	// says at once what AvPx draws (added 2026-12-04 for the AvP port)
	void WaterLook_FollowNow();

	// THE SKY READ AGAIN FOR A SCREEN CHANGE (added 2026-12-12 for the AvP port; editor_screen_keys.cpp ShowTheWorkingBytes): when the edits since the game's view
	// was loaded changed only the level's sky, its AVPXSUNS and AVPXSYST, the view is not loaded again; instead every AVPXDATA record the editor holds is
	// handed to AvPx's AvPxData_ReadSkyAgain, which takes the level's sun and star system off and puts them on again from those records as the load does,
	// a black hole folded in first. The water is handed too when its records differ from the last handed, as each frame does. False, with nothing read,
	// when no level is open or its block is damaged or doubled: the caller then loads the view whole
	bool WaterLook_ReadTheSkyAgain();

	// The left button in the 3D view, ONLY WATCHED (nothing is taken: the editor goes on with each as before). WaterLook_Press: a press in the view (editor_main.cpp
	// calls it first, where the press is the view's): its dip, and the button held. WaterLook_Pointer: a move not taken by a gizmo's drag. WaterLook_Release: the
	// button up (WM_LBUTTONUP, or a move with it up: let go outside the window)
	void WaterLook_Press(int32_t x, int32_t y);
	void WaterLook_Pointer(int32_t x, int32_t y);
	void WaterLook_Release();

	// The harness's fields: waterlook (shown or hidden), watertiles ("tiles <n> sheets <n>": the water tiles and waterfall sheets AvPx drew this frame),
	// waterripples ("moving <n>": the game's ripples still moving), waterrippled (the last the editor made: none, "dip <x> <z>", or "drag <n>"),
	// watergame (what AvPx holds: "<n> | x0 z0 x1 z1 y | ...; falls <n>"), watersame ("yes" when AvPx holds the level's water surfaces as they are).
	// Added 2026-12-04 for the AvP port, what AvPx draws, measured: waterheld (each surface as AvPx draws it: "<n> | square S tiles X by Z swell W spread P
	// fade F | ..."), waterswell (the waves' clock and each surface's waves, in steps a second over the last stretch of at least a second: "clock C a second |
	// 1: S a second | ..."), waterdip (the last dip's ring by the game's own time: "after T ms: radius R height H, spreads S a second, fades F a second",
	// "gone after T ms", or "none"). Added 2026-12-05 for the AvP port: waterwire (the water's own squares AvPx drew again as lines while Water Options is
	// open: "surface N tiles T draws D squares S" or "all tiles ...", N being AvPx's own number; "off" when none is asked for). Added 2026-12-08 for the AvP
	// port: underwater (on or off: whether AvPx's look under the water was allowed this frame, which it is exactly when the water is drawn; allowed, it shows
	// only while the eye is under a water's surface, as in the game)
	void WaterLook_StateLine();
}
