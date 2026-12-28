// See avpx_weather.h: the weather of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from avpx_weather.cpp's bytes so a unit test needs no level
// and no chunk library. Written 2026-12-22 for AVP_OpenInteng, on avpx_sun_level.cpp's pattern. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_weather.h"

#include "avpx_data.h"

namespace host
{
	WeatherResult Weather_Read(OpenLevelFile *file, WeatherRead *out)
	{
		std::vector<char> image;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		*out = WeatherRead();

		if (got == AvpxDataResult::NothingOpen)
		{
			return WeatherResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done || !Weather_FromImage(image, out))
		{
			return WeatherResult::CantRead;
		}

		if (out->damaged)
		{
			return WeatherResult::CantRead;
		}

		return out->containers > 1 ? WeatherResult::TwoContainers : WeatherResult::Done;
	}

	WeatherResult Weather_Write(OpenLevelFile *file, WeatherSettings::Settings const &settings, std::string *why)
	{
		std::vector<char> image, made;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		why->clear();

		if (got == AvpxDataResult::NothingOpen)
		{
			return WeatherResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done)
		{
			*why = "the level can't be put together from its bytes";
			return WeatherResult::CantRead;
		}

		WeatherResult const built = Weather_ToImage(image, settings, &made, why);

		if (built != WeatherResult::Done)
		{
			return built;
		}

		switch (AvpxData_PutLevel(file, image, made))
		{
			case AvpxDataResult::Done: return WeatherResult::Done;
			case AvpxDataResult::NothingOpen: return WeatherResult::NothingOpen;
			case AvpxDataResult::LoaderRefused: return WeatherResult::LoaderRefused;
			default: return WeatherResult::CantRead;
		}
	}
}
