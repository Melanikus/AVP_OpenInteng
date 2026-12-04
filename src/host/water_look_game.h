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
	// in percent of stock's, as AvPx holds them (100 by default, 25 to 400: AVPXWATR version 2's; added 2026-12-04 for the AvP port)
	struct WaterLookGameSurface
	{
		int32_t xMin, zMin, xMax, zMax, y;
		int32_t rippleSpread, rippleFade;
	};

	void WaterLookGame_Give(bool shown, bool flat);                        // AvPx's R_SetEditorWater (renderer.h): the editor's water shown or hidden, and flat
	void WaterLookGame_MoveRipples();                                      // the game's HandleRipples (particle.cpp): every ripple a frame wider and lower
	// the game's AddRippleAt (particle.cpp): one ripple at the world's x, z, spreading and fading at its surface's percents, as the game's own on that surface
	// (changed 2026-12-04 for the AvP port, from AddRipple's stock ring)
	void WaterLookGame_Ripple(int32_t x, int32_t z, int32_t amplitude, int32_t spreadPercent, int32_t fadePercent);
	int32_t WaterLookGame_RipplesMoving();                                 // how many of the game's ripples are still moving (its pool, RippleStorage)
	void WaterLookGame_Drawn(int32_t *tiles, int32_t *sheets);             // AvPx's R_EditorWaterDrawn: the water tiles and waterfall sheets it drew this frame
	// AvPx's AvPxData_ReadWaterAgain: its water surfaces and waterfalls made again from these AVPXDATA records (whole chunks, in the file's order);
	// false, and nothing done, when there are more bytes than AvPx's reader takes (an int)
	bool WaterLookGame_ReadAgain(std::vector<char> const &records);
	void WaterLookGame_Held(std::vector<WaterLookGameSurface> *surfaces, int32_t *falls);   // what AvPx holds now: its surfaces, in its order, and its waterfalls
	// AvPx's AvPxData_KeepLevelPicture: a picture the editor has just added to the level's list (its name as the list names it, the texture it was loaded as),
	// known to AvPx's water from now on, so a water or a fall that takes it is drawn at once
	void WaterLookGame_KeepPicture(std::string const &name, int32_t texture);
}
