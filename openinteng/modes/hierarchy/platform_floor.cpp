// platform_floor.cpp: see platform_floor.h. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "platform_floor.h"

#include <string.h>

#include "RimLoader.h"

namespace host
{
	PlatformFloorFile PlatformFloor_Load(std::string const &folder, PlatformFloorPicture *picture, std::string *why)
	{
		why->clear();
		*picture = PlatformFloorPicture();

		RimLoaderToolAllowance const allowance;   // a tool's picture neither spends the open level's allowance nor starts it over
		RimLoader loader;

		if (!loader.Open(folder + "Platform.rim"))
		{
			if (loader.Problem() == kRimNoFile)
			{
				return PlatformFloorFile::NoFile;
			}

			*why = std::string("Platform.rim is not used: ") + RimLoader_ProblemWords(loader.Problem());
			return PlatformFloorFile::Refused;
		}

		uint32_t width = 0, height = 0;

		loader.GetDimensions(width, height);

		if (width == 0 || height == 0 || width > (uint32_t)kPlatformFloorMostSide || height > (uint32_t)kPlatformFloorMostSide)
		{
			*why = "Platform.rim is not used: its picture is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) + ", and 1 to " +
				std::to_string((long long)kPlatformFloorMostSide) + " a side is taken";
			return PlatformFloorFile::Refused;
		}

		std::vector<uint8_t> bgra((size_t)width * height * 4, 0);

		if (!loader.Decode(bgra.data(), width * 4))
		{
			*why = std::string("Platform.rim is not used: its picture could not be decoded: ") + RimLoader_ProblemWords(loader.Problem());
			return PlatformFloorFile::Refused;
		}

		picture->width = (int32_t)width;
		picture->height = (int32_t)height;
		picture->argb.resize((size_t)width * height);

		for (size_t p = 0; p < picture->argb.size(); p++)
		{
			// blue, green, red, alpha as the reader lays them down; opaque (a see-through colour shows as its colour)
			picture->argb[p] = 0xff000000u | ((uint32_t)bgra[p * 4 + 2] << 16) | ((uint32_t)bgra[p * 4 + 1] << 8) | (uint32_t)bgra[p * 4];
		}

		return PlatformFloorFile::Loaded;
	}

	int32_t PlatformFloor_Advance(int32_t offsetMm, int32_t speedMmPerSecond, int64_t elapsedMs)
	{
		int64_t const time = elapsedMs < 0 ? 0 : (elapsedMs > kPlatformFloorMostFrameMs ? kPlatformFloorMostFrameMs : elapsedMs);
		int64_t const start = (int64_t)offsetMm % kPlatformFloorCycleMm;   // as inteng's IDIV: the sign stays
		int64_t const product = (int64_t)speedMmPerSecond * time;
		int64_t const moved = product >= 0 ? product / 1000 : -((-product + 999) / 1000);   // rounded down, as inteng's shift of the 16.16 product is

		return (int32_t)((start + moved) % kPlatformFloorCycleMm);
	}

	bool PlatformFloor_Corners(int32_t offsetMm, int32_t pictureWidth, int32_t pictureHeight, float u[4], float v[4])
	{
		if (pictureWidth < 1 || pictureHeight < 1)
		{
			return false;
		}

		int64_t const offset = (int64_t)offsetMm % kPlatformFloorCycleMm;
		int64_t const nearTexels = (-offset * kPlatformFloorCycleTexels) / kPlatformFloorCycleMm;   // whole texels, rounded toward 0, as inteng's (offset x -128) / 2000
		int64_t const farTexels = nearTexels + kPlatformFloorAlongTexels;

		u[0] = 0.0f;
		u[1] = (float)((double)kPlatformFloorAcrossTexels / pictureWidth);
		u[2] = u[1];
		u[3] = 0.0f;
		v[0] = v[1] = (float)((double)nearTexels / pictureHeight);
		v[2] = v[3] = (float)((double)farTexels / pictureHeight);
		return true;
	}

	bool PlatformFloor_IsNewWords(std::string *lastLogged, std::string const &words)
	{
		if (words.empty())
		{
			lastLogged->clear();   // nothing to say now: the next words, even the same, are news again
			return false;
		}

		if (*lastLogged == words)
		{
			return false;
		}

		*lastLogged = words;
		return true;
	}

	std::string PlatformFloor_Words(bool shown, bool pictureUsed, int32_t pictureWidth, int32_t pictureHeight, int32_t offsetMm, std::string const &refusal)
	{
		if (!shown)
		{
			return std::string();
		}

		if (!pictureUsed)
		{
			return refusal.empty() ? std::string("white") : "white (" + refusal + ")";
		}

		return "picture " + std::to_string((long long)pictureWidth) + " x " + std::to_string((long long)pictureHeight) + ", offset " + std::to_string((long long)offsetMm) + " of " +
			std::to_string((long long)kPlatformFloorCycleMm) + " mm";
	}
}
