// host_platform_floor_test.cpp: Hierarchy's platform floor, the textured case (openinteng/modes/hierarchy/platform_floor.h; issue #205). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//   (1) the offset: (offset + speed x time), the remainder of 2000 mm keeping its sign as inteng's IDIV does, so a NEGATIVE speed runs backward (it is not taken as 0), a negative time counts as 0,
//       a frame counts for at most 250 ms, the biggest speed wraps nothing; and WHICH WAY: a positive speed makes the offset grow and every v of the corners fall (the picture runs toward -z);
//   (2) the corners' places on the picture: inteng's texels (0, 0) (127, 0) (127, 1280) (0, 1280) over the picture's size, every v moved by the offset x -128 / 2000 in whole texels (toward 0);
//   (3) the file: none there is "no file" (the white floor); a good one is read through the game's own RIM reader, every pixel; a damaged one, a truncated one, an empty one, garbage and one
//       whose picture is too large are REFUSED in words that name no path, and nothing is given back (never a crash); the side's edge: 512 taken, 513 refused (by this file's own check); a picture with
//       no width or no height refused; 65535 x 65535 refused (by the reader's own most, 8192 a side); a wrong first word with the right length; a FOLDER named Platform.rim;
//   (4) the state line's words;
//   (5) the log: the same words are news once, until something else (or nothing) is said.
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
#include "given_paths.h"   // GivenScratchFolder: the scratch folder the runner gives, made whole and checked

static std::string scratchFolder;   // the runner's scratch folder ({OUT}): every file this test makes goes under it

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

// A stock-form RIM of any size, even one the writer would refuse (rim_write.h holds to 512): IFF ILBM, 8 planes, 256 colours, rows not packed, every pixel colour 3. For the sizes at the edge.
static std::vector<uint8_t> AnyRim(uint32_t width, uint32_t height)
{
	std::vector<uint8_t> bytes;
	auto id = [&](char const *text) { bytes.insert(bytes.end(), text, text + 4); };
	auto u32 = [&](uint32_t n) { bytes.push_back((uint8_t)(n >> 24)); bytes.push_back((uint8_t)(n >> 16)); bytes.push_back((uint8_t)(n >> 8)); bytes.push_back((uint8_t)n); };
	auto u16 = [&](uint32_t n) { bytes.push_back((uint8_t)(n >> 8)); bytes.push_back((uint8_t)n); };
	auto setSize = [&](size_t at) { uint32_t const n = (uint32_t)(bytes.size() - (at + 4)); bytes[at] = (uint8_t)(n >> 24); bytes[at + 1] = (uint8_t)(n >> 16); bytes[at + 2] = (uint8_t)(n >> 8); bytes[at + 3] = (uint8_t)n; };
	uint32_t const rowBytes = ((width + 15) / 16) * 2;

	id("LIST"); size_t const listAt = bytes.size(); u32(0); id("ILBM");
	id("PROP"); u32(20); id("ILBM"); id("TRAN"); u32(8); u32(0); u32(0);
	id("FORM"); size_t const formAt = bytes.size(); u32(0); id("ILBM");
	id("BMHD"); u32(20); u16(width); u16(height); u16(0); u16(0); bytes.push_back(8); bytes.push_back(0); bytes.push_back(0); bytes.push_back(0); u16(0); bytes.push_back(1); bytes.push_back(1); u16(width); u16(height);
	id("CMAP"); u32(768);

	for (int i = 0; i < 256; i++)
	{
		bytes.push_back((uint8_t)i); bytes.push_back((uint8_t)(255 - i)); bytes.push_back(0);
	}

	id("BODY"); u32(rowBytes * 8 * height);
	bytes.insert(bytes.end(), (size_t)rowBytes * 8 * height, 0x55);
	setSize(formAt); setSize(listAt);
	return bytes;
}

int main(int argc, char **argv)
{
	// the first word is the scratch folder ({OUT}), made whole and checked; the levels (when the test is given any) follow it, so the words are taken from the next one on
	if (argc < 2 || !GivenScratchFolder(argv[1], &scratchFolder))
	{
		printf("  FAILED  usage: host_platform_floor_test <a scratch folder> <levels...>: nothing was tested\n");
		return 1;
	}

	argv++;   // (argv[0] is now the scratch folder's word; argv[1] is the first level, as it was)
	argc--;

	// ---- (1) THE OFFSET
	Check(host::PlatformFloor_Advance(0, 3000, 100) == 300, "(1) 3000 mm a second for 100 ms moves the offset 300 mm");
	Check(host::PlatformFloor_Advance(1900, 3000, 100) == 200, "(1) past 2000 it turns: 1900 + 300 is 200");
	Check(host::PlatformFloor_Advance(500, 0, 200) == 500, "(1) speed 0: the offset stays");
	Check(host::PlatformFloor_Advance(500, -3000, 200) == -100, "(1) a negative speed runs backward, as inteng's: 500 - 600 is -100 (the sign stays)");
	Check(host::PlatformFloor_Advance(0, 200, 250) == 50 && host::PlatformFloor_Advance(0, 200, 100) == 20, "(1) 200 mm a second: 50 mm in a frame of 250 ms (the most counted), 20 in 100 ms: a positive speed grows the offset");
	Check(host::PlatformFloor_Advance(-1900, -3000, 100) == -200, "(1) backward past -2000 it turns: -1900 - 300 is -200");
	Check(host::PlatformFloor_Advance(0, -1, 1) == -1 && host::PlatformFloor_Advance(0, -1000, 1) == -1 && host::PlatformFloor_Advance(0, 1, 1) == 0, "(1) rounded down as inteng's shift is: -1 mm a second for 1 ms is -1, +1 for 1 ms is 0");
	Check(host::PlatformFloor_Advance(500, 3000, -50) == 500, "(1) a negative time counts as 0");
	Check(host::PlatformFloor_Advance(0, 3000, 100000) == 750, "(1) a frame counts for at most 250 ms (a stall of the machine is no jump of the floor): 750");
	Check(host::PlatformFloor_Advance(-100, 0, 0) == -100, "(1) an offset below 0 stays (inteng's sign): -100");
	Check(host::PlatformFloor_Advance(4100, 0, 0) == 100, "(1) an offset over 1999 is brought in: 4100 is 100");
	Check(host::PlatformFloor_Advance(0, 2147483647, 250) == (int32_t)(((int64_t)2147483647 * 250 / 1000) % 2000), "(1) the biggest speed wraps nothing");
	Check(host::PlatformFloor_Advance(2147483647, 2147483647, 9223372036854775807ll) > -2000 && host::PlatformFloor_Advance(2147483647, 2147483647, 9223372036854775807ll) < 2000 &&
		host::PlatformFloor_Advance(-2147483647 - 1, -2147483647 - 1, 9223372036854775807ll) > -2000 && host::PlatformFloor_Advance(-2147483647 - 1, -2147483647 - 1, 9223372036854775807ll) < 2000,
		"(1) the biggest and the smallest everything stay inside -1999 .. 1999");

	// ---- (2) THE CORNERS
	float u[4], v[4];

	Check(host::PlatformFloor_Corners(0, 128, 128, u, v) && u[0] == 0.0f && u[3] == 0.0f && u[1] == 127.0f / 128.0f && u[2] == u[1] && v[0] == 0.0f && v[1] == 0.0f && v[2] == 10.0f && v[3] == 10.0f,
		"(2) offset 0 on 128 x 128: u 0, 127/128, 127/128, 0; v 0, 0, 10, 10 (the picture ten times along the floor)");
	Check(host::PlatformFloor_Corners(1000, 128, 128, u, v) && v[0] == -0.5f && v[1] == -0.5f && v[2] == 9.5f && v[3] == 9.5f, "(2) offset 1000 mm: every v moved by -64 texels (-0.5 of 128)");
	Check(host::PlatformFloor_Corners(2000, 128, 128, u, v) && v[0] == 0.0f, "(2) offset 2000 is offset 0 (one turn)");
	Check(host::PlatformFloor_Corners(-300, 128, 128, u, v) && v[0] == 19.0f / 128.0f && v[2] == 1299.0f / 128.0f, "(2) offset -300 (a backward run): v moves +19 texels (38400 / 2000 = 19.2, toward 0)");
	Check(host::PlatformFloor_Corners(300, 128, 128, u, v) && v[0] == -19.0f / 128.0f, "(2) offset 300: v moves -19 texels (a whole texel, toward 0)");
	{
		// WHICH WAY: more offset = every v lower = the picture runs toward the far (-z) corners
		float before[4], after[4], uu[4];

		Check(host::PlatformFloor_Corners(200, 128, 128, uu, before) && host::PlatformFloor_Corners(host::PlatformFloor_Advance(200, 200, 700), 128, 128, uu, after) && after[0] < before[0] && after[2] < before[2],
			"(2) a positive speed lowers every v: the picture runs from the +z corners toward the -z corners");
	}
	Check(host::PlatformFloor_Corners(0, 64, 64, u, v) && u[1] == 127.0f / 64.0f && v[2] == 20.0f, "(2) on a 64 x 64 picture inteng's texels are the same texels: u 127/64, v 20");
	Check(!host::PlatformFloor_Corners(0, 0, 128, u, v) && !host::PlatformFloor_Corners(0, 128, 0, u, v) && !host::PlatformFloor_Corners(0, -4, 4, u, v), "(2) a picture with no size: no corners");

	// ---- (3) THE FILE
	std::string const folder = scratchFolder + "\\platform_floor_test_" + std::to_string(GetCurrentProcessId()) + "\\";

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

	// a FOLDER named Platform.rim, a name that is there and is no file: nothing is used and nothing breaks
	DeleteFileA(file.c_str());

	if (CreateDirectoryA(file.c_str(), nullptr))
	{
		picture = host::PlatformFloorPicture();
		RimLoader_NewLevel();

		host::PlatformFloorFile const result = host::PlatformFloor_Load(folder, &picture, &why);

		Check(result != host::PlatformFloorFile::Loaded && picture.argb.empty() && why.find(folder) == std::string::npos, "(3) HOSTILE: Platform.rim is a folder: not used, nothing given (" + std::string(result == host::PlatformFloorFile::NoFile ? "seen as no file" : "refused: " + why) + ")");
		RemoveDirectoryA(file.c_str());
	}
	else
	{
		Check(false, "(3) the test's Platform.rim folder could not be made");
	}

	// HOSTILE FILES: each is refused in words, nothing is given back, and the words hold no path
	model::RimPicture const tiny = Pattern(32, 16);

	Check(model::RimWrite_Stock(tiny, &bytes, &writeWhy) == model::RimWriteResult::Written, "(3) a tiny RIM is made for the damaged copies");

	std::vector<uint8_t> const whole = bytes;
	struct Damage
	{
		char const *name;
		std::vector<uint8_t> bytes;
		char const *saysSo;   // words the refusal must hold, so that WHICH check refused it is pinned (0: any refusal in words)
	};
	std::vector<Damage> damaged;

	damaged.push_back({ "truncated after 100 bytes", std::vector<uint8_t>(whole.begin(), whole.begin() + 100), nullptr });
	damaged.push_back({ "truncated in its body", std::vector<uint8_t>(whole.begin(), whole.end() - 40), nullptr });
	damaged.push_back({ "an empty file", std::vector<uint8_t>(), nullptr });
	damaged.push_back({ "garbage", std::vector<uint8_t>(600, 0xA5), nullptr });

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

		damaged.push_back({ "a picture with no planes", noPlanes, nullptr });

		std::vector<uint8_t> wide = whole;

		if (bmhd && bmhd + 4 < wide.size())
		{
			wide[bmhd] = 0x04;        // the width, 1024 + 32
			wide[bmhd + 1] = 0x20;
		}

		damaged.push_back({ "a header saying 1056 wide over a body made for 32 (the reader finds the body too short)", wide, "too short" });
		damaged.push_back({ "a real picture 1056 wide (more than 512): THIS FILE's check", AnyRim(1056, 16), "1056 x 16" });

		[[maybe_unused]] auto headerSize = [&](uint8_t w0, uint8_t w1, uint8_t h0, uint8_t h1) {
			std::vector<uint8_t> copy = whole;

			if (bmhd && bmhd + 4 < copy.size())
			{
				copy[bmhd] = w0;
				copy[bmhd + 1] = w1;
				copy[bmhd + 2] = h0;
				copy[bmhd + 3] = h1;
			}

			return copy;
		};

		damaged.push_back({ "a picture with no width (0 x 16): the READER refuses it, it has no size", AnyRim(0, 16), "no size" });
		damaged.push_back({ "a picture with no height (32 x 0): the READER refuses it, it has no size", AnyRim(32, 0), "no size" });
		damaged.push_back({ "a picture 65535 x 65535: the READER's own most (8192 a side) refuses it", headerSize(0xFF, 0xFF, 0xFF, 0xFF), "larger than a picture can be" });
		damaged.push_back({ "a picture 513 wide, one more than the 512 taken: THIS FILE's check", AnyRim(513, 16), "513 x 16" });
		damaged.push_back({ "a picture 513 high, one more than the 512 taken: THIS FILE's check", AnyRim(32, 513), "32 x 513" });
		damaged.push_back({ "a picture 600 wide and 1 high (a side over 512, few pixels)", AnyRim(600, 1), "600 x 1" });

		std::vector<uint8_t> wrongWord = whole;

		if (wrongWord.size() > 4)
		{
			memcpy(wrongWord.data(), "XXXX", 4);   // the first word of the file is not one a RIM begins with, the length is right
		}

		damaged.push_back({ "a wrong first word with the right length", wrongWord, nullptr });
	}

	for (Damage const &one : damaged)
	{
		picture = host::PlatformFloorPicture();
		Save(file, one.bytes);
		RimLoader_NewLevel();

		host::PlatformFloorFile const result = host::PlatformFloor_Load(folder, &picture, &why);

		Check(result == host::PlatformFloorFile::Refused && why.compare(0, 26, "Platform.rim is not used: ") == 0 && picture.argb.empty() && picture.width == 0 && why.find(folder) == std::string::npos &&
				(one.saysSo == nullptr || why.find(one.saysSo) != std::string::npos),
			std::string("(3) HOSTILE: ") + one.name + ": refused in words, nothing given (" + why + ")");
	}

	// the edge: 512 taken is above; 512 x 1 and 1 x 512 are taken too
	{
		Check(Save(file, AnyRim(512, 1)), "(3) a 512 x 1 RIM is made and saved");
		RimLoader_NewLevel();
		Check(host::PlatformFloor_Load(folder, &picture, &why) == host::PlatformFloorFile::Loaded && picture.width == 512 && picture.height == 1, "(3) 512 x 1 is read");
		Check(Save(file, AnyRim(1, 512)), "(3) a 1 x 512 RIM is made and saved");
		RimLoader_NewLevel();
		Check(host::PlatformFloor_Load(folder, &picture, &why) == host::PlatformFloorFile::Loaded && picture.width == 1 && picture.height == 512, "(3) 1 x 512 is read");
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

	// ---- (5) THE LOG: the same words once
	{
		std::string last;

		Check(host::PlatformFloor_IsNewWords(&last, "a") && !host::PlatformFloor_IsNewWords(&last, "a") && !host::PlatformFloor_IsNewWords(&last, "a"), "(5) the same words, pressed three times: one line");
		Check(host::PlatformFloor_IsNewWords(&last, "b") && !host::PlatformFloor_IsNewWords(&last, "b"), "(5) other words are news once");
		Check(!host::PlatformFloor_IsNewWords(&last, "") && host::PlatformFloor_IsNewWords(&last, "b"), "(5) nothing said in between, and the same words come back: news again");
	}

	printf("%d failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
