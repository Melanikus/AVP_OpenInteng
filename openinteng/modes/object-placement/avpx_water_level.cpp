// See avpx_water.h: the water of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from avpx_water.cpp's bytes so its
// unit test needs no level and no chunk library. Written 2026-11-29 by Melanikus (Drake), from Melanikus (Dietrich)'s water_surface_level.cpp of the same day,
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_water.h"

#include "avpx_data.h"

namespace host
{
	WaterResult WaterSurfaces_Read(OpenLevelFile *file, WaterRead *out)
	{
		std::vector<char> image;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		*out = WaterRead();

		if (got == AvpxDataResult::NothingOpen)
		{
			return WaterResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done || !WaterSurfaces_FromImage(image, out))
		{
			return WaterResult::CantRead;
		}

		return out->damaged ? WaterResult::CantRead : WaterResult::Done;
	}

	WaterResult WaterSurfaces_Write(OpenLevelFile *file, std::vector<WaterSurface> const &surfaces, std::string *why)
	{
		std::vector<char> image, made;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		why->clear();

		if (got == AvpxDataResult::NothingOpen)
		{
			return WaterResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done)
		{
			*why = "the level can't be put together from its bytes";
			return WaterResult::CantRead;
		}

		WaterResult const built = WaterSurfaces_ToImage(image, surfaces, &made, why);

		if (built != WaterResult::Done)
		{
			return built;
		}

		switch (AvpxData_PutLevel(file, image, made))
		{
			case AvpxDataResult::Done: return WaterResult::Done;
			case AvpxDataResult::NothingOpen: return WaterResult::NothingOpen;
			case AvpxDataResult::LoaderRefused: return WaterResult::LoaderRefused;
			default: return WaterResult::CantRead;
		}
	}
}
