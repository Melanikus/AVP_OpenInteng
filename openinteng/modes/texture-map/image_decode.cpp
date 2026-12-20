// image_decode.cpp: our own PNG and BMP decoders (image_decode.h says what they take and the rules they keep). Written 2026-12-20 for the Open Inteng Linux release.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Plain C++, no call of any operating system.
#include "image_decode.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <new>
#include <vector>

namespace host
{
	namespace
	{
		// ---- reading numbers out of the bytes, each place checked by the caller against the size it was given
		uint32_t Be32(uint8_t const *at) { return ((uint32_t)at[0] << 24) | ((uint32_t)at[1] << 16) | ((uint32_t)at[2] << 8) | (uint32_t)at[3]; }
		uint32_t Le16(uint8_t const *at) { return (uint32_t)at[0] | ((uint32_t)at[1] << 8); }
		uint32_t Le32(uint8_t const *at) { return (uint32_t)at[0] | ((uint32_t)at[1] << 8) | ((uint32_t)at[2] << 16) | ((uint32_t)at[3] << 24); }

		ImageDecodeResult Refuse(ImageDecodeResult result, std::string const &words, std::string *why)
		{
			if (why)
			{
				*why = words;
			}

			return result;
		}

		// the sides are held to their limits, in 64 bits so that no product can wrap
		bool SidesAllowed(uint64_t width, uint64_t height, uint32_t mostSide, uint64_t mostPixels)
		{
			return width >= 1 && height >= 1 && width <= mostSide && height <= mostSide && width * height <= mostPixels;
		}

		std::string SidesWords(uint64_t width, uint64_t height, uint32_t mostSide, uint64_t mostPixels)
		{
			return "it is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) + ": each side 1 to " + std::to_string(mostSide) + ", at most " +
				std::to_string((unsigned long long)mostPixels) + " pixels";
		}

		// the memory for the picture's pixels: width x height x 4 bytes, asked for only after the sides were allowed
		bool MakePixels(ImagePixels *out, uint32_t width, uint32_t height)
		{
			try
			{
				out->bgra.assign((size_t)width * height * 4, 0);
			}
			catch (std::bad_alloc const &)
			{
				out->bgra.clear();
				return false;
			}

			out->width = width;
			out->height = height;
			out->fileWidth = width;
			out->fileHeight = height;
			return true;
		}

		void Empty(ImagePixels *out)
		{
			*out = ImagePixels();
		}

		// ================================================================ PNG
		uint32_t const *CrcTable()
		{
			static uint32_t table[256];
			static bool made = false;

			if (!made)
			{
				for (uint32_t n = 0; n < 256; n++)
				{
					uint32_t c = n;

					for (int k = 0; k < 8; k++)
					{
						c = (c & 1) ? 0xEDB88320u ^ (c >> 1) : c >> 1;
					}

					table[n] = c;
				}

				made = true;
			}

			return table;
		}

		uint32_t Crc32(uint8_t const *bytes, size_t size)
		{
			uint32_t const *table = CrcTable();
			uint32_t c = 0xFFFFFFFFu;

			for (size_t i = 0; i < size; i++)
			{
				c = table[(c ^ bytes[i]) & 0xFF] ^ (c >> 8);
			}

			return c ^ 0xFFFFFFFFu;
		}

		uint32_t Adler32(uint8_t const *bytes, size_t size)
		{
			uint32_t a = 1, b = 0;

			for (size_t i = 0; i < size; i++)
			{
				a = (a + bytes[i]) % 65521u;
				b = (b + a) % 65521u;
			}

			return (b << 16) | a;
		}

		// ---- inflate (RFC 1951), bit by bit, small and plain; the output is held to exactly `limit` bytes
		struct InflateState
		{
			uint8_t const *in;
			size_t size, pos;
			uint32_t bitBuffer;
			int bitCount;
			std::vector<uint8_t> *out;
			size_t limit;
			char const *error;
		};

		struct Huffman
		{
			uint16_t count[16];     // how many codes of each length
			uint16_t symbol[288];   // the symbols, by code
		};

		bool NeedBits(InflateState &s, int need, uint32_t *value)
		{
			while (s.bitCount < need)
			{
				if (s.pos >= s.size)
				{
					s.error = "the compressed data ends too soon";
					return false;
				}

				s.bitBuffer |= (uint32_t)s.in[s.pos++] << s.bitCount;
				s.bitCount += 8;
			}

			*value = s.bitBuffer & ((1u << need) - 1u);
			s.bitBuffer >>= need;
			s.bitCount -= need;
			return true;
		}

		// the code tables as RFC 1951 builds them from the lengths; a negative answer is an over-subscribed set (not a code), a positive one an incomplete set
		int Construct(Huffman *h, uint16_t const *length, int n)
		{
			for (int len = 0; len <= 15; len++)
			{
				h->count[len] = 0;
			}

			for (int symbol = 0; symbol < n; symbol++)
			{
				h->count[length[symbol]]++;
			}

			if (h->count[0] == n)
			{
				return 0;
			}

			int left = 1;

			for (int len = 1; len <= 15; len++)
			{
				left <<= 1;
				left -= h->count[len];

				if (left < 0)
				{
					return left;
				}
			}

			uint16_t offs[16];

			offs[1] = 0;

			for (int len = 1; len < 15; len++)
			{
				offs[len + 1] = (uint16_t)(offs[len] + h->count[len]);
			}

			for (int symbol = 0; symbol < n; symbol++)
			{
				if (length[symbol] != 0)
				{
					h->symbol[offs[length[symbol]]++] = (uint16_t)symbol;
				}
			}

			return left;
		}

		bool DecodeSymbol(InflateState &s, Huffman const &h, int *symbol)
		{
			int code = 0, first = 0, index = 0;

			for (int len = 1; len <= 15; len++)
			{
				uint32_t bit;

				if (!NeedBits(s, 1, &bit))
				{
					return false;
				}

				code |= (int)bit;

				int const count = h.count[len];

				if (code - count < first)
				{
					*symbol = h.symbol[index + (code - first)];
					return true;
				}

				index += count;
				first += count;
				first <<= 1;
				code <<= 1;
			}

			s.error = "a compressed code is not one of the table's";
			return false;
		}

		bool Put(InflateState &s, uint8_t value)
		{
			if (s.out->size() >= s.limit)
			{
				s.error = "the compressed data holds more than the picture's header says";
				return false;
			}

			s.out->push_back(value);
			return true;
		}

		bool Codes(InflateState &s, Huffman const &lengths, Huffman const &distances)
		{
			static uint16_t const lengthBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
			static uint16_t const lengthExtra[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
			static uint16_t const distanceBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
			static uint16_t const distanceExtra[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

			for (;;)
			{
				int symbol;

				if (!DecodeSymbol(s, lengths, &symbol))
				{
					return false;
				}

				if (symbol < 256)
				{
					if (!Put(s, (uint8_t)symbol))
					{
						return false;
					}
				}
				else if (symbol == 256)
				{
					return true;
				}
				else
				{
					symbol -= 257;

					if (symbol >= 29)
					{
						s.error = "a compressed length is not one of the table's";
						return false;
					}

					uint32_t extra;

					if (!NeedBits(s, lengthExtra[symbol], &extra))
					{
						return false;
					}

					size_t const length = (size_t)lengthBase[symbol] + extra;
					int distanceSymbol;

					if (!DecodeSymbol(s, distances, &distanceSymbol))
					{
						return false;
					}

					if (distanceSymbol >= 30)
					{
						s.error = "a compressed distance is not one of the table's";
						return false;
					}

					if (!NeedBits(s, distanceExtra[distanceSymbol], &extra))
					{
						return false;
					}

					size_t const distance = (size_t)distanceBase[distanceSymbol] + extra;

					if (distance > s.out->size())
					{
						s.error = "a compressed distance reaches before the start of the data";
						return false;
					}

					for (size_t i = 0; i < length; i++)
					{
						if (!Put(s, (*s.out)[s.out->size() - distance]))
						{
							return false;
						}
					}
				}
			}
		}

		bool Inflate(uint8_t const *in, size_t size, std::vector<uint8_t> *out, size_t limit, std::string *why)
		{
			InflateState s = { in, size, 0, 0, 0, out, limit, nullptr };

			for (;;)
			{
				uint32_t last, type;

				if (!NeedBits(s, 1, &last) || !NeedBits(s, 2, &type))
				{
					break;
				}

				if (type == 0)
				{
					s.bitBuffer = 0;   // a stored block starts on a byte
					s.bitCount = 0;

					if (s.pos + 4 > s.size)
					{
						s.error = "the compressed data ends too soon";
						break;
					}

					uint32_t const len = Le16(s.in + s.pos), nlen = Le16(s.in + s.pos + 2);

					s.pos += 4;

					if ((len ^ 0xFFFFu) != nlen)
					{
						s.error = "a stored block's length does not match its check";
						break;
					}

					if (len > s.size - s.pos)
					{
						s.error = "a stored block runs past the data";
						break;
					}

					if (len > s.limit - s.out->size())
					{
						s.error = "the compressed data holds more than the picture's header says";
						break;
					}

					s.out->insert(s.out->end(), s.in + s.pos, s.in + s.pos + len);
					s.pos += len;
				}
				else if (type == 1)
				{
					Huffman lengths, distances;
					uint16_t length[288];
					int symbol = 0;

					for (; symbol < 144; symbol++) length[symbol] = 8;
					for (; symbol < 256; symbol++) length[symbol] = 9;
					for (; symbol < 280; symbol++) length[symbol] = 7;
					for (; symbol < 288; symbol++) length[symbol] = 8;
					Construct(&lengths, length, 288);

					for (symbol = 0; symbol < 30; symbol++) length[symbol] = 5;
					Construct(&distances, length, 30);

					if (!Codes(s, lengths, distances))
					{
						break;
					}
				}
				else if (type == 2)
				{
					static uint8_t const order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
					uint32_t nlen, ndist, ncode;

					if (!NeedBits(s, 5, &nlen) || !NeedBits(s, 5, &ndist) || !NeedBits(s, 4, &ncode))
					{
						break;
					}

					nlen += 257;
					ndist += 1;
					ncode += 4;

					if (nlen > 286 || ndist > 30)
					{
						s.error = "a block says more codes than the format has";
						break;
					}

					uint16_t length[320];
					uint32_t index = 0;

					for (; index < ncode; index++)
					{
						uint32_t value;

						if (!NeedBits(s, 3, &value))
						{
							break;
						}

						length[order[index]] = (uint16_t)value;
					}

					if (index < ncode)
					{
						break;
					}

					for (; index < 19; index++)
					{
						length[order[index]] = 0;
					}

					Huffman lengthCodes;

					if (Construct(&lengthCodes, length, 19) != 0)
					{
						s.error = "a block's table of code lengths is not a complete code";
						break;
					}

					index = 0;
					bool bad = false;

					while (index < nlen + ndist)
					{
						int symbol;

						if (!DecodeSymbol(s, lengthCodes, &symbol))
						{
							bad = true;
							break;
						}

						if (symbol < 16)
						{
							length[index++] = (uint16_t)symbol;
						}
						else
						{
							uint16_t previous = 0;
							uint32_t repeat;

							if (symbol == 16)
							{
								if (index == 0)
								{
									s.error = "a block repeats a length before there is one";
									bad = true;
									break;
								}

								previous = length[index - 1];

								if (!NeedBits(s, 2, &repeat))
								{
									bad = true;
									break;
								}

								repeat += 3;
							}
							else if (symbol == 17)
							{
								if (!NeedBits(s, 3, &repeat))
								{
									bad = true;
									break;
								}

								repeat += 3;
							}
							else
							{
								if (!NeedBits(s, 7, &repeat))
								{
									bad = true;
									break;
								}

								repeat += 11;
							}

							if (index + repeat > nlen + ndist)
							{
								s.error = "a block's code lengths run past their number";
								bad = true;
								break;
							}

							while (repeat--)
							{
								length[index++] = previous;
							}
						}
					}

					if (bad)
					{
						break;
					}

					if (length[256] == 0)
					{
						s.error = "a block has no end code";
						break;
					}

					Huffman lengths, distances;
					int const lengthLeft = Construct(&lengths, length, (int)nlen);

					if (lengthLeft < 0 || (lengthLeft > 0 && nlen - lengths.count[0] != 1))
					{
						s.error = "a block's table of lengths is not a code";
						break;
					}

					int const distanceLeft = Construct(&distances, length + nlen, (int)ndist);

					if (distanceLeft < 0 || (distanceLeft > 0 && ndist - distances.count[0] != 1))
					{
						s.error = "a block's table of distances is not a code";
						break;
					}

					if (!Codes(s, lengths, distances))
					{
						break;
					}
				}
				else
				{
					s.error = "a block is of a kind the format does not have";
					break;
				}

				if (last)
				{
					if (s.out->size() != s.limit)
					{
						s.error = "the compressed data holds fewer bytes than the picture's header says";
						break;
					}

					return true;
				}
			}

			if (why)
			{
				*why = s.error ? s.error : "the compressed data is not whole";
			}

			return false;
		}

		struct PngHeader
		{
			uint32_t width, height;
			int depth, colour, interlace;
			int channels;
			int bitsPerPixel;
		};

		int ChannelsOf(int colour)
		{
			return colour == 0 ? 1 : colour == 2 ? 3 : colour == 3 ? 1 : colour == 4 ? 2 : 4;
		}

		// IHDR's thirteen bytes, judged
		bool ReadPngHeader(uint8_t const *data, PngHeader *h, std::string *why)
		{
			h->width = Be32(data);
			h->height = Be32(data + 4);
			h->depth = data[8];
			h->colour = data[9];
			h->interlace = data[12];

			bool const depthOk = h->depth == 1 || h->depth == 2 || h->depth == 4 || h->depth == 8 || h->depth == 16;
			bool const colourOk = h->colour == 0 || h->colour == 2 || h->colour == 3 || h->colour == 4 || h->colour == 6;

			if (!depthOk || !colourOk || data[10] != 0 || data[11] != 0 || h->interlace > 1)
			{
				*why = "its header holds a depth, a colour type, a method or an interlace that the format does not have";
				return false;
			}

			bool const together = h->colour == 0 || (h->colour == 3 && h->depth <= 8) || ((h->colour == 2 || h->colour == 4 || h->colour == 6) && h->depth >= 8);

			if (!together)
			{
				*why = "its header holds a depth the colour type does not have";
				return false;
			}

			h->channels = ChannelsOf(h->colour);
			h->bitsPerPixel = h->channels * h->depth;
			return true;
		}

		uint64_t RowBytes(uint64_t pixels, int bitsPerPixel)
		{
			return (pixels * (uint64_t)bitsPerPixel + 7) / 8;
		}

		struct Pass
		{
			uint32_t width, height, x0, y0, dx, dy;
		};

		// Adam7's seven passes, or the one whole picture
		int Passes(PngHeader const &h, Pass *passes)
		{
			if (!h.interlace)
			{
				passes[0] = { h.width, h.height, 0, 0, 1, 1 };
				return 1;
			}

			static uint8_t const x0[7] = { 0, 4, 0, 2, 0, 1, 0 }, y0[7] = { 0, 0, 4, 0, 2, 0, 1 }, dx[7] = { 8, 8, 4, 4, 2, 2, 1 }, dy[7] = { 8, 8, 8, 4, 4, 2, 2 };

			for (int i = 0; i < 7; i++)
			{
				passes[i].x0 = x0[i];
				passes[i].y0 = y0[i];
				passes[i].dx = dx[i];
				passes[i].dy = dy[i];
				passes[i].width = h.width > x0[i] ? (h.width - x0[i] + dx[i] - 1) / dx[i] : 0;
				passes[i].height = h.height > y0[i] ? (h.height - y0[i] + dy[i] - 1) / dy[i] : 0;
			}

			return 7;
		}

		// the bytes the inflated data must be: each pass's rows, each with its filter byte
		uint64_t RawSize(PngHeader const &h)
		{
			Pass passes[7];
			int const count = Passes(h, passes);
			uint64_t total = 0;

			for (int i = 0; i < count; i++)
			{
				if (passes[i].width && passes[i].height)
				{
					total += (uint64_t)passes[i].height * (1 + RowBytes(passes[i].width, h.bitsPerPixel));
				}
			}

			return total;
		}

		int Paeth(int a, int b, int c)
		{
			int const p = a + b - c, pa = abs(p - a), pb = abs(p - b), pc = abs(p - c);

			return pa <= pb && pa <= pc ? a : (pb <= pc ? b : c);
		}

		// one row unfiltered in place; `previous` is the row above (or null for the first)
		bool Unfilter(uint8_t *row, size_t rowBytes, uint8_t const *previous, int bytesPerPixel, int filter)
		{
			switch (filter)
			{
				case 0:
					break;
				case 1:
					for (size_t i = (size_t)bytesPerPixel; i < rowBytes; i++)
					{
						row[i] = (uint8_t)(row[i] + row[i - bytesPerPixel]);
					}
					break;
				case 2:
					if (previous)
					{
						for (size_t i = 0; i < rowBytes; i++)
						{
							row[i] = (uint8_t)(row[i] + previous[i]);
						}
					}
					break;
				case 3:
					for (size_t i = 0; i < rowBytes; i++)
					{
						int const left = i >= (size_t)bytesPerPixel ? row[i - bytesPerPixel] : 0, up = previous ? previous[i] : 0;

						row[i] = (uint8_t)(row[i] + ((left + up) >> 1));
					}
					break;
				case 4:
					for (size_t i = 0; i < rowBytes; i++)
					{
						int const left = i >= (size_t)bytesPerPixel ? row[i - bytesPerPixel] : 0, up = previous ? previous[i] : 0, upLeft = (previous && i >= (size_t)bytesPerPixel) ? previous[i - bytesPerPixel] : 0;

						row[i] = (uint8_t)(row[i] + Paeth(left, up, upLeft));
					}
					break;
				default:
					return false;
			}

			return true;
		}

		// a 16-bit sample as 8 bits
		uint8_t Narrow16(uint32_t value)
		{
			return (uint8_t)((value * 255u + 32767u) / 65535u);
		}

		// the sample at index `index` of a row (a sample is one channel of one pixel), of depth 1, 2, 4, 8 or 16 bits; the caller keeps index inside the row
		uint32_t Sample(uint8_t const *row, size_t index, int depth)
		{
			if (depth == 8)
			{
				return row[index];
			}

			if (depth == 16)
			{
				return ((uint32_t)row[index * 2] << 8) | row[index * 2 + 1];
			}

			size_t const bit = index * (size_t)depth;
			int const shift = 8 - depth - (int)(bit & 7);

			return ((uint32_t)row[bit >> 3] >> shift) & ((1u << depth) - 1u);
		}

		uint8_t Scale(uint32_t value, int depth)
		{
			return depth == 16 ? Narrow16(value) : depth == 8 ? (uint8_t)value : (uint8_t)(value * 255u / ((1u << depth) - 1u));
		}

		struct PngColours
		{
			bool palette = false;
			size_t paletteCount = 0;
			uint8_t paletteRgb[256 * 3] = {};
			uint8_t paletteAlpha[256];
			bool key = false;
			uint32_t keyValue[3] = {};
		};
	}

	bool ImageDecode_PngSides(uint8_t const *bytes, size_t size, uint32_t *width, uint32_t *height, std::string *why)
	{
		static uint8_t const signature[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
		std::string ignored;
		std::string &words = why ? *why : ignored;

		if (!bytes || size < 8 + 12 + 13 || memcmp(bytes, signature, 8) != 0 || Be32(bytes + 8) != 13 || memcmp(bytes + 12, "IHDR", 4) != 0)
		{
			words = "it is not a PNG: its first part is not the header";
			return false;
		}

		PngHeader h;

		if (!ReadPngHeader(bytes + 16, &h, &words))
		{
			return false;
		}

		*width = h.width;
		*height = h.height;
		return true;
	}

	ImageDecodeResult ImageDecode_Png(uint8_t const *bytes, size_t size, uint32_t mostSide, uint64_t mostPixels, ImagePixels *out, std::string *why)
	{
		Empty(out);

		std::string words;
		uint32_t width, height;

		if (!ImageDecode_PngSides(bytes, size, &width, &height, &words))
		{
			return Refuse(ImageDecodeResult::BadPicture, words, why);
		}

		// 1. THE HEADER FIRST: the sides are held before anything else is read for the pixels
		if (!SidesAllowed(width, height, mostSide, mostPixels))
		{
			return Refuse(ImageDecodeResult::TooLarge, SidesWords(width, height, mostSide, mostPixels), why);
		}

		PngHeader h;

		ReadPngHeader(bytes + 16, &h, &words);

		// 2. THE PARTS, each length against what is left, each checked by its own check number
		PngColours colours;
		std::vector<uint8_t> compressed;
		size_t at = 8;

		// the compressed data is at most the file's own size, so one place for it is made at once and the vector never doubles (a doubling would hold the old and the new together)
		try
		{
			compressed.reserve(size);
		}
		catch (std::bad_alloc const &)
		{
			return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
		}

		bool sawHeader = false, sawData = false, dataEnded = false, sawEnd = false, sawPalette = false, sawKey = false;

		while (at < size && !sawEnd)
		{
			if (size - at < 12)
			{
				return Refuse(ImageDecodeResult::BadPicture, "a part of the picture is cut short", why);
			}

			uint32_t const length = Be32(bytes + at);
			uint8_t const *type = bytes + at + 4;

			if (length > 0x7FFFFFFFu || (size_t)length > size - at - 12)
			{
				return Refuse(ImageDecodeResult::BadPicture, "a part of the picture says it is longer than the file", why);
			}

			uint8_t const *data = bytes + at + 8;

			if (Crc32(type, (size_t)length + 4) != Be32(data + length))
			{
				return Refuse(ImageDecodeResult::BadPicture, "a part of the picture does not match its check number", why);
			}

			bool const isHeader = memcmp(type, "IHDR", 4) == 0, isPalette = memcmp(type, "PLTE", 4) == 0, isData = memcmp(type, "IDAT", 4) == 0, isEnd = memcmp(type, "IEND", 4) == 0, isKey = memcmp(type, "tRNS", 4) == 0;

			if (!sawHeader && !isHeader)
			{
				return Refuse(ImageDecodeResult::BadPicture, "the picture's first part is not its header", why);
			}

			if (isHeader)
			{
				if (sawHeader)
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture has two headers", why);
				}

				sawHeader = true;
			}
			else if (isPalette)
			{
				if (sawPalette || sawData || length == 0 || length % 3 != 0 || length > 256 * 3 || h.colour == 0 || h.colour == 4)
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture's palette is not allowed where it is, or is not a palette", why);
				}

				if (h.colour == 3 && length / 3 > (1u << h.depth))
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture's palette has more colours than its depth holds", why);
				}

				sawPalette = true;
				colours.paletteCount = length / 3;
				memcpy(colours.paletteRgb, data, length);
			}
			else if (isData)
			{
				if (dataEnded)
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture's data is in two parts with something between", why);
				}

				sawData = true;

				if (length > 0)
				{
					try
					{
						compressed.insert(compressed.end(), data, data + length);
					}
					catch (std::bad_alloc const &)
					{
						return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
					}
				}
			}
			else if (isEnd)
			{
				if (length != 0)
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture's last part is not empty", why);
				}

				sawEnd = true;
			}
			else if (isKey)
			{
				if (sawData || sawKey)
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture's see-through part is out of place", why);
				}

				sawKey = true;

				if (h.colour == 3)
				{
					if (!sawPalette || length > colours.paletteCount)
					{
						return Refuse(ImageDecodeResult::BadPicture, "the picture's see-through part is longer than its palette", why);
					}

					memset(colours.paletteAlpha, 255, sizeof colours.paletteAlpha);
					memcpy(colours.paletteAlpha, data, length);
				}
				else if (h.colour == 0 && length == 2)
				{
					colours.key = true;
					colours.keyValue[0] = ((uint32_t)data[0] << 8) | data[1];
				}
				else if (h.colour == 2 && length == 6)
				{
					colours.key = true;

					for (int i = 0; i < 3; i++)
					{
						colours.keyValue[i] = ((uint32_t)data[i * 2] << 8) | data[i * 2 + 1];
					}
				}
				else
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture's see-through part does not fit its colour type", why);
				}
			}
			else if (memcmp(type, "acTL", 4) == 0 || memcmp(type, "fcTL", 4) == 0 || memcmp(type, "fdAT", 4) == 0)
			{
				return Refuse(ImageDecodeResult::NotTaken, "it is an animated PNG: it has more than one picture in it", why);
			}
			else if ((type[0] & 0x20) == 0)
			{
				return Refuse(ImageDecodeResult::NotTaken, "it holds a part that a PNG reader must know and this one does not", why);
			}

			if (sawData && !isData)
			{
				dataEnded = true;
			}

			at += (size_t)length + 12;
		}

		if (!sawEnd || at != size)
		{
			return Refuse(ImageDecodeResult::BadPicture, "the picture does not end with its last part, or has something after it", why);
		}

		if (!sawData || (h.colour == 3 && !sawPalette))
		{
			return Refuse(ImageDecodeResult::BadPicture, "the picture has no data, or no palette where it needs one", why);
		}

		// 3. WHAT INFLATES IS BOUNDED BY WHAT THE HEADER SAYS
		uint64_t const rawSize = RawSize(h);

		if (rawSize > 0x7FFFFFFFull)
		{
			return Refuse(ImageDecodeResult::TooLarge, "the picture's data is too much to hold", why);
		}

		if (compressed.size() < 6 || (compressed[0] & 0x0F) != 8 || (compressed[0] >> 4) > 7 || (((uint32_t)compressed[0] << 8) | compressed[1]) % 31 != 0 || (compressed[1] & 0x20) != 0)
		{
			return Refuse(ImageDecodeResult::BadPicture, "the picture's data does not begin as compressed data begins", why);
		}

		std::vector<uint8_t> raw;

		try
		{
			raw.reserve((size_t)rawSize);
		}
		catch (std::bad_alloc const &)
		{
			return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
		}

		try
		{
			if (!Inflate(compressed.data() + 2, compressed.size() - 6, &raw, (size_t)rawSize, &words))
			{
				return Refuse(ImageDecodeResult::BadPicture, words, why);
			}
		}
		catch (std::bad_alloc const &)
		{
			return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
		}

		// the check number of the compressed data, which ends it
		if (Be32(compressed.data() + compressed.size() - 4) != Adler32(raw.data(), raw.size()))
		{
			return Refuse(ImageDecodeResult::BadPicture, "the picture's data does not match its check number", why);
		}

		// the compressed data is done with: its memory goes before the pixels are made, so the rows and the pixels are held together, never the compressed data as well
		std::vector<uint8_t>().swap(compressed);

		// 4. THE PIXELS
		if (!MakePixels(out, h.width, h.height))
		{
			return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
		}

		if (h.colour == 3)
		{
			if (!sawKey)
			{
				memset(colours.paletteAlpha, 255, sizeof colours.paletteAlpha);
			}

			colours.palette = true;
		}

		Pass passes[7];
		int const count = Passes(h, passes);
		int const bytesPerPixel = h.bitsPerPixel >= 8 ? h.bitsPerPixel / 8 : 1;
		size_t offset = 0;

		for (int p = 0; p < count; p++)
		{
			Pass const &pass = passes[p];

			if (!pass.width || !pass.height)
			{
				continue;
			}

			size_t const rowBytes = (size_t)RowBytes(pass.width, h.bitsPerPixel);
			uint8_t const *previous = nullptr;

			for (uint32_t row = 0; row < pass.height; row++)
			{
				uint8_t *line = raw.data() + offset;
				int const filter = line[0];

				line++;

				if (!Unfilter(line, rowBytes, previous, bytesPerPixel, filter))
				{
					Empty(out);
					return Refuse(ImageDecodeResult::BadPicture, "a row of the picture says a way of being filtered that the format does not have", why);
				}

				uint32_t const y = pass.y0 + row * pass.dy;

				for (uint32_t i = 0; i < pass.width; i++)
				{
					uint32_t const x = pass.x0 + i * pass.dx;
					uint8_t *to = out->bgra.data() + ((size_t)y * h.width + x) * 4;
					uint8_t blue, green, red, alpha = 255;

					if (h.colour == 3)
					{
						uint32_t const index = Sample(line, i, h.depth);

						if (index >= colours.paletteCount)
						{
							Empty(out);
							return Refuse(ImageDecodeResult::BadPicture, "a pixel of the picture names a colour that its palette does not have", why);
						}

						red = colours.paletteRgb[index * 3];
						green = colours.paletteRgb[index * 3 + 1];
						blue = colours.paletteRgb[index * 3 + 2];
						alpha = colours.paletteAlpha[index];
					}
					else if (h.colour == 0 || h.colour == 4)
					{
						uint32_t const grey = Sample(line, (size_t)i * h.channels, h.depth);

						red = green = blue = Scale(grey, h.depth);

						if (h.colour == 4)
						{
							alpha = Scale(Sample(line, (size_t)i * 2 + 1, h.depth), h.depth);
						}
						else if (colours.key && grey == colours.keyValue[0])
						{
							alpha = 0;

							if (h.depth <= 8)
							{
								red = green = blue = 0;   // as Windows' decoder gives the see-through colour of a grey picture of 8 bits or fewer: all zero (found by tests/host_image_decode_wic_test.cpp; at 16 bits, and a colour picture's, the colour stays)
							}
						}
					}
					else
					{
						uint32_t const r = Sample(line, (size_t)i * h.channels, h.depth), g = Sample(line, (size_t)i * h.channels + 1, h.depth), b = Sample(line, (size_t)i * h.channels + 2, h.depth);

						red = Scale(r, h.depth);
						green = Scale(g, h.depth);
						blue = Scale(b, h.depth);

						if (h.colour == 6)
						{
							alpha = Scale(Sample(line, (size_t)i * 4 + 3, h.depth), h.depth);
						}
						else if (colours.key && r == colours.keyValue[0] && g == colours.keyValue[1] && b == colours.keyValue[2])
						{
							alpha = 0;
						}
					}

					to[0] = blue;
					to[1] = green;
					to[2] = red;
					to[3] = alpha;
				}

				previous = line;
				offset += rowBytes + 1;
			}
		}

		return ImageDecodeResult::Done;
	}

	// ================================================================ BMP
	namespace
	{
		struct BmpHeader
		{
			uint32_t dibSize = 0;
			uint32_t width = 0, height = 0;
			bool topDown = false;
			int bits = 0;
			uint32_t compression = 0;
			uint32_t colorsUsed = 0;
			uint32_t offset = 0;
			size_t paletteAt = 0, paletteEntries = 0, paletteEntryBytes = 4;
			uint32_t masks[4] = {};
			bool useAlphaMask = false;
		};

		// the header's numbers, judged against the bytes there are; the sides are read here and held by the caller
		bool ReadBmpHeader(uint8_t const *bytes, size_t size, BmpHeader *h, ImageDecodeResult *kind, std::string *why)
		{
			*kind = ImageDecodeResult::BadPicture;

			if (!bytes || size < 14 + 12 || bytes[0] != 'B' || bytes[1] != 'M')
			{
				*why = "it is not a BMP: it does not begin with its header";
				return false;
			}

			h->offset = Le32(bytes + 10);
			h->dibSize = Le32(bytes + 14);

			int64_t width, height;

			if (h->dibSize == 12)
			{
				width = Le16(bytes + 18);
				height = Le16(bytes + 20);

				if (Le16(bytes + 22) != 1)
				{
					*why = "its header says more than one plane";
					return false;
				}

				h->bits = (int)Le16(bytes + 24);
				h->compression = 0;
				h->paletteEntryBytes = 3;
			}
			else if (h->dibSize == 40 || h->dibSize == 52 || h->dibSize == 56 || h->dibSize == 108 || h->dibSize == 124)
			{
				if (size < 14 + (size_t)h->dibSize)
				{
					*why = "its header is cut short";
					return false;
				}

				width = (int32_t)Le32(bytes + 18);
				height = (int32_t)Le32(bytes + 22);

				if (Le16(bytes + 26) != 1)
				{
					*why = "its header says more than one plane";
					return false;
				}

				h->bits = (int)Le16(bytes + 28);
				h->compression = Le32(bytes + 30);
				h->colorsUsed = Le32(bytes + 46);
			}
			else
			{
				*kind = ImageDecodeResult::NotTaken;
				*why = "its header is of a size this decoder does not take (" + std::to_string(h->dibSize) + ")";
				return false;
			}

			if (width < 1 || height == 0 || height == INT32_MIN || width > 0x7FFFFFFF)
			{
				*why = "its header holds a side of 0 or a negative width";
				return false;
			}

			h->width = (uint32_t)width;
			h->topDown = height < 0;
			h->height = (uint32_t)(height < 0 ? -height : height);
			return true;
		}

		// where the masks, the palette and the pixels are, and what they say; called once the sides are allowed
		bool ReadBmpLayout(uint8_t const *bytes, size_t size, BmpHeader *h, ImageDecodeResult *kind, std::string *why)
		{
			*kind = ImageDecodeResult::BadPicture;

			int const bits = h->bits;

			if (!(bits == 1 || bits == 4 || bits == 8 || bits == 16 || bits == 24 || bits == 32))
			{
				*why = "its depth is not one a BMP has";
				return false;
			}

			uint32_t const c = h->compression;

			if (c == 4 || c == 5)
			{
				*kind = ImageDecodeResult::NotTaken;
				*why = "it holds a JPEG or a PNG inside (a BMP made that way is not taken)";
				return false;
			}

			bool const bitfields = c == 3 || c == 6;

			if (!(c == 0 || bitfields || (c == 1 && bits == 8) || (c == 2 && bits == 4)) || (bitfields && bits != 16 && bits != 32) || ((c == 1 || c == 2) && h->topDown))
			{
				*why = "its kind of packing does not go with its depth";
				return false;
			}

			size_t headerEnd = 14 + (size_t)h->dibSize;
			uint32_t defaults[4] = { 0, 0, 0, 0 };

			if (bits == 16)
			{
				defaults[0] = 0x7C00;
				defaults[1] = 0x03E0;
				defaults[2] = 0x001F;
			}
			else if (bits == 32)
			{
				defaults[0] = 0x00FF0000;
				defaults[1] = 0x0000FF00;
				defaults[2] = 0x000000FF;
			}

			for (int i = 0; i < 4; i++)
			{
				h->masks[i] = defaults[i];
			}

			if (bitfields)
			{
				size_t at;
				int count = 3;

				if (h->dibSize == 40)
				{
					at = headerEnd;
					count = c == 6 ? 4 : 3;
					headerEnd += (size_t)count * 4;
				}
				else
				{
					at = 14 + 40;
					count = h->dibSize >= 56 ? 4 : 3;
				}

				if (size < at + (size_t)count * 4)
				{
					*why = "its bit masks are cut short";
					return false;
				}

				for (int i = 0; i < count; i++)
				{
					h->masks[i] = Le32(bytes + at + (size_t)i * 4);
				}

				h->useAlphaMask = count == 4 && h->masks[3] != 0;
			}

			// a mask is one run of bits, and its bits fit the pixel
			if (bits == 16 || bits == 32)
			{
				for (int i = 0; i < 4; i++)
				{
					uint32_t m = h->masks[i];

					if (m == 0)
					{
						continue;
					}

					while ((m & 1) == 0)
					{
						m >>= 1;
					}

					if ((m & (m + 1)) != 0 || (bits == 16 && h->masks[i] > 0xFFFFu))
					{
						*why = "one of its bit masks is not a run of bits that fits the pixel";
						return false;
					}
				}
			}

			if (h->dibSize >= 108 && !bitfields && bits == 32)
			{
				h->useAlphaMask = false;   // an uncompressed 32-bit pixel's fourth byte is not taken for see-through
			}

			if (bits <= 8)
			{
				uint64_t const most = 1ull << bits;
				uint64_t const entries = h->colorsUsed ? h->colorsUsed : most;

				if (entries > most)
				{
					*why = "its palette has more colours than its depth holds";
					return false;
				}

				h->paletteAt = headerEnd;
				h->paletteEntries = (size_t)entries;

				if ((uint64_t)h->paletteAt + entries * h->paletteEntryBytes > size)
				{
					*why = "its palette is cut short";
					return false;
				}

				headerEnd += (size_t)entries * h->paletteEntryBytes;
			}

			if (h->offset < 14 || h->offset > size || (size_t)h->offset < 14 + (size_t)(h->dibSize == 12 ? 12 : 0) || (h->dibSize != 12 && (size_t)h->offset < 14 + (size_t)h->dibSize))
			{
				*why = "the place its pixels start is not inside the file";
				return false;
			}

			if (c == 0 || bitfields)
			{
				uint64_t const stride = (((uint64_t)h->width * (uint64_t)bits + 31) / 32) * 4;

				if (stride * h->height > (uint64_t)size - h->offset)
				{
					*why = "the file holds fewer pixels than its header says";
					return false;
				}
			}

			return true;
		}

		uint8_t ComponentOf(uint32_t pixel, uint32_t mask)
		{
			if (mask == 0)
			{
				return 0;
			}

			int shift = 0;
			uint32_t m = mask;

			while ((m & 1) == 0)
			{
				m >>= 1;
				shift++;
			}

			uint32_t const value = (pixel & mask) >> shift;

			// a component of n bits made 8 by REPEATING ITS BITS (5 bits: 8v + v/4), as Windows' decoder makes them (found by tests/host_image_decode_wic_test.cpp), not by scaling; more than 8 bits keep the top 8
			int bits = 0;

			while ((1u << bits) <= m && bits < 32)
			{
				bits++;
			}

			if (bits >= 8)
			{
				return (uint8_t)(value >> (bits - 8));
			}

			uint32_t out = value;
			int have = bits;

			while (have < 8)
			{
				out = (out << bits) | value;
				have += bits;
			}

			return (uint8_t)(out >> (have - 8));
		}
	}

	bool ImageDecode_BmpSides(uint8_t const *bytes, size_t size, uint32_t *width, uint32_t *height, std::string *why)
	{
		std::string ignored;
		std::string &words = why ? *why : ignored;
		BmpHeader h;
		ImageDecodeResult kind;

		if (!ReadBmpHeader(bytes, size, &h, &kind, &words))
		{
			return false;
		}

		*width = h.width;
		*height = h.height;
		return true;
	}

	ImageDecodeResult ImageDecode_Bmp(uint8_t const *bytes, size_t size, uint32_t mostSide, uint64_t mostPixels, ImagePixels *out, std::string *why)
	{
		Empty(out);

		std::string words;
		BmpHeader h;
		ImageDecodeResult kind;

		if (!ReadBmpHeader(bytes, size, &h, &kind, &words))
		{
			return Refuse(kind, words, why);
		}

		// THE HEADER FIRST
		if (!SidesAllowed(h.width, h.height, mostSide, mostPixels))
		{
			return Refuse(ImageDecodeResult::TooLarge, SidesWords(h.width, h.height, mostSide, mostPixels), why);
		}

		if (!ReadBmpLayout(bytes, size, &h, &kind, &words))
		{
			return Refuse(kind, words, why);
		}

		uint8_t palette[256][3] = {};

		for (size_t i = 0; i < h.paletteEntries; i++)
		{
			uint8_t const *entry = bytes + h.paletteAt + i * h.paletteEntryBytes;

			palette[i][0] = entry[2];   // red
			palette[i][1] = entry[1];
			palette[i][2] = entry[0];
		}

		if (!MakePixels(out, h.width, h.height))
		{
			return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
		}

		// what is not written by a run-length picture is black and opaque
		for (size_t i = 3; i < out->bgra.size(); i += 4)
		{
			out->bgra[i] = 255;
		}

		auto const put = [&](uint32_t x, uint32_t row, uint8_t r, uint8_t g, uint8_t b, uint8_t a)
		{
			uint32_t const y = h.topDown ? row : h.height - 1 - row;
			uint8_t *to = out->bgra.data() + ((size_t)y * h.width + x) * 4;

			to[0] = b;
			to[1] = g;
			to[2] = r;
			to[3] = a;
		};

		uint8_t const *data = bytes + h.offset;
		size_t const dataSize = size - h.offset;

		if (h.compression == 1 || h.compression == 2)
		{
			// RUN-LENGTH: bottom row first; every run is held to the row, every escape to the picture
			size_t at = 0;
			uint32_t x = 0, row = 0;
			bool done = false;
			bool const four = h.compression == 2;

			auto const index = [&](uint32_t value, bool low) { return four ? (low ? value & 15u : value >> 4) : value; };

			while (!done)
			{
				if (at + 2 > dataSize)
				{
					Empty(out);
					return Refuse(ImageDecodeResult::BadPicture, "its run-length data ends before its end mark", why);
				}

				uint32_t const first = data[at], second = data[at + 1];

				at += 2;

				if (first > 0)
				{
					if (x + first > h.width || row >= h.height)
					{
						Empty(out);
						return Refuse(ImageDecodeResult::BadPicture, "a run of its run-length data goes past its row", why);
					}

					for (uint32_t i = 0; i < first; i++)
					{
						uint32_t const p = four ? index(second, (i & 1) != 0) : second;

						if (p >= h.paletteEntries && h.paletteEntries > 0)
						{
							Empty(out);
							return Refuse(ImageDecodeResult::BadPicture, "a pixel names a colour that its palette does not have", why);
						}

						put(x + i, row, palette[p][0], palette[p][1], palette[p][2], 255);
					}

					x += first;
				}
				else if (second == 0)
				{
					x = 0;
					row++;
				}
				else if (second == 1)
				{
					done = true;
				}
				else if (second == 2)
				{
					if (at + 2 > dataSize)
					{
						Empty(out);
						return Refuse(ImageDecodeResult::BadPicture, "its run-length data ends inside a move", why);
					}

					uint64_t const nx = (uint64_t)x + data[at], nrow = (uint64_t)row + data[at + 1];

					at += 2;

					if (nx > h.width || nrow >= h.height)
					{
						Empty(out);
						return Refuse(ImageDecodeResult::BadPicture, "a move of its run-length data goes outside the picture", why);
					}

					x = (uint32_t)nx;
					row = (uint32_t)nrow;
				}
				else
				{
					uint32_t const count = second;
					size_t const bytesNeeded = four ? (count + 1) / 2 : count;

					if (at + bytesNeeded > dataSize || x + count > h.width || row >= h.height)
					{
						Empty(out);
						return Refuse(ImageDecodeResult::BadPicture, "a literal run of its run-length data goes past its data or its row", why);
					}

					for (uint32_t i = 0; i < count; i++)
					{
						uint32_t const p = four ? index(data[at + i / 2], (i & 1) != 0) : data[at + i];

						if (p >= h.paletteEntries && h.paletteEntries > 0)
						{
							Empty(out);
							return Refuse(ImageDecodeResult::BadPicture, "a pixel names a colour that its palette does not have", why);
						}

						put(x + i, row, palette[p][0], palette[p][1], palette[p][2], 255);
					}

					at += bytesNeeded + (bytesNeeded & 1);
					x += count;
				}
			}

			return ImageDecodeResult::Done;
		}

		uint64_t const stride = (((uint64_t)h.width * (uint64_t)h.bits + 31) / 32) * 4;

		for (uint32_t row = 0; row < h.height; row++)
		{
			uint8_t const *line = data + (size_t)stride * row;

			for (uint32_t x = 0; x < h.width; x++)
			{
				if (h.bits <= 8)
				{
					uint32_t const bit = x * (uint32_t)h.bits;
					uint32_t const p = ((uint32_t)line[bit >> 3] >> (8 - h.bits - (bit & 7))) & ((1u << h.bits) - 1u);

					if (p >= h.paletteEntries)
					{
						Empty(out);
						return Refuse(ImageDecodeResult::BadPicture, "a pixel names a colour that its palette does not have", why);
					}

					put(x, row, palette[p][0], palette[p][1], palette[p][2], 255);
				}
				else if (h.bits == 24)
				{
					uint8_t const *px = line + (size_t)x * 3;

					put(x, row, px[2], px[1], px[0], 255);
				}
				else
				{
					uint32_t const pixel = h.bits == 16 ? Le16(line + (size_t)x * 2) : Le32(line + (size_t)x * 4);

					put(x, row, ComponentOf(pixel, h.masks[0]), ComponentOf(pixel, h.masks[1]), ComponentOf(pixel, h.masks[2]), h.useAlphaMask ? ComponentOf(pixel, h.masks[3]) : (uint8_t)255);
				}
			}
		}

		return ImageDecodeResult::Done;
	}

	// ================================================================ SCALING
	bool ImageDecode_ScaleDown(ImagePixels *pixels, uint64_t mostPixels)
	{
		uint64_t const total = (uint64_t)pixels->width * pixels->height;

		if (mostPixels == 0 || total <= mostPixels || pixels->width == 0 || pixels->height == 0)
		{
			return true;
		}

		double const scale = sqrt((double)mostPixels / (double)total);
		uint32_t const newWidth = (uint32_t)(pixels->width * scale) > 0 ? (uint32_t)(pixels->width * scale) : 1, newHeight = (uint32_t)(pixels->height * scale) > 0 ? (uint32_t)(pixels->height * scale) : 1;

		try
		{
			std::vector<uint8_t> result((size_t)newWidth * newHeight * 4);
			std::vector<double> sums((size_t)newWidth * 4), across((size_t)newWidth * 4);
			double const xRatio = (double)pixels->width / newWidth, yRatio = (double)pixels->height / newHeight;

			for (uint32_t ny = 0; ny < newHeight; ny++)
			{
				std::fill(sums.begin(), sums.end(), 0.0);

				double const top = ny * yRatio, bottom = (ny + 1) * yRatio;
				uint32_t const firstRow = (uint32_t)top, lastRow = (std::min<uint32_t>)((uint32_t)ceil(bottom), pixels->height);

				for (uint32_t y = firstRow; y < lastRow; y++)
				{
					double const rowWeight = (std::min<double>)(bottom, y + 1.0) - (std::max<double>)(top, (double)y);

					if (rowWeight <= 0)
					{
						continue;
					}

					uint8_t const *source = pixels->bgra.data() + (size_t)y * pixels->width * 4;

					for (uint32_t nx = 0; nx < newWidth; nx++)
					{
						double const left = nx * xRatio, right = (nx + 1) * xRatio;
						uint32_t const firstColumn = (uint32_t)left, lastColumn = (std::min<uint32_t>)((uint32_t)ceil(right), pixels->width);
						double sum[4] = { 0, 0, 0, 0 };

						for (uint32_t x = firstColumn; x < lastColumn; x++)
						{
							double const w = (std::min<double>)(right, x + 1.0) - (std::max<double>)(left, (double)x);

							for (int k = 0; k < 4; k++)
							{
								sum[k] += w * source[(size_t)x * 4 + k];
							}
						}

						for (int k = 0; k < 4; k++)
						{
							sums[(size_t)nx * 4 + k] += rowWeight * sum[k];
						}
					}
				}

				double const area = xRatio * yRatio;

				for (uint32_t nx = 0; nx < newWidth; nx++)
				{
					for (int k = 0; k < 4; k++)
					{
						double const value = sums[(size_t)nx * 4 + k] / area + 0.5;

						result[((size_t)ny * newWidth + nx) * 4 + k] = (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
					}
				}
			}

			pixels->bgra.swap(result);
			pixels->width = newWidth;
			pixels->height = newHeight;
			return true;
		}
		catch (std::bad_alloc const &)
		{
			return false;
		}
	}
}
