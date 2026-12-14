// water_look_game.h: what water_look.cpp asks of AvPx itself (its renderer's editor switch and the game's own pool of ripples), on their own so water_look.cpp
// needs none of the game's headers. Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code".

#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace host
{
	// A water surface as AvPx holds it (its tables, avpx_data.h): its box in the world's x and z, and its height; and how fast its rings spread and fade,
	// in percent of stock's, as AvPx holds them (100 by default, 25 to 400: AVPXWATR version 2's; added 2026-12-04 for the AvP port). Added the same day: the
	// squares it is drawn in (its quad size, or bigger where the level's water together needed fewer tiles), its tiles across and along on the card, and how
	// fast its waves run, in percent of stock's, as AvPx draws them
	// Added 2026-12-05 for the AvP port, AVPXWATR layout 6 as AvPx holds it: its own wind (toward, strength, its sea's size; strength 0 is the game's own
	// wind), what its colour is made of (its picture, what is behind it, the tint), the tint and its amount, and how far one sees under it
	struct WaterLookGameSurface
	{
		int32_t xMin, zMin, xMax, zMax, y;
		int32_t rippleSpread, rippleFade;
		int32_t square, tilesX, tilesZ, swellSpeed;
		int32_t windDirection, windStrength, windSize;
		bool colourFromPicture, colourFromBehind, colourFromTint;
		int32_t tintRed, tintGreen, tintBlue, tintAmount, viewDistance;
	};

	void WaterLookGame_Give(bool shown, bool flat);                        // AvPx's R_SetEditorWater (renderer.h): the editor's water shown or hidden, and flat
	// AvPx's Underwater_Set (underwater_view.h; added 2026-12-08 for the AvP port): its look when the eye is under a water's surface allowed (true) or not.
	// It is the game console's UNDERWATER switch; the editor has no game console, so only water_look.cpp sets it, every frame, true only where the water is drawn
	void WaterLookGame_LookUnder(bool allowed);
	void WaterLookGame_MoveRipples();                                      // the game's HandleRipples (particle.cpp): every ripple a frame wider and lower
	// the game's AddRippleAt (particle.cpp): one ripple at the world's x, z, spreading and fading at its surface's percents, as the game's own on that surface
	// (changed 2026-12-04 for the AvP port, from AddRipple's stock ring)
	void WaterLookGame_Ripple(int32_t x, int32_t z, int32_t amplitude, int32_t spreadPercent, int32_t fadePercent);
	int32_t WaterLookGame_RipplesMoving();                                 // how many of the game's ripples are still moving (its pool, RippleStorage)
	void WaterLookGame_Drawn(int32_t *tiles, int32_t *sheets);             // AvPx's R_EditorWaterDrawn: the water tiles and waterfall sheets it drew this frame

	// THE WATER'S WIRE (AvPx's R_SetEditorWaterWire, renderer.h; added 2026-12-05 for the AvP port): a surface's own squares drawn again by AvPx as lines over
	// it, moving with its corners; while one is asked for, AvPx's flat look is off, so the waves move them too. surface: AvPx's own index of it (its order,
	// as WaterLookGame_Held gives them), kWaterWireEvery for every surface, kWaterWireNone for none (renderer.h's kEditorWaterWireNone and Every, the same
	// numbers). WaterLookGame_WireAsked: what was last asked. WaterLookGame_WireDrawn: what AvPx's draws counted this frame: the tiles, the draws (a tile, or
	// its quarters) and the squares drawn as lines (a tile always draws 127 x 127, those past the surface's far edge folded flat onto it)
	int32_t const kWaterWireNone = -2;
	int32_t const kWaterWireEvery = -1;
	void WaterLookGame_Wire(int32_t surface);
	int32_t WaterLookGame_WireAsked();
	void WaterLookGame_WireDrawn(int32_t *tiles, int32_t *draws, int32_t *squares);
	// AvPx's AvPxData_ReadWaterAgain: its water surfaces and waterfalls made again from these AVPXDATA records (whole chunks, in the file's order);
	// false, and nothing done, when there are more bytes than AvPx's reader takes (an int)
	bool WaterLookGame_ReadAgain(std::vector<char> const &records);
	// AvPx's AvPxData_ReadSkyAgain (added 2026-12-06 for the AvP port): the level's own sun taken off, and put on again from the AVPXSUNS record among
	// these AVPXDATA records (all of them, whole chunks, in the file's order), as the load puts it on; false, and nothing done, past an int's bytes
	bool WaterLookGame_ReadSkyAgain(std::vector<char> const &records);
	// AvPx's AvPxData_ReadShipsAgain (added 2026-12-14 for the AvP port): the level's ships read again from the AVPXSHIP records among these
	// AVPXDATA records (all of them, whole chunks, in the file's order), the sky left running; false, and nothing done, past an int's bytes
	bool WaterLookGame_ReadShipsAgain(std::vector<char> const &records);
	void WaterLookGame_Held(std::vector<WaterLookGameSurface> *surfaces, int32_t *falls);   // what AvPx holds now: its surfaces, in its order, and its waterfalls
	// AvPx's AvPxData_KeepLevelPicture: a picture the editor has just added to the level's list (its name as the list names it, the texture it was loaded as),
	// known to AvPx's water from now on, so a water or a fall that takes it is drawn at once
	void WaterLookGame_KeepPicture(std::string const &name, int32_t texture);

	// THE GAME'S CLOCKS, READ ONLY, for the state line's measures of what AvPx draws (added 2026-12-04 for the AvP port): its waves' clock (CloakingPhase,
	// 2048 steps a second as the game moves it), and the last frame's length (NormalFrameTime: 65536 is a second), the time the rings were last moved by
	int32_t WaterLookGame_WaveClock();
	int32_t WaterLookGame_FrameTime();
	// Where a surface's waves stand at that clock, at its own pace in percent of stock's (AvPx's own sum, avpx_water_card.h SwellPhase, as its draw takes it)
	long long WaterLookGame_SwellPhase(int32_t clock, int32_t percent);
	// The newest ring still moving at the world's x, z (the game's pool): its radius and height; false when none is
	bool WaterLookGame_RingAt(int32_t x, int32_t z, int32_t *radius, int32_t *height);
}
