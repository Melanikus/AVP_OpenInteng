// video_system_clip_run.cpp: ONE REAL VIDEO FILE through Video mode's import on Linux, with the video library behind it (oi_video_system.so, loaded as the editor loads it). Written 2026-12-21 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// It is a program of its own and opens no window: CMakeLists.txt builds it only with -DOI_VIDEO_SYSTEM_LIBRARY=ON, beside the library, and it is run by hand on the file to look at (it is not in
// ctest, which has no video of its own to give it):  video_system_clip_run <a video file>   It does exactly what Video mode's Import does with the file, step by step, and says what each step gave: the file read
// (VideoImport_ReadFile), what the file says of itself (VideoImport_Probe), the clip (VideoImport_ReadBytes: the pictures fitted to the clip's size, the sound at 22,050 Hz, 8 bits) and the still
// (VideoImport_Still). The file is hostile: the same refusals as in the editor, in words. It gives back 0 only if every step was Done and the clip has pictures with colour in them.
//   video_system_clip_run <a video file> --ppm <n>   writes the clip's n-th picture (0 is the first; one past the end gives the last) to the STANDARD OUTPUT as a P6 picture, to be looked at (redirect it);
//   it writes no file of its own and takes no path but the one it reads.
// THE LIBRARY. It is loaded by the editor's own loader (stand-ins/video_system_loader.cpp) from the one place the editor looks, beside this program, with every check the editor makes. This TEST
// TOOL switches it on for itself (VideoSystem_SetOn): the editor takes the switch only from the user's settings file. When the library cannot be used, its words are what the import says.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "video_decode.h"
#include "video_import.h"
#include "video_system_switch.h"

using namespace host;

static std::wstring Wide(std::string const &narrow)
{
	return std::wstring(narrow.begin(), narrow.end());
}

static int failed = 0;

static void Say(bool good, std::string const &words)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", words.c_str());
	failed += good ? 0 : 1;
}

int main(int argc, char **argv)
{
	if (argc != 2 && !(argc == 4 && strcmp(argv[2], "--ppm") == 0))
	{
		printf("usage: video_system_clip_run <a video file> [--ppm <picture number>]\n");
		return 2;
	}

	VideoSystem_SetOn(true);   // a test tool's own switch (see above)

	std::wstring const path = Wide(argv[1]);

	if (argc == 4)
	{
		std::vector<uint8_t> fileBytes;
		std::string problem;
		VideoImportClip picked;

		if (VideoImport_ReadFile(path, &fileBytes, &problem) != VideoImportResult::Done || VideoImport_ContentType(path) == nullptr ||
			VideoImport_ReadBytes(fileBytes, VideoImport_ContentType(path), VideoImportFit::Fit, &picked, &problem) != VideoImportResult::Done || picked.frameCount < 1)
		{
			fprintf(stderr, "not read: %s\n", problem.c_str());
			return 1;
		}

		int const wanted = std::min(std::max(atoi(argv[3]), 0), picked.frameCount - 1);

		printf("P6\n%d %d\n255\n", (int)kVideoImportWidth, (int)kVideoImportHeight);
		fwrite(&picked.frames[(size_t)wanted * kVideoImportFrameBytes], 1, (size_t)kVideoImportFrameBytes, stdout);
		return 0;
	}

	std::vector<uint8_t> bytes;
	std::string why;

	VideoImportResult const read = VideoImport_ReadFile(path, &bytes, &why);

	Say(read == VideoImportResult::Done, "the file is read: " + std::to_string((unsigned long long)bytes.size()) + " bytes" + (why.empty() ? "" : " (" + why + ")"));

	if (read != VideoImportResult::Done)
	{
		return 1;
	}

	wchar_t const *const contentType = VideoImport_ContentType(path);

	Say(contentType != nullptr, "the name's ending is one a decoder takes");

	if (!contentType)
	{
		return 1;
	}

	VideoImportInfo info;
	why.clear();

	VideoImportResult const probed = VideoImport_Probe(bytes, contentType, &info, &why);

	Say(probed == VideoImportResult::Done, "the probe: the picture is " + std::to_string((unsigned)info.width) + " x " + std::to_string((unsigned)info.height) + ", pixel shape " + std::to_string((unsigned)info.parWidth) + ":" +
		std::to_string((unsigned)info.parHeight) + ", length " + std::to_string((long long)info.length) + " (100 ns), sound " + (info.hasSound ? "yes" : "no") + (why.empty() ? "" : " (" + why + ")") +
		(info.soundLeftOut.empty() ? "" : "; sound left out: " + info.soundLeftOut));

	if (probed != VideoImportResult::Done)
	{
		return 1;
	}

	VideoImportClip clip;
	why.clear();

	VideoImportResult const made = VideoImport_ReadBytes(bytes, contentType, VideoImportFit::Fit, &clip, &why);

	Say(made == VideoImportResult::Done, "the clip is made: " + std::to_string(clip.frameCount) + " pictures, source " + std::to_string((unsigned)clip.sourceWidth) + " x " + std::to_string((unsigned)clip.sourceHeight) +
		", sound " + std::to_string((unsigned long long)clip.sound.size()) + " samples, length " + std::to_string((long long)clip.length) + (why.empty() ? "" : " (" + why + ")") +
		(clip.lostWords.empty() ? "" : "; " + clip.lostWords));

	if (made != VideoImportResult::Done)
	{
		return 1;
	}

	Say(clip.frameCount > 0 && clip.frames.size() == (size_t)clip.frameCount * (size_t)kVideoImportFrameBytes, "the pictures are exactly " + std::to_string(clip.frameCount) + " of " + std::to_string(kVideoImportFrameBytes) + " bytes");

	// the pictures hold colour: the first, the middle and the last are not all one colour, and the sound is not all silence
	size_t coloured = 0;

	for (int k : { 0, clip.frameCount / 2, clip.frameCount - 1 })
	{
		if (k < 0 || k >= clip.frameCount)
		{
			continue;
		}

		uint8_t const *const picture = &clip.frames[(size_t)k * kVideoImportFrameBytes];
		uint8_t least = 255, most = 0;

		for (size_t i = 0; i < (size_t)kVideoImportFrameBytes; i++)
		{
			least = std::min(least, picture[i]);
			most = std::max(most, picture[i]);
		}

		printf("  picture %d: byte values %d to %d, first pixel %d %d %d\n", k, (int)least, (int)most, (int)picture[0], (int)picture[1], (int)picture[2]);
		coloured += most > least ? 1 : 0;
	}

	Say(coloured > 0, "the pictures are not one flat colour");

	if (!clip.sound.empty())
	{
		uint8_t least = 255, most = 0;

		for (uint8_t sample : clip.sound)
		{
			least = std::min(least, sample);
			most = std::max(most, sample);
		}

		printf("  sound: 8-bit samples %d to %d, %d samples (%d a picture)\n", (int)least, (int)most, (int)clip.sound.size(), (int)(clip.sound.size() / (size_t)std::max(1, clip.frameCount)));
		Say(clip.sound.size() == (size_t)clip.frameCount * (size_t)kVideoImportSamplesPerFrame, "the sound is exactly " + std::to_string(kVideoImportSamplesPerFrame) + " samples a picture");
	}
	else
	{
		printf("  the clip has no sound%s\n", clip.soundLeftOut.empty() ? "" : (": " + clip.soundLeftOut).c_str());
	}

	std::vector<uint8_t> rgb;
	uint32_t width = 0, height = 0;
	why.clear();

	VideoImportResult const still = VideoImport_Still(bytes, contentType, 0, 640, &rgb, &width, &height, &why);

	Say(still == VideoImportResult::Done && width > 0 && height > 0 && rgb.size() == (size_t)width * height * 3, "the still at the start: " + std::to_string((unsigned)width) + " x " + std::to_string((unsigned)height) + (why.empty() ? "" : " (" + why + ")"));

	printf("%d failed\n", failed);
	return failed == 0 ? 0 : 1;
}
