// image_fixtures.h: PICTURES MADE BY THE TEST ITSELF, from pixels it chose, with the BGRA each must decode to worked out beside them by the plainest sums (never by the decoder under test). Written
// 2026-12-20 for the Open Inteng Linux release. Header only: tests/host_image_decode_test.cpp (both systems) and the test that lays our decoder beside Windows' own (host_image_decode_wic_test.cpp) use it.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//   - a PNG of any colour type and depth, filtered with every filter in turn (a row each), interlaced (Adam7) or not, with a palette and its see-through, or a see-through colour, whose data is stored
//     (blocks with no compression) or fixed-Huffman coded with a greedy match search (so both block kinds of the compressed data the decoder reads, besides the dynamic ones real encoders make);
//   - a BMP of 1, 4, 8, 16, 24 and 32 bits, with a palette or masks, bottom-up or top-down, run-length coded (RLE8 and RLE4).
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <string>
#include <vector>

namespace fixtures
{
	struct Picture
	{
		std::vector<uint8_t> bytes;      // the file
		uint32_t width = 0, height = 0;
		std::vector<uint8_t> bgra;       // what it must decode to
	};

	struct Random
	{
		uint64_t state;
		explicit Random(uint64_t seed) : state(seed * 2654435761u + 88172645463325252ull) {}
		uint32_t Next()
		{
			state ^= state << 13;
			state ^= state >> 7;
			state ^= state << 17;
			return (uint32_t)(state >> 11);
		}
	};

	inline void Put32Be(std::vector<uint8_t> *to, uint32_t value)
	{
		to->push_back((uint8_t)(value >> 24));
		to->push_back((uint8_t)(value >> 16));
		to->push_back((uint8_t)(value >> 8));
		to->push_back((uint8_t)value);
	}

	inline void Put16Le(std::vector<uint8_t> *to, uint32_t value)
	{
		to->push_back((uint8_t)value);
		to->push_back((uint8_t)(value >> 8));
	}

	inline void Put32Le(std::vector<uint8_t> *to, uint32_t value)
	{
		Put16Le(to, value & 0xFFFF);
		Put16Le(to, value >> 16);
	}

	inline uint32_t Crc(uint8_t const *bytes, size_t size)
	{
		uint32_t c = 0xFFFFFFFFu;

		for (size_t i = 0; i < size; i++)
		{
			c ^= bytes[i];

			for (int k = 0; k < 8; k++)
			{
				c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
			}
		}

		return c ^ 0xFFFFFFFFu;
	}

	inline uint32_t AdlerOf(std::vector<uint8_t> const &bytes)
	{
		uint32_t a = 1, b = 0;

		for (uint8_t v : bytes)
		{
			a = (a + v) % 65521u;
			b = (b + a) % 65521u;
		}

		return (b << 16) | a;
	}

	inline void Chunk(std::vector<uint8_t> *file, char const *type, std::vector<uint8_t> const &data)
	{
		std::vector<uint8_t> body(type, type + 4);

		body.insert(body.end(), data.begin(), data.end());
		Put32Be(file, (uint32_t)data.size());
		file->insert(file->end(), body.begin(), body.end());
		Put32Be(file, Crc(body.data(), body.size()));
	}

	// ---- the compressed data
	struct BitWriter
	{
		std::vector<uint8_t> bytes;
		uint32_t buffer = 0;
		int count = 0;

		void Bits(uint32_t value, int n)   // least significant bit first
		{
			for (int i = 0; i < n; i++)
			{
				buffer |= ((value >> i) & 1u) << count;

				if (++count == 8)
				{
					bytes.push_back((uint8_t)buffer);
					buffer = 0;
					count = 0;
				}
			}
		}

		void Code(uint32_t code, int n)   // a Huffman code, most significant bit first
		{
			for (int i = n - 1; i >= 0; i--)
			{
				Bits((code >> i) & 1u, 1);
			}
		}

		void Flush()
		{
			if (count)
			{
				bytes.push_back((uint8_t)buffer);
				buffer = 0;
				count = 0;
			}
		}
	};

	inline void FixedLiteral(BitWriter *w, uint32_t symbol)
	{
		if (symbol < 144) w->Code(0x30 + symbol, 8);
		else if (symbol < 256) w->Code(0x190 + (symbol - 144), 9);
		else if (symbol < 280) w->Code(symbol - 256, 7);
		else w->Code(0xC0 + (symbol - 280), 8);
	}

	// zlib data: stored blocks (compress false) or one fixed-Huffman block with a greedy search for earlier copies (compress true)
	inline std::vector<uint8_t> Zlib(std::vector<uint8_t> const &raw, bool compress)
	{
		std::vector<uint8_t> out = { 0x78, 0x01 };

		if (!compress)
		{
			size_t at = 0;

			do
			{
				size_t const n = (std::min<size_t>)(raw.size() - at, 65535);
				bool const last = at + n >= raw.size();

				out.push_back(last ? 1 : 0);
				Put16Le(&out, (uint32_t)n);
				Put16Le(&out, (uint32_t)(n ^ 0xFFFF));
				out.insert(out.end(), raw.begin() + (std::ptrdiff_t)at, raw.begin() + (std::ptrdiff_t)(at + n));
				at += n;
			} while (at < raw.size());
		}
		else
		{
			static uint16_t const lengthBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
			static uint8_t const lengthExtra[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
			static uint16_t const distanceBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
			static uint8_t const distanceExtra[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };
			BitWriter w;

			w.Bits(1, 1);   // the last block
			w.Bits(1, 2);   // fixed codes

			size_t at = 0;

			while (at < raw.size())
			{
				size_t bestLength = 0, bestDistance = 0;
				size_t const from = at > 4096 ? at - 4096 : 0;

				for (size_t candidate = from; candidate < at; candidate++)
				{
					size_t n = 0;

					while (at + n < raw.size() && n < 258 && raw[candidate + n] == raw[at + n])
					{
						n++;
					}

					if (n > bestLength)
					{
						bestLength = n;
						bestDistance = at - candidate;
					}
				}

				if (bestLength >= 3)
				{
					int code = 28;

					while (lengthBase[code] > bestLength)
					{
						code--;
					}

					FixedLiteral(&w, 257 + (uint32_t)code);
					w.Bits((uint32_t)(bestLength - lengthBase[code]), lengthExtra[code]);

					int dcode = 29;

					while (distanceBase[dcode] > bestDistance)
					{
						dcode--;
					}

					w.Code((uint32_t)dcode, 5);
					w.Bits((uint32_t)(bestDistance - distanceBase[dcode]), distanceExtra[dcode]);
					at += bestLength;
				}
				else
				{
					FixedLiteral(&w, raw[at]);
					at++;
				}
			}

			FixedLiteral(&w, 256);
			w.Flush();
			out.insert(out.end(), w.bytes.begin(), w.bytes.end());
		}

		Put32Be(&out, AdlerOf(raw));
		return out;
	}

	// ---- PNG
	struct PngOptions
	{
		int colour = 6;        // 0 grey, 2 colour, 3 palette, 4 grey and alpha, 6 colour and alpha
		int depth = 8;
		bool interlace = false;
		bool compress = false;
		bool see = false;      // a palette's see-through values, or the one see-through colour of a grey or a colour picture
		uint32_t seed = 1;
	};

	inline int PngChannels(int colour) { return colour == 0 ? 1 : colour == 2 ? 3 : colour == 3 ? 1 : colour == 4 ? 2 : 4; }

	inline uint8_t Narrow(uint32_t v, int depth) { return depth == 16 ? (uint8_t)((v * 255u + 32767u) / 65535u) : depth == 8 ? (uint8_t)v : (uint8_t)(v * 255u / ((1u << depth) - 1u)); }

	inline Picture MakePng(uint32_t width, uint32_t height, PngOptions const &o)
	{
		Picture p;
		Random random(o.seed);
		int const channels = PngChannels(o.colour);
		uint32_t const maxValue = o.depth == 16 ? 65535u : (1u << o.depth) - 1u;
		std::vector<uint32_t> samples((size_t)width * height * channels);
		std::vector<uint8_t> palette;
		std::vector<uint8_t> alphaOfPalette;
		uint32_t key[3] = { 0, 0, 0 };

		p.width = width;
		p.height = height;

		size_t const paletteSize = o.colour == 3 ? (size_t)(std::min<uint32_t>)(maxValue + 1, 200) : 0;

		for (size_t i = 0; i < paletteSize; i++)
		{
			palette.push_back((uint8_t)random.Next());
			palette.push_back((uint8_t)random.Next());
			palette.push_back((uint8_t)random.Next());
			alphaOfPalette.push_back((uint8_t)(o.see ? random.Next() : 255));
		}

		for (uint32_t &v : samples)
		{
			v = o.colour == 3 ? random.Next() % (uint32_t)paletteSize : random.Next() % (maxValue + 1);
		}

		if (o.see && (o.colour == 0 || o.colour == 2))
		{
			// the see-through colour is one that is used: the first pixel's
			for (int c = 0; c < channels; c++)
			{
				key[c] = samples[(size_t)c];
			}
		}

		// what each pixel must decode to
		p.bgra.assign((size_t)width * height * 4, 0);

		for (size_t i = 0; i < (size_t)width * height; i++)
		{
			uint32_t const *s = &samples[i * channels];
			uint8_t r, g, b, a = 255;

			if (o.colour == 3)
			{
				r = palette[s[0] * 3];
				g = palette[s[0] * 3 + 1];
				b = palette[s[0] * 3 + 2];
				a = alphaOfPalette[s[0]];
			}
			else if (o.colour == 0 || o.colour == 4)
			{
				r = g = b = Narrow(s[0], o.depth);

				if (o.colour == 4)
				{
					a = Narrow(s[1], o.depth);
				}
				else if (o.see && s[0] == key[0])
				{
					a = 0;

					if (o.depth <= 8)
					{
						r = g = b = 0;   // Windows' decoder gives the see-through colour of a grey picture of 8 bits or fewer as all zero
					}
				}
			}
			else
			{
				r = Narrow(s[0], o.depth);
				g = Narrow(s[1], o.depth);
				b = Narrow(s[2], o.depth);

				if (o.colour == 6)
				{
					a = Narrow(s[3], o.depth);
				}
				else if (o.see && s[0] == key[0] && s[1] == key[1] && s[2] == key[2])
				{
					a = 0;
				}
			}

			p.bgra[i * 4] = b;
			p.bgra[i * 4 + 1] = g;
			p.bgra[i * 4 + 2] = r;
			p.bgra[i * 4 + 3] = a;
		}

		// the rows, filtered, pass by pass
		struct PassShape { uint32_t x0, y0, dx, dy; };
		std::vector<PassShape> passes;

		if (o.interlace)
		{
			passes = { { 0, 0, 8, 8 }, { 4, 0, 8, 8 }, { 0, 4, 4, 8 }, { 2, 0, 4, 4 }, { 0, 2, 2, 4 }, { 1, 0, 2, 2 }, { 0, 1, 1, 2 } };
		}
		else
		{
			passes = { { 0, 0, 1, 1 } };
		}

		std::vector<uint8_t> raw;
		int const bitsPerPixel = channels * o.depth;
		size_t const bytesPerPixel = bitsPerPixel >= 8 ? (size_t)bitsPerPixel / 8 : 1;
		int filterRotor = 0;

		for (PassShape const &pass : passes)
		{
			uint32_t const pw = width > pass.x0 ? (width - pass.x0 + pass.dx - 1) / pass.dx : 0, ph = height > pass.y0 ? (height - pass.y0 + pass.dy - 1) / pass.dy : 0;

			if (!pw || !ph)
			{
				continue;
			}

			size_t const rowBytes = ((size_t)pw * bitsPerPixel + 7) / 8;
			std::vector<uint8_t> previous(rowBytes, 0);

			for (uint32_t row = 0; row < ph; row++)
			{
				std::vector<uint8_t> line(rowBytes, 0);
				uint32_t const y = pass.y0 + row * pass.dy;

				for (uint32_t i = 0; i < pw; i++)
				{
					uint32_t const x = pass.x0 + i * pass.dx;

					for (int c = 0; c < channels; c++)
					{
						uint32_t const v = samples[((size_t)y * width + x) * channels + c];
						size_t const index = (size_t)i * channels + c;

						if (o.depth == 16)
						{
							line[index * 2] = (uint8_t)(v >> 8);
							line[index * 2 + 1] = (uint8_t)v;
						}
						else if (o.depth == 8)
						{
							line[index] = (uint8_t)v;
						}
						else
						{
							size_t const bit = index * (size_t)o.depth;

							line[bit >> 3] = (uint8_t)(line[bit >> 3] | (v << (8 - o.depth - (int)(bit & 7))));
						}
					}
				}

				int const filter = filterRotor++ % 5;
				std::vector<uint8_t> filtered(rowBytes);

				for (size_t i = 0; i < rowBytes; i++)
				{
					int const left = i >= bytesPerPixel ? line[i - bytesPerPixel] : 0, up = previous[i], upLeft = i >= bytesPerPixel ? previous[i - bytesPerPixel] : 0;
					int predictor = 0;

					if (filter == 1) predictor = left;
					else if (filter == 2) predictor = up;
					else if (filter == 3) predictor = (left + up) / 2;
					else if (filter == 4)
					{
						int const pa = abs(up - upLeft), pb = abs(left - upLeft), pc = abs(left + up - 2 * upLeft);

						predictor = (pa <= pb && pa <= pc) ? left : (pb <= pc ? up : upLeft);
					}

					filtered[i] = (uint8_t)(line[i] - predictor);
				}

				raw.push_back((uint8_t)filter);
				raw.insert(raw.end(), filtered.begin(), filtered.end());
				previous = line;
			}
		}

		std::vector<uint8_t> file = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
		std::vector<uint8_t> header;

		Put32Be(&header, width);
		Put32Be(&header, height);
		header.push_back((uint8_t)o.depth);
		header.push_back((uint8_t)o.colour);
		header.push_back(0);
		header.push_back(0);
		header.push_back(o.interlace ? 1 : 0);
		Chunk(&file, "IHDR", header);

		if (o.colour == 3)
		{
			Chunk(&file, "PLTE", palette);

			if (o.see)
			{
				Chunk(&file, "tRNS", alphaOfPalette);
			}
		}
		else if (o.see && (o.colour == 0 || o.colour == 2))
		{
			std::vector<uint8_t> k;

			for (int c = 0; c < channels; c++)
			{
				k.push_back((uint8_t)(key[c] >> 8));
				k.push_back((uint8_t)key[c]);
			}

			Chunk(&file, "tRNS", k);
		}

		std::vector<uint8_t> const z = Zlib(raw, o.compress);

		// the data in parts of at most 3000 bytes, as an encoder writes several
		for (size_t at = 0; at < z.size(); at += 3000)
		{
			Chunk(&file, "IDAT", std::vector<uint8_t>(z.begin() + (std::ptrdiff_t)at, z.begin() + (std::ptrdiff_t)(std::min)(z.size(), at + 3000)));
		}

		Chunk(&file, "IEND", std::vector<uint8_t>());
		p.bytes = file;
		return p;
	}

	// ---- BMP
	struct BmpOptions
	{
		int bits = 24;
		bool topDown = false;
		int compression = 0;     // 0 none, 1 RLE8, 2 RLE4, 3 bit masks
		uint32_t seed = 1;
		bool coreHeader = false; // the 12-byte OS/2 header (no compression, bottom-up)
	};

	inline Picture MakeBmp(uint32_t width, uint32_t height, BmpOptions const &o)
	{
		Picture p;
		Random random(o.seed);
		std::vector<uint8_t> palette;
		size_t const entries = o.bits <= 8 ? (size_t)1 << o.bits : 0;

		p.width = width;
		p.height = height;
		p.bgra.assign((size_t)width * height * 4, 0);

		for (size_t i = 0; i < entries; i++)
		{
			palette.push_back((uint8_t)random.Next());   // blue
			palette.push_back((uint8_t)random.Next());   // green
			palette.push_back((uint8_t)random.Next());   // red
		}

		std::vector<uint8_t> pixelData;
		size_t const stride = (((size_t)width * o.bits + 31) / 32) * 4;

		auto const setPixel = [&](uint32_t x, uint32_t y, uint8_t r, uint8_t g, uint8_t b)
		{
			uint8_t *to = &p.bgra[((size_t)y * width + x) * 4];

			to[0] = b;
			to[1] = g;
			to[2] = r;
			to[3] = 255;
		};

		if (o.compression == 1 || o.compression == 2)
		{
			// run-length: each row bottom first is runs of a repeated index and absolute runs, ended by an end of line, the last by the end of the picture
			bool const four = o.compression == 2;

			for (uint32_t row = 0; row < height; row++)
			{
				uint32_t const y = height - 1 - row;   // bottom-up
				std::vector<uint32_t> index(width);

				for (uint32_t x = 0; x < width; x++)
				{
					index[x] = (random.Next() % 3 == 0 && x > 0) ? index[x - 1] : random.Next() % (uint32_t)entries;
					setPixel(x, y, palette[index[x] * 3 + 2], palette[index[x] * 3 + 1], palette[index[x] * 3]);
				}

				uint32_t x = 0;

				while (x < width)
				{
					uint32_t run = 1;

					while (x + run < width && index[x + run] == index[x] && run < 255)
					{
						run++;
					}

					if (four)
					{
						if (run >= 2 && x + run <= width)
						{
							pixelData.push_back((uint8_t)run);
							pixelData.push_back((uint8_t)((index[x] << 4) | index[x]));
							x += run;
							continue;
						}

						uint32_t literal = (std::min<uint32_t>)(width - x, 4);

						if (literal < 3)
						{
							// a short tail: single pixels as runs of 1 (one pixel, in the high nibble, with a low one that is not used)
							pixelData.push_back(1);
							pixelData.push_back((uint8_t)(index[x] << 4));
							x++;
							continue;
						}

						pixelData.push_back(0);
						pixelData.push_back((uint8_t)literal);

						std::vector<uint8_t> packed((literal + 1) / 2, 0);

						for (uint32_t i = 0; i < literal; i++)
						{
							packed[i / 2] = (uint8_t)(packed[i / 2] | ((i & 1) ? index[x + i] : index[x + i] << 4));
						}

						pixelData.insert(pixelData.end(), packed.begin(), packed.end());

						if (packed.size() & 1)
						{
							pixelData.push_back(0);
						}

						x += literal;
					}
					else if (run >= 2)
					{
						pixelData.push_back((uint8_t)run);
						pixelData.push_back((uint8_t)index[x]);
						x += run;
					}
					else
					{
						uint32_t literal = (std::min<uint32_t>)(width - x, 5);

						if (literal < 3)
						{
							pixelData.push_back(1);
							pixelData.push_back((uint8_t)index[x]);
							x++;
							continue;
						}

						pixelData.push_back(0);
						pixelData.push_back((uint8_t)literal);

						for (uint32_t i = 0; i < literal; i++)
						{
							pixelData.push_back((uint8_t)index[x + i]);
						}

						if (literal & 1)
						{
							pixelData.push_back(0);
						}

						x += literal;
					}
				}

				pixelData.push_back(0);
				pixelData.push_back(row + 1 == height ? 1 : 0);
			}
		}
		else
		{
			uint32_t const rMask = o.bits == 16 ? 0xF800u : 0x00FF0000u, gMask = o.bits == 16 ? 0x07E0u : 0x0000FF00u, bMask = o.bits == 16 ? 0x001Fu : 0x000000FFu;

			for (uint32_t row = 0; row < height; row++)
			{
				std::vector<uint8_t> line(stride, 0);
				uint32_t const y = o.topDown ? row : height - 1 - row;

				for (uint32_t x = 0; x < width; x++)
				{
					if (o.bits <= 8)
					{
						uint32_t const index = random.Next() % (uint32_t)entries;
						size_t const bit = (size_t)x * o.bits;

						line[bit >> 3] = (uint8_t)(line[bit >> 3] | (index << (8 - o.bits - (int)(bit & 7))));
						setPixel(x, y, palette[index * 3 + 2], palette[index * 3 + 1], palette[index * 3]);
					}
					else if (o.bits == 24)
					{
						uint8_t const b = (uint8_t)random.Next(), g = (uint8_t)random.Next(), r = (uint8_t)random.Next();

						line[(size_t)x * 3] = b;
						line[(size_t)x * 3 + 1] = g;
						line[(size_t)x * 3 + 2] = r;
						setPixel(x, y, r, g, b);
					}
					else if (o.bits == 32)
					{
						uint8_t const b = (uint8_t)random.Next(), g = (uint8_t)random.Next(), r = (uint8_t)random.Next(), fourth = (uint8_t)random.Next();

						line[(size_t)x * 4] = b;
						line[(size_t)x * 4 + 1] = g;
						line[(size_t)x * 4 + 2] = r;
						line[(size_t)x * 4 + 3] = fourth;   // not see-through: a plain 32-bit BMP's fourth byte is not taken for alpha
						setPixel(x, y, r, g, b);
					}
					else
					{
						// 16 bits: 5-5-5 without masks, 5-6-5 with them
						uint32_t const r5 = random.Next() & 31u, g6 = random.Next() & 63u, b5 = random.Next() & 31u;
						uint32_t pixel;
						uint8_t r, g, b;

						if (o.compression == 3)
						{
							pixel = (r5 << 11) | (g6 << 5) | b5;
							r = (uint8_t)((r5 << 3) | (r5 >> 2));   // the bits repeated
							g = (uint8_t)((g6 << 2) | (g6 >> 4));
							b = (uint8_t)((b5 << 3) | (b5 >> 2));
						}
						else
						{
							uint32_t const g5 = g6 & 31u;

							pixel = (r5 << 10) | (g5 << 5) | b5;
							r = (uint8_t)((r5 << 3) | (r5 >> 2));
							g = (uint8_t)((g5 << 3) | (g5 >> 2));
							b = (uint8_t)((b5 << 3) | (b5 >> 2));
						}

						line[(size_t)x * 2] = (uint8_t)pixel;
						line[(size_t)x * 2 + 1] = (uint8_t)(pixel >> 8);
						setPixel(x, y, r, g, b);
					}
				}

				pixelData.insert(pixelData.end(), line.begin(), line.end());
			}

			(void)rMask;
			(void)gMask;
			(void)bMask;
		}

		std::vector<uint8_t> file = { 'B', 'M', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
		std::vector<uint8_t> dib;
		std::vector<uint8_t> masks;

		if (o.coreHeader)
		{
			Put32Le(&dib, 12);
			Put16Le(&dib, width);
			Put16Le(&dib, height);
			Put16Le(&dib, 1);
			Put16Le(&dib, (uint32_t)o.bits);
		}
		else
		{
			Put32Le(&dib, 40);
			Put32Le(&dib, width);
			Put32Le(&dib, o.topDown ? (uint32_t)(-(int32_t)height) : height);
			Put16Le(&dib, 1);
			Put16Le(&dib, (uint32_t)o.bits);
			Put32Le(&dib, (uint32_t)o.compression);
			Put32Le(&dib, (uint32_t)pixelData.size());
			Put32Le(&dib, 2835);
			Put32Le(&dib, 2835);
			Put32Le(&dib, 0);
			Put32Le(&dib, 0);

			if (o.compression == 3)
			{
				Put32Le(&masks, 0xF800);
				Put32Le(&masks, 0x07E0);
				Put32Le(&masks, 0x001F);
			}
		}

		std::vector<uint8_t> paletteBytes;

		for (size_t i = 0; i < entries; i++)
		{
			if (o.coreHeader)
			{
				paletteBytes.insert(paletteBytes.end(), palette.begin() + (std::ptrdiff_t)i * 3, palette.begin() + (std::ptrdiff_t)i * 3 + 3);
			}
			else
			{
				paletteBytes.insert(paletteBytes.end(), palette.begin() + (std::ptrdiff_t)i * 3, palette.begin() + (std::ptrdiff_t)i * 3 + 3);
				paletteBytes.push_back(0);
			}
		}

		size_t const dataAt = 14 + dib.size() + masks.size() + paletteBytes.size();

		file.insert(file.end(), dib.begin(), dib.end());
		file.insert(file.end(), masks.begin(), masks.end());
		file.insert(file.end(), paletteBytes.begin(), paletteBytes.end());
		file.insert(file.end(), pixelData.begin(), pixelData.end());

		uint32_t const total = (uint32_t)file.size();

		memcpy(&file[2], &total, 4);   // (little-endian machines: the tests run on x86)
		uint32_t const at = (uint32_t)dataAt;

		memcpy(&file[10], &at, 4);
		p.bytes = file;
		return p;
	}
}
