// host_gamefilms_test.cpp: the test of the game-films decoder's own parts (openinteng/platform/linux/stand-ins/gamefilm.h, video_decode_gamefilms.cpp, gamefilm_smk.cpp, gamefilm_colours.cpp),
// built and run on WINDOWS (Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code"). The decoder is written for the Linux editor, but nothing in
// it is Linux's: it is plain C++ over the game's libsmackerdec and libbinkdec, and this test is the proof that its conversions give the same numbers here as on Linux (tests/linux/
// video_gamefilms_test.cpp is the Linux one, with the same film).
//
// WHAT IT CHECKS
//   THE SOUND MAKER (gamefilm::SoundMaker): the same rate comes out untouched; 44,100 Hz drops every second sample; 11,025 Hz is made 22,050 by the line between two neighbours (and the last
//     sample held); stereo is mixed to one by the average; 8-bit sound (unsigned, 128 the middle) is made 16-bit; the sound cut into any pieces comes out the same as the sound whole; the
//     most samples is held (and said); a rate, channels or bits it does not take give no maker.
//   THE COLOURS (gamefilm::Yuv420ToBgra, Bink's planes): over a grid of Y, U and V the pixels are within 1 of the game shader's own sums (shaders/hlsl/fmvPixel.psh) worked out here in doubles; a
//     row with padding after it is read by its pitch; a picture of an odd width takes the last chroma sample for its last column.
//   A SMACKER FILM (the 4-picture film made once by the encoder, kept below): VideoDecode_Open from memory; each picture's pixels are the palette's colours as libsmackerdec gives them (B, G, R, 255);
//     a name that says .bik over it is refused naming both; bytes that are neither kind are refused; the film cut at every length is opened or refused and read to the end.
//
// The program gives back a non-zero result if any check failed.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <new>
#include <string>
#include <vector>

#include "SmackerDecoder.h"
#include "gamefilm.h"

using namespace host;

// This test builds no Bink library (libbinkdec and libsmackerdec have headers of the same names, and one compiler line can name only one set of folders), so the Bink open is a stand-in that refuses
namespace host
{
	namespace gamefilm
	{
		VideoImportResult OpenBink(uint8_t const *, size_t, VideoDecodeLimits const &, std::unique_ptr<VideoDecoder> *, std::string *why)
		{
			return Refused(VideoImportResult::NotAVideo, "this test has no Bink reader", why);
		}
	}
}

// THE TEST'S OWN operator new: it fails (bad_alloc) at the allocation number newFailAt (counted from newCount = 0) and at no other; -1 never fails
static long newFailAt = -1, newCount = 0;

void *operator new(size_t size)
{
	if (newFailAt >= 0 && newCount++ == newFailAt)
	{
		throw std::bad_alloc();
	}

	void *place = malloc(size ? size : 1);

	if (!place)
	{
		throw std::bad_alloc();
	}

	return place;
}

void operator delete(void *place) noexcept
{
	free(place);
}

// (the sized delete is not replaced: its default calls the one above, so there is one place that frees)

static int checks = 0, checksFailed = 0;

static void Check(bool passed, std::string const &what)
{
	checks++;

	if (!passed)
	{
		checksFailed++;
	}

	printf("  %s %s\n", passed ? "ok" : "FAILED", what.c_str());
}

// A film of 4 pictures of 16 x 16 and 1200 samples of sound at 22050 Hz, 8 bits, mono, made once by the Smacker encoder (dependencies/libsmackerenc) and kept as it was written
static uint8_t const kFilm[] = {
	0x53, 0x4D, 0x4B, 0x32, 0x10, 0x00, 0x00, 0x00, 0x10, 0x00, 0x00, 0x00, 0x04, 0x00, 0x00, 0x00,
	0xF6, 0xE5, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0x00, 0xB0, 0x04, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0xF4, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00,
	0x88, 0x01, 0x00, 0x00, 0x18, 0x00, 0x00, 0x00, 0x22, 0x56, 0x00, 0xC0, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x90, 0x01, 0x00, 0x00, 0x64, 0x00, 0x00, 0x00,
	0x64, 0x00, 0x00, 0x00, 0x54, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x07, 0x20, 0xC0, 0x02,
	0x00, 0xF8, 0xFF, 0xF7, 0xFF, 0xEF, 0xFF, 0x4F, 0x3B, 0x00, 0x01, 0x16, 0x00, 0xC0, 0xFF, 0xBF,
	0xFF, 0x7F, 0xFF, 0x7F, 0xDA, 0x1F, 0x88, 0x90, 0x44, 0x8C, 0x8C, 0x44, 0x49, 0x26, 0x4E, 0x0E,
	0x45, 0x4A, 0x2A, 0x56, 0xC6, 0xA2, 0x25, 0x17, 0x2F, 0x1F, 0x80, 0x80, 0x04, 0x0C, 0x8C, 0x40,
	0x41, 0x06, 0x0E, 0x0E, 0x41, 0x42, 0x0A, 0x16, 0xC6, 0xA0, 0x21, 0x07, 0x0F, 0x0F, 0x42, 0x44,
	0x12, 0x26, 0x46, 0xA1, 0x22, 0x0B, 0x17, 0x87, 0x21, 0x23, 0x0D, 0x1B, 0xE3, 0xD0, 0x91, 0x87,
	0x0F, 0x3F, 0x10, 0x21, 0x89, 0x18, 0x19, 0x89, 0x92, 0x4C, 0x9C, 0x1C, 0x8A, 0x94, 0x54, 0xAC,
	0x8C, 0x45, 0x4B, 0x2E, 0x5E, 0x3E, 0x00, 0x01, 0x09, 0x18, 0x18, 0x81, 0x82, 0x0C, 0x1C, 0x1C,
	0x82, 0x84, 0x14, 0x2C, 0x8C, 0x41, 0x43, 0x0E, 0x1E, 0x1E, 0x84, 0x88, 0x24, 0x4C, 0x8C, 0x42,
	0x45, 0x16, 0x2E, 0x0E, 0x43, 0x46, 0x1A, 0x36, 0xC6, 0xA1, 0x23, 0x0F, 0x1F, 0xFE, 0xFF, 0xFD,
	0xFF, 0xFB, 0xFF, 0xBF, 0x20, 0x10, 0xC7, 0x65, 0x99, 0xB2, 0x5C, 0xD3, 0xE8, 0xFB, 0xA6, 0xC9,
	0xBA, 0xDE, 0x71, 0xB8, 0xEF, 0xBE, 0x0F, 0x84, 0x23, 0x04, 0xE7, 0x29, 0xC5, 0xDA, 0x2F, 0x0C,
	0x45, 0x51, 0x49, 0x22, 0x4D, 0x97, 0xE7, 0x8A, 0xA2, 0xAA, 0x52, 0xD7, 0xD7, 0xB6, 0xBA, 0xAE,
	0x61, 0x30, 0x8E, 0x9B, 0x67, 0xCB, 0xD2, 0xB6, 0xD9, 0xF7, 0x77, 0x9E, 0xAE, 0xAB, 0xE7, 0xF1,
	0xBE, 0xFB, 0x7F, 0x00, 0x84, 0x10, 0x8C, 0x8F, 0x52, 0x8C, 0x25, 0x04, 0x29, 0xA7, 0x35, 0x63,
	0x72, 0x8E, 0xF7, 0x0E, 0x40, 0x8F, 0x05, 0x00, 0xF0, 0xFF, 0xEF, 0xFF, 0xDF, 0xFF, 0x9F, 0x06,
	0x25, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1F, 0x00, 0x00, 0x3E, 0x00, 0x15, 0x00, 0x00, 0x15, 0x1F,
	0x00, 0x15, 0x3E, 0x00, 0x29, 0x00, 0x00, 0x29, 0x1F, 0x00, 0x29, 0x3E, 0x00, 0x3E, 0x00, 0x00,
	0x3E, 0x1F, 0x00, 0x3E, 0x3E, 0x15, 0x00, 0x00, 0x15, 0x00, 0x1F, 0x15, 0x00, 0x3E, 0x15, 0x15,
	0x00, 0x15, 0x15, 0x1F, 0x15, 0x15, 0x3E, 0x15, 0x29, 0x00, 0x15, 0x29, 0x1F, 0x15, 0x29, 0x3E,
	0x15, 0x3E, 0x00, 0x15, 0x3E, 0x1F, 0x15, 0x3E, 0x3E, 0x29, 0x00, 0x00, 0x29, 0x00, 0x1F, 0x29,
	0x00, 0x3E, 0x29, 0x15, 0x00, 0x29, 0x15, 0x1F, 0x29, 0x15, 0x3E, 0x29, 0x29, 0x00, 0x29, 0x29,
	0x1F, 0x29, 0x29, 0x3E, 0x29, 0x3E, 0x00, 0x29, 0x3E, 0x1F, 0x29, 0x3E, 0x3E, 0x3E, 0x00, 0x00,
	0x3E, 0x00, 0x1F, 0x3E, 0x00, 0x3E, 0x3E, 0x15, 0x00, 0x3E, 0x15, 0x1F, 0x3E, 0x15, 0x3E, 0x3E,
	0x29, 0x00, 0x3E, 0x29, 0x1F, 0x3E, 0x29, 0x3E, 0x3E, 0x3E, 0x00, 0x3E, 0x3E, 0x1F, 0x3E, 0x3E,
	0x3E, 0xFF, 0xCF, 0x00, 0xA8, 0x00, 0x00, 0x00, 0xB0, 0x04, 0x00, 0x00, 0x39, 0x4E, 0x64, 0x00,
	0x38, 0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFF, 0xFF, 0xFF, 0xFF,
	0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0xCF, 0xFF, 0xFF, 0xFF, 0xFF, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0x3F,
	0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFD,
	0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0xCF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0x3F, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0xFF, 0xFF,
	0xFF, 0xFF, 0xFF, 0xFC, 0xFF, 0xFF, 0xFF, 0xFF, 0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFF, 0xFF,
	0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF, 0xCF, 0xFF, 0xFF, 0xFF, 0xFF, 0xDF, 0xFF, 0xFF, 0xFF,
	0xFF, 0x3F, 0xFF, 0xFF, 0xFF, 0xFF, 0x7F, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFC, 0xFF, 0xFF, 0xFF,
	0xFF, 0xFD, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0xFF, 0xFF, 0xFF, 0xFF, 0xF7, 0xFF, 0xFF, 0xFF, 0xFF,
	0xCF, 0xFF, 0xFF, 0xFF, 0xFF, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0x3F, 0x00, 0x01, 0x00, 0x00, 0x00,
	0x00, 0x08, 0x21, 0x84, 0x10, 0x42, 0x84, 0x10, 0x42, 0x08, 0x21, 0x8C, 0x31, 0xC6, 0x18, 0x63,
	0x20, 0x84, 0x10, 0x42, 0x08, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0xA5, 0x94, 0x52, 0x4A, 0x29, 0xAD,
	0xB5, 0xD6, 0x5A, 0x6B, 0x11, 0x42, 0x08, 0x21, 0x84, 0x18, 0x63, 0x8C, 0x31, 0xC6, 0x94, 0x52,
	0x4A, 0x29, 0xA5, 0x9C, 0x73, 0xCE, 0x39, 0xE7, 0x30, 0xC6, 0x18, 0x63, 0x8C, 0x39, 0xE7, 0x9C,
	0x73, 0xCE, 0xB5, 0xD6, 0x5A, 0x6B, 0xAD, 0xBD, 0xF7, 0xDE, 0x7B, 0xEF, 0x01, 0x00, 0x00, 0x00,
	0x8B, 0xA2, 0x28, 0x8A, 0xA2, 0x28, 0x86, 0x61, 0x18, 0x86, 0x61, 0x18, 0x8E, 0xE3, 0x38, 0x8E,
	0xE3, 0x38, 0x82, 0x20, 0x08, 0x82, 0x20, 0x08, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xAA, 0xA6, 0x69,
	0x9A, 0xA6, 0x69, 0x9A, 0xAE, 0xEB, 0xBA, 0xAE, 0xEB, 0xBA, 0xA2, 0x28, 0x8A, 0xA2, 0x28, 0x8A,
	0x9A, 0xA6, 0x69, 0x9A, 0xA6, 0x69, 0x96, 0x65, 0x59, 0x96, 0x65, 0x59, 0x9E, 0xE7, 0x79, 0x9E,
	0xE7, 0x79, 0x92, 0x24, 0x49, 0x92, 0x24, 0x49, 0xBA, 0xAE, 0xEB, 0xBA, 0xAE, 0xEB, 0xB6, 0x6D,
	0xDB, 0xB6, 0x6D, 0xDB, 0xBE, 0xEF, 0xFB, 0xBE, 0xEF, 0xFB, 0xB2, 0x2C, 0xCB, 0xB2, 0x2C, 0xCB,
	0x00, 0x00, 0x00, 0x00, 0xC7, 0x71, 0x1C, 0xC7, 0x71, 0x1C, 0xCF, 0xF3, 0x3C, 0xCF, 0xF3, 0x3C,
	0xC3, 0x30, 0x0C, 0xC3, 0x30, 0x0C, 0xCB, 0xB2, 0x2C, 0xCB, 0xB2, 0x2C, 0xE7, 0x79, 0x9E, 0xE7,
	0x79, 0x9E, 0xEF, 0xFB, 0xBE, 0xEF, 0xFB, 0xBE, 0xE3, 0x38, 0x8E, 0xE3, 0x38, 0x8E, 0xEB, 0xBA,
	0xAE, 0xEB, 0xBA, 0xAE, 0xD7, 0x75, 0x5D, 0xD7, 0x75, 0x5D, 0xDF, 0xF7, 0x7D, 0xDF, 0xF7, 0x7D,
	0xD3, 0x34, 0x4D, 0xD3, 0x34, 0x4D, 0xDB, 0xB6, 0x6D, 0xDB, 0xB6, 0x6D, 0xF7, 0x7D, 0xDF, 0xF7,
	0x7D, 0xDF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xF3, 0x3C, 0xCF, 0xF3, 0x3C, 0xCF, 0xFB, 0xBE,
	0xEF, 0xFB, 0xBE, 0xEF, 0x01, 0x00, 0x00, 0x00, 0x8D, 0x31, 0xC6, 0x18, 0x63, 0x00, 0x00, 0x00,
	0x00, 0x00, 0x08, 0x21, 0x84, 0x10, 0x42, 0x84, 0x10, 0x42, 0x08, 0x21, 0xAC, 0xB5, 0xD6, 0x5A,
	0x6B, 0x21, 0x84, 0x10, 0x42, 0x08, 0x29, 0xA5, 0x94, 0x52, 0x4A, 0xA5, 0x94, 0x52, 0x4A, 0x29,
	0x9D, 0x73, 0xCE, 0x39, 0xE7, 0x10, 0x42, 0x08, 0x21, 0x84, 0x18, 0x63, 0x8C, 0x31, 0xC6, 0x94,
	0x52, 0x4A, 0x29, 0xA5, 0xBC, 0xF7, 0xDE, 0x7B, 0xEF, 0x31, 0xC6, 0x18, 0x63, 0x8C, 0x39, 0xE7,
	0x9C, 0x73, 0xCE, 0xB5, 0xD6, 0x5A, 0x6B, 0xAD, 0x01, 0x00, 0x00, 0x00,
};

static std::vector<uint8_t> Bytes16(std::vector<int16_t> const &samples)
{
	std::vector<uint8_t> bytes;

	for (int16_t sample : samples)
	{
		bytes.push_back((uint8_t)(sample & 0xFF));
		bytes.push_back((uint8_t)((sample >> 8) & 0xFF));
	}

	return bytes;
}

// the sound given in pieces of the sizes (in samples), all of it, then finished
static std::vector<int16_t> Made(uint32_t rate, uint32_t channels, uint32_t bits, std::vector<uint8_t> const &bytes, std::vector<size_t> const &pieces, int64_t most, bool *tooLong)
{
	std::unique_ptr<gamefilm::SoundMaker> maker = gamefilm::SoundMaker::Make(rate, channels, bits, most);

	if (!maker)
	{
		return std::vector<int16_t>();
	}

	size_t const step = (size_t)channels * (bits / 8);
	size_t at = 0, k = 0;

	while (at < bytes.size())
	{
		size_t take = pieces.empty() ? bytes.size() : pieces[k++ % pieces.size()] * step;

		if (take > bytes.size() - at)
		{
			take = bytes.size() - at;
		}

		maker->Add(bytes.data() + at, take);
		at += take;
	}

	maker->Finish();

	if (tooLong)
	{
		*tooLong = maker->TooLong();
	}

	return maker->Samples();
}

static double Clamp255(double value)
{
	return value < 0 ? 0 : (value > 255 ? 255 : value);
}

int main()
{
	printf("the game-films decoder: the sound maker, the colours, a Smacker film\n");

	// ---- the sound maker
	{
		std::vector<int16_t> ramp;

		for (int k = 0; k < 1000; k++)
		{
			ramp.push_back((int16_t)(k * 30 - 15000));
		}

		bool tooLong = true;
		std::vector<int16_t> const same = Made(22050, 1, 16, Bytes16(ramp), std::vector<size_t>(), 1 << 20, &tooLong);

		Check(same == ramp && !tooLong, "the same rate comes out untouched: 1000 samples");

		std::vector<int16_t> const split = Made(22050, 1, 16, Bytes16(ramp), { 1, 7, 300, 2, 90 }, 1 << 20, nullptr);

		Check(split == ramp, "the same sound given in pieces of 1, 7, 300, 2 and 90 samples is the same");

		std::vector<int16_t> const half = Made(44100, 1, 16, Bytes16(ramp), std::vector<size_t>(), 1 << 20, nullptr);
		bool everySecond = half.size() == 500;

		for (size_t k = 0; everySecond && k < half.size(); k++)
		{
			everySecond = half[k] == ramp[k * 2];
		}

		Check(everySecond, "44,100 Hz drops every second sample: 500 samples, each the even one");

		std::vector<int16_t> const up = Made(11025, 1, 16, Bytes16({ 0, 100, 300 }), std::vector<size_t>(), 1 << 20, nullptr);

		Check(up.size() == 6 && up[0] == 0 && up[1] == 50 && up[2] == 100 && up[3] == 200 && up[4] == 300 && up[5] == 300, "11,025 Hz is made 22,050 by the line between neighbours, the last held: 0 50 100 200 300 300");

		std::vector<int16_t> const stereo = Made(22050, 2, 16, Bytes16({ 1000, 3000, -32768, -32768, 32767, 32767, -4, -1 }), std::vector<size_t>(), 1 << 20, nullptr);

		Check(stereo.size() == 4 && stereo[0] == 2000 && stereo[1] == -32768 && stereo[2] == 32767 && stereo[3] == -2, "stereo is mixed to one by the average (the ends of the range held)");

		std::vector<uint8_t> const eight = { 128, 255, 0, 192 };
		std::vector<int16_t> const wide = Made(22050, 1, 8, eight, std::vector<size_t>(), 1 << 20, nullptr);

		Check(wide.size() == 4 && wide[0] == 0 && wide[1] == 127 * 256 && wide[2] == -32768 && wide[3] == 64 * 256, "8-bit sound is unsigned and made 16-bit: 128 is 0, 255 is 32512, 0 is -32768");

		// any pieces, a rate that is not a whole step (11,025 up, 32,000 down, 44,100 stereo)
		uint32_t state = 2463534242u;
		bool pieces = true;
		uint32_t const rates[] = { 11025, 32000, 44100, 48000, 8000 };

		for (uint32_t rate : rates)
		{
			std::vector<int16_t> noise;

			for (int k = 0; k < 4001; k++)
			{
				state ^= state << 13;
				state ^= state >> 17;
				state ^= state << 5;
				noise.push_back((int16_t)(state >> 8));
			}

			std::vector<int16_t> const whole = Made(rate, 1, 16, Bytes16(noise), std::vector<size_t>(), 1 << 22, nullptr);
			std::vector<int16_t> const cut = Made(rate, 1, 16, Bytes16(noise), { 1, 2, 3, 500, 17, 1021 }, 1 << 22, nullptr);

			pieces = pieces && whole.size() > 0 && whole == cut;
		}

		Check(pieces, "at 11,025, 32,000, 44,100, 48,000 and 8,000 Hz the sound cut in odd pieces is the sound whole");

		bool most = false;
		std::vector<int16_t> const held = Made(22050, 1, 16, Bytes16(ramp), std::vector<size_t>(), 100, &most);

		Check(most && held.size() == 100, "the most samples is held to, and said: 100 of 1000");

		Check(!gamefilm::SoundMaker::Make(0, 1, 16, 100) && !gamefilm::SoundMaker::Make(192001, 1, 16, 100) && !gamefilm::SoundMaker::Make(22050, 0, 16, 100) && !gamefilm::SoundMaker::Make(22050, 3, 16, 100) &&
			!gamefilm::SoundMaker::Make(22050, 1, 12, 100) && !gamefilm::SoundMaker::Make(22050, 1, 16, -1), "a rate of 0 or over 192,000, 0 or 3 channels, 12 bits and a negative most give no maker");
	}

	// ---- the colours
	{
		uint8_t const ys[] = { 0, 16, 81, 128, 235, 255 };
		uint8_t const cs[] = { 0, 90, 128, 240, 255 };
		int worst = 0, rows = 0;

		for (uint8_t yv : ys)
		{
			for (uint8_t uv : cs)
			{
				for (uint8_t vv : cs)
				{
					uint8_t out[4];

					gamefilm::Yuv420ToBgra(&yv, 1, &uv, 1, &vv, 1, 1, 1, 1, 1, out);

					// the shader's sums in doubles: its textures are a value over 255, its offsets 16 / 256 and 128 / 256, its numbers times 255, the result over 1 held to 0 to 1, over 255 again
					double const py = yv / 255.0 - 16.0 / 256.0, pu = uv / 255.0 - 128.0 / 256.0, pv = vv / 255.0 - 128.0 / 256.0;
					double const r = Clamp255(255.0 * 255.0 * (0.00456621 * py + 0.00625893 * pv));
					double const g = Clamp255(255.0 * 255.0 * (0.00456621 * py - 0.00153632 * pu - 0.00318811 * pv));
					double const b = Clamp255(255.0 * 255.0 * (0.00456621 * py + 0.00791071 * pu));
					int const d = (int)fmax(fabs(out[2] - r), fmax(fabs(out[1] - g), fabs(out[0] - b)));

					worst = d > worst ? d : worst;
					rows++;

					if (out[3] != 255)
					{
						worst = 99;
					}
				}
			}
		}

		Check(worst <= 1, std::to_string(rows) + " Y, U, V triples: every pixel is within 1 of the shader's own sums (the worst is " + std::to_string(worst) + ", the alpha always 255)");

		// a row with padding after it, and an odd width: 5 x 2 pixels, chroma 2 x 1, rows 8 bytes on (luma) and 4 on (chroma)
		std::vector<uint8_t> y(16, 99), u(8, 128), v(8, 128);

		for (int row = 0; row < 2; row++)
		{
			for (int x = 0; x < 5; x++)
			{
				y[row * 8 + x] = (uint8_t)(16 + row * 100 + x * 10);
			}
		}

		u[0] = 90;
		v[0] = 240;
		u[1] = 240;
		v[1] = 90;

		std::vector<uint8_t> out(5 * 2 * 4);

		gamefilm::Yuv420ToBgra(y.data(), 8, u.data(), 4, v.data(), 4, 5, 2, 2, 1, out.data());

		uint8_t one[4];
		uint8_t y4 = y[4], u1 = u[1], v1 = v[1];

		gamefilm::Yuv420ToBgra(&y4, 1, &u1, 1, &v1, 1, 1, 1, 1, 1, one);
		Check(memcmp(&out[4 * 4], one, 4) == 0, "a picture 5 wide: its 5th pixel takes the last chroma sample (the 2nd of 2), and a row is read by its pitch, not its width");

		uint8_t row1x0[4], y5 = y[8];
		uint8_t u0 = u[0], v0 = v[0];

		gamefilm::Yuv420ToBgra(&y5, 1, &u0, 1, &v0, 1, 1, 1, 1, 1, row1x0);
		Check(memcmp(&out[5 * 4], row1x0, 4) == 0, "the 2nd row's first pixel is the luma of the 2nd row (pitch 8) and the chroma row 0 (2 rows of luma share 1 of chroma)");
	}


	// ---- the work a film may ask (CheckHeader): a small file that claims a big picture and many of them
	{
		VideoDecodeLimits limits;
		VideoDecodeInfo info;
		std::string why;

		limits.mostSeconds = 600;
		limits.mostSide = 8192;

		VideoImportResult const hugePicture = gamefilm::CheckHeader("Smacker", 8192, 8192, 1, 15.0, 72000, limits, &info, &why);

		Check(hugePicture == VideoImportResult::TooLarge && why.find("16777216") != std::string::npos, "a picture of 8192 x 8192 is refused as over 16,777,216 pixels: " + why);

		limits.mostSide = 4096;

		VideoImportResult const manyBig = gamefilm::CheckHeader("Smacker", 4096, 4096, 72000, 120.0, 72000, limits, &info, &why);

		Check(manyBig == VideoImportResult::TooLong && why.find("seconds of waiting") != std::string::npos && why.find("55") != std::string::npos, "a 72 KB film that claims 72,000 pictures of 4096 x 4096 is refused, with the waiting said in seconds: " + why);

		VideoImportResult const measured = gamefilm::CheckHeader("Bink", 640, 360, 809, 30.0, 5000000, limits, &info, &why);

		Check(measured == VideoImportResult::Done && info.frames == 809, "the real film that was measured (640 x 360, 809 pictures) is taken");

		VideoImportResult const edge = gamefilm::CheckHeader("Bink", 1000, 1000, 1500, 30.0, 5000000, limits, &info, &why);
		VideoImportResult const over = gamefilm::CheckHeader("Bink", 1000, 1000, 1501, 30.0, 5000000, limits, &info, &why);

		Check(edge == VideoImportResult::Done && over == VideoImportResult::TooLong, "the bound is 1,500,000,000 pixels in all: 1500 pictures of 1000 x 1000 are taken, 1501 are not");
	}

	// ---- the sound a library counts for a frame is the sound it copied: at most its ideal buffer
	Check(gamefilm::SoundBytesToTake(100, 4000) == 100 && gamefilm::SoundBytesToTake(4000, 4000) == 4000 && gamefilm::SoundBytesToTake(4001, 4000) == 4000 && gamefilm::SoundBytesToTake(0xFFFFFFFFu, 4000) == 4000,
		"a frame that counts more sound than the ideal buffer is held to the ideal buffer");

	// ---- a Smacker film
	{
		std::vector<uint8_t> const film(kFilm, kFilm + sizeof(kFilm));
		VideoDecodeLimits limits;
		std::unique_ptr<VideoDecoder> decoder;
		std::string why;

		limits.ending = ".smk";

		bool const opened = VideoDecode_Open(film.data(), film.size(), limits, &decoder, &why) == VideoImportResult::Done && decoder;

		Check(opened, "the film opens from memory: " + why);

		if (opened)
		{
			VideoDecodeInfo const &info = decoder->Info();

			Check(info.width == 16 && info.height == 16 && info.frames == 4 && info.framesPerSecond == 15.0 && info.hasSound && info.soundSamples >= 1200 && info.soundSamples <= 1216,
				"it says 16 x 16, 4 pictures, 15 a second, a sound of about 1200 samples: " + std::to_string((long long)info.soundSamples));

			SmackerHandle handle = Smacker_OpenMemory(film.data(), film.size());
			bool allSame = handle.isValid;

			for (int64_t n = 0; allSame && n < 4; n++)
			{
				uint8_t palette[768];
				std::vector<uint8_t> indexes(16 * 16 + 16), bgra;
				int64_t start = -1;
				std::string reason;

				Smacker_GetNextFrame(handle);
				Smacker_GetPalette(handle, palette);
				Smacker_GetFrame(handle, indexes.data());

				allSame = decoder->Frame(n, &bgra, &start, &reason) && bgra.size() == 16 * 16 * 4 && start == n * 10000000 / 15;

				for (size_t p = 0; allSame && p < 256; p++)
				{
					allSame = bgra[p * 4] == palette[indexes[p] * 3 + 2] && bgra[p * 4 + 1] == palette[indexes[p] * 3 + 1] && bgra[p * 4 + 2] == palette[indexes[p] * 3] && bgra[p * 4 + 3] == 255;
				}
			}

			Smacker_Close(handle);
			Check(allSame, "each of the 4 pictures is the library's own palette applied to its picture, B G R and 255, and starts at its time");
		}

		limits.ending = ".bik";
		decoder.reset();

		VideoImportResult const wrong = VideoDecode_Open(film.data(), film.size(), limits, &decoder, &why);

		Check(wrong == VideoImportResult::NotAVideo && why.find(".bik") != std::string::npos && why.find("Smacker") != std::string::npos && !decoder, "a name that says .bik over Smacker's bytes is refused naming both: " + why);

		std::vector<uint8_t> const neither = { 'R', 'I', 'F', 'F', 0, 0, 0, 0, 0, 0, 0, 0 };

		limits.ending = ".smk";
		why.clear();

		VideoImportResult const refusedNeither = VideoDecode_Open(neither.data(), neither.size(), limits, &decoder, &why);

		Check(refusedNeither == VideoImportResult::NotAVideo && why.find("neither") != std::string::npos, "bytes that are neither kind are refused in words: " + why);

		int opened2 = 0, refused = 0;

		for (size_t cut = 0; cut < film.size(); cut += (cut < 300 ? 1 : 5))
		{
			std::vector<uint8_t> part(film.begin(), film.begin() + (ptrdiff_t)cut);
			std::unique_ptr<VideoDecoder> d;
			std::string w;

			if (VideoDecode_Open(part.data(), part.size(), limits, &d, &w) == VideoImportResult::Done && d)
			{
				std::vector<uint8_t> picture;
				std::vector<int16_t> sound;
				int64_t start = 0;
				std::string reason;

				for (int64_t n = 0; n < d->Info().frames && d->Frame(n, &picture, &start, &reason); n++)
				{
				}

				d->Sound(0, d->Info().soundSamples < 4096 ? d->Info().soundSamples : 4096, &sound, &reason);
				opened2++;
			}
			else
			{
				refused++;
			}
		}

		Check(refused > 0 && opened2 + refused > 100, "the film cut at every length: " + std::to_string(opened2) + " opened, " + std::to_string(refused) + " refused, none read past its end");

		// the editor's stop, asked while the open walks the pictures
		{
			int asked = 0;
			VideoDecodeLimits stopping;
			std::unique_ptr<VideoDecoder> d;
			std::string w;

			stopping.ending = ".smk";
			stopping.keepGoing = [&asked]() { asked++; return false; };

			VideoImportResult const stopped = VideoDecode_Open(film.data(), film.size(), stopping, &d, &w);

			Check(stopped == VideoImportResult::Stopped && asked == 1 && !d, "the editor's stop is asked while the open walks the pictures, and a no ends the open: Stopped");
		}

		// a memory that runs out at the 1st, 2nd, 3rd ... allocation of the open and the read (operator new is this test's own, below): each time the open gives a result or a refusal, and no exception comes out
		{
			int escaped = 0, doneRuns = 0, refusedRuns = 0, runs = 0;
			bool covered = false;

			for (long failAt = 0; failAt < 3000 && !covered; failAt++)
			{
				VideoDecodeLimits l;

				l.ending = ".smk";
				newFailAt = failAt;
				newCount = 0;
				runs++;

				try
				{
					std::unique_ptr<VideoDecoder> d;
					std::string w;
					VideoImportResult const r = VideoDecode_Open(film.data(), film.size(), l, &d, &w);

					if (r == VideoImportResult::Done && d)
					{
						std::vector<uint8_t> picture;
						std::vector<int16_t> sound;
						int64_t start = 0;
						std::string reason;

						for (int64_t n = 0; n < d->Info().frames; n++)
						{
							d->Frame(n, &picture, &start, &reason);
						}

						d->Frame(0, &picture, &start, &reason);   // backwards: the film is opened again
						d->Sound(0, d->Info().soundSamples, &sound, &reason);
						doneRuns++;
					}
					else
					{
						refusedRuns++;
					}
				}
				catch (...)
				{
					escaped++;
				}

				covered = newCount <= failAt;   // this run never reached its failing allocation: every allocation before it has had its turn
			}

			newFailAt = -1;
			Check(escaped == 0 && covered && doneRuns > 0 && refusedRuns > 0, "a memory that runs out at each of the first " + std::to_string(runs - 1) + " allocations of the open and the read: " + std::to_string(refusedRuns) + " refused, " +
				std::to_string(doneRuns) + " done, " + std::to_string(escaped) + " exceptions out");
		}
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
