// ground_proof_view.h (written 2026-12-08 for the AvP port): Sky Map's view from the ground, a mini screen in the mode (asked for on
// 2026-12-08). Its camera stands on a flat ground with an artificial
// horizon round it, under the game's own sky: the level's sun and its star system's bodies where the game's clock puts them, lit as AvPx
// lights a level (the game's own sky passes draw them). The full-screen view it began as (the hub's Mode > From the ground (proof)) is gone
// with Sky Map's one mode.

#pragma once

#include <string>
#include <vector>

struct FlyCamera;

namespace host
{
	// SKY MAP'S GROUND INSET (asked for on 2026-12-08: "a mini screen in the mode"): the same view from the ground, live, in a
	// box over the bottom right corner of Sky Map's 3D view, over whichever main view Sky Map shows (its orbits, or the level). Its own camera stands on its
	// own flat ground, eye high, under the horizon ring and its compass, and always looks at the body it is aimed at as that moves across the sky: it opens
	// on the sun (the widest star above the horizon), F6 aims it at the next body above the horizon, Shift+F6 hides or shows it. The inset is the frame's
	// last drawing (LevelView_Inset), so the game's own sky pass, the dome and the bodies, are drawn in it; the main view is drawn before it, so over the level
	// the level is drawn unlit while the inset is up (its words say so; Shift+F6 to see the level lit). Its lines and triangles are its own (slot 1), and the
	// level is hidden in its drawing alone (LevelView_InsetHidesTheLevel).

	// Each frame, after the plot's preview has set its inset (or not) and before LevelView_Draw: onSkyMap, the screen is Sky Map; the window's size in pixels
	void GroundInset_Frame(bool onSkyMap, int windowWidth, int windowHeight);

	// On Sky Map with the inset up: the frame is lit per pixel for it (view_toggles_game.cpp)
	bool GroundInset_Shown();

	// F6 and Shift+F6 on Sky Map; each gives back the status line's words
	char const *GroundInset_AimNext();
	char const *GroundInset_Toggle();

	// SKY MAP'S SELECTED BODY (the ask of 2026-12-08: "I want to be able to select the planets") is the body the inset looks at: one choice, whether a click
	// on the orbits (star_proof_view.h StarProof_ClickBody) or F6 made it. Its number in the system, -1 before the inset has opened on one
	int GroundInset_Aimed();

	// How many times an aim was ASKED for (F6, a click, a change that selects a body), counted from the editor's start; the inset's own opening aim isn't
	// counted. Sky Map's orbit camera follows a selection only when this moves (added 2026-12-14: its start view stays on the middle)
	unsigned GroundInset_AimsAsked();

	// A click chose this body (its number in the system): the inset is shown, aimed at it and follows it. Gives back the status line's words: its name, and
	// whether the ground view can see it (above the horizon), looks down toward it (below), or can't look at it at all (the game's sky leaves out the body
	// the map stands on, and any the eye would be inside)
	std::string GroundInset_AimAt(int body);

	// THE GROUND VIEW AIMED AT A SHIP (added 2026-12-14): a ship of the level (its place among them, sky_ships_view.h), looked at where the
	// game's sky draws it (SunLight_SkyShipNow) and followed, as a body is; what the status line says. Aiming at a body, F6 onto a body, Esc
	// and a new home let go of it. GroundInset_AimedShip: the ship aimed at, -1 for none
	std::string GroundInset_AimAtShip(int ship);
	int GroundInset_AimedShip();

	// Whether a click (x, y, in window pixels) is on the inset's box while it is shown: a click there is the inset's, not the main view's
	bool GroundInset_Holds(int x, int y);

	// A CLICK ON A BODY IN THE INSET (added 2026-12-08): selects it as a click on the orbits does (the inset then follows it, the orbits box
	// it). Each body above the horizon is put on the inset as its camera draws it: the inset's own eye, turn and look (the axes measured at the top of
	// ground_proof_view.cpp), the game's way to the body (StarSystem::InTheSky way), and the projection the game draws the box with (its down scale, the
	// game's own, which the box keeps; its across scale that over the box's width to height: avpx d3d_render.cpp, the main view's box). The click takes
	// the nearest whose middle is no farther than its width on the screen plus kInsetClickSlack pixels. Empty sky, the ground (a body under the horizon
	// is behind it), or a click off the box keep the selection. x, y in window pixels; the view's size, for the frame's camera (PickGame_Camera). Gives
	// back the status line's words
	std::string GroundInset_Click(int x, int y, int viewWidth, int viewHeight);

	// The harness's field insetmarks: each body above the horizon where the inset draws it, "<number> <x> <y> <half>" in window pixels, joined by "; "
	// ("" while the inset isn't shown)
	void GroundInset_MarksStateLine(int viewWidth, int viewHeight);

	// A new home (star_home.h): the inset aimed again as it opens, at the sun (the widest star above the horizon), else the first body above it, from
	// there; so the selection is that body too (the old one may be the new home, which the game's sky leaves out)
	void GroundInset_AimAgain();

	// The words for the status line about the ground view after a new home was set (added 2026-12-20): made a few frames after GroundInset_AimAgain, once the new
	// home has been drawn, true to what the small screen then shows. True with the words once; false while they are not made yet or were taken
	bool GroundInset_TakeLookFromHomeWords(std::string *words);

	// Asks for those words: only a PLANET or moon made the home (a ship home says its own: the ground view looks from the ship, with no ground)
	void GroundInset_AskLookFromHomeWords();

	// The aim put back as it was (a number GroundInset_Aimed gave, -1 too), not counted as one asked for and saying nothing: a double click's first
	// click turned the ground view, and a double click leaves it as it was (star_proof_view.h StarProof_ClickBody; added 2026-12-14)
	void GroundInset_AimBack(int body);

	// Its words over its box (the body aimed at, its bearing and height, the hour, the keys, the unlit level), and where the first goes: x, y in window pixels
	std::vector<std::string> GroundInset_Lines(int *x, int *y);

	// The harness's field: groundinset ("off", "hidden", "on, box x y w h, aimed <name> <bearing> <height>, hour <h>", or while it looks free
	// "on, box x y w h, free <bearing> <height> <compass point>, hour <h>")
	void GroundInset_StateLine();

	// LOOKING FREE (asked 2026-12-14: "I want ESC to unselect any target we're viewing and allow me to use the mouse crossair to move the viewport in
	// the directions I want (it's important because of the RIF's alignment to the world so I want to be able to see the sky N/S/E/W using the mouse").
	// Esc (GroundInset_LookFree) lets go of the body the inset looks at: it stays looking where it looked, aimed at nothing. A left drag in its box
	// (press, pointer, release) turns it the way the mouse goes: right looks further east round the compass, up looks higher; a drag across the whole
	// box turns it about as far as the box shows. Its words say the bearing, the height and the compass point. A click on a body, F6 or a new home
	// aims it again as before.

	// Esc on Sky Map with the inset shown: looks free; gives back the status line's words, or nullptr when the inset isn't shown (Esc isn't its)
	char const *GroundInset_LookFree();

	// Whether it looks free (no body aimed at)
	bool GroundInset_LookingFree();

	// THE GROUND ON OR OFF (asked 2026-12-14, of a ship as the home: "when on ship we show the compass ribbon but no ground so you can look down (as ships
	// may have glass windows on the bottom/every side)"). On (the start): the flat ground square under the eye, as a person on a planet stands. Off: no
	// ground, so the view can look down at the sky under it; the horizon ring, its ticks and the four letters stay. Whoever makes a ship the home calls it
	// with false, and with true once the home is a planet or a moon again. Its state: the harness's field insetground ("on" or "off")
	void GroundInset_SetGround(bool on);
	bool GroundInset_GroundOn();

	// A left press at x, y (window pixels): true when it is in the inset's box, and a drag from it turns the view
	bool GroundInset_LookPress(int x, int y);

	// Whether a press in the box is held (the left button down since)
	bool GroundInset_LookHeld();

	// The pointer at x, y while the press is held: once it has gone kLookDragStart pixels from the press, the view looks free and turns with it.
	// The view's size, for the frame's camera (PickGame_Camera: how many degrees a pixel is). Gives back the status line's words, "" before it turns
	std::string GroundInset_LookPointer(int x, int y, int viewWidth, int viewHeight);

	// The left button up (or seen up): the press is let go
	void GroundInset_LookRelease();
}
