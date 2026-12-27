// See avpx_water_taps.h: the water sources and drains of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from
// avpx_water_taps.cpp's bytes so they need no level and no chunk library. Written 2026-12-27 for AVP_OpenInteng, after the waterfall's avpx_waterfall_level.cpp.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_water_taps.h"

#include "avpx_data.h"

namespace host
{
	WaterTapsResult WaterTaps_Read(OpenLevelFile *file, WaterTapsRead *out)
	{
		std::vector<char> image;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		*out = WaterTapsRead();

		if (got == AvpxDataResult::NothingOpen)
		{
			return WaterTapsResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done || !WaterTaps_FromImage(image, out))
		{
			return WaterTapsResult::CantRead;
		}

		return out->damaged ? WaterTapsResult::CantRead : WaterTapsResult::Done;
	}

	WaterTapsResult WaterTaps_Write(OpenLevelFile *file, std::vector<WaterTapRecord::Tap> const &taps, std::string *why)
	{
		std::vector<char> image, made;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		why->clear();

		if (got == AvpxDataResult::NothingOpen)
		{
			return WaterTapsResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done)
		{
			*why = "the level can't be put together from its bytes";
			return WaterTapsResult::CantRead;
		}

		WaterTapsResult const built = WaterTaps_ToImage(image, taps, &made, why);

		if (built != WaterTapsResult::Done)
		{
			return built;
		}

		switch (AvpxData_PutLevel(file, image, made))
		{
			case AvpxDataResult::Done: return WaterTapsResult::Done;
			case AvpxDataResult::NothingOpen: return WaterTapsResult::NothingOpen;
			case AvpxDataResult::LoaderRefused:
				*why = WaterTapsWords(WaterTapsResult::LoaderRefused);
				return WaterTapsResult::LoaderRefused;
			default: return WaterTapsResult::CantRead;
		}
	}
}
