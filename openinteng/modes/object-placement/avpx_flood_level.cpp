// See avpx_flood.h: the look and play of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from avpx_flood.cpp's bytes so a unit test needs no level
// and no chunk library. Written 2026-12-28 for AVP_OpenInteng, on avpx_weather_level.cpp's pattern. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_flood.h"

#include "avpx_data.h"

namespace host
{
	FloodResult Flood_Read(OpenLevelFile *file, FloodRead *out)
	{
		std::vector<char> image;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		*out = FloodRead();

		if (got == AvpxDataResult::NothingOpen)
		{
			return FloodResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done || !Flood_FromImage(image, out))
		{
			return FloodResult::CantRead;
		}

		if (out->damaged)
		{
			return FloodResult::CantRead;
		}

		return out->containers > 1 ? FloodResult::TwoContainers : FloodResult::Done;
	}

	FloodResult Flood_Write(OpenLevelFile *file, FloodSettings::Settings const &settings, std::string *why)
	{
		std::vector<char> image, made;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		why->clear();

		if (got == AvpxDataResult::NothingOpen)
		{
			return FloodResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done)
		{
			*why = "the level can't be put together from its bytes";
			return FloodResult::CantRead;
		}

		FloodResult const built = Flood_ToImage(image, settings, &made, why);

		if (built != FloodResult::Done)
		{
			return built;
		}

		switch (AvpxData_PutLevel(file, image, made))
		{
			case AvpxDataResult::Done: return FloodResult::Done;
			case AvpxDataResult::NothingOpen: return FloodResult::NothingOpen;
			case AvpxDataResult::LoaderRefused: return FloodResult::LoaderRefused;
			default: return FloodResult::CantRead;
		}
	}
}
