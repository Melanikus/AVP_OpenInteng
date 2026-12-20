// See water_look_game.h. Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "3dc.h"
#include "inline.h"
#include "module.h"
#include "gamedef.h"
#include "dynblock.h"
#include "particle.h"       // RIPPLE: the game's ripple, as its pool holds it
#include "../../../avpx/avpx/game/levels/avpx_data.h"  // AvPx's water tables and AvPxData_ReadWaterAgain (by its folder: openinteng/engine/level has an avpx_data.h of its own, the editor's)
#include "../../../avpx/avpx/game/weather-water/avpx_water_card.h"   // SwellPhase: a surface's waves at its own pace, AvPx's own sum (added 2026-12-04 for the AvP port)

#include <limits.h>

#include "underwater_view.h"   // Underwater_Set: the look under AvPx's water allowed or not (added 2026-12-08 for the AvP port)
#include "water_look_game.h"

// The game's own, declared as its files declare them for themselves (d3d_render.cpp declares the pool the same way): no header has them
extern RIPPLE RippleStorage[];
extern int const RippleStorageSize;   // particle.cpp's MAX_NO_OF_RIPPLES
extern void HandleRipples(void);
extern void AddRippleAt(int x, int z, int amplitude, int spreadPercent, int fadePercent);   // particle.h, AvPx's ring on its own surfaces (2026-12-04)
extern void R_SetEditorWater(bool shown, bool flat);       // avpx renderer.h (d3d_render.cpp)
extern void R_EditorWaterDrawn(int *tiles, int *sheets);   // avpx renderer.h (d3d_render.cpp)
extern void R_SetEditorWaterWire(int surface);             // avpx renderer.h (d3d_render.cpp; added 2026-12-05 for the AvP port)
extern void R_EditorWaterWireDrawn(int *tiles, int *draws, int *squares);
extern int CloakingPhase;     // win95/io.cpp: the waves' clock, moved each frame by the frame's length (FrameCounterHandler)
extern int NormalFrameTime;   // win95/io.cpp: the last frame's length, 65536 a second

void host::WaterLookGame_Give(bool shown, bool flat)
{
	R_SetEditorWater(shown, flat);
}

void host::WaterLookGame_LookUnder(bool allowed)
{
	Underwater_Set(allowed);
}

void host::WaterLookGame_MoveRipples()
{
	HandleRipples();
}

void host::WaterLookGame_Ripple(int32_t x, int32_t z, int32_t amplitude, int32_t spreadPercent, int32_t fadePercent)
{
	AddRippleAt((int)x, (int)z, (int)amplitude, (int)spreadPercent, (int)fadePercent);
}

int32_t host::WaterLookGame_RipplesMoving()
{
	int32_t moving = 0;

	for (int i = 0; i < RippleStorageSize; i++)
	{
		moving += RippleStorage[i].Active ? 1 : 0;
	}

	// and AvPx's surfaces' rings, in their own pool since 2026-12-04 (particle.h AvPxRingStorage): every one there is in use
	return moving + (int32_t)AvPxRingsInUse;
}

void host::WaterLookGame_Drawn(int32_t *tiles, int32_t *sheets)
{
	int t = 0, s = 0;

	R_EditorWaterDrawn(&t, &s);
	*tiles = (int32_t)t;
	*sheets = (int32_t)s;
}

namespace
{
	int32_t wireAsked = host::kWaterWireNone;   // what WaterLookGame_Wire last asked AvPx for (added 2026-12-05 for the AvP port)
}

void host::WaterLookGame_Wire(int32_t surface)
{
	wireAsked = surface >= kWaterWireEvery ? surface : kWaterWireNone;
	R_SetEditorWaterWire((int)wireAsked);
}

int32_t host::WaterLookGame_WireAsked()
{
	return wireAsked;
}

void host::WaterLookGame_WireDrawn(int32_t *tiles, int32_t *draws, int32_t *squares)
{
	int t = 0, d = 0, s = 0;

	R_EditorWaterWireDrawn(&t, &d, &s);
	*tiles = (int32_t)t;
	*draws = (int32_t)d;
	*squares = (int32_t)s;
}

bool host::WaterLookGame_ReadAgain(std::vector<char> const &records)
{
	if (records.size() > (size_t)INT_MAX)
	{
		return false;
	}

	AvPxData_ReadWaterAgain(records.empty() ? nullptr : records.data(), (int)records.size());
	return true;
}

bool host::WaterLookGame_ReadSkyAgain(std::vector<char> const &records)
{
	if (records.size() > (size_t)INT_MAX)
	{
		return false;
	}

	AvPxData_ReadSkyAgain(records.empty() ? nullptr : records.data(), (int)records.size());
	return true;
}

bool host::WaterLookGame_ReadShipsAgain(std::vector<char> const &records)
{
	if (records.size() > (size_t)INT_MAX)
	{
		return false;
	}

	AvPxData_ReadShipsAgain(records.empty() ? nullptr : records.data(), (int)records.size());
	return true;
}

void host::WaterLookGame_Held(std::vector<WaterLookGameSurface> *surfaces, int32_t *falls)
{
	surfaces->clear();

	for (int s = 0; s < AvPxWaterSurfaceCount && s < kAvPxWaterMostSurfaces; s++)
	{
		AvPxWaterSurface const &surface = AvPxWaterSurfaces[s];

		surfaces->push_back(WaterLookGameSurface{ surface.xMin, surface.zMin, surface.xMax, surface.zMax, surface.y, surface.rippleSpread, surface.rippleFade,
			surface.square, surface.tilesX, surface.tilesZ, surface.swellSpeed,
			// and layout 6's, as AvPx holds them (added 2026-12-05 for the AvP port)
			surface.windDirection, surface.windStrength, surface.windSize, surface.colourFromPicture, surface.colourFromBehind, surface.colourFromTint,
			surface.tintRed, surface.tintGreen, surface.tintBlue, surface.tintAmount, surface.viewDistance });
	}

	*falls = AvPxFallCount;
}

void host::WaterLookGame_KeepPicture(std::string const &name, int32_t texture)
{
	AvPxData_KeepLevelPicture(name.c_str(), (int)texture);
}

int32_t host::WaterLookGame_WaveClock()
{
	return (int32_t)CloakingPhase;
}

int32_t host::WaterLookGame_FrameTime()
{
	return (int32_t)NormalFrameTime;
}

long long host::WaterLookGame_SwellPhase(int32_t clock, int32_t percent)
{
	return AvPxWaterCard::SwellPhase((int)clock, (int)percent);
}

bool host::WaterLookGame_RingAt(int32_t x, int32_t z, int32_t *radius, int32_t *height)
{
	bool found = false;

	// the stock pool's, then AvPx's surfaces' own (particle.h AvPxRingStorage, since 2026-12-04: the editor's dip is a ring on an AvPx surface)
	for (int pool = 0; pool < 2; pool++)
	{
		RIPPLE const *const rings = pool == 0 ? RippleStorage : AvPxRingStorage;
		int const count = pool == 0 ? RippleStorageSize : AvPxRingsInUse;

		for (int i = 0; i < count; i++)
		{
			RIPPLE const &ring = rings[i];

			// the newest: a ring's radius only grows, so the one with the smallest radius at that place was made last
			if (ring.Active && ring.X == x && ring.Z == z && (!found || ring.Radius < *radius))
			{
				*radius = (int32_t)ring.Radius;
				*height = (int32_t)ring.Amplitude;
				found = true;
			}
		}
	}

	return found;
}
