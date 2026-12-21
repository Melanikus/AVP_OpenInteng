// video_import_linux_test.cpp: the test of Video mode's import on Linux (openinteng/platform/linux/stand-ins/video_import_linux.cpp), through the PNG-film stand-in decoder (video_decode_pngfilm.cpp),
// so that the WHOLE PATH is proved with no third-party library: the file read, the name's ending, the probe, the clip, the still, and every refusal. Written 2026-12-20 for AVP_OpenInteng.
// It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it. It works in a folder it makes with mkdtemp and takes no path
// from anywhere.
//
// WHAT IT CHECKS (the path, not the stand-in's own format):
//   - a film of 3 solid pictures (red, green, blue) at 15 a second and 4410 samples of sound reads through VideoImport_ReadFile, VideoImport_Probe and VideoImport_ReadBytes into a clip of exactly
//     3 frames of 128 x 96 whose pixels ARE those colours (absolute values worked out here, not from the code under test), whose sound is exactly 3 x 1470 8-bit samples, and whose source size and length
//     are the film's;
//   - a wide picture (160 x 90) is FITTED with black bars above and below, cropped to fill, and expanded: the bars are where the letterbox puts them;
//   - the same pictures through VideoImport_Letterbox directly give the same bytes as the clip (the plain sums are the Windows editor's, so the clip is the same function of the same pictures);
//   - the still (VideoImport_Still) is the picture shown at the time asked, at most mostSide a side, with the picture's own colours;
//   - the name's ending: .pngfilm is taken (capitals too), a .mp4 is not (NotAVideoName), a name with no ending is not;
//   - the hostile files, each refused in words and never a crash: empty; a file that is not a film; a count of pictures over the limit (and over what the bytes can hold); a length that goes past the
//     end; a picture of another size than the first; a picture that is not a PNG; a sound whose length does not match; a film that claims hours; a rate of 0; and a link, a pipe and a folder given as the file.
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string>
#include <vector>

#include "png_film_maker.h"
#include "video_decode.h"
#include "video_drop.h"
#include "video_import.h"

namespace host
{
	void VideoImport_StillMostSecondsForTest(int64_t seconds);   // stand-ins/video_import_linux.cpp, built with OI_VIDEO_IMPORT_TEST
}

using namespace host;

static int videoTestChecksRun = 0, videoTestChecksFailed = 0;

static void VideoTestCheck(bool holds, std::string const &what)
{
	videoTestChecksRun++;

	if (holds)
	{
		printf("  ok %s\n", what.c_str());
	}
	else
	{
		videoTestChecksFailed++;
		printf("  FAILED %s\n", what.c_str());
	}
}

// ---- making films: tests/linux/png_film_maker.h (VideoTestSolidPng, VideoTestFilm)

// The folder the test works in: made by main() with mkdtemp, a new private folder of the test's own. Nothing from the command line, the environment or a file reaches it
// (main() takes no arguments). The helpers here carry the prefix VideoTest so that no other program's helper of the same plain name is taken for them.
static std::string videoTestFolder;

static std::wstring VideoTestWide(std::string const &narrow)
{
	return std::wstring(narrow.begin(), narrow.end());
}

// Writes one file in that folder. The name is always one of the test's own words (three.pngfilm, wide.pngfilm, clip.mp4, target.pngfilm): no name is ever read from outside
static void VideoTestWriteFile(std::string const &name, std::vector<uint8_t> const &bytes)
{
	FILE *file = fopen((videoTestFolder + "/" + name).c_str(), "wb");

	if (file)
	{
		fwrite(bytes.data(), 1, bytes.size(), file);
		fclose(file);
	}
}

// the file through the whole path: read, the ending's content type, then ReadBytes
static VideoImportResult VideoTestReadThrough(std::string const &name, VideoImportFit fit, VideoImportClip *clip, std::string *why)
{
	std::vector<uint8_t> bytes;
	std::wstring const path = VideoTestWide(videoTestFolder + "/" + name);
	VideoImportResult const read = VideoImport_ReadFile(path, &bytes, why);

	if (read != VideoImportResult::Done)
	{
		return read;
	}

	return VideoImport_ReadBytes(bytes, VideoImport_ContentType(path), fit, clip, why);
}

// the film's own bytes straight to ReadBytes (for the hostile ones: no name's ending or file rule in the way)
static VideoImportResult VideoTestReadBytesOf(std::vector<uint8_t> const &bytes, std::string *why)
{
	VideoImportClip clip;

	return VideoImport_ReadBytes(bytes, L"video/taken", VideoImportFit::Fit, &clip, why);
}

int main()
{
	char folderTemplate[] = "/tmp/oi-video-test-XXXXXX";
	char *const made = mkdtemp(folderTemplate);

	if (!made)
	{
		printf("  FAILED a folder for the test could not be made\n");
		return 1;
	}

	videoTestFolder = made;

	puts("A film of three solid pictures (red, green, blue), 15 a second, with 4410 samples of sound:");
	{
		VideoTestWriteFile("three.pngfilm", VideoTestFilm({ VideoTestSolidPng(160, 120, 255, 0, 0), VideoTestSolidPng(160, 120, 0, 255, 0), VideoTestSolidPng(160, 120, 0, 0, 255) }, 15, 4410, 8192));

		VideoImportClip clip;
		std::string why;
		VideoImportResult const done = VideoTestReadThrough("three.pngfilm", VideoImportFit::Fit, &clip, &why);

		VideoTestCheck(done == VideoImportResult::Done && why.empty(), "ReadFile, the ending, and ReadBytes say Done: " + why);
		VideoTestCheck(clip.frameCount == 3 && clip.frames.size() == 3 * (size_t)kVideoImportFrameBytes, "a clip of exactly 3 pictures of 128 x 96 (" + std::to_string(clip.frameCount) + ")");

		bool colours = clip.frames.size() == 3 * (size_t)kVideoImportFrameBytes;
		uint8_t const want[3][3] = { { 255, 0, 0 }, { 0, 255, 0 }, { 0, 0, 255 } };

		for (size_t k = 0; colours && k < 3; k++)
		{
			for (size_t pixel = 0; colours && pixel < (size_t)kVideoImportWidth * kVideoImportHeight; pixel++)
			{
				uint8_t const *at = &clip.frames[k * kVideoImportFrameBytes + pixel * 3];

				colours = at[0] == want[k][0] && at[1] == want[k][1] && at[2] == want[k][2];
			}
		}

		VideoTestCheck(colours, "every pixel of picture 1 is red, of 2 green, of 3 blue (R, G, B, the top row first)");
		VideoTestCheck(clip.sound.size() == 3 * (size_t)kVideoImportSamplesPerFrame && clip.sound16.size() == clip.sound.size(), "the sound is exactly 1470 samples a picture: " + std::to_string(clip.sound.size()));
		VideoTestCheck(!clip.sound.empty() && clip.sound[0] == 128 + 32 && clip.sound[clip.sound.size() - 1] == 128 + 32, "8192 of 16 bits is 8-bit 160 (128 and 32 above silence): " + std::to_string((int)(clip.sound.empty() ? 0 : clip.sound[0])));
		VideoTestCheck(clip.sourceWidth == 160 && clip.sourceHeight == 120, "the source size is the film's");
		VideoTestCheck(clip.length == 200 * (kVideoImportTimeUnitsPerSecond / 1000), "the length is the film's, in 100 ns: " + std::to_string((long long)clip.length));

		VideoImportInfo info;
		std::vector<uint8_t> bytes;

		VideoImport_ReadFile(VideoTestWide(videoTestFolder + "/three.pngfilm"), &bytes, &why);

		VideoImportResult const probed = VideoImport_Probe(bytes, VideoImport_ContentType(VideoTestWide("three.pngfilm")), &info, &why);

		VideoTestCheck(probed == VideoImportResult::Done && info.width == 160 && info.height == 120 && info.hasSound && info.length == clip.length, "the probe says its size, its sound and its length");
	}

	puts("The same pictures through the letterbox directly give the clip's bytes (the plain sums are Windows'):");
	{
		std::vector<uint8_t> const wide = VideoTestSolidPng(160, 90, 10, 200, 30);

		VideoTestWriteFile("wide.pngfilm", VideoTestFilm({ wide }, 15, 0, 0));

		for (int mode = 0; mode < 3; mode++)
		{
			VideoImportFit const fit = mode == 0 ? VideoImportFit::Fit : (mode == 1 ? VideoImportFit::Crop : VideoImportFit::Expand);
			VideoImportClip clip;
			std::string why;
			VideoImportResult const done = VideoTestReadThrough("wide.pngfilm", fit, &clip, &why);
			std::vector<uint8_t> bgra((size_t)160 * 90 * 4);
			std::vector<uint8_t> direct((size_t)kVideoImportFrameBytes);

			for (size_t i = 0; i < (size_t)160 * 90; i++)
			{
				bgra[i * 4] = 30;       // B
				bgra[i * 4 + 1] = 200;  // G
				bgra[i * 4 + 2] = 10;   // R
				bgra[i * 4 + 3] = 255;
			}

			bool const letterboxed = VideoImport_Letterbox(bgra.data(), 160, 90, 160 * 4, 1, 1, fit, direct.data());
			char const *const name = mode == 0 ? "Fit" : (mode == 1 ? "Crop" : "Expand");

			VideoTestCheck(done == VideoImportResult::Done && letterboxed && clip.frameCount == 1 && clip.frames == direct, std::string(name) + ": the clip's picture is the letterbox's own bytes");
			VideoTestCheck(clip.sound.empty() && clip.sound16.empty(), std::string(name) + ": a film with no sound makes a clip with none");

			if (mode == 0)
			{
				// 160 x 90 fitted into 128 x 96: 128 x 72, centred: 12 rows of black above and below, the colour between
				bool bars = true;

				for (int y = 0; y < kVideoImportHeight; y++)
				{
					uint8_t const *const first = &clip.frames[((size_t)y * kVideoImportWidth) * 3];
					bool const black = first[0] == 0 && first[1] == 0 && first[2] == 0;
					bool const colour = first[0] == 10 && first[1] == 200 && first[2] == 30;

					bars = bars && ((y < 12 || y >= 84) ? black : colour);
				}

				VideoTestCheck(bars, "Fit: 12 rows of black above and below a 128 x 72 picture of the colour");
			}
		}
	}

	puts("The still:");
	{
		std::vector<uint8_t> bytes;
		std::string why;

		VideoImport_ReadFile(VideoTestWide(videoTestFolder + "/three.pngfilm"), &bytes, &why);

		std::vector<uint8_t> rgb;
		uint32_t width = 0, height = 0;
		VideoImportResult const second = VideoImport_Still(bytes, L"video/taken", 70 * (kVideoImportTimeUnitsPerSecond / 1000), 4096, &rgb, &width, &height, &why);

		VideoTestCheck(second == VideoImportResult::Done && width == 160 && height == 120 && rgb.size() == (size_t)160 * 120 * 3 && rgb[0] == 0 && rgb[1] == 255 && rgb[2] == 0, "at 70 ms the picture shown is the second (green), 160 x 120, R G B");

		VideoImportResult const small = VideoImport_Still(bytes, L"video/taken", 0, 40, &rgb, &width, &height, &why);

		VideoTestCheck(small == VideoImportResult::Done && width == 40 && height == 30 && rgb.size() == (size_t)40 * 30 * 3 && rgb[0] == 255 && rgb[1] == 0, "at most 40 a side: the first picture (red) made smaller in proportion, 40 x 30");

		VideoImportResult const late = VideoImport_Still(bytes, L"video/taken", 5 * kVideoImportTimeUnitsPerSecond, 4096, &rgb, &width, &height, &why);

		VideoTestCheck(late == VideoImportResult::NotAVideo && !why.empty(), "a time past the end is refused in words: " + why);

		// THE STILL'S GIVE-UP (a film that makes the walk to its picture long): the limit is lowered to -1 s, which any walk has already passed at its first look, and the same still that was taken above is refused
		// in words as too long, with nothing made; with the limit back at 15 s it is taken again (the control: it was the limit that refused it)
		VideoImport_StillMostSecondsForTest(-1);
		rgb.clear();
		VideoImportResult const slow = VideoImport_Still(bytes, L"video/taken", 70 * (kVideoImportTimeUnitsPerSecond / 1000), 4096, &rgb, &width, &height, &why);
		VideoTestCheck(slow == VideoImportResult::TooLong && rgb.empty() && why.find("too far into the film") != std::string::npos, "a still whose walk passes the time limit is refused as too long, in words, with no picture: " + why);
		VideoImport_StillMostSecondsForTest(15);
		VideoImportResult const again = VideoImport_Still(bytes, L"video/taken", 70 * (kVideoImportTimeUnitsPerSecond / 1000), 4096, &rgb, &width, &height, &why);
		VideoTestCheck(again == VideoImportResult::Done && !rgb.empty(), "with the limit back at 15 s the same still is taken (the control)");
	}

	puts("The name's ending:");
	{
		VideoTestCheck(VideoImport_ContentType(VideoTestWide("a.pngfilm")) != nullptr && VideoImport_ContentType(VideoTestWide("B.PngFilm")) != nullptr, ".pngfilm is taken, capitals or not");
		VideoTestCheck(VideoImport_ContentType(VideoTestWide("clip.mp4")) == nullptr && VideoImport_ContentType(VideoTestWide("pngfilm")) == nullptr && VideoImport_ContentType(VideoTestWide("a.pngfilm.txt")) == nullptr, "a .mp4, a name with no ending and a longer ending are not");

		std::vector<uint8_t> bytes;
		std::string why;

		VideoTestWriteFile("clip.mp4", VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3) }, 15, 0, 0));
		VideoTestCheck(VideoImport_ReadFile(VideoTestWide(videoTestFolder + "/clip.mp4"), &bytes, &why) == VideoImportResult::NotAVideoName && why.find(".pngfilm") != std::string::npos, "a .mp4 is refused by name, and the words name what is taken: " + why);

		// the same file dropped on Video mode: the same words after its own front (video_import.h: one place makes them)
		std::wstring dropped;
		std::string dropWhy;
		bool const dropRefused = !VideoDrop_Check({ VideoTestWide(videoTestFolder + "/clip.mp4") }, 1, &dropped, &dropWhy);

		VideoTestCheck(dropRefused && dropWhy.compare(0, 11, "Not taken: ") == 0 && why.compare(0, 14, "Import video: ") == 0 && dropWhy.substr(11) == why.substr(14), "a drop of it says the same words as Import: " + dropWhy);
	}

	puts("The hostile films, each refused in words and never a crash:");
	{
		std::string why;
		std::vector<uint8_t> const good = VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3), VideoTestSolidPng(16, 12, 4, 5, 6) }, 15, 100, 5);

		VideoTestCheck(VideoTestReadBytesOf(good, &why) == VideoImportResult::Done, "the control: the same film unbroken reads");

		VideoTestCheck(VideoTestReadBytesOf(std::vector<uint8_t>(), &why) != VideoImportResult::Done && !why.empty(), "empty: refused: " + why);
		VideoTestCheck(VideoTestReadBytesOf(std::vector<uint8_t>(1, 'P'), &why) != VideoImportResult::Done && !why.empty(), "one byte: refused: " + why);
		VideoTestCheck(VideoTestReadBytesOf(std::vector<uint8_t>(good.begin(), good.begin() + 12), &why) != VideoImportResult::Done && !why.empty(), "12 bytes of a good header and nothing more: refused: " + why);

		std::vector<uint8_t> notAFilm = good;

		notAFilm[0] = 'X';
		VideoTestCheck(VideoTestReadBytesOf(notAFilm, &why) == VideoImportResult::NotAVideo && why.find("PNGF") != std::string::npos, "not a film: its first letters: " + why);

		std::vector<uint8_t> manyPictures = good;

		manyPictures[8] = 0xff; manyPictures[9] = 0xff; manyPictures[10] = 0xff; manyPictures[11] = 0x7f;   // 2^31 - 1 pictures claimed
		VideoTestCheck(VideoTestReadBytesOf(manyPictures, &why) != VideoImportResult::Done && !why.empty(), "a count of pictures over every limit, with bytes for two: refused before anything is made of it: " + why);

		VideoTestCheck(VideoTestReadBytesOf(VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3) }, 15, 0, 0, 3), &why) == VideoImportResult::BadPicture && why.find("picture 2") != std::string::npos, "it says 3 pictures and holds 1: picture 2 is missing: " + why);

		std::vector<uint8_t> past = good;

		past[20] = 0xff; past[21] = 0xff; past[22] = 0xff; past[23] = 0x0f;   // picture 1's length goes far past the end
		VideoTestCheck(VideoTestReadBytesOf(past, &why) == VideoImportResult::BadPicture && why.find("picture 1") != std::string::npos, "a length that goes past the end: " + why);

		VideoTestCheck(VideoTestReadBytesOf(VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3), VideoTestSolidPng(20, 12, 4, 5, 6) }, 15, 0, 0), &why) == VideoImportResult::BadPicture && why.find("picture 2") != std::string::npos && why.find("same size") != std::string::npos,
			"a picture of another size than the first: " + why);

		VideoTestCheck(VideoTestReadBytesOf(VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3), std::vector<uint8_t>(40, 7) }, 15, 0, 0), &why) == VideoImportResult::BadPicture && why.find("picture 2") != std::string::npos, "a picture that is not a PNG: " + why);

		std::vector<uint8_t> wrongSound = good;

		wrongSound.push_back(0);
		wrongSound.push_back(0);
		VideoTestCheck(VideoTestReadBytesOf(wrongSound, &why) == VideoImportResult::BadSound, "a sound whose length is not what the file's end leaves: " + why);

		VideoTestCheck(VideoTestReadBytesOf(VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3) }, 1, 0, 0, 100000), &why) != VideoImportResult::Done && !why.empty(), "100,000 pictures at 1 a second (more than a day): refused: " + why);

		VideoImportClip clip;
		std::string tooLong;
		std::vector<uint8_t> const longFilm = VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3), VideoTestSolidPng(16, 12, 4, 5, 6), VideoTestSolidPng(16, 12, 7, 8, 9) }, 1, 0, 0);

		VideoTestCheck(VideoImport_ReadBytes(longFilm, L"video/taken", VideoImportFit::Fit, &clip, &tooLong, 2) == VideoImportResult::TooLong && !tooLong.empty(), "3 seconds of film with 2 s asked: TooLong, in words: " + tooLong);

		std::vector<uint8_t> noRate = good;

		noRate[12] = 0; noRate[13] = 0; noRate[14] = 0; noRate[15] = 0;
		VideoTestCheck(VideoTestReadBytesOf(noRate, &why) != VideoImportResult::Done && why.find("rate") != std::string::npos, "a rate of 0: " + why);

		VideoTestCheck(VideoTestReadBytesOf(VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3) }, 15, 0, 0, 1), &why) == VideoImportResult::Done, "the control again after all that: a one-picture film reads");
	}

	puts("A link, a pipe and a folder given as the film:");
	{
		std::string why;
		std::vector<uint8_t> bytes;

		VideoTestWriteFile("target.pngfilm", VideoTestFilm({ VideoTestSolidPng(16, 12, 1, 2, 3) }, 15, 0, 0));

		VideoTestCheck(symlink((videoTestFolder + "/target.pngfilm").c_str(), (videoTestFolder + "/link.pngfilm").c_str()) == 0, "the test made a link");
		VideoTestCheck(VideoImport_ReadFile(VideoTestWide(videoTestFolder + "/link.pngfilm"), &bytes, &why) != VideoImportResult::Done && bytes.empty() && !why.empty(), "a link is refused, nothing read: " + why);

		VideoTestCheck(mkfifo((videoTestFolder + "/pipe.pngfilm").c_str(), 0600) == 0, "the test made a pipe");
		VideoTestCheck(VideoImport_ReadFile(VideoTestWide(videoTestFolder + "/pipe.pngfilm"), &bytes, &why) != VideoImportResult::Done && !why.empty(), "a pipe is refused and does not wait: " + why);

		VideoTestCheck(mkdir((videoTestFolder + "/folder.pngfilm").c_str(), 0700) == 0, "the test made a folder");
		VideoTestCheck(VideoImport_ReadFile(VideoTestWide(videoTestFolder + "/folder.pngfilm"), &bytes, &why) != VideoImportResult::Done && !why.empty(), "a folder is refused: " + why);

		VideoTestCheck(VideoImport_ReadFile(VideoTestWide(videoTestFolder + "/missing.pngfilm"), &bytes, &why) != VideoImportResult::Done && !why.empty(), "a file that is not there is refused: " + why);
	}

	// WHAT COULD NOT BE READ, in words (VideoDecode_LostWords, 2026-12-21): a cut or damaged file is imported with what could be read and says what it lost. The info a decoder gives is made
	// here by hand, in the shapes the FFmpeg decoder gives for cut MP4 files (the numbers measured on cut copies of a 6 s clip: at 15 a second it is 90 pictures)
	{
		VideoDecodeInfo whole;

		whole.lengthMs = 6000;
		whole.hasSound = true;
		whole.soundSamples = 132300;
		VideoTestCheck(VideoDecode_LostWords(whole, 90).empty(), "a file read whole: no words");

		VideoDecodeInfo cut = whole;

		cut.lengthMs = 1033;
		cut.declaredLengthMs = 5998;
		cut.hasSound = false;
		cut.soundSamples = 0;
		cut.soundUnread = true;
		std::string const cutWords = VideoDecode_LostWords(cut, 16);
		VideoTestCheck(cutWords == "Imported 16 of 90 pictures, without its sound: the rest of the file could not be read", "pictures and the sound lost: " + cutWords);

		VideoDecodeInfo pictures = whole;

		pictures.lengthMs = 2833;
		pictures.declaredLengthMs = 6000;
		pictures.soundSamples = 84992;          // the sound read runs past the pictures read: it is not "part" of the clip's sound that is missing
		pictures.declaredSoundSamples = 132608;
		std::string const pictureWords = VideoDecode_LostWords(pictures, 43);
		VideoTestCheck(pictureWords == "Imported 43 of 90 pictures: the rest of the file could not be read", "pictures lost, the sound covers what was read: " + pictureWords);

		VideoDecodeInfo sound = whole;

		sound.soundUnread = true;
		sound.hasSound = false;
		sound.soundSamples = 0;
		std::string const soundWords = VideoDecode_LostWords(sound, 90);
		VideoTestCheck(soundWords == "Imported without its sound: the sound could not be read", "only the sound lost: " + soundWords);

		VideoDecodeInfo part = whole;

		part.soundSamples = 19968;
		part.declaredSoundSamples = 132608;
		std::string const partWords = VideoDecode_LostWords(part, 90);
		VideoTestCheck(partWords == "Imported with only part of its sound: the rest of the sound could not be read", "part of the sound lost: " + partWords);

		VideoDecodeInfo shortSound = whole;

		shortSound.soundSamples = 132300 - 1470;   // a sound read in full that ends one picture early (an AAC track and its pictures are not cut to the same sample): not a loss
		shortSound.declaredSoundSamples = 132300;
		VideoTestCheck(VideoDecode_LostWords(shortSound, 90).empty(), "a sound one picture short of the clip is not said to be lost");

		VideoDecodeInfo same = whole;

		same.declaredLengthMs = 6000;   // a declared length that is not more than the length read: nothing lost
		VideoTestCheck(VideoDecode_LostWords(same, 90).empty(), "a declared length no longer than what was read: no words");

		VideoDecodeInfo hostile = whole;

		hostile.lengthMs = 1000;
		hostile.declaredLengthMs = INT64_MAX;   // a decoder that gave an unbounded number: held to the longest read, no sum overflows
		std::string const hostileWords = VideoDecode_LostWords(hostile, 15);
		VideoTestCheck(hostileWords == "Imported 15 of " + std::to_string((long long)(kVideoImportLongestSeconds * kVideoImportFramesPerSecond)) + " pictures: the rest of the file could not be read",
			"an unbounded declared length is held to the longest read: " + hostileWords);
	}

	std::string const clean = std::string("rm -rf ") + videoTestFolder;
	int const cleaned = system(clean.c_str());

	(void)cleaned;
	printf("%s (%d checks, %d failed)\n", videoTestChecksFailed ? "SOME CHECKS FAILED" : "All checks passed", videoTestChecksRun, videoTestChecksFailed);
	return videoTestChecksFailed ? 1 : 0;
}
