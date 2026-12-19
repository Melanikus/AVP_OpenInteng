// See avpx_waterfall.h: the waterfalls of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from avpx_waterfall.cpp's bytes so
// they need no level and no chunk library. Written 2026-11-29 by Melanikus (Dietrich) for AVP_OpenInteng, after Drake's avpx_water_level.cpp of the same day.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_waterfall.h"

#include "avpx_data.h"

namespace host
{
	WaterfallResult Waterfalls_Read(OpenLevelFile *file, WaterfallRead *out)
	{
		std::vector<char> image;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		*out = WaterfallRead();

		if (got == AvpxDataResult::NothingOpen)
		{
			return WaterfallResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done || !Waterfalls_FromImage(image, out))
		{
			return WaterfallResult::CantRead;
		}

		return out->damaged ? WaterfallResult::CantRead : WaterfallResult::Done;
	}

	WaterfallResult Waterfalls_Write(OpenLevelFile *file, std::vector<Waterfall> const &falls, std::string *why)
	{
		std::vector<char> image, made;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		why->clear();

		if (got == AvpxDataResult::NothingOpen)
		{
			return WaterfallResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done)
		{
			*why = "the level can't be put together from its bytes";
			return WaterfallResult::CantRead;
		}

		WaterfallResult const built = Waterfalls_ToImage(image, falls, &made, why);

		if (built != WaterfallResult::Done)
		{
			return built;
		}

		switch (AvpxData_PutLevel(file, image, made))
		{
			case AvpxDataResult::Done: return WaterfallResult::Done;
			case AvpxDataResult::NothingOpen: return WaterfallResult::NothingOpen;
			case AvpxDataResult::LoaderRefused: return WaterfallResult::LoaderRefused;
			default: return WaterfallResult::CantRead;
		}
	}
}
