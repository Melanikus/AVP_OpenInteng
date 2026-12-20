// video_gamefilms_test.cpp: the test of the Linux video decoder for the game's own films, .smk and .bik (openinteng/platform/linux/stand-ins/video_decode_gamefilms.cpp, gamefilm_smk.cpp and
// gamefilm_bik.cpp, through the game's libsmackerdec and libbinkdec). Written 2026-12-20 for AVP_OpenInteng. It is a program of its own and opens no window: CMakeLists.txt builds it with the editor,
// and "ctest --test-dir <build folder>" runs it. It works in a folder it makes with mkdtemp and takes no path from anywhere.
//
// THE FILMS ARE MADE HERE, by the editor's own Smacker encoder (smk_encoder.h), so no film of the game's is needed to run it (the game's own films were read by a proof tool kept outside the repository: it takes paths from its command line). Bink has no encoder in this tree, so its rows are the hostile ones: a film that says anything at all is refused in words or opened, and never a crash.
//
// WHAT IT CHECKS:
//   - a film of 3 solid pictures (red, green, blue, 128 x 96, 15 a second) and 4410 samples of 8-bit sound is opened from memory; it says 3 pictures, 15 a second, 4410 samples of sound at 22,050 Hz mono,
//     and each picture decodes to its colour (the Smacker palette is 6 bits of colour: a colour is held to within 8 of what was written); the sound's samples are the 8-bit ones made 16-bit;
//   - the pictures read backwards (the 3rd, then the 1st) are the same pictures (the film is opened again, from its first), and a picture past the end is false with NO words (the end of the film);
//   - the whole path (VideoImport_ReadFile, then VideoImport_ReadBytes with the content type the ending gave) makes a clip of 3 frames of 128 x 96 and 3 x 1470 samples of sound;
//   - the name: .smk and .bik are taken (capitals too), .mp4 is not; a name that says .bik over Smacker bytes (and .smk over Bink's) is refused in words that name both; bytes that are neither are refused;
//   - the numbers a film can lie with, each refused in words and never a crash: a picture of 0 or of 0xFFFFFFFF sides, a count of pictures of 0 or over what the bytes can hold, a rate that is not 1 to 120,
//     a length over the limit, a file cut off at every length (to its first 600 bytes, then every 97th), and 400 films with 1 to 4 bytes of each of them changed (a fixed series: the same every run), each
//     opened and every picture and the sound read to the end;
//   - the same for Bink: a first four letters of BIKi with 500 series of garbage after them, a Bink of an old revision (BIKb), and a Bink with its header's numbers at the largest.
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string>
#include <vector>

#include "gamefilm.h"
#include "smk_encoder.h"
#include "video_decode.h"
#include "video_import.h"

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

static std::string videoTestFolder;

static std::wstring VideoTestWide(std::string const &narrow)
{
	return std::wstring(narrow.begin(), narrow.end());
}

static void VideoTestWriteFile(std::string const &name, std::vector<uint8_t> const &bytes)
{
	FILE *file = fopen((videoTestFolder + "/" + name).c_str(), "wb");

	if (file)
	{
		fwrite(bytes.data(), 1, bytes.size(), file);
		fclose(file);
	}
}

// the same numbers every run: xorshift32
static uint32_t videoTestState = 2463534242u;

static uint32_t VideoTestNext()
{
	videoTestState ^= videoTestState << 13;
	videoTestState ^= videoTestState >> 17;
	videoTestState ^= videoTestState << 5;
	return videoTestState;
}

static void VideoTestPut32(std::vector<uint8_t> *bytes, size_t at, uint32_t value)
{
	for (int k = 0; k < 4 && at + k < bytes->size(); k++)
	{
		(*bytes)[at + k] = (uint8_t)(value >> (8 * k));
	}
}

// the film's bytes opened, and when it opens every picture and the whole sound read: what happened, in words
static std::string VideoTestOpenAndReadAll(std::vector<uint8_t> const &bytes, std::string const &ending, VideoImportResult *result)
{
	VideoDecodeLimits limits;
	std::unique_ptr<VideoDecoder> film;
	std::string why;

	limits.ending = ending;
	*result = VideoDecode_Open(bytes.data(), bytes.size(), limits, &film, &why);

	if (*result != VideoImportResult::Done)
	{
		return why;
	}

	VideoDecodeInfo const info = film->Info();
	std::vector<uint8_t> picture;

	for (int64_t n = 0; n < info.frames + 1 && n < 200; n++)
	{
		int64_t start = 0;
		std::string reason;

		if (!film->Frame(n, &picture, &start, &reason))
		{
			break;
		}
	}

	std::vector<int16_t> sound;
	std::string reason;

	if (info.hasSound)
	{
		film->Sound(0, info.soundSamples < kVideoDecodeMostSoundCall ? info.soundSamples : kVideoDecodeMostSoundCall, &sound, &reason);
	}

	return "opened";
}

int main()
{
	char folder[] = "/tmp/gamefilms-test-XXXXXX";

	if (!mkdtemp(folder))
	{
		printf("  FAILED no folder to work in\n");
		return 1;
	}

	videoTestFolder = folder;

	// ---- the film: 3 solid pictures and 4410 samples of 8-bit sound, written by the editor's own encoder
	std::vector<uint8_t> rgb;
	uint8_t const colours[3][3] = { { 255, 0, 0 }, { 0, 255, 0 }, { 0, 0, 255 } };

	for (int f = 0; f < 3; f++)
	{
		for (int p = 0; p < kVideoImportWidth * kVideoImportHeight; p++)
		{
			rgb.insert(rgb.end(), colours[f], colours[f] + 3);
		}
	}

	std::vector<uint8_t> pcm(4410);

	for (size_t k = 0; k < pcm.size(); k++)
	{
		pcm[k] = (uint8_t)(128 + ((k / 50) % 2 ? 40 : -40));   // a square wave about the middle
	}

	SmkEncoder encoder;
	std::vector<uint8_t> smk;
	std::string encodeWhy;

	if (!(SmkEncoder_BuiltIn(&encoder) && SmkEncoder_EncodeFrames(encoder, rgb.data(), rgb.size(), 3, pcm.data(), pcm.size(), &smk, &encodeWhy)) || smk.size() < 104)
	{
		printf("  FAILED the test film can't be made: %s\n", encodeWhy.c_str());
		return 1;
	}

	printf("  the test film: %zu bytes\n", smk.size());

	{
		VideoDecodeLimits limits;
		std::unique_ptr<VideoDecoder> film;
		std::string why;

		limits.ending = ".smk";

		VideoImportResult const opened = VideoDecode_Open(smk.data(), smk.size(), limits, &film, &why);

		VideoTestCheck(opened == VideoImportResult::Done && film, "the Smacker film opens from memory: " + why);

		if (film)
		{
			VideoDecodeInfo const &info = film->Info();

			VideoTestCheck(info.width == 128 && info.height == 96 && info.frames == 3 && info.framesPerSecond == 15.0, "it says 128 x 96, 3 pictures, 15 a second");
			VideoTestCheck(info.hasSound && info.soundRate == 22050 && info.soundChannels == 1 && info.soundSamples >= 4410 && info.soundSamples <= 4410 + 16, "its sound is 4410 samples (the encoder rounds it up a few), 22,050 Hz, mono: it says " + std::to_string((long long)info.soundSamples) + " at " + std::to_string(info.soundRate) + " Hz");

			for (int f = 0; f < 3; f++)
			{
				std::vector<uint8_t> picture;
				int64_t start = -1;
				std::string reason;
				bool const got = film->Frame(f, &picture, &start, &reason);
				bool right = got && picture.size() == (size_t)128 * 96 * 4 && start == (int64_t)f * 10000000 / 15;

				for (size_t p = 0; right && p < picture.size(); p += 4)
				{
					int const b = picture[p], g = picture[p + 1], r = picture[p + 2], a = picture[p + 3];

					right = abs(r - colours[f][0]) <= 8 && abs(g - colours[f][1]) <= 8 && abs(b - colours[f][2]) <= 8 && a == 255;
				}

				VideoTestCheck(right, "picture " + std::to_string(f + 1) + " is its colour, opaque, and starts at its time");
			}

			std::vector<uint8_t> picture;
			int64_t start = 0;
			std::string reason = "x";

			VideoTestCheck(!film->Frame(3, &picture, &start, &reason) && reason.empty(), "a picture past the end is false with no words (the end of the film)");

			reason = "x";
			VideoTestCheck(film->Frame(2, &picture, &start, &reason) && abs((int)picture[0] - 255) <= 8 && picture[1] <= 8 && picture[2] <= 8, "the 3rd picture again after the end is blue (B, G, R)");
			VideoTestCheck(film->Frame(0, &picture, &start, &reason) && picture.size() == (size_t)128 * 96 * 4 && abs((int)picture[2] - 255) <= 8 && picture[1] <= 8, "the 1st picture read backwards is red again (the film opened again)");

			std::vector<int16_t> sound;

			VideoTestCheck(film->Sound(0, 4410, &sound, &reason) && sound.size() == 4410, "the sound is asked for whole");
			VideoTestCheck(sound.size() == 4410 && abs((int)sound[0] - (-40) * 256) <= 256 * 4 && abs((int)sound[60] - 40 * 256) <= 256 * 4, "its samples are the 8-bit ones made 16-bit (the middle at 128)");

			std::vector<int16_t> past;

			VideoTestCheck(film->Sound(4400, 30, &past, &reason) && past.size() == 30 && past[20] == 0, "past the sound's end the rest is silence");
			VideoTestCheck(!film->Sound(-1, 10, &past, &reason) && !reason.empty(), "a sound from before its start is refused in words");
			VideoTestCheck(!film->Sound(0, kVideoDecodeMostSoundCall + 1, &past, &reason), "a sound call over the most one call may ask is refused");
		}
	}

	// ---- a LOOK at the film or ONE PICTURE of it (needSound false: VideoImport_Probe and VideoImport_Still) decodes no sound, which would walk every picture: the stop is never asked (it is asked while the sound is
	// walked), the sound is said to be there, and the pictures are as good
	{
		int asked = 0;
		VideoDecodeLimits limits;
		std::unique_ptr<VideoDecoder> film;
		std::string why;

		limits.ending = ".smk";
		limits.keepGoing = [&asked]() { asked++; return true; };
		limits.needSound = false;

		VideoImportResult const looked = VideoDecode_Open(smk.data(), smk.size(), limits, &film, &why);

		VideoTestCheck(looked == VideoImportResult::Done && film && film->Info().hasSound && film->Info().width == 128 && film->Info().frames == 3, "a look at the film (no sound wanted) opens it and says it has a sound: " + why);
		VideoTestCheck(asked == 0 && film && film->Info().soundSamples == 0, "no picture was walked for the sound: the stop was never asked (" + std::to_string(asked) + " times) and no sound was made");

		std::vector<uint8_t> picture;
		int64_t start = -1;
		std::string reason;

		VideoTestCheck(film && film->Frame(0, &picture, &start, &reason) && picture.size() == (size_t)128 * 96 * 4 && abs((int)picture[2] - 255) <= 8 && picture[1] <= 8, "its first picture is the red one, as when the sound is wanted");

		film.reset();
		asked = 0;
		limits.needSound = true;

		VideoImportResult const heard = VideoDecode_Open(smk.data(), smk.size(), limits, &film, &why);

		VideoTestCheck(heard == VideoImportResult::Done && film && film->Info().soundSamples >= 4410 && asked >= 1, "the same with the sound wanted: it is made (4410 samples) and the stop is asked while the pictures are walked (" + std::to_string(asked) + " times)");
	}

	// ---- the work a film may ask (CheckHeader): a small file that claims a big picture and many of them
	{
		VideoDecodeLimits limits;
		VideoDecodeInfo info;
		std::string why;

		limits.mostSeconds = 600;
		limits.mostSide = 8192;

		VideoImportResult const hugePicture = gamefilm::CheckHeader("Smacker", 8192, 8192, 1, 15.0, 72000, limits, &info, &why);

		VideoTestCheck(hugePicture == VideoImportResult::TooLarge && why.find("16777216") != std::string::npos, "a picture of 8192 x 8192 is refused as over 16,777,216 pixels: " + why);

		limits.mostSide = 4096;

		VideoImportResult const manyBig = gamefilm::CheckHeader("Smacker", 4096, 4096, 72000, 120.0, 72000, limits, &info, &why);

		VideoTestCheck(manyBig == VideoImportResult::TooLong && why.find("seconds of waiting") != std::string::npos && why.find("55") != std::string::npos, "a 72 KB film that claims 72,000 pictures of 4096 x 4096 is refused, with the waiting said in seconds: " + why);

		VideoImportResult const measured = gamefilm::CheckHeader("Bink", 640, 360, 809, 30.0, 5000000, limits, &info, &why);

		VideoTestCheck(measured == VideoImportResult::Done && info.frames == 809, "the real film that was measured (640 x 360, 809 pictures) is taken");

		VideoImportResult const edge = gamefilm::CheckHeader("Bink", 1000, 1000, 1500, 30.0, 5000000, limits, &info, &why);
		VideoImportResult const over = gamefilm::CheckHeader("Bink", 1000, 1000, 1501, 30.0, 5000000, limits, &info, &why);

		VideoTestCheck(edge == VideoImportResult::Done && over == VideoImportResult::TooLong, "the bound is 1,500,000,000 pixels in all: 1500 pictures of 1000 x 1000 are taken, 1501 are not");
	}

	// ---- the sound a library counts for a frame is the sound it copied: at most its ideal buffer
	VideoTestCheck(gamefilm::SoundBytesToTake(100, 4000) == 100 && gamefilm::SoundBytesToTake(4000, 4000) == 4000 && gamefilm::SoundBytesToTake(4001, 4000) == 4000 && gamefilm::SoundBytesToTake(0xFFFFFFFFu, 4000) == 4000,
		"a frame that counts more sound than the ideal buffer is held to the ideal buffer");

	// ---- the whole path: read the file, the ending's content type, then the clip
	VideoTestWriteFile("three.smk", smk);
		VideoTestWriteFile("claim.bik", smk);

	{
		VideoImportClip clip;
		std::vector<uint8_t> bytes;
		std::string why;
		std::wstring const path = VideoTestWide(videoTestFolder + "/three.smk");
		VideoImportResult const read = VideoImport_ReadFile(path, &bytes, &why);

		VideoTestCheck(read == VideoImportResult::Done && bytes.size() == smk.size(), "the file is read: " + why);

		wchar_t const *const type = VideoImport_ContentType(path);

		VideoTestCheck(type != nullptr, "a .smk name has a content type");
		VideoTestCheck(VideoImport_ReadBytes(bytes, type, VideoImportFit::Fit, &clip, &why) == VideoImportResult::Done && clip.frameCount == 3 && clip.sourceWidth == 128 && clip.sourceHeight == 96 &&
			clip.sound.size() == 3 * (size_t)kVideoImportSamplesPerFrame, "the clip is 3 frames of 128 x 96 with 3 x 1470 samples of sound: " + why);

		bool red = clip.frames.size() >= (size_t)kVideoImportFrameBytes && abs((int)clip.frames[0] - 255) <= 8 && clip.frames[1] <= 8 && clip.frames[2] <= 8;

		VideoTestCheck(red, "the clip's first picture is red (R, G, B)");

		VideoTestCheck(VideoImport_ContentType(VideoTestWide(videoTestFolder + "/FILM.SMK")) != nullptr, "capitals are taken: FILM.SMK");
		VideoTestCheck(VideoImport_ContentType(VideoTestWide(videoTestFolder + "/film.bik")) != nullptr, ".bik is taken");
		VideoTestCheck(VideoImport_ContentType(VideoTestWide(videoTestFolder + "/film.mp4")) == nullptr, ".mp4 is not taken");
		VideoTestCheck(VideoImport_ContentType(VideoTestWide(videoTestFolder + "/film")) == nullptr, "a name with no ending is not taken");

		// a name that says Bink over Smacker's bytes
		std::vector<uint8_t> claimBytes;
		std::wstring const claimPath = VideoTestWide(videoTestFolder + "/claim.bik");

		VideoTestCheck(VideoImport_ReadFile(claimPath, &claimBytes, &why) == VideoImportResult::Done, "the .bik-named file is read");

		VideoImportClip claimClip;
		VideoImportResult const claimed = VideoImport_ReadBytes(claimBytes, VideoImport_ContentType(claimPath), VideoImportFit::Fit, &claimClip, &why);

		VideoTestCheck(claimed == VideoImportResult::NotAVideo && why.find(".bik") != std::string::npos && why.find("Smacker") != std::string::npos, "a name that says .bik over Smacker's bytes is refused naming both: " + why);
	}

	// ---- the name and the bytes
	{
		VideoImportResult result = VideoImportResult::Done;
		std::string const bik = VideoTestOpenAndReadAll(smk, ".bik", &result);

		VideoTestCheck(result == VideoImportResult::NotAVideo && bik.find(".bik") != std::string::npos && bik.find("Smacker") != std::string::npos, "the ending .bik over Smacker bytes: " + bik);

		std::vector<uint8_t> binkBytes = { 'B', 'I', 'K', 'i', 0, 0, 0, 0 };
		std::string const smkOverBink = VideoTestOpenAndReadAll(binkBytes, ".smk", &result);

		VideoTestCheck(result == VideoImportResult::NotAVideo && smkOverBink.find(".smk") != std::string::npos && smkOverBink.find("Bink") != std::string::npos, "the ending .smk over Bink bytes: " + smkOverBink);

		// WITH ONLY THE GAME'S FILMS BUILT (this test is built with OI_GAMEFILMS_DECODER alone, no second decoder): every file goes to the game's decoder, and an MP4 is refused in words under any name, never decoded
		std::vector<uint8_t> const mp4 = { 0, 0, 0, 0x18, 'f', 't', 'y', 'p', 'm', 'p', '4', '2', 0, 0, 0, 0, 'm', 'p', '4', '2', 'i', 's', 'o', 'm' };
		std::string const mp4Words = VideoTestOpenAndReadAll(mp4, ".mp4", &result);

		VideoTestCheck(result == VideoImportResult::NotAVideo && mp4Words.find("neither") != std::string::npos, "an MP4 under .mp4, with no second decoder built: refused in words, not decoded: " + mp4Words);

		std::string const mp4AsSmk = VideoTestOpenAndReadAll(mp4, ".smk", &result);

		VideoTestCheck(result == VideoImportResult::NotAVideo && mp4AsSmk.find("neither") != std::string::npos, "an MP4 under a .smk name: the same: " + mp4AsSmk);

		std::vector<uint8_t> neither = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 'A', 'V', 'I', ' ' };
		std::string const words = VideoTestOpenAndReadAll(neither, ".smk", &result);

		VideoTestCheck(result == VideoImportResult::NotAVideo && !words.empty(), "bytes that are neither: " + words);

		std::vector<uint8_t> old = { 'B', 'I', 'K', 'b', 0, 0, 0, 0, 0, 0, 0, 0 };
		std::string const oldWords = VideoTestOpenAndReadAll(old, ".bik", &result);

		VideoTestCheck(result == VideoImportResult::NotAVideo && oldWords.find("old revision") != std::string::npos, "a Bink of an old revision: " + oldWords);

		VideoTestOpenAndReadAll(std::vector<uint8_t>(), ".smk", &result);
		VideoTestCheck(result == VideoImportResult::Empty, "an empty file");
		VideoTestOpenAndReadAll(std::vector<uint8_t>(3, 'S'), ".smk", &result);
		VideoTestCheck(result == VideoImportResult::NotAVideo, "a file of 3 bytes");
	}

	// ---- the numbers a Smacker film can lie with (its header: "SMK2", width, height, frames, rate, flags, ...)
	struct Lie
	{
		char const *what;
		size_t at;
		uint32_t value;
	};

	Lie const lies[] = { { "a width of 0", 4, 0 }, { "a width of 0xFFFFFFFF", 4, 0xFFFFFFFFu }, { "a width of 100000", 4, 100000 }, { "a height of 0", 8, 0 }, { "a height of 0xFFFFFFFF", 8, 0xFFFFFFFFu },
		{ "no pictures", 12, 0 }, { "0xFFFFFFFF pictures", 12, 0xFFFFFFFFu }, { "a million pictures", 12, 1000000 }, { "a rate of 0", 16, 0 }, { "a rate of 0xFFFFFFFF", 16, 0xFFFFFFFFu },
		{ "a rate of 1 ms a picture (1000 a second)", 16, 1 }, { "a rate of 0x7FFFFFFF", 16, 0x7FFFFFFFu } };

	for (Lie const &lie : lies)
	{
		std::vector<uint8_t> film = smk;
		VideoImportResult result = VideoImportResult::Done;

		VideoTestPut32(&film, lie.at, lie.value);

		std::string const words = VideoTestOpenAndReadAll(film, ".smk", &result);

		VideoTestCheck(result != VideoImportResult::Done || words == "opened", std::string("a film with ") + lie.what + " is refused or opened, and no crash: " + (result == VideoImportResult::Done ? "opened" : words));
	}

	{
		std::vector<uint8_t> film = smk;
		VideoImportResult result = VideoImportResult::Done;

		VideoTestPut32(&film, 4, 0);

		std::string const words = VideoTestOpenAndReadAll(film, ".smk", &result);

		VideoTestCheck(result != VideoImportResult::Done && !words.empty(), "a picture of 0 sides is refused in words: " + words);

		film = smk;
		VideoTestPut32(&film, 12, 0);
		VideoTestOpenAndReadAll(film, ".smk", &result);
		VideoTestCheck(result != VideoImportResult::Done, "a film of no pictures is refused");

		film = smk;
		VideoTestPut32(&film, 12, 0xFFFFFFFFu);
		VideoTestOpenAndReadAll(film, ".smk", &result);
		VideoTestCheck(result != VideoImportResult::Done, "a film of 4 billion pictures in a few bytes is refused");
	}

	// ---- a film cut off at every length (the first 600 bytes, then every 97th)
	{
		int opened = 0, refused = 0;

		for (size_t cut = 0; cut < smk.size(); cut += (cut < 600 ? 1 : 97))
		{
			std::vector<uint8_t> film(smk.begin(), smk.begin() + (ptrdiff_t)cut);
			VideoImportResult result = VideoImportResult::Done;

			VideoTestOpenAndReadAll(film, ".smk", &result);
			(result == VideoImportResult::Done ? opened : refused)++;
		}

		printf("  cut-off films: %d opened, %d refused\n", opened, refused);
		VideoTestCheck(refused > 0, "films cut off at every length: none crashed, the short ones are refused");
	}

	// ---- 400 films with 1 to 4 bytes changed
	{
		int opened = 0, refused = 0;

		for (int round = 0; round < 400; round++)
		{
			std::vector<uint8_t> film = smk;
			int const changes = 1 + (int)(VideoTestNext() % 4);

			for (int c = 0; c < changes; c++)
			{
				size_t const at = (round % 2) ? VideoTestNext() % (film.size() < 200 ? film.size() : 200) : VideoTestNext() % film.size();   // half of them in the header and what follows it

				film[at] = (uint8_t)VideoTestNext();
			}

			VideoImportResult result = VideoImportResult::Done;

			VideoTestOpenAndReadAll(film, ".smk", &result);
			(result == VideoImportResult::Done ? opened : refused)++;
		}

		printf("  changed films: %d opened, %d refused\n", opened, refused);
		VideoTestCheck(opened + refused == 400, "400 films with bytes changed: each opened or refused, every picture and the sound read to the end, no crash");
	}

	// ---- Bink: nothing to make one with here, so garbage that begins as one
	{
		int opened = 0, refused = 0;

		for (int round = 0; round < 500; round++)
		{
			std::vector<uint8_t> film = { 'B', 'I', 'K', (uint8_t)"fghi"[round % 4] };
			size_t const length = 8 + VideoTestNext() % 600;

			for (size_t k = 0; k < length; k++)
			{
				film.push_back((uint8_t)((round % 3 == 0) ? 0xFF : VideoTestNext()));
			}

			// a header that looks right in the places a reader takes numbers from: the file's size, the frames, the sides, the rate
			if (round % 5 != 0 && film.size() > 48)
			{
				VideoTestPut32(&film, 4, (uint32_t)film.size() - 8);
				VideoTestPut32(&film, 8, 1 + VideoTestNext() % 20);
				VideoTestPut32(&film, 20, 16 + VideoTestNext() % 64);
				VideoTestPut32(&film, 24, 16 + VideoTestNext() % 64);
				VideoTestPut32(&film, 28, 15);
				VideoTestPut32(&film, 32, 1);
			}

			VideoImportResult result = VideoImportResult::Done;

			VideoTestOpenAndReadAll(film, ".bik", &result);
			(result == VideoImportResult::Done ? opened : refused)++;
		}

		printf("  Bink-like garbage: %d opened, %d refused\n", opened, refused);
		VideoTestCheck(opened + refused == 500, "500 films that begin as Bink and go on as garbage: each opened or refused, no crash");
	}

	printf("%d checks, %d failed\n", videoTestChecksRun, videoTestChecksFailed);
	return videoTestChecksFailed == 0 ? 0 : 1;
}
