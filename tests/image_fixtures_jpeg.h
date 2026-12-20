// image_fixtures_jpeg.h: BASELINE AND PROGRESSIVE JPEGs MADE BY THE TEST ITSELF, with the pixels each must decode to worked out beside them by a different road from the decoder's (the decoder under test uses the standard's
// integer inverse DCT and fixed-point colour change; the road here is the plain cosine sum in double numbers). Written 2026-12-20 for the Open Inteng Linux release. Header only; the PNG and BMP makers
// are in image_fixtures.h, whose Picture and Random this uses. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// What a picture is made of: smooth ramps, hard edges and a little noise in RGB; changed to YCbCr in double numbers; each chroma plane the average of the luma samples it covers; each block taken
// through the forward cosine sum, divided by the table's number and rounded (so what the file holds is real coefficients); written with Huffman tables of three kinds (all codes one length; two lengths;
// lengths from 2 to 16, so that the decoder's code search is made to take every length), with or without restart intervals, in ONE scan or one scan a component.
// The picture the decoder must give is made from the COEFFICIENTS THE FILE HOLDS, not from the source pixels: dequantised, the cosine sum back, +128, the chroma repeated over the luma samples it covers, the
// colour change in double numbers, rounded. The decoder's integer maths may differ from that by rounding: tests allow a difference of at most kJpegAllowed levels a channel and print the largest seen.
#pragma once

#include <math.h>

#include <algorithm>

#include "image_fixtures.h"

namespace fixtures
{
	int const kJpegAllowed = 3;   // levels a channel: the integer inverse DCT rounds each sample (1) and the colour change multiplies that by up to 1.77 and rounds again (1 and 1), against double numbers

	struct JpegOptions
	{
		int components = 3;          // 1 (grey) or 3
		int lumaAcross = 2, lumaDown = 2;   // the luma's sampling; the chroma is 1 x 1 (2 x 2: 4:2:0, 2 x 1: 4:2:2, 1 x 1: 4:4:4)
		int quality = 75;            // 1 to 100, the way libjpeg scales its tables
		uint32_t restart = 0;        // MCUs between restart markers (0: none)
		int tables = 0;              // 0, 1 or 2: the kind of Huffman tables (above)
		bool separateScans = false;  // one scan a component instead of one scan
		bool rgbAdobe = false;       // three components that are R, G, B (an Adobe marker saying so), no colour change; sampling forced to 1 x 1
		bool jfif = true;
		int progressive = 0;         // 0: baseline; 1: a progressive file with a libjpeg-like script (successive approximation, spectral bands); 2: spectral selection only; 3: deep successive approximation (3 bits, every refining scan);
		                             // 4: DC one component a scan, AC whole bands one component a scan, no approximation. The coefficients are the baseline file's own, so the decoded picture is the same
		uint32_t seed = 1;
	};

	namespace jpeg
	{
		inline uint8_t const *Zigzag()
		{
			static uint8_t const z[64] = {
				0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
				35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };
			return z;
		}

		inline void BaseTable(bool chroma, int out[64])
		{
			static int const luma[64] = {
				16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62,
				18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112, 100, 103, 99 };
			static int const chrom[64] = {
				17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99,
				99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99 };

			memcpy(out, chroma ? chrom : luma, sizeof(int) * 64);
		}

		inline void ScaledTable(bool chroma, int quality, int out[64])
		{
			int base[64];

			BaseTable(chroma, base);

			int const q = quality < 1 ? 1 : quality > 100 ? 100 : quality;
			int const scale = q < 50 ? 5000 / q : 200 - 2 * q;

			for (int i = 0; i < 64; i++)
			{
				int v = (base[i] * scale + 50) / 100;

				out[i] = v < 1 ? 1 : v > 255 ? 255 : v;
			}
		}

		// a Huffman table by the length of the code of each symbol in rank order (lengths never get smaller down the ranks), the codes given the canonical way
		struct EncTable
		{
			uint8_t counts[17] = { 0 };
			std::vector<uint8_t> values;
			uint32_t code[256] = { 0 };
			uint8_t length[256] = { 0 };
		};

		inline EncTable MakeEncTable(std::vector<uint8_t> const &rankedSymbols, std::vector<int> const &lengthByRank)
		{
			EncTable t;
			uint32_t code = 0;
			size_t i = 0;

			t.values = rankedSymbols;

			for (int l = 1; l <= 16; l++)
			{
				for (; i < rankedSymbols.size() && lengthByRank[i] == l; i++)
				{
					t.counts[l]++;
					t.code[rankedSymbols[i]] = code++;
					t.length[rankedSymbols[i]] = (uint8_t)l;
				}

				code <<= 1;
			}

			return t;
		}

		// the DC table: the 12 categories; the AC table: the 162 symbols the 8-bit sequential format has, most likely first
		inline EncTable DcTable(int kind)
		{
			std::vector<uint8_t> symbols;
			std::vector<int> lengths;

			for (int i = 0; i < 12; i++)
			{
				symbols.push_back((uint8_t)i);
				lengths.push_back(kind == 0 ? 4 : kind == 1 ? (i < 2 ? 2 : i < 6 ? 4 : 6) : (i < 2 ? 2 : i < 4 ? 5 : i < 8 ? 9 : 14));
			}

			return MakeEncTable(symbols, lengths);
		}

inline EncTable AcTable(int kind, bool progressive = false)
		{
			std::vector<uint8_t> symbols = { 0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x21, 0x05, 0x12, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07 };
			bool seen[256] = { false };

			for (uint8_t s : symbols)
			{
				seen[s] = true;
			}

			for (int run = 0; run < 16; run++)
			{
				for (int size = 1; size <= 10; size++)
				{
					uint8_t const s = (uint8_t)(run * 16 + size);

					if (!seen[s])
					{
						symbols.push_back(s);
						seen[s] = true;
					}
				}
			}

			symbols.push_back(0xF0);   // sixteen zeros

			if (progressive)
			{
				for (int run = 1; run <= 14; run++)
				{
					symbols.push_back((uint8_t)(run * 16));   // an end-of-band run of 2^run blocks and more (a progressive file's)
				}
			}

			std::vector<int> lengths;

			for (size_t i = 0; i < symbols.size(); i++)
			{
				lengths.push_back(kind == 0 ? 8 : kind == 1 ? (i < 10 ? 4 : 10) : (i < 2 ? 2 : i < 8 ? 5 : i < 38 ? 9 : i < 98 ? 12 : 16));
			}

			return MakeEncTable(symbols, lengths);
		}

		// the bits of the entropy-coded data, high bit first, a 0 after every 0xFF byte, the last byte filled up with 1s
		struct Bits
		{
			std::vector<uint8_t> *out;
			uint32_t buffer = 0;
			int held = 0;

			explicit Bits(std::vector<uint8_t> *to) : out(to) {}

			void Put(uint32_t value, int count)
			{
				for (int i = count - 1; i >= 0; i--)
				{
					buffer = (buffer << 1) | ((value >> i) & 1u);
					held++;

					if (held == 8)
					{
						out->push_back((uint8_t)buffer);

						if ((buffer & 0xFF) == 0xFF)
						{
							out->push_back(0);
						}

						buffer = 0;
						held = 0;
					}
				}
			}

			void Flush()
			{
				while (held != 0)
				{
					Put(1, 1);
				}
			}
		};

		inline int Category(int v)
		{
			int a = v < 0 ? -v : v, n = 0;

			while (a)
			{
				n++;
				a >>= 1;
			}

			return n;
		}

		inline void PutValue(Bits *b, int v, int category)
		{
			if (category > 0)
			{
				b->Put((uint32_t)(v < 0 ? v + (1 << category) - 1 : v), category);
			}
		}

		inline void Put16(std::vector<uint8_t> *to, uint32_t v) { to->push_back((uint8_t)(v >> 8)); to->push_back((uint8_t)v); }
	}

	inline Picture MakeJpeg(uint32_t width, uint32_t height, JpegOptions o)
	{
		using namespace jpeg;
		Picture p;
		Random random(o.seed);
		bool const grey = o.components == 1;

		if (o.rgbAdobe)
		{
			o.lumaAcross = o.lumaDown = 1;
		}

		if (grey)
		{
			o.lumaAcross = o.lumaDown = 1;
		}

		int const nComp = grey ? 1 : 3;
		int const h[3] = { o.lumaAcross, 1, 1 }, v[3] = { o.lumaDown, 1, 1 };
		int const hMax = o.lumaAcross, vMax = o.lumaDown;
		uint32_t const mcusAcross = (width + 8u * (uint32_t)hMax - 1) / (8u * (uint32_t)hMax), mcusDown = (height + 8u * (uint32_t)vMax - 1) / (8u * (uint32_t)vMax);

		p.width = width;
		p.height = height;

		// 1. the source: RGB in double numbers
		std::vector<double> src((size_t)width * height * 3);

		for (uint32_t y = 0; y < height; y++)
		{
			for (uint32_t x = 0; x < width; x++)
			{
				double rgb[3] = { 255.0 * x / (width > 1 ? width - 1 : 1), 255.0 * y / (height > 1 ? height - 1 : 1), 128.0 + 100.0 * sin(0.7 * x + 0.3 * y) };

				if (((x / 5) + (y / 7)) % 3 == 0)
				{
					rgb[0] = 255 - rgb[0];   // hard edges
					rgb[2] = 20;
				}

				for (int c = 0; c < 3; c++)
				{
					double const noisy = rgb[c] + (double)(int)(random.Next() % 21) - 10.0;

					src[((size_t)y * width + x) * 3 + (size_t)c] = noisy < 0 ? 0 : noisy > 255 ? 255 : noisy;
				}
			}
		}

		// 2. the planes the encoder works on: Y, Cb, Cr (or R, G, B, or grey), each at its own size, padded to whole MCUs by repeating the last sample
		struct Plane { uint32_t w = 0, h = 0; std::vector<double> s; };
		Plane planes[3];

		for (int c = 0; c < nComp; c++)
		{
			planes[c].w = mcusAcross * (uint32_t)h[c] * 8;
			planes[c].h = mcusDown * (uint32_t)v[c] * 8;
			planes[c].s.assign((size_t)planes[c].w * planes[c].h, 0.0);

			uint32_t const cellAcross = (uint32_t)(hMax / h[c]), cellDown = (uint32_t)(vMax / v[c]);

			for (uint32_t y = 0; y < planes[c].h; y++)
			{
				for (uint32_t x = 0; x < planes[c].w; x++)
				{
					double sum = 0;

					for (uint32_t dy = 0; dy < cellDown; dy++)
					{
						for (uint32_t dx = 0; dx < cellAcross; dx++)
						{
							uint32_t const sx = (std::min)(x * cellAcross + dx, width - 1), sy = (std::min)(y * cellDown + dy, height - 1);
							double const *rgb = &src[((size_t)sy * width + sx) * 3];
							double value;

							if (grey)
							{
								value = 0.299 * rgb[0] + 0.587 * rgb[1] + 0.114 * rgb[2];
							}
							else if (o.rgbAdobe)
							{
								value = rgb[c];
							}
							else
							{
								value = c == 0 ? 0.299 * rgb[0] + 0.587 * rgb[1] + 0.114 * rgb[2] :
									c == 1 ? -0.168736 * rgb[0] - 0.331264 * rgb[1] + 0.5 * rgb[2] + 128.0 : 0.5 * rgb[0] - 0.418688 * rgb[1] - 0.081312 * rgb[2] + 128.0;
							}

							sum += value;
						}
					}

					planes[c].s[(size_t)y * planes[c].w + x] = sum / (double)(cellAcross * cellDown);
				}
			}
		}

		// 3. the coefficients: forward cosine sum, divided by the table's number, rounded
		int quant[2][64];

		ScaledTable(false, o.quality, quant[0]);
		ScaledTable(true, o.quality, quant[1]);

		double cosine[8][8];

		for (int x = 0; x < 8; x++)
		{
			for (int u = 0; u < 8; u++)
			{
				cosine[x][u] = cos((2 * x + 1) * u * 3.14159265358979323846 / 16.0);
			}
		}

		std::vector<int> coefficient[3];   // blocks in the plane's own row-major order, 64 each, natural (not zigzag) order

		for (int c = 0; c < nComp; c++)
		{
			uint32_t const blocksAcross = planes[c].w / 8, blocksDown = planes[c].h / 8;
			int const *q = quant[(c == 0 || o.rgbAdobe) ? 0 : 1];

			coefficient[c].assign((size_t)blocksAcross * blocksDown * 64, 0);

			for (uint32_t by = 0; by < blocksDown; by++)
			{
				for (uint32_t bx = 0; bx < blocksAcross; bx++)
				{
					double block[64];

					for (int y = 0; y < 8; y++)
					{
						for (int x = 0; x < 8; x++)
						{
							block[y * 8 + x] = planes[c].s[(size_t)(by * 8 + (uint32_t)y) * planes[c].w + bx * 8 + (uint32_t)x] - 128.0;
						}
					}

					for (int vv = 0; vv < 8; vv++)
					{
						for (int u = 0; u < 8; u++)
						{
							double sum = 0;

							for (int y = 0; y < 8; y++)
							{
								for (int x = 0; x < 8; x++)
								{
									sum += block[y * 8 + x] * cosine[x][u] * cosine[y][vv];
								}
							}

							double const cu = u == 0 ? 0.70710678118654752 : 1.0, cv = vv == 0 ? 0.70710678118654752 : 1.0;
							double const coef = 0.25 * cu * cv * sum / (double)q[vv * 8 + u];
							int r = (int)floor(coef + 0.5);

							if (vv == 0 && u == 0)
							{
								r = r < -1023 ? -1023 : r > 1023 ? 1023 : r;
							}
							else
							{
								r = r < -1023 ? -1023 : r > 1023 ? 1023 : r;
							}

							coefficient[c][((size_t)by * blocksAcross + bx) * 64 + (size_t)(vv * 8 + u)] = r;
						}
					}
				}
			}
		}

		// 4. the picture the decoder must give: from the coefficients the file holds
		std::vector<double> decoded[3];

		for (int c = 0; c < nComp; c++)
		{
			uint32_t const blocksAcross = planes[c].w / 8, blocksDown = planes[c].h / 8;
			int const *q = quant[(c == 0 || o.rgbAdobe) ? 0 : 1];

			decoded[c].assign((size_t)planes[c].w * planes[c].h, 0.0);

			for (uint32_t by = 0; by < blocksDown; by++)
			{
				for (uint32_t bx = 0; bx < blocksAcross; bx++)
				{
					int const *co = &coefficient[c][((size_t)by * blocksAcross + bx) * 64];

					for (int y = 0; y < 8; y++)
					{
						for (int x = 0; x < 8; x++)
						{
							double sum = 0;

							for (int vv = 0; vv < 8; vv++)
							{
								for (int u = 0; u < 8; u++)
								{
									double const cu = u == 0 ? 0.70710678118654752 : 1.0, cv = vv == 0 ? 0.70710678118654752 : 1.0;

									sum += cu * cv * (double)(co[vv * 8 + u] * q[vv * 8 + u]) * cosine[x][u] * cosine[y][vv];
								}
							}

							// a decoder's inverse DCT gives whole samples, held to 0 to 255, before the colour change (the standard's reference does: ringing at a hard edge is cut off, not carried into the colours)
							double const sample = floor(0.25 * sum + 128.0 + 0.5);

							decoded[c][(size_t)(by * 8 + (uint32_t)y) * planes[c].w + bx * 8 + (uint32_t)x] = sample < 0 ? 0 : sample > 255 ? 255 : sample;
						}
					}
				}
			}
		}

		p.bgra.assign((size_t)width * height * 4, 255);

		// A component sampled at half the luma's rate (across, down, or both) is made as wide as the luma by the standard reference's "fancy" way, which is what Windows' own decoder does: a sample's own
		// share 3/4 and its nearer neighbour's 1/4, the neighbours ending at the component's real size (the last sample taken again past it). Here in double numbers: the decoder does it in whole numbers.
		auto upsampled = [&](int c, uint32_t x, uint32_t y) -> double
		{
			int const rx = hMax / h[c], ry = vMax / v[c];
			int64_t const realWidth = (width * (uint32_t)h[c] + (uint32_t)hMax - 1) / (uint32_t)hMax, realHeight = (height * (uint32_t)v[c] + (uint32_t)vMax - 1) / (uint32_t)vMax;
			auto const at = [&](int64_t column, int64_t row) -> double
			{
				column = column < 0 ? 0 : column >= realWidth ? realWidth - 1 : column;
				row = row < 0 ? 0 : row >= realHeight ? realHeight - 1 : row;
				return decoded[c][(size_t)row * planes[c].w + (size_t)column];
			};

			if (rx == 2 && ry == 1)
			{
				int64_t const i = x / 2;

				return x % 2 == 0 ? (i == 0 ? at(i, y) : 0.75 * at(i, y) + 0.25 * at(i - 1, y)) : (i + 1 >= realWidth ? at(i, y) : 0.75 * at(i, y) + 0.25 * at(i + 1, y));
			}

			if (rx == 2 && ry == 2)
			{
				int64_t const i = x / 2, j = y / 2, other = y % 2 == 0 ? j - 1 : j + 1;
				auto const column = [&](int64_t col) { return 0.75 * at(col, j) + 0.25 * at(col, other); };

				return x % 2 == 0 ? (i == 0 ? column(i) : 0.75 * column(i) + 0.25 * column(i - 1)) : (i + 1 >= realWidth ? column(i) : 0.75 * column(i) + 0.25 * column(i + 1));
			}

			if (rx == 1 && ry == 2)
			{
				int64_t const j = y / 2, other = y % 2 == 0 ? j - 1 : j + 1;

				return 0.75 * at(x, j) + 0.25 * at(x, other);
			}

			return at(x / (uint32_t)rx, y / (uint32_t)ry);
		};

		auto limit = [](double d) { double const r = floor(d + 0.5); return (uint8_t)(r < 0 ? 0 : r > 255 ? 255 : r); };

		for (uint32_t y = 0; y < height; y++)
		{
			for (uint32_t x = 0; x < width; x++)
			{
				double s[3] = { 0, 0, 0 };

				for (int c = 0; c < nComp; c++)
				{
					s[c] = upsampled(c, x, y);
				}

				uint8_t r, g, b;

				if (grey)
				{
					r = g = b = limit(s[0]);
				}
				else if (o.rgbAdobe)
				{
					r = limit(s[0]);
					g = limit(s[1]);
					b = limit(s[2]);
				}
				else
				{
					r = limit(s[0] + 1.402 * (s[2] - 128.0));
					g = limit(s[0] - 0.344136 * (s[1] - 128.0) - 0.714136 * (s[2] - 128.0));
					b = limit(s[0] + 1.772 * (s[1] - 128.0));
				}

				uint8_t *to = &p.bgra[((size_t)y * width + x) * 4];

				to[0] = b;
				to[1] = g;
				to[2] = r;
			}
		}

		// 5. the file
		std::vector<uint8_t> f = { 0xFF, 0xD8 };

		if (o.jfif && !o.rgbAdobe)
		{
			f.insert(f.end(), { 0xFF, 0xE0, 0x00, 0x10, 'J', 'F', 'I', 'F', 0, 1, 1, 0, 0, 1, 0, 1, 0, 0 });
		}

		if (o.rgbAdobe)
		{
			f.insert(f.end(), { 0xFF, 0xEE, 0x00, 0x0E, 'A', 'd', 'o', 'b', 'e', 0, 100, 0, 0, 0, 0, 0 });   // transform 0: RGB
		}

		for (int t = 0; t < (grey ? 1 : 2); t++)
		{
			f.insert(f.end(), { 0xFF, 0xDB, 0x00, 0x43, (uint8_t)t });

			for (int i = 0; i < 64; i++)
			{
				f.push_back((uint8_t)quant[t][Zigzag()[i]]);
			}
		}

		f.insert(f.end(), { 0xFF, (uint8_t)(o.progressive ? 0xC2 : 0xC0) });
		Put16(&f, 8 + 3u * (uint32_t)nComp);
		f.push_back(8);
		Put16(&f, height);
		Put16(&f, width);
		f.push_back((uint8_t)nComp);

		for (int c = 0; c < nComp; c++)
		{
			f.push_back((uint8_t)(o.rgbAdobe ? "RGB"[c] : c + 1));
			f.push_back((uint8_t)(h[c] << 4 | v[c]));
			f.push_back((uint8_t)((c == 0 || o.rgbAdobe) ? 0 : 1));
		}

		EncTable dc[2] = { DcTable(o.tables % 3), DcTable((o.tables + 1) % 3) }, ac[2] = { AcTable(o.tables % 3, o.progressive != 0), AcTable((o.tables + 1) % 3, o.progressive != 0) };

		for (int t = 0; t < (grey ? 1 : 2); t++)
		{
			for (int cls = 0; cls < 2; cls++)
			{
				EncTable const &table = cls == 0 ? dc[t] : ac[t];

				f.insert(f.end(), { 0xFF, 0xC4 });
				Put16(&f, 2 + 1 + 16 + (uint32_t)table.values.size());
				f.push_back((uint8_t)(cls << 4 | t));

				for (int l = 1; l <= 16; l++)
				{
					f.push_back(table.counts[l]);
				}

				f.insert(f.end(), table.values.begin(), table.values.end());
			}
		}

		if (o.restart)
		{
			f.insert(f.end(), { 0xFF, 0xDD, 0x00, 0x04 });
			Put16(&f, o.restart);
		}

		// the blocks of one component's MCU slot, entropy coded
		int previous[3] = { 0, 0, 0 };

		auto codeBlock = [&](Bits *bits, int c, uint32_t bx, uint32_t by)
		{
			int const t = (c == 0 || o.rgbAdobe) ? 0 : 1;
			uint32_t const blocksAcross = planes[c].w / 8;
			int const *co = &coefficient[c][((size_t)by * blocksAcross + bx) * 64];
			int const diff = co[0] - previous[c];
			int const category = Category(diff);

			previous[c] = co[0];
			bits->Put(dc[t].code[category], dc[t].length[category]);
			PutValue(bits, diff, category);

			int zeros = 0;

			for (int k = 1; k < 64; k++)
			{
				int const value = co[Zigzag()[k]];

				if (value == 0)
				{
					zeros++;
					continue;
				}

				while (zeros > 15)
				{
					bits->Put(ac[t].code[0xF0], ac[t].length[0xF0]);
					zeros -= 16;
				}

				int const size = Category(value);
				int const symbol = zeros * 16 + size;

				bits->Put(ac[t].code[symbol], ac[t].length[symbol]);
				PutValue(bits, value, size);
				zeros = 0;
			}

			if (zeros > 0)
			{
				bits->Put(ac[t].code[0x00], ac[t].length[0x00]);   // end of block
			}
		};

		auto scan = [&](std::vector<int> const &comps)
		{
			f.insert(f.end(), { 0xFF, 0xDA });
			Put16(&f, 6 + 2u * (uint32_t)comps.size());
			f.push_back((uint8_t)comps.size());

			for (int c : comps)
			{
				f.push_back((uint8_t)(o.rgbAdobe ? "RGB"[c] : c + 1));
				f.push_back((uint8_t)(((c == 0 || o.rgbAdobe) ? 0 : 1) << 4 | ((c == 0 || o.rgbAdobe) ? 0 : 1)));
			}

			f.insert(f.end(), { 0, 63, 0 });
			previous[0] = previous[1] = previous[2] = 0;

			Bits bits(&f);
			uint64_t count, columns;
			uint32_t blocksAcross0 = 0, blocksDown0 = 0;

			if (comps.size() == 1)
			{
				int const c = comps[0];
				uint32_t const compWidth = (width * (uint32_t)h[c] + (uint32_t)hMax - 1) / (uint32_t)hMax, compHeight = (height * (uint32_t)v[c] + (uint32_t)vMax - 1) / (uint32_t)vMax;

				blocksAcross0 = (compWidth + 7) / 8;
				blocksDown0 = (compHeight + 7) / 8;
				columns = blocksAcross0;
				count = (uint64_t)blocksAcross0 * blocksDown0;
			}
			else
			{
				columns = mcusAcross;
				count = (uint64_t)mcusAcross * mcusDown;
			}

			int restartNumber = 0;

			for (uint64_t m = 0; m < count; m++)
			{
				if (o.restart && m > 0 && m % o.restart == 0)
				{
					bits.Flush();
					f.push_back(0xFF);
					f.push_back((uint8_t)(0xD0 + restartNumber));
					restartNumber = (restartNumber + 1) & 7;
					previous[0] = previous[1] = previous[2] = 0;
				}

				if (comps.size() == 1)
				{
					codeBlock(&bits, comps[0], (uint32_t)(m % columns), (uint32_t)(m / columns));
				}
				else
				{
					for (int c : comps)
					{
						for (int by = 0; by < v[c]; by++)
						{
							for (int bx = 0; bx < h[c]; bx++)
							{
								codeBlock(&bits, c, (uint32_t)(m % columns) * (uint32_t)h[c] + (uint32_t)bx, (uint32_t)(m / columns) * (uint32_t)v[c] + (uint32_t)by);
							}
						}
					}
				}
			}

			bits.Flush();
		};

		// ---- the progressive scans (ITU T.81 G.1.2): the same coefficients the baseline file holds, sent as a script of scans
		struct ProgScan { std::vector<int> comps; int ss, se, ah, al; };

		if (o.progressive)
		{
			std::vector<ProgScan> script;
			std::vector<int> every;

			for (int c = 0; c < nComp; c++)
			{
				every.push_back(c);
			}

			if (o.progressive == 1)   // the way libjpeg's default progressive script goes
			{
				script.push_back({ every, 0, 0, 0, 1 });
				script.push_back({ { 0 }, 1, 5, 0, 2 });

				for (int c = nComp - 1; c >= 1; c--)
				{
					script.push_back({ { c }, 1, 63, 0, 1 });
				}

				script.push_back({ { 0 }, 6, 63, 0, 2 });
				script.push_back({ { 0 }, 1, 63, 2, 1 });
				script.push_back({ every, 0, 0, 1, 0 });

				for (int c = nComp - 1; c >= 1; c--)
				{
					script.push_back({ { c }, 1, 63, 1, 0 });
				}

				script.push_back({ { 0 }, 1, 63, 1, 0 });
			}
			else if (o.progressive == 2)   // bands only
			{
				script.push_back({ every, 0, 0, 0, 0 });

				for (int c = 0; c < nComp; c++)
				{
					script.push_back({ { c }, 1, 5, 0, 0 });
					script.push_back({ { c }, 6, 63, 0, 0 });
				}
			}
			else if (o.progressive == 3)   // three bits of approximation, every refinement
			{
				script.push_back({ every, 0, 0, 0, 3 });

				for (int c = 0; c < nComp; c++)
				{
					script.push_back({ { c }, 1, 63, 0, 3 });
				}

				for (int al = 2; al >= 0; al--)
				{
					script.push_back({ every, 0, 0, al + 1, al });

					for (int c = 0; c < nComp; c++)
					{
						script.push_back({ { c }, 1, 63, al + 1, al });
					}
				}
			}
			else   // 4: every scan one component's, DC alone, then all its AC
			{
				for (int c = 0; c < nComp; c++)
				{
					script.push_back({ { c }, 0, 0, 0, 0 });
				}

				for (int c = 0; c < nComp; c++)
				{
					script.push_back({ { c }, 1, 63, 0, 0 });
				}
			}

			for (ProgScan const &sc : script)
			{
				f.insert(f.end(), { 0xFF, 0xDA });
				Put16(&f, 6 + 2u * (uint32_t)sc.comps.size());
				f.push_back((uint8_t)sc.comps.size());

				for (int c : sc.comps)
				{
					int const t = (c == 0 || o.rgbAdobe) ? 0 : 1;

					f.push_back((uint8_t)(o.rgbAdobe ? "RGB"[c] : c + 1));
					f.push_back((uint8_t)(t << 4 | t));
				}

				f.push_back((uint8_t)sc.ss);
				f.push_back((uint8_t)sc.se);
				f.push_back((uint8_t)(sc.ah << 4 | sc.al));

				Bits bits(&f);
				int pred[3] = { 0, 0, 0 };
				uint32_t eobrun = 0;
				std::vector<int> pending;   // correction bits that belong to the end-of-band run
				int const sizeAcross = (int)sc.comps.size();
				uint64_t count, columns;

				if (sizeAcross == 1)
				{
					int const c = sc.comps[0];
					uint32_t const compWidth = (width * (uint32_t)h[c] + (uint32_t)hMax - 1) / (uint32_t)hMax, compHeight = (height * (uint32_t)v[c] + (uint32_t)vMax - 1) / (uint32_t)vMax;

					columns = (compWidth + 7) / 8;
					count = columns * ((compHeight + 7) / 8);
				}
				else
				{
					columns = mcusAcross;
					count = (uint64_t)mcusAcross * mcusDown;
				}

				auto const emitEobrun = [&](EncTable const &acTable)
				{
					if (eobrun > 0)
					{
						int bitsOfRun = 0;

						for (uint32_t r = eobrun; r > 1; r >>= 1)
						{
							bitsOfRun++;
						}

						bits.Put(acTable.code[bitsOfRun << 4], acTable.length[bitsOfRun << 4]);

						if (bitsOfRun > 0)
						{
							bits.Put(eobrun & ((1u << bitsOfRun) - 1), bitsOfRun);
						}

						eobrun = 0;

						for (int bit : pending)
						{
							bits.Put((uint32_t)bit, 1);
						}

						pending.clear();
					}
				};

				auto const codeProgBlock = [&](int c, uint32_t bx, uint32_t by)
				{
					int const t = (c == 0 || o.rgbAdobe) ? 0 : 1;
					uint32_t const blocksAcross = planes[c].w / 8;
					int const *co = &coefficient[c][((size_t)by * blocksAcross + bx) * 64];
					EncTable const &dcTable = dc[t], &acTable = ac[t];

					if (sc.ss == 0)
					{
						if (sc.ah == 0)
						{
							int const value = co[0] >> sc.al, diff = value - pred[c];
							int const category = Category(diff);

							pred[c] = value;
							bits.Put(dcTable.code[category], dcTable.length[category]);
							PutValue(&bits, diff, category);
						}
						else
						{
							bits.Put((uint32_t)((co[0] >> sc.al) & 1), 1);
						}

						return;
					}

					if (sc.ah == 0)
					{
						int run = 0;

						for (int k = sc.ss; k <= sc.se; k++)
						{
							int const raw = co[Zigzag()[k]];
							int const magnitude = (raw < 0 ? -raw : raw) >> sc.al;

							if (magnitude == 0)
							{
								run++;
								continue;
							}

							emitEobrun(acTable);

							while (run > 15)
							{
								bits.Put(acTable.code[0xF0], acTable.length[0xF0]);
								run -= 16;
							}

							int const category = Category(magnitude);
							int const symbol = run * 16 + category;

							bits.Put(acTable.code[symbol], acTable.length[symbol]);
							PutValue(&bits, raw < 0 ? -magnitude : magnitude, category);
							run = 0;
						}

						if (run > 0)
						{
							eobrun++;

							if (eobrun == 0x7FFF)
							{
								emitEobrun(acTable);
							}
						}

						return;
					}

					// a refining scan of an AC band
					int absolute[64];
					int lastNew = 0;

					for (int k = sc.ss; k <= sc.se; k++)
					{
						int const raw = co[Zigzag()[k]];

						absolute[k] = (raw < 0 ? -raw : raw) >> sc.al;

						if (absolute[k] == 1)
						{
							lastNew = k;
						}
					}

					int run = 0;
					std::vector<int> mine;   // this block's own correction bits, not yet sent

					for (int k = sc.ss; k <= sc.se; k++)
					{
						if (absolute[k] == 0)
						{
							run++;
							continue;
						}

						while (run > 15 && k <= lastNew)
						{
							emitEobrun(acTable);
							bits.Put(acTable.code[0xF0], acTable.length[0xF0]);
							run -= 16;

							for (int bit : mine)
							{
								bits.Put((uint32_t)bit, 1);
							}

							mine.clear();
						}

						if (absolute[k] > 1)
						{
							mine.push_back(absolute[k] & 1);
							continue;
						}

						emitEobrun(acTable);
						bits.Put(acTable.code[run * 16 + 1], acTable.length[run * 16 + 1]);
						bits.Put(co[Zigzag()[k]] < 0 ? 0u : 1u, 1);

						for (int bit : mine)
						{
							bits.Put((uint32_t)bit, 1);
						}

						mine.clear();
						run = 0;
					}

					if (run > 0 || !mine.empty())
					{
						eobrun++;
						pending.insert(pending.end(), mine.begin(), mine.end());

						if (eobrun == 0x7FFF || pending.size() > 900)
						{
							emitEobrun(acTable);
						}
					}
				};

				int restartNumber = 0;
				int const lastT = (sc.comps[0] == 0 || o.rgbAdobe) ? 0 : 1;

				for (uint64_t m = 0; m < count; m++)
				{
					if (o.restart && m > 0 && m % o.restart == 0)
					{
						emitEobrun(ac[lastT]);
						bits.Flush();
						f.push_back(0xFF);
						f.push_back((uint8_t)(0xD0 + restartNumber));
						restartNumber = (restartNumber + 1) & 7;
						pred[0] = pred[1] = pred[2] = 0;
					}

					if (sizeAcross == 1)
					{
						codeProgBlock(sc.comps[0], (uint32_t)(m % columns), (uint32_t)(m / columns));
					}
					else
					{
						for (int c : sc.comps)
						{
							for (int by = 0; by < v[c]; by++)
							{
								for (int bx = 0; bx < h[c]; bx++)
								{
									codeProgBlock(c, (uint32_t)(m % columns) * (uint32_t)h[c] + (uint32_t)bx, (uint32_t)(m / columns) * (uint32_t)v[c] + (uint32_t)by);
								}
							}
						}
					}
				}

				emitEobrun(ac[lastT]);
				bits.Flush();
			}
		}
		else if (o.separateScans && nComp > 1)
		{
			for (int c = 0; c < nComp; c++)
			{
				scan({ c });
			}
		}
		else
		{
			std::vector<int> all;

			for (int c = 0; c < nComp; c++)
			{
				all.push_back(c);
			}

			scan(all);
		}

		f.push_back(0xFF);
		f.push_back(0xD9);
		p.bytes = f;
		return p;
	}

	// THE WORST SMALL PROGRESSIVE FILES the order rules allow: components 4:4:4 (1 or 3), every one of the 64 places of each its own scan, first at bit scansPerPlace - 1 and then refined down bit by bit to bit 0
	// (3 components, 14 scans a place: 2,688 scans in all), every AC scan end-of-band runs over the whole picture (a few bytes), every DC scan one symbol or one bit a block. All the numbers are zero, so the picture
	// is flat grey; what is measured is the work the decoder does: each scan visits every block of its component. restart: blocks between restart markers (0: none; each interval holds its own runs).
	// runExtra: blocks the FIRST run of each AC scan claims past the ones there are (a lie: a run does not go past its scan or its interval).
	struct WorstProgressiveOptions
	{
		int components = 3;
		int scansPerPlace = 14;
		uint32_t restart = 0;
		uint32_t runExtra = 0;
	};

	inline std::vector<uint8_t> WorstProgressiveJpeg(uint32_t width, uint32_t height, WorstProgressiveOptions o)
	{
		using namespace jpeg;
		std::vector<uint8_t> f = { 0xFF, 0xD8, 0xFF, 0xDB, 0x00, 0x43, 0x00 };

		f.insert(f.end(), 64, (uint8_t)16);
		f.insert(f.end(), { 0xFF, 0xC2 });
		Put16(&f, 8 + 3u * (uint32_t)o.components);
		f.push_back(8);
		Put16(&f, height);
		Put16(&f, width);
		f.push_back((uint8_t)o.components);

		for (int c = 0; c < o.components; c++)
		{
			f.push_back((uint8_t)(c + 1));
			f.push_back(0x11);
			f.push_back(0);
		}

		EncTable const dc = DcTable(0);
		std::vector<uint8_t> symbols;
		std::vector<int> lengths;

		for (int run = 0; run <= 14; run++)
		{
			symbols.push_back((uint8_t)(run * 16));
			lengths.push_back(4);
		}

		EncTable const ac = MakeEncTable(symbols, lengths);

		for (int cls = 0; cls < 2; cls++)
		{
			EncTable const &t = cls == 0 ? dc : ac;

			f.insert(f.end(), { 0xFF, 0xC4 });
			Put16(&f, 2 + 1 + 16 + (uint32_t)t.values.size());
			f.push_back((uint8_t)(cls << 4));

			for (int l = 1; l <= 16; l++)
			{
				f.push_back(t.counts[l]);
			}

			f.insert(f.end(), t.values.begin(), t.values.end());
		}

		if (o.restart)
		{
			f.insert(f.end(), { 0xFF, 0xDD, 0x00, 0x04 });
			Put16(&f, o.restart);
		}

		uint64_t const blocks = (uint64_t)((width + 7) / 8) * ((height + 7) / 8);

		for (int c = 0; c < o.components; c++)
		{
			for (int place = 0; place < 64; place++)
			{
				for (int al = o.scansPerPlace - 1; al >= 0; al--)
				{
					int const ah = al == o.scansPerPlace - 1 ? 0 : al + 1;

					f.insert(f.end(), { 0xFF, 0xDA });
					Put16(&f, 6 + 2);
					f.push_back(1);
					f.push_back((uint8_t)(c + 1));
					f.push_back(0x00);
					f.push_back((uint8_t)place);
					f.push_back((uint8_t)place);
					f.push_back((uint8_t)(ah << 4 | al));

					Bits bits(&f);
					int restartNumber = 0;
					bool firstRun = true;

					for (uint64_t from = 0; from < blocks; from += o.restart ? o.restart : blocks)
					{
						uint64_t const inInterval = o.restart ? (std::min)((uint64_t)o.restart, blocks - from) : blocks;

						if (from > 0)
						{
							bits.Flush();
							f.push_back(0xFF);
							f.push_back((uint8_t)(0xD0 + restartNumber));
							restartNumber = (restartNumber + 1) & 7;
						}

						if (place == 0)
						{
							for (uint64_t b = 0; b < inInterval; b++)
							{
								if (ah == 0)
								{
									bits.Put(dc.code[0], dc.length[0]);   // a difference of 0
								}
								else
								{
									bits.Put(0, 1);   // the next bit of a DC number, 0
								}
							}
						}
						else
						{
							uint64_t left = inInterval + (firstRun ? o.runExtra : 0);

							firstRun = false;

							while (left > 0)
							{
								uint64_t const take = left > 32767 ? 32767 : left;
								int run = 0;

								while ((2ull << run) <= take)
								{
									run++;
								}

								bits.Put(ac.code[run * 16], ac.length[run * 16]);

								if (run > 0)
								{
									bits.Put((uint32_t)(take - (1ull << run)), run);
								}

								left -= take;
							}
						}
					}

					bits.Flush();
				}
			}
		}

		f.push_back(0xFF);
		f.push_back(0xD9);
		return f;
	}

	inline std::vector<uint8_t> WorstProgressiveJpeg(uint32_t width, uint32_t height, int scansPerPlace)
	{
		WorstProgressiveOptions o;

		o.scansPerPlace = scansPerPlace;
		return WorstProgressiveJpeg(width, height, o);
	}
}
