// gamefilm_colours.cpp: BINK'S PLANES MADE PICTURE COLOURS (gamefilm.h, Yuv420ToBgra). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE COLOURS: libbinkdec gives three planes (Y whole size, U and V half of it each way). The game's own shader (shaders/hlsl/fmvPixel.psh) turns them into red, green and blue with these numbers, and so
// does this, in whole-number arithmetic, so a Bink film looks here as it does in the game: the same coefficients, the same offsets (Y less 16/256 of full, U and V less 128/256 of full), each chroma
// sample used for the 2 x 2 pixels it covers (the game's chroma is stretched by the video card; here it is the nearest sample). It is a file of its own, with no library header, so a test can build it
// without either film library (tests/host_gamefilms_test.cpp).
#ifdef OI_GAMEFILMS_DECODER

#include "gamefilm.h"

#include <algorithm>

namespace host
{
	namespace gamefilm
	{
		namespace
		{
			// the shader's numbers (each times 255), as 16.16 whole numbers
			int64_t const kYFor = (int64_t)(0.00456621 * 255.0 * 65536.0 + 0.5);
			int64_t const kVForRed = (int64_t)(0.00625893 * 255.0 * 65536.0 + 0.5);
			int64_t const kUForGreen = (int64_t)(0.00153632 * 255.0 * 65536.0 + 0.5);     // taken away
			int64_t const kVForGreen = (int64_t)(0.00318811 * 255.0 * 65536.0 + 0.5);     // taken away
			int64_t const kUForBlue = (int64_t)(0.00791071 * 255.0 * 65536.0 + 0.5);

			uint8_t Clamp8(int64_t value)
			{
				return (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
			}

		}

		void Yuv420ToBgra(uint8_t const *y, size_t yPitch, uint8_t const *u, size_t uPitch, uint8_t const *v, size_t vPitch, uint32_t width, uint32_t height, uint32_t chromaWidth, uint32_t chromaHeight, uint8_t *out)
		{
			uint8_t *to = out;

			for (uint32_t row = 0; row < height; row++)
			{
				uint32_t const cy = std::min(row / 2, chromaHeight - 1);
				uint8_t const *const lumaRow = y + (size_t)row * yPitch;
				uint8_t const *const uRow = u + (size_t)cy * uPitch;
				uint8_t const *const vRow = v + (size_t)cy * vPitch;

				for (uint32_t x = 0; x < width; x++)
				{
					uint32_t const cx = std::min(x / 2, chromaWidth - 1);
					// the shader's own offsets: Y less 16/256 of full scale, U and V less 128/256 (a value v of 0 to 255 is v / 255 there), all times 256 here
					int64_t const y256 = (int64_t)lumaRow[x] * 256 - 16 * 255;
					int64_t const u256 = (int64_t)uRow[cx] * 256 - 128 * 255;
					int64_t const v256 = (int64_t)vRow[cx] * 256 - 128 * 255;
					int64_t const scale = 65536 * 256;

					*to++ = Clamp8((kYFor * y256 + kUForBlue * u256 + scale / 2) / scale);                          // blue
					*to++ = Clamp8((kYFor * y256 - kUForGreen * u256 - kVForGreen * v256 + scale / 2) / scale);      // green
					*to++ = Clamp8((kYFor * y256 + kVForRed * v256 + scale / 2) / scale);                           // red
					*to++ = 255;
				}
			}
		}

	}
}

#endif
