// See water_look_game.h. Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "3dc.h"
#include "inline.h"
#include "module.h"
#include "gamedef.h"
#include "dynblock.h"
#include "particle.h"       // RIPPLE: the game's ripple, as its pool holds it
#include "avp/avpx_data.h"  // AvPx's water tables and AvPxData_ReadWaterAgain (by its folder: src/host has an avpx_data.h of its own, the editor's)

#include <limits.h>

#include "water_look_game.h"

// The game's own, declared as its files declare them for themselves (d3d_render.cpp declares the pool the same way): no header has them
extern RIPPLE RippleStorage[];
extern int const RippleStorageSize;   // particle.cpp's MAX_NO_OF_RIPPLES
extern void HandleRipples(void);
extern void AddRippleAt(int x, int z, int amplitude, int spreadPercent, int fadePercent);   // particle.h, AvPx's ring on its own surfaces (2026-12-04)
extern void R_SetEditorWater(bool shown, bool flat);       // avpx renderer.h (d3d_render.cpp)
extern void R_EditorWaterDrawn(int *tiles, int *sheets);   // avpx renderer.h (d3d_render.cpp)

void host::WaterLookGame_Give(bool shown, bool flat)
{
	R_SetEditorWater(shown, flat);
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

	return moving;
}

void host::WaterLookGame_Drawn(int32_t *tiles, int32_t *sheets)
{
	int t = 0, s = 0;

	R_EditorWaterDrawn(&t, &s);
	*tiles = (int32_t)t;
	*sheets = (int32_t)s;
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

void host::WaterLookGame_Held(std::vector<WaterLookGameSurface> *surfaces, int32_t *falls)
{
	surfaces->clear();

	for (int s = 0; s < AvPxWaterSurfaceCount && s < kAvPxWaterMostSurfaces; s++)
	{
		AvPxWaterSurface const &surface = AvPxWaterSurfaces[s];

		surfaces->push_back(WaterLookGameSurface{ surface.xMin, surface.zMin, surface.xMax, surface.zMax, surface.y, surface.rippleSpread, surface.rippleFade });
	}

	*falls = AvPxFallCount;
}

void host::WaterLookGame_KeepPicture(std::string const &name, int32_t texture)
{
	AvPxData_KeepLevelPicture(name.c_str(), (int)texture);
}
