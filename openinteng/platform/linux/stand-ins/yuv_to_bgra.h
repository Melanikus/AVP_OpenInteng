// yuv_to_bgra.h: A FILM PICTURE'S Y, U AND V MADE INTO B, G, R, A, with our own sums (no libswscale). Added 2026-12-21 for the AVP port. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// A video decoder gives a picture as up to three planes: Y, the brightness, one value a pixel; U and V, the colour (how much bluer and how much redder than grey), one value
// for each block of 1, 2 or 4 pixels. The importer takes 32-bit B, G, R, A, the top row first. This file turns the one into the other. It is apart from the FFmpeg wrapper
// (video_decode_ffmpeg.cpp) and has no FFmpeg type in it, so a test (tests/linux/yuv_to_bgra_test.cpp) can give it planes it made itself and check every pixel against the
// colour standards' own sums.
//
// THE SUMS, from ITU-R BT.601 (standard-definition pictures) and BT.709 (high-definition ones):
//   red   = Y + Kr x V
//   green = Y - Kgu x U - Kgv x V
//   blue  = Y + Kb x U
// with Y first brought to 0 to 255 and U, V to -128 to 127. A "video range" picture keeps Y in 16 to 235 and U, V in 16 to 240, so it is stretched by 255/219 and 255/224;
// a "full range" (JPEG) picture is taken as it is. Every number is a whole number times 65536 (16.16 fixed point), so every machine gives the same bytes, and the colour is
// kept to that precision until the last rounding (a colour rounded to a whole step first moved blue by up to 2 of 255).
//
// HOSTILE INPUT: the planes come from a decoder that read a hostile file. Before any byte is read, each plane is checked to hold every row the picture needs: its stride at
// least the row's width, and its bytes at least stride x (rows - 1) + width. A picture that does not is refused in words and never read past. The picture's own sides are
// bounded by the importer's limits before this is reached; the size of the result is checked against overflow anyway.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

namespace host
{
	enum class YuvMatrix
	{
		Bt601,   // standard definition
		Bt709,   // high definition
	};

	struct YuvPicture
	{
		uint32_t width = 0;
		uint32_t height = 0;
		bool gray = false;              // Y only: U and V are not read, and may be missing
		uint32_t chromaShiftX = 1;      // the colour planes' width is the picture's halved this many times, rounded up (4:2:0 and 4:2:2: 1; 4:4:4: 0)
		uint32_t chromaShiftY = 1;      // and their height (4:2:0: 1; 4:2:2 and 4:4:4: 0)
		bool fullRange = false;         // true: Y, U and V use 0 to 255 (JPEG); false: video range
		YuvMatrix matrix = YuvMatrix::Bt601;
		uint8_t const *planes[3] = {};  // Y, U (the blue difference), V (the red difference)
		size_t strides[3] = {};         // bytes from one row's start to the next row's
		size_t planeBytes[3] = {};      // bytes there are from planes[i] onward
	};

	// The matrix a picture is made in: the one it says, else its size decides (720 rows or more is high definition: BT.709; fewer: BT.601)
	inline YuvMatrix YuvMatrix_For(bool says709, bool says601, uint32_t height)
	{
		if (says709)
		{
			return YuvMatrix::Bt709;
		}

		if (says601)
		{
			return YuvMatrix::Bt601;
		}

		return height >= 720 ? YuvMatrix::Bt709 : YuvMatrix::Bt601;
	}

	namespace yuv_sums
	{
		inline uint8_t Clamp8(int64_t value)
		{
			return value < 0 ? 0 : (value > 255 ? 255 : (uint8_t)value);
		}

		// whether a plane holds `rows` rows of `rowBytes` each, one every `stride` bytes, inside its `bytes` (no sum here can wrap round)
		inline bool PlaneHolds(uint8_t const *plane, size_t stride, size_t bytes, size_t rowBytes, size_t rows)
		{
			if (!plane || rowBytes == 0 || rows == 0 || stride < rowBytes)
			{
				return false;
			}

			if (rows - 1 > (SIZE_MAX - rowBytes) / stride)
			{
				return false;
			}

			return stride * (rows - 1) + rowBytes <= bytes;
		}

		// (value + one half) / 65536, rounded down; for the 16.16 sums (a value below zero is clamped to 0 by the caller anyway)
		inline int64_t RoundDown16(int64_t value)
		{
			int64_t const shifted = value + 32768;

			return shifted >= 0 ? shifted / 65536 : -((-shifted + 65535) / 65536);
		}
	}

	// The picture as B, G, R, A (A always 255) in *bgra, width x height x 4 bytes. False with *why, and *bgra left empty, when the picture does not hold what its size says
	inline bool YuvToBgra(YuvPicture const &picture, std::vector<uint8_t> *bgra, std::string *why)
	{
		bgra->clear();

		uint32_t const width = picture.width;
		uint32_t const height = picture.height;

		if (width == 0 || height == 0 || picture.chromaShiftX > 1 || picture.chromaShiftY > 1 || (size_t)width > SIZE_MAX / 4 / (size_t)height)
		{
			*why = "Import video: a picture has no size, or a size this editor does not take";
			return false;
		}

		size_t const chromaWidth = ((size_t)width + ((size_t)1 << picture.chromaShiftX) - 1) >> picture.chromaShiftX;
		size_t const chromaHeight = ((size_t)height + ((size_t)1 << picture.chromaShiftY) - 1) >> picture.chromaShiftY;

		if (!yuv_sums::PlaneHolds(picture.planes[0], picture.strides[0], picture.planeBytes[0], width, height) ||
			(!picture.gray && (!yuv_sums::PlaneHolds(picture.planes[1], picture.strides[1], picture.planeBytes[1], chromaWidth, chromaHeight) ||
			!yuv_sums::PlaneHolds(picture.planes[2], picture.strides[2], picture.planeBytes[2], chromaWidth, chromaHeight))))
		{
			*why = "Import video: a picture's rows are not the size it says (or turned over: not taken)";
			return false;
		}

		// 16.16: red from V; green from U and from V; blue from U (BT.709: 1.5748, -0.1873, -0.4681, 1.8556; BT.601: 1.402, -0.3441, -0.7141, 1.772)
		bool const hd = picture.matrix == YuvMatrix::Bt709;
		int64_t const redFromV = hd ? 103206 : 91881;
		int64_t const greenFromU = hd ? -12276 : -22554;
		int64_t const greenFromV = hd ? -30679 : -46802;
		int64_t const blueFromU = hd ? 121609 : 116130;
		int64_t const lumaOffset = picture.fullRange ? 0 : 16;
		int64_t const lumaScale = picture.fullRange ? 65536 : 76309;     // 255 / 219, x 65536
		int64_t const chromaScale = picture.fullRange ? 65536 : 74605;   // 255 / 224, x 65536 (74604.6: the draft had 74898, which is 8 / 7)

		bgra->assign((size_t)width * (size_t)height * 4u, 0);

		for (uint32_t y = 0; y < height; y++)
		{
			uint8_t const *const luma = picture.planes[0] + (size_t)y * picture.strides[0];
			uint8_t const *const blue = picture.gray ? nullptr : picture.planes[1] + (size_t)(y >> picture.chromaShiftY) * picture.strides[1];
			uint8_t const *const red = picture.gray ? nullptr : picture.planes[2] + (size_t)(y >> picture.chromaShiftY) * picture.strides[2];
			uint8_t *const out = &(*bgra)[(size_t)y * (size_t)width * 4u];

			for (uint32_t x = 0; x < width; x++)
			{
				int64_t const brightness = ((int64_t)luma[x] - lumaOffset) * lumaScale;   // 16.16

				if (picture.gray)
				{
					uint8_t const grey = yuv_sums::Clamp8(yuv_sums::RoundDown16(brightness));

					out[x * 4 + 0] = grey;
					out[x * 4 + 1] = grey;
					out[x * 4 + 2] = grey;
				}
				else
				{
					int64_t const u = ((int64_t)blue[x >> picture.chromaShiftX] - 128) * chromaScale;   // 16.16, kept whole to the last rounding
					int64_t const v = ((int64_t)red[x >> picture.chromaShiftX] - 128) * chromaScale;

					out[x * 4 + 0] = yuv_sums::Clamp8(yuv_sums::RoundDown16(brightness + (blueFromU * u) / 65536));
					out[x * 4 + 1] = yuv_sums::Clamp8(yuv_sums::RoundDown16(brightness + (greenFromU * u + greenFromV * v) / 65536));
					out[x * 4 + 2] = yuv_sums::Clamp8(yuv_sums::RoundDown16(brightness + (redFromV * v) / 65536));
				}

				out[x * 4 + 3] = 255;
			}
		}

		return true;
	}
}
