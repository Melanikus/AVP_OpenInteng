// sky_clock_window.h: "AvPx Sky Map", the sky's clock in the editing modes. Written 2026-12-14 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// Asked for that day: "On the other modes I want 'AvPx Sky Map' entry, it just opens a modal with 'play' button and 'speed' (how many seconds per real second)
// and reset (to the actual start time saved in the Sky Map, other modes play the sim but don't change/set it's start time, reloading the map would return you to
// zero)". The window has a Play / Stop button, a Speed box (sim seconds a real second, typed: whole numbers, 1 to 360,000,000) and a Reset button (the clock
// back at the level's saved start, held), and Close. It moves the game's own system clock, the one Sky Map and the game's sky read (star_proof_view.h, THE
// SIM OUTSIDE SKY MAP); it never writes the level's start (only Sky Map's Sky > Start the level's clock here does). The view stays live while it is open.

#pragma once

namespace host
{
	// Open the window; says on the status line when the level has no star system the game reads (there is no clock to play then)
	void SkyClockWindow_Open();

	// Once a frame: while the window is open its top line keeps the hour (he watches it move)
	void SkyClockWindow_Frame();
}
