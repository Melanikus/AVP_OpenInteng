// See avpx_sun.h: the sun of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from avpx_sun.cpp's bytes so its
// unit test needs no level and no chunk library. Written 2026-12-06 for AVP_OpenInteng, on avpx_rain_level.cpp's pattern. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_sun.h"

#include "avpx_data.h"

namespace host
{
	SunResult Sun_Read(OpenLevelFile *file, SunRead *out)
	{
		std::vector<char> image;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		*out = SunRead();
		out->settings = Sun_NoneOfItsOwn();

		if (got == AvpxDataResult::NothingOpen)
		{
			return SunResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done || !Sun_FromImage(image, out))
		{
			return SunResult::CantRead;
		}

		if (out->damaged)
		{
			return SunResult::CantRead;
		}

		return out->containers > 1 ? SunResult::TwoContainers : SunResult::Done;
	}

	SunResult Sun_Write(OpenLevelFile *file, SunSettings::Settings const &settings, std::string *why)
	{
		std::vector<char> image, made;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		why->clear();

		if (got == AvpxDataResult::NothingOpen)
		{
			return SunResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done)
		{
			*why = "the level can't be put together from its bytes";
			return SunResult::CantRead;
		}

		SunResult const built = Sun_ToImage(image, settings, &made, why);

		if (built != SunResult::Done)
		{
			return built;
		}

		switch (AvpxData_PutLevel(file, image, made))
		{
			case AvpxDataResult::Done: return SunResult::Done;
			case AvpxDataResult::NothingOpen: return SunResult::NothingOpen;
			case AvpxDataResult::LoaderRefused: return SunResult::LoaderRefused;
			default: return SunResult::CantRead;
		}
	}
}
