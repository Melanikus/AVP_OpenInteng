// video_film_golden_test.cpp: THE SAME FILM ON BOTH SYSTEMS. Written 2026-12-20 for AVP_OpenInteng. The Windows editor reads a video through Media Foundation, the Linux editor through its own decoder, but
// the rest of the way to the film file is shared C: the plain sums (video_import_plain.cpp: the letterbox, the sound's sums), the sound's level (video_make.cpp) and the Smacker encoder (libsmackerenc).
// This test makes ONE clip, three solid pictures (red, green, blue, 160 x 120) and 4410 samples of sound, then levels its sound as Video mode does and encodes it as the editor saves a film, and says
// the SHA-256 of the CLIP'S BYTES and of the FILM'S BYTES. The same two numbers are written in this file as the GOLDEN ones: whichever system runs the test must give them. So when the Windows
// editor and the Linux editor are given the same pictures, the film each writes is the same film (or this test is red, and says on which level).
//   - On Windows the clip is made from the pictures' pixels through the same plain calls the Linux import makes it with (no decoder is in the way of a test made of pixels).
//   - On Linux the clip is what VideoImport_ReadBytes makes from a PNG film (stand-ins/video_decode_pngfilm.cpp) of the same three pictures: the whole import path.
// THE LEVELS, the strictest first (a failure of a level says which is the first to differ): 1. the clip's picture and sound bytes; 2. the written film's bytes (its SHA-256). A third level, the
// two films decoded by libsmackerdec and compared picture by picture, is for a difference: it is not needed while the second holds.
// The plain sums use doubles (the letterbox averages) and the Windows editor is 32-bit while the Linux one may be 64-bit: equal is the claim this test makes, not an assumption.
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "smk_encoder.h"
#include "video_import.h"
#include "video_make.h"

#ifndef _WIN32
#include "linux/png_film_maker.h"
#endif

using namespace host;

// THE GOLDEN NUMBERS (made by this test on Windows, the first system, 2026-12-20): while a string is empty the test is red and prints what this system made
static char const kGoldenClip[] = "943b47c3a37d4fe5849414b0a1d77539177472277a955d017aeb3b58faa793f6";
static char const kGoldenFilm[] = "d4a7f97bd435ed7dfde4dfebbed13002aeafe14802dd092a608abaf180bfc810";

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

// ---- SHA-256 (FIPS 180-4), the plain way: nothing here is fast, and nothing needs to be ----------------------------------------------------------------------------------------------------

namespace
{
	uint32_t VideoTestRotr(uint32_t x, int n)
	{
		return (x >> n) | (x << (32 - n));
	}

	std::string VideoTestSha256(std::vector<uint8_t> const &data)
	{
		static uint32_t const k[64] = { 0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe,
			0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147,
			0x06ca6351, 0x14292967, 0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624,
			0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb,
			0xbef9a3f7, 0xc67178f2 };
		uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
		std::vector<uint8_t> message = data;
		uint64_t const bits = (uint64_t)data.size() * 8;

		message.push_back(0x80);

		while (message.size() % 64 != 56)
		{
			message.push_back(0);
		}

		for (int i = 7; i >= 0; i--)
		{
			message.push_back((uint8_t)(bits >> (i * 8)));
		}

		for (size_t block = 0; block < message.size(); block += 64)
		{
			uint32_t w[64];

			for (int i = 0; i < 16; i++)
			{
				w[i] = ((uint32_t)message[block + i * 4] << 24) | ((uint32_t)message[block + i * 4 + 1] << 16) | ((uint32_t)message[block + i * 4 + 2] << 8) | message[block + i * 4 + 3];
			}

			for (int i = 16; i < 64; i++)
			{
				uint32_t const s0 = VideoTestRotr(w[i - 15], 7) ^ VideoTestRotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
				uint32_t const s1 = VideoTestRotr(w[i - 2], 17) ^ VideoTestRotr(w[i - 2], 19) ^ (w[i - 2] >> 10);

				w[i] = w[i - 16] + s0 + w[i - 7] + s1;
			}

			uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4], f = h[5], g = h[6], hh = h[7];

			for (int i = 0; i < 64; i++)
			{
				uint32_t const s1 = VideoTestRotr(e, 6) ^ VideoTestRotr(e, 11) ^ VideoTestRotr(e, 25);
				uint32_t const ch = (e & f) ^ (~e & g);
				uint32_t const t1 = hh + s1 + ch + k[i] + w[i];
				uint32_t const s0 = VideoTestRotr(a, 2) ^ VideoTestRotr(a, 13) ^ VideoTestRotr(a, 22);
				uint32_t const maj = (a & b) ^ (a & c) ^ (b & c);
				uint32_t const t2 = s0 + maj;

				hh = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
			}

			h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; h[5] += f; h[6] += g; h[7] += hh;
		}

		char hex[65];

		for (int i = 0; i < 8; i++)
		{
			snprintf(hex + i * 8, 9, "%08x", h[i]);
		}

		return hex;
	}

	// The clip of this test: three solid pictures (red, green, blue), 160 x 120, 15 a second, and 4410 samples of sound (3 x 1470)
	bool VideoTestMakeTheClip(VideoImportClip *clip, std::string *why)
	{
#ifdef _WIN32
		uint8_t const colours[3][3] = { { 255, 0, 0 }, { 0, 255, 0 }, { 0, 0, 255 } };

		for (int k = 0; k < 3; k++)
		{
			std::vector<uint8_t> bgra((size_t)160 * 120 * 4);
			std::vector<uint8_t> fitted((size_t)kVideoImportFrameBytes);

			for (size_t i = 0; i < (size_t)160 * 120; i++)
			{
				bgra[i * 4] = colours[k][2];
				bgra[i * 4 + 1] = colours[k][1];
				bgra[i * 4 + 2] = colours[k][0];
				bgra[i * 4 + 3] = 255;
			}

			if (!VideoImport_Letterbox(bgra.data(), 160, 120, 160 * 4, 1, 1, VideoImportFit::Fit, fitted.data()))
			{
				*why = "the letterbox refused a picture";
				return false;
			}

			clip->frames.insert(clip->frames.end(), fitted.begin(), fitted.end());
			clip->frameCount++;
		}

		clip->sound16.assign((size_t)3 * kVideoImportSamplesPerFrame, 8192);
		VideoImport_SoundTo8(clip->sound16.data(), clip->sound16.size(), &clip->sound);
		return true;
#else
		std::vector<uint8_t> const film = VideoTestFilm({ VideoTestSolidPng(160, 120, 255, 0, 0), VideoTestSolidPng(160, 120, 0, 255, 0), VideoTestSolidPng(160, 120, 0, 0, 255) }, 15, 4410, 8192);

		return VideoImport_ReadBytes(film, L"video/taken", VideoImportFit::Fit, clip, why) == VideoImportResult::Done;
#endif
	}
}

int main()
{
	VideoImportClip clip;
	std::string why;

	VideoTestCheck(VideoTestMakeTheClip(&clip, &why) && clip.frameCount == 3 && clip.frames.size() == 3 * (size_t)kVideoImportFrameBytes && clip.sound.size() == 3 * (size_t)kVideoImportSamplesPerFrame, "the clip is made: 3 pictures of 128 x 96 and 4410 samples of sound " + why);

	// the sound's level, as Video mode brings it to AvP's own (video_make.cpp): doubles, the first place a 32-bit and a 64-bit program could part
	std::string levelWords;

	VideoMake_Level(&clip, kVideoMakeStockLevel, 0.0, &levelWords);

	std::vector<uint8_t> clipBytes = clip.frames;

	clipBytes.insert(clipBytes.end(), clip.sound.begin(), clip.sound.end());

	std::string const clipSha = VideoTestSha256(clipBytes);

	printf("  clip: %zu picture bytes + %zu sound bytes, sha256 %s (%s)\n", clip.frames.size(), clip.sound.size(), clipSha.c_str(), levelWords.c_str());

	// the film as the editor saves it (smk_encoder.h: the built-in encoder, the frames read where they are held)
	SmkEncoder encoder;
	std::vector<uint8_t> smk;
	std::string encodeWhy;
	bool const encoded = SmkEncoder_BuiltIn(&encoder) && SmkEncoder_EncodeFrames(encoder, clip.frames.data(), clip.frames.size(), clip.frameCount, clip.sound.data(), clip.sound.size(), &smk, &encodeWhy);

	VideoTestCheck(encoded && smk.size() > 104, "the film is written (the built-in encoder): " + std::to_string(smk.size()) + " bytes " + encodeWhy);

	std::string const filmSha = VideoTestSha256(smk);

	printf("  film: %zu bytes, sha256 %s\n", smk.size(), filmSha.c_str());

	if (strlen(kGoldenClip) != 64)
	{
		VideoTestCheck(false, "LEVEL 1, the clip's bytes: no golden number is written in this test yet (this system made " + clipSha + ")");
	}
	else
	{
		VideoTestCheck(clipSha == kGoldenClip, "LEVEL 1, the clip's picture and sound bytes are the golden ones (" + clipSha + ")");
	}

	if (strlen(kGoldenFilm) != 64)
	{
		VideoTestCheck(false, "LEVEL 2, the written film's bytes: no golden number is written in this test yet (this system made " + filmSha + ")");
	}
	else
	{
		VideoTestCheck(filmSha == kGoldenFilm, "LEVEL 2, the written film's SHA-256 is the golden one (" + filmSha + ")");
	}

	printf("%s (%d checks, %d failed)\n", videoTestChecksFailed ? "SOME CHECKS FAILED" : "All checks passed", videoTestChecksRun, videoTestChecksFailed);
	return videoTestChecksFailed ? 1 : 0;
}
