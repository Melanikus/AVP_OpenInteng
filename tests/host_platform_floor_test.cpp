// host_platform_floor_test.cpp: Hierarchy's platform floor, the textured case (openinteng/modes/hierarchy/platform_floor.h; issue #205). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//   (1) the offset: (offset + speed x time) mod 2000 mm, a negative speed and a negative time count as 0, a frame counts for at most 250 ms, the biggest speed wraps nothing;
//   (2) the corners' places on the picture: inteng's texels (0, 0) (127, 0) (127, 1280) (0, 1280) over the picture's size, every v moved by the offset x -128 / 2000;
//   (3) the file: none there is "no file" (the white floor); a good one is read through the game's own RIM reader, every pixel; a damaged one, a truncated one, an empty one, garbage and one
//       whose picture is too large are REFUSED in words that name no path, and nothing is given back (never a crash);
//   (4) the state line's words.
// The program gives back a non-zero result if any check failed.
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <fstream>
#include <string>
#include <vector>

#include <windows.h>

#include "FastFile.h"
#include "RimLoader.h"
#include "platform_floor.h"
#include "rim_write.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// ---- What the game's FileStream asks of the rest of the game: these pictures are plain files, never in a fastfile
FastFileHandle *FF_Find(const std::string &)
{
	return 0;
}

const std::string &FF_GetFastFileName(int32_t)
{
	static std::string const none;
	return none;
}

namespace Util
{
	void FtoBslash(std::string &text)
	{
		for (char &letter : text)
		{
			letter = letter == '/' ? '\\' : letter;
		}
	}
}

static bool Save(std::string const &file, std::vector<uint8_t> const &bytes)
{
	std::ofstream out(file, std::ios::binary | std::ios::trunc);

	out.write((char const *)bytes.data(), (std::streamsize)bytes.size());
	return (bool)out;
}

static model::RimPicture Pattern(uint32_t width, uint32_t height)
{
	model::RimPicture picture;

	picture.width = width;
	picture.height = height;

	for (size_t i = 0; i < 16; i++)
	{
		model::RimRgb rgb;

		rgb.red = (uint8_t)(i * 16);
		rgb.green = (uint8_t)(255 - i * 16);
		rgb.blue = (uint8_t)((i * 7) & 255);
		picture.palette.push_back(rgb);
	}

	for (uint32_t y = 0; y < height; y++)
	{
		for (uint32_t x = 0; x < width; x++)
		{
			picture.indices.push_back((uint8_t)((x * 3 + y * 5) % 16));
		}
	}

	return picture;
}

int main()
{
	// ---- (1) THE OFFSET
	Check(host::PlatformFloor_Advance(0, 3000, 100) == 300, "(1) 3000 mm a second for 100 ms moves the offset 300 mm");
	Check(host::PlatformFloor_Advance(1900, 3000, 100) == 200, "(1) past 2000 it turns: 1900 + 300 is 200");
	Check(host::PlatformFloor_Advance(500, 0, 200) == 500, "(1) speed 0: the offset stays");
	Check(host::PlatformFloor_Advance(500, -3000, 200) == 500, "(1) a negative speed counts as 0");
	Check(host::PlatformFloor_Advance(500, 3000, -50) == 500, "(1) a negative time counts as 0");
	Check(host::PlatformFloor_Advance(0, 3000, 100000) == 750, "(1) a frame counts for at most 250 ms (a stall of the machine is no jump of the floor): 750");
	Check(host::PlatformFloor_Advance(-100, 0, 0) == 1900, "(1) an offset below 0 is brought into 0 .. 1999: -100 is 1900");
	Check(host::PlatformFloor_Advance(4100, 0, 0) == 100, "(1) an offset over 1999 is brought in: 4100 is 100");
	Check(host::PlatformFloor_Advance(0, 2147483647, 250) == (int32_t)(((int64_t)2147483647 * 250 / 1000) % 2000), "(1) the biggest speed wraps nothing");
	Check(host::PlatformFloor_Advance(2147483647, 2147483647, 9223372036854775807ll) >= 0 && host::PlatformFloor_Advance(2147483647, 2147483647, 9223372036854775807ll) < 2000,
		"(1) the biggest everything stays in 0 .. 1999");

	// ---- (2) THE CORNERS
	float u[4], v[4];

	Check(host::PlatformFloor_Corners(0, 128, 128, u, v) && u[0] == 0.0f && u[3] == 0.0f && u[1] == 127.0f / 128.0f && u[2] == u[1] && v[0] == 0.0f && v[1] == 0.0f && v[2] == 10.0f && v[3] == 10.0f,
		"(2) offset 0 on 128 x 128: u 0, 127/128, 127/128, 0; v 0, 0, 10, 10 (the picture ten times along the floor)");
	Check(host::PlatformFloor_Corners(1000, 128, 128, u, v) && v[0] == -0.5f && v[1] == -0.5f && v[2] == 9.5f && v[3] == 9.5f, "(2) offset 1000 mm: every v moved by -64 texels (-0.5 of 128)");
	Check(host::PlatformFloor_Corners(2000, 128, 128, u, v) && v[0] == 0.0f, "(2) offset 2000 is offset 0 (one turn)");
	Check(host::PlatformFloor_Corners(0, 64, 64, u, v) && u[1] == 127.0f / 64.0f && v[2] == 20.0f, "(2) on a 64 x 64 picture inteng's texels are the same texels: u 127/64, v 20");
	Check(!host::PlatformFloor_Corners(0, 0, 128, u, v) && !host::PlatformFloor_Corners(0, 128, 0, u, v) && !host::PlatformFloor_Corners(0, -4, 4, u, v), "(2) a picture with no size: no corners");

	// ---- (3) THE FILE
	std::string const folder = "platform_floor_test_" + std::to_string(GetCurrentProcessId()) + "\\";

	if (!CreateDirectoryA(folder.c_str(), nullptr))
	{
		printf("  FAILED  the test's folder %s couldn't be made\n", folder.c_str());
		return 1;
	}

	std::string const file = folder + "Platform.rim";
	host::PlatformFloorPicture picture;
	std::string why;

	RimLoader_NewLevel();
	Check(host::PlatformFloor_Load(folder, &picture, &why) == host::PlatformFloorFile::NoFile && why.empty() && picture.argb.empty(), "(3) no Platform.rim: no file, no words, nothing given (the white floor)");

	model::RimPicture const good = Pattern(128, 128);
	std::vector<uint8_t> bytes;
	std::string writeWhy;

	Check(model::RimWrite_Stock(good, &bytes, &writeWhy) == model::RimWriteResult::Written && Save(file, bytes), "(3) the test's good 128 x 128 RIM is made and saved");
	RimLoader_NewLevel();

	bool const loaded = host::PlatformFloor_Load(folder, &picture, &why) == host::PlatformFloorFile::Loaded;

	Check(loaded && why.empty() && picture.width == 128 && picture.height == 128 && picture.argb.size() == 128 * 128, "(3) a good Platform.rim is read: 128 x 128");

	bool everyPixel = loaded;

	for (size_t i = 0; everyPixel && i < picture.argb.size(); i++)
	{
		model::RimRgb const &want = good.palette[good.indices[i]];

		everyPixel = picture.argb[i] == (0xff000000u | ((uint32_t)want.red << 16) | ((uint32_t)want.green << 8) | want.blue);
	}

	Check(everyPixel, "(3) every pixel is its palette colour, opaque");

	// a 512 x 512 one (the most a RIM is) is taken; the picture is whole
	model::RimPicture const biggest = Pattern(512, 512);

	Check(model::RimWrite_Stock(biggest, &bytes, &writeWhy) == model::RimWriteResult::Written && Save(file, bytes), "(3) a 512 x 512 RIM is made and saved");
	RimLoader_NewLevel();
	Check(host::PlatformFloor_Load(folder, &picture, &why) == host::PlatformFloorFile::Loaded && picture.width == 512 && picture.height == 512, "(3) 512 x 512, the most, is read");

	// HOSTILE FILES: each is refused in words, nothing is given back, and the words hold no path
	model::RimPicture const tiny = Pattern(32, 16);

	Check(model::RimWrite_Stock(tiny, &bytes, &writeWhy) == model::RimWriteResult::Written, "(3) a tiny RIM is made for the damaged copies");

	std::vector<uint8_t> const whole = bytes;
	struct Damage
	{
		char const *name;
		std::vector<uint8_t> bytes;
	};
	std::vector<Damage> damaged;

	damaged.push_back({ "truncated after 100 bytes", std::vector<uint8_t>(whole.begin(), whole.begin() + 100) });
	damaged.push_back({ "truncated in its body", std::vector<uint8_t>(whole.begin(), whole.end() - 40) });
	damaged.push_back({ "an empty file", std::vector<uint8_t>() });
	damaged.push_back({ "garbage", std::vector<uint8_t>(600, 0xA5) });

	{
		std::vector<uint8_t> noPlanes = whole;
		size_t bmhd = 0;

		for (size_t i = 0; i + 8 < noPlanes.size() && !bmhd; i++)
		{
			if (memcmp(&noPlanes[i], "BMHD", 4) == 0)
			{
				bmhd = i + 8;
			}
		}

		if (bmhd && bmhd + 9 < noPlanes.size())
		{
			noPlanes[bmhd + 8] = 0;   // the planes
		}

		damaged.push_back({ "a picture with no planes", noPlanes });

		std::vector<uint8_t> wide = whole;

		if (bmhd && bmhd + 4 < wide.size())
		{
			wide[bmhd] = 0x04;        // the width, 1024 + 32
			wide[bmhd + 1] = 0x20;
		}

		damaged.push_back({ "a picture 1056 wide (more than 512)", wide });
	}

	for (Damage const &one : damaged)
	{
		picture = host::PlatformFloorPicture();
		Save(file, one.bytes);
		RimLoader_NewLevel();

		host::PlatformFloorFile const result = host::PlatformFloor_Load(folder, &picture, &why);

		Check(result == host::PlatformFloorFile::Refused && why.compare(0, 26, "Platform.rim is not used: ") == 0 && picture.argb.empty() && picture.width == 0 && why.find(folder) == std::string::npos,
			std::string("(3) HOSTILE: ") + one.name + ": refused in words, nothing given (" + why + ")");
	}

	// the good one again after the damaged: the reader is not left in a state
	Save(file, whole);
	RimLoader_NewLevel();
	Check(host::PlatformFloor_Load(folder, &picture, &why) == host::PlatformFloorFile::Loaded && picture.width == 32 && picture.height == 16, "(3) a good file after the damaged ones is read: 32 x 16");

	DeleteFileA(file.c_str());
	RemoveDirectoryA(folder.c_str());

	// ---- (4) THE STATE LINE'S WORDS
	Check(host::PlatformFloor_Words(false, true, 128, 128, 10, "") == "", "(4) off: no words");
	Check(host::PlatformFloor_Words(true, false, 0, 0, 0, "") == "white", "(4) on, no picture: white");
	Check(host::PlatformFloor_Words(true, false, 0, 0, 0, "Platform.rim is not used: x") == "white (Platform.rim is not used: x)", "(4) on, a refusal: white and why");
	Check(host::PlatformFloor_Words(true, true, 128, 128, 700, "") == "picture 128 x 128, offset 700 of 2000 mm", "(4) on, a picture: its size and the offset");

	printf("%d failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
