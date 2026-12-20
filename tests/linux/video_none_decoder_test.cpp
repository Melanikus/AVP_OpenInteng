// video_none_decoder_test.cpp: Video mode's import on Linux when NO video decoder is built (stand-ins/video_decode_none.cpp), which is what a release build is until the FFmpeg decoder is in it.
// Written 2026-12-20 for AVP_OpenInteng. It opens no window and no file: a name's ending is judged before any file is touched.
//
// WHAT IT CHECKS: with no decoder the list of endings a video's name may have is empty, so the refusal must be ONE plain sentence of its own, never "a video's name ends in one of <nothing>":
//   - Import's refusal of a .mp4, a .avi and a name with no ending is NotAVideoName, in the words "Import video: a video can't be read on Linux yet", which hold no "ends in one of";
//   - the words of that result (VideoImport_Words) hold no list either;
//   - bytes handed straight to the reader are refused in words too, and a still asked of them as well (never a crash, and no film made).
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "video_decode.h"
#include "video_drop.h"
#include "video_import.h"

using namespace host;

static int noneChecksRun = 0, noneChecksFailed = 0;

static void NoneCheck(bool holds, std::string const &what)
{
	noneChecksRun++;

	if (!holds)
	{
		noneChecksFailed++;
	}

	printf("  %s %s\n", holds ? "ok" : "FAILED", what.c_str());
}

static std::wstring NoneWide(char const *narrow)
{
	std::string const text = narrow;

	return std::wstring(text.begin(), text.end());
}

int main()
{
	NoneCheck(VideoDecode_EndingsWords()[0] == '\0', "the build has no decoder: its list of endings is empty");

	puts("A name's refusal says plainly that video can't be read:");

	for (char const *name : { "film.mp4", "film.AVI", "film", "film.pngfilm" })
	{
		std::vector<uint8_t> bytes;
		std::string why;
		VideoImportResult const result = VideoImport_ReadFile(NoneWide(name), &bytes, &why);

		NoneCheck(result == VideoImportResult::NotAVideoName && bytes.empty(), std::string(name) + ": refused by name, nothing read");
		NoneCheck(why == "Import video: a video can't be read on Linux yet", std::string(name) + ": the words are the sentence of its own: " + why);
		NoneCheck(why.find("ends in one of") == std::string::npos, std::string(name) + ": no list of endings in the words");
	}

	puts("A file dropped on Video mode gets the same sentence as Import video, behind its own front:");

	for (char const *name : { "/tmp/film.mp4", "/tmp/film.AVI", "/tmp/film" })
	{
		std::vector<uint8_t> bytes;
		std::string importWhy, dropWhy;
		std::wstring taken;

		VideoImport_ReadFile(NoneWide(name), &bytes, &importWhy);

		bool const refused = !VideoDrop_Check({ NoneWide(name) }, 1, &taken, &dropWhy);

		NoneCheck(refused && dropWhy.compare(0, 11, "Not taken: ") == 0 && importWhy.compare(0, 14, "Import video: ") == 0, std::string(name) + ": the drop is refused, behind \"Not taken: \" (\"" + dropWhy + "\")");
		NoneCheck(refused && dropWhy.substr(11) == importWhy.substr(14), std::string(name) + ": the same words after the front as Import's: \"" + importWhy.substr(14) + "\"");
		NoneCheck(dropWhy == "Not taken: a video can't be read on Linux yet", std::string(name) + ": the drop says that a video can't be read on Linux yet");
	}

	NoneCheck(std::string(VideoImport_Words(VideoImportResult::NotAVideoName)).find("one of") == std::string::npos, std::string("the result's own words hold no list: ") + VideoImport_Words(VideoImportResult::NotAVideoName));

	puts("Bytes handed to the reader are refused in words:");
	{
		std::vector<uint8_t> const bytes(64, 0x41);
		VideoImportClip clip;
		std::string why;
		VideoImportResult const result = VideoImport_ReadBytes(bytes, L"video/taken", VideoImportFit::Fit, &clip, &why);

		NoneCheck(result != VideoImportResult::Done && !why.empty() && clip.frameCount == 0, "a read of bytes is refused in words, and no film is made: " + why);

		std::vector<uint8_t> rgb;
		uint32_t width = 0, height = 0;
		std::string stillWhy;
		VideoImportResult const still = VideoImport_Still(bytes, L"video/taken", 0, 256, &rgb, &width, &height, &stillWhy);

		NoneCheck(still != VideoImportResult::Done && !stillWhy.empty() && rgb.empty(), "a still of bytes is refused in words, and no picture is made: " + stillWhy);
	}

	printf("%d ok, %d failed\n", noneChecksRun - noneChecksFailed, noneChecksFailed);
	return noneChecksFailed == 0 ? 0 : 1;
}
