// image_decode_jpeg.cpp: our own JPEG decoder (image_decode.h says what it takes and the rules it keeps). Written 2026-12-20 for the Open Inteng Linux release, after the PNG and BMP
// decoders (image_decode.cpp), and kept in a file of its own. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Plain C++, no call of any operating system.
//
// WHAT IT TAKES: JPEG as a Huffman picture, sequential (the markers SOF0 and SOF1) or progressive (SOF2), 8 bits a sample, one component (grey) or three (YCbCr, or RGB as the file says), any sampling the format allows
// (1 to 4 across and down), restart intervals. A sequential picture is one scan with every component or one scan for each. A progressive one is a script of scans (ITU T.81 G.1.2): the DC numbers, bands of the
// AC numbers, each at first with some bits of approximation and then refined bit by bit, with end-of-band runs; its coefficients are held (16 bits each) until the last scan and made into samples then. WHAT IT
// REFUSES, IN WORDS: lossless, hierarchical and arithmetic-coded pictures, 12-bit samples, four components (CMYK and YCCK), a picture whose height is given by a DNL marker later, a picture with a scan missing
// (a progressive one must have every number of every component sent and refined down to the last bit), one cut short, a progressive script out of order (a place sent first twice, a refinement of a bit no scan left).
//
// THE BYTES ARE HOSTILE INPUT (Tao 3), checked in the order the PNG decoder uses: 1. the sides from the start-of-frame, held to the limits BEFORE any memory for pixels is asked for; 2. every segment's length
// against what is left of the file, every table number against the tables there are, every count against its bound; 3. a Huffman table that has more codes than its lengths allow, or a code that points past its
// values, is refused; 4. the scan's bits are read with a counter of the real bits there were, so a scan that ends before its last block is refused and never completed with zeros; a restart marker is looked
// for where it must be and nowhere else; 5. nothing is given back on a refusal.
// WHAT IT MAKES: 32-bit BGRA, alpha 255, the top row first, as the other two decoders do. The inverse DCT is the integer one of the JPEG standard's reference (the "slow" 13-bit one), the colour change is
// the JFIF one in 16-bit fixed point, the chroma is made as wide as the luma by repeating each sample (the "box" way); tests/host_image_decode_wic_test.cpp lays the result beside Windows' own decoder.
#include "image_decode.h"

#include <string.h>

#include <algorithm>
#include <memory>
#include <new>
#include <vector>

namespace host
{
	namespace
	{
		uint32_t Be16(uint8_t const *at) { return ((uint32_t)at[0] << 8) | (uint32_t)at[1]; }

		// the most scans a picture may have: each scan visits every block of its component (see where it is held)
		int const kMostScans = 64;

		ImageDecodeResult Refuse(ImageDecodeResult result, std::string const &words, std::string *why)
		{
			if (why)
			{
				*why = words;
			}

			return result;
		}

		// the sides held to their limits, in 64 bits so that no product can wrap (the same rule as the PNG and BMP decoders')
		bool SidesAllowed(uint64_t width, uint64_t height, uint32_t mostSide, uint64_t mostPixels)
		{
			return width >= 1 && height >= 1 && width <= mostSide && height <= mostSide && width * height <= mostPixels;
		}

		std::string SidesWords(uint64_t width, uint64_t height, uint32_t mostSide, uint64_t mostPixels)
		{
			return "it is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) + ": each side 1 to " + std::to_string(mostSide) + ", at most " +
				std::to_string((unsigned long long)mostPixels) + " pixels";
		}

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

		// the order in which a block's 64 numbers are stored in the file (zigzag), as the place each one takes in the block
		uint8_t const kZigzag[64] = {
			0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28,
			35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 };

		struct HuffmanTable
		{
			bool defined = false;
			uint8_t values[256];
			int count = 0;            // how many values
			int32_t maxCode[18];      // the biggest code of each length (-1 for none), and one past the last length so that the search ends
			int32_t minCode[17];      // the smallest code of each length
			int32_t firstValue[17];   // where the values of that length start in values
		};

		struct Component
		{
			int id = 0, h = 1, v = 1, quantTable = 0;
			int dcTable = 0, acTable = 0;
			uint32_t blocksAcross = 0, blocksDown = 0;     // in the component's own size (what a one-component scan walks)
			uint32_t planeWidth = 0, planeHeight = 0;       // padded to whole MCUs
			std::vector<uint8_t> plane;
			bool done = false;
			std::vector<int16_t> coef;                        // a progressive picture's coefficients (natural order, 64 a block, the plane's blocks row by row), put together scan after scan
			int8_t lastAl[64];                                // a progressive picture: the bit the last scan left each place at (-1: no scan yet); read by the order checks of every scan and by the check at the end
			uint32_t quantCopy[64] = {};                      // the component's quantisation table (natural order), taken when its first scan begins; read when its blocks are made into samples
			bool quantLatched = false;

			Component()
			{
				for (int8_t &bit : lastAl)
				{
					bit = -1;
				}
			}
		};

		// ---- the bits of a scan, read with the stuffing taken out. A marker ends the bytes (zeros after it, and the count of real bits says whether any were used).
		struct Bits
		{
			uint8_t const *p = nullptr, *end = nullptr;
			uint32_t buffer = 0;
			int held = 0;
			bool atMarker = false;
			uint64_t added = 0, taken = 0;   // real bits put in the buffer, and bits taken out of it

			void Start(uint8_t const *from, uint8_t const *to) { p = from; end = to; buffer = 0; held = 0; atMarker = false; added = taken = 0; }

			void Fill()
			{
				while (held <= 24)
				{
					uint32_t byte = 0;
					bool real = false;

					if (!atMarker && p < end)
					{
						byte = *p;

						if (byte == 0xFF)
						{
							if (p + 1 < end && p[1] == 0x00)
							{
								p += 2;
								real = true;
							}
							else if (p + 1 < end && p[1] == 0xFF)
							{
								p++;           // a fill byte before a marker
								continue;
							}
							else
							{
								atMarker = true;   // a marker (or the end of the file): no more bits
								byte = 0;
							}
						}
						else
						{
							p++;
							real = true;
						}
					}
					else
					{
						atMarker = true;
					}

					buffer |= byte << (24 - held);
					held += 8;
					added += real ? 8 : 0;
				}
			}

			uint32_t Take(int n)   // n from 1 to 16
			{
				if (held < n)
				{
					Fill();
				}

				uint32_t const v = buffer >> (32 - n);

				buffer <<= n;
				held -= n;
				taken += (uint64_t)n;
				return v;
			}

			bool Short() const { return taken > added; }   // bits were taken that the file never had
		};

		// the bit-by-bit search of the standard's flow chart; false for a code that is none of the table's
		bool DecodeSymbol(Bits *bits, HuffmanTable const &table, int *symbol)
		{
			int32_t code = (int32_t)bits->Take(1);
			int length = 1;

			while (length <= 16 && code > table.maxCode[length])
			{
				code = (code << 1) | (int32_t)bits->Take(1);
				length++;
			}

			if (length > 16)
			{
				return false;
			}

			int32_t const at = table.firstValue[length] + code - table.minCode[length];

			if (at < 0 || at >= table.count)
			{
				return false;
			}

			*symbol = table.values[at];
			return true;
		}

		int32_t Extend(uint32_t value, int bits) { return bits == 0 ? 0 : (value < (1u << (bits - 1)) ? (int32_t)value - (int32_t)((1u << bits) - 1) : (int32_t)value); }

		// ---- the inverse DCT of the standard's reference code (the 13-bit "slow" one): 64 dequantised numbers in, 64 samples out. Sums in 64 bits, so no hostile number can wrap them.
		int const kConstBits = 13, kPass1Bits = 2;
		int64_t const kFix_0_298631336 = 2446, kFix_0_390180644 = 3196, kFix_0_541196100 = 4433, kFix_0_765366865 = 6270, kFix_0_899976223 = 7373, kFix_1_175875602 = 9633,
			kFix_1_501321110 = 12299, kFix_1_847759065 = 15137, kFix_1_961570560 = 16069, kFix_2_053119869 = 16819, kFix_2_562915447 = 20995, kFix_3_072711026 = 25172;

		inline int64_t Descale(int64_t x, int n) { return (x + ((int64_t)1 << (n - 1))) >> n; }

		inline uint8_t Limit(int64_t v) { return (uint8_t)(v < 0 ? 0 : v > 255 ? 255 : v); }

		void InverseDct(int32_t const *in, uint8_t *out, size_t stride)
		{
			int64_t work[64];

			for (int c = 0; c < 8; c++)   // the columns
			{
				if (in[8 + c] == 0 && in[16 + c] == 0 && in[24 + c] == 0 && in[32 + c] == 0 && in[40 + c] == 0 && in[48 + c] == 0 && in[56 + c] == 0)
				{
					int64_t const dc = (int64_t)in[c] * ((int64_t)1 << kPass1Bits);

					for (int r = 0; r < 8; r++)
					{
						work[r * 8 + c] = dc;
					}

					continue;
				}

				int64_t z2 = in[16 + c], z3 = in[48 + c];
				int64_t z1 = (z2 + z3) * kFix_0_541196100;
				int64_t tmp2 = z1 + z3 * -kFix_1_847759065;
				int64_t tmp3 = z1 + z2 * kFix_0_765366865;

				z2 = in[c];
				z3 = in[32 + c];

				int64_t tmp0 = (z2 + z3) * ((int64_t)1 << kConstBits);
				int64_t tmp1 = (z2 - z3) * ((int64_t)1 << kConstBits);
				int64_t const tmp10 = tmp0 + tmp3, tmp13 = tmp0 - tmp3, tmp11 = tmp1 + tmp2, tmp12 = tmp1 - tmp2;

				tmp0 = in[56 + c];
				tmp1 = in[40 + c];
				tmp2 = in[24 + c];
				tmp3 = in[8 + c];

				z1 = tmp0 + tmp3;
				z2 = tmp1 + tmp2;
				z3 = tmp0 + tmp2;
				int64_t z4 = tmp1 + tmp3;
				int64_t const z5 = (z3 + z4) * kFix_1_175875602;

				tmp0 *= kFix_0_298631336;
				tmp1 *= kFix_2_053119869;
				tmp2 *= kFix_3_072711026;
				tmp3 *= kFix_1_501321110;
				z1 *= -kFix_0_899976223;
				z2 *= -kFix_2_562915447;
				z3 *= -kFix_1_961570560;
				z4 *= -kFix_0_390180644;
				z3 += z5;
				z4 += z5;
				tmp0 += z1 + z3;
				tmp1 += z2 + z4;
				tmp2 += z2 + z3;
				tmp3 += z1 + z4;

				work[0 * 8 + c] = Descale(tmp10 + tmp3, kConstBits - kPass1Bits);
				work[7 * 8 + c] = Descale(tmp10 - tmp3, kConstBits - kPass1Bits);
				work[1 * 8 + c] = Descale(tmp11 + tmp2, kConstBits - kPass1Bits);
				work[6 * 8 + c] = Descale(tmp11 - tmp2, kConstBits - kPass1Bits);
				work[2 * 8 + c] = Descale(tmp12 + tmp1, kConstBits - kPass1Bits);
				work[5 * 8 + c] = Descale(tmp12 - tmp1, kConstBits - kPass1Bits);
				work[3 * 8 + c] = Descale(tmp13 + tmp0, kConstBits - kPass1Bits);
				work[4 * 8 + c] = Descale(tmp13 - tmp0, kConstBits - kPass1Bits);
			}

			for (int r = 0; r < 8; r++)   // the rows
			{
				int64_t const *w = work + r * 8;
				uint8_t *o = out + (size_t)r * stride;
				int64_t z2 = w[2], z3 = w[6];
				int64_t z1 = (z2 + z3) * kFix_0_541196100;
				int64_t tmp2 = z1 + z3 * -kFix_1_847759065;
				int64_t tmp3 = z1 + z2 * kFix_0_765366865;
				int64_t tmp0 = (w[0] + w[4]) * ((int64_t)1 << kConstBits);
				int64_t tmp1 = (w[0] - w[4]) * ((int64_t)1 << kConstBits);
				int64_t const tmp10 = tmp0 + tmp3, tmp13 = tmp0 - tmp3, tmp11 = tmp1 + tmp2, tmp12 = tmp1 - tmp2;

				tmp0 = w[7];
				tmp1 = w[5];
				tmp2 = w[3];
				tmp3 = w[1];

				z1 = tmp0 + tmp3;
				z2 = tmp1 + tmp2;
				z3 = tmp0 + tmp2;
				int64_t z4 = tmp1 + tmp3;
				int64_t const z5 = (z3 + z4) * kFix_1_175875602;

				tmp0 *= kFix_0_298631336;
				tmp1 *= kFix_2_053119869;
				tmp2 *= kFix_3_072711026;
				tmp3 *= kFix_1_501321110;
				z1 *= -kFix_0_899976223;
				z2 *= -kFix_2_562915447;
				z3 *= -kFix_1_961570560;
				z4 *= -kFix_0_390180644;
				z3 += z5;
				z4 += z5;
				tmp0 += z1 + z3;
				tmp1 += z2 + z4;
				tmp2 += z2 + z3;
				tmp3 += z1 + z4;

				int const shift = kConstBits + kPass1Bits + 3;

				o[0] = Limit(Descale(tmp10 + tmp3, shift) + 128);
				o[7] = Limit(Descale(tmp10 - tmp3, shift) + 128);
				o[1] = Limit(Descale(tmp11 + tmp2, shift) + 128);
				o[6] = Limit(Descale(tmp11 - tmp2, shift) + 128);
				o[2] = Limit(Descale(tmp12 + tmp1, shift) + 128);
				o[5] = Limit(Descale(tmp12 - tmp1, shift) + 128);
				o[3] = Limit(Descale(tmp13 + tmp0, shift) + 128);
				o[4] = Limit(Descale(tmp13 - tmp0, shift) + 128);
			}
		}

		// what the file says about itself before its scans
		struct Frame
		{
			bool haveFrame = false;
			bool progressive = false;   // SOF2
			uint32_t width = 0, height = 0;
			int count = 0;
			Component comp[3];
			uint32_t quant[4][64];
			bool quantDefined[4] = { false, false, false, false };
			HuffmanTable dc[4], ac[4];
			uint32_t restartInterval = 0;
			bool haveJfif = false, haveAdobe = false;
			int adobeTransform = 0;
			int hMax = 1, vMax = 1;
			uint32_t mcusAcross = 0, mcusDown = 0;
		};

		// builds the search arrays of a table from its counts; false when the counts hold more codes than the lengths have room for
		bool MakeTable(HuffmanTable *table, uint8_t const bits[17])
		{
			int total = 0;
			int32_t code = 0;
			int k = 0;

			for (int l = 1; l <= 16; l++)
			{
				total += bits[l];
			}

			if (total > 256)
			{
				return false;
			}

			table->count = total;

			for (int l = 1; l <= 16; l++)
			{
				table->firstValue[l] = k;
				table->minCode[l] = code;

				if (bits[l] > 0)
				{
					if (code + (int32_t)bits[l] > ((int32_t)1 << l))
					{
						return false;   // more codes of this length than there are bit patterns left
					}

					code += bits[l];
					k += bits[l];
					table->maxCode[l] = code - 1;
				}
				else
				{
					table->maxCode[l] = -1;
				}

				code <<= 1;
			}

			table->maxCode[17] = 0x7FFFFFFF;
			return true;
		}

		// a segment's length and place checked against what is left: *body at its first byte after the length, *length what the body holds
		bool Segment(uint8_t const *bytes, size_t size, size_t at, size_t *body, size_t *length, std::string *why)
		{
			if (at + 4 > size)
			{
				*why = "a part of the picture is cut short";
				return false;
			}

			size_t const all = Be16(bytes + at + 2);

			if (all < 2 || at + 2 + all > size)
			{
				*why = "a part of the picture says it is longer than the file, or too short to be one";
				return false;
			}

			*body = at + 4;
			*length = all - 2;
			return true;
		}

		ImageDecodeResult ReadHeaders(uint8_t const *bytes, size_t size, Frame *f, size_t *scanAt, uint32_t mostSide, uint64_t mostPixels, bool sidesOnly, std::string *why)
		{
			if (size < 4 || bytes[0] != 0xFF || bytes[1] != 0xD8)
			{
				return Refuse(ImageDecodeResult::BadPicture, "it does not begin as a JPEG begins", why);
			}

			size_t at = 2;

			for (;;)
			{
				// the next marker: 0xFF, any number of fill 0xFF, then a code
				if (at < size && bytes[at] != 0xFF)
				{
					return Refuse(ImageDecodeResult::BadPicture, "something that is not a marker where a part of the picture should begin", why);
				}

				while (at < size && bytes[at] == 0xFF)
				{
					at++;
				}

				if (at >= size)
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture ends before its data", why);
				}

				uint8_t const marker = bytes[at];

				at++;   // now just after the marker's code
				size_t const markerAt = at - 2;

				if (marker == 0xD9)
				{
					*scanAt = markerAt;
					return f->haveFrame ? ImageDecodeResult::Done : Refuse(ImageDecodeResult::BadPicture, "the picture has no frame header", why);
				}

				if (marker == 0x01 || (marker >= 0xD0 && marker <= 0xD8) || marker == 0x00)
				{
					return Refuse(ImageDecodeResult::BadPicture, "a marker that cannot be here", why);
				}

				size_t body = 0, length = 0;
				std::string words;

				if (!Segment(bytes, size, markerAt, &body, &length, &words))
				{
					return Refuse(ImageDecodeResult::BadPicture, words, why);
				}

				uint8_t const *b = bytes + body;
				size_t const next = body + length;

				if (marker == 0xDA)   // SOS: a scan begins; the frame must be known
				{
					if (!f->haveFrame)
					{
						return Refuse(ImageDecodeResult::BadPicture, "a scan comes before the frame header", why);
					}

					*scanAt = markerAt;
					return ImageDecodeResult::Done;
				}

				if (marker == 0xC0 || marker == 0xC1 || marker == 0xC2)
				{
					if (f->haveFrame)
					{
						return Refuse(ImageDecodeResult::BadPicture, "the picture has two frame headers", why);
					}

					if (length < 6)
					{
						return Refuse(ImageDecodeResult::BadPicture, "the frame header is too short", why);
					}

					int const precision = b[0];
					uint32_t const height = Be16(b + 1), width = Be16(b + 3);
					int const count = b[5];

					if (precision != 8)
					{
						return Refuse(ImageDecodeResult::NotTaken, "a JPEG of " + std::to_string(precision) + " bits a sample is not taken (8 only)", why);
					}

					if (width == 0 || height == 0)
					{
						return Refuse(height == 0 && width != 0 ? ImageDecodeResult::NotTaken : ImageDecodeResult::BadPicture, "a JPEG whose height or width is 0 (a height left to a later DNL part) is not taken", why);
					}

					if (!SidesAllowed(width, height, mostSide, mostPixels))
					{
						return Refuse(ImageDecodeResult::TooLarge, SidesWords(width, height, mostSide, mostPixels), why);
					}

					if (count == 4)
					{
						return Refuse(ImageDecodeResult::NotTaken, "a JPEG of four colours (CMYK or YCCK) is not taken: save it as a PNG or a BMP", why);
					}

					if (count != 1 && count != 3)
					{
						return Refuse(ImageDecodeResult::BadPicture, "a JPEG of " + std::to_string(count) + " components is not one the format has here", why);
					}

					if (length != 6 + 3 * (size_t)count)
					{
						return Refuse(ImageDecodeResult::BadPicture, "the frame header's length is not what its components need", why);
					}

					f->width = width;
					f->height = height;
					f->count = count;

					for (int i = 0; i < count; i++)
					{
						Component &c = f->comp[i];

						c.id = b[6 + 3 * i];
						c.h = b[7 + 3 * i] >> 4;
						c.v = b[7 + 3 * i] & 15;
						c.quantTable = b[8 + 3 * i];

						if (c.h < 1 || c.h > 4 || c.v < 1 || c.v > 4 || c.quantTable > 3)
						{
							return Refuse(ImageDecodeResult::BadPicture, "a component has a sampling or a table number outside what the format has", why);
						}

						for (int j = 0; j < i; j++)
						{
							if (f->comp[j].id == c.id)
							{
								return Refuse(ImageDecodeResult::BadPicture, "two components have the same number", why);
							}
						}

						f->hMax = std::max(f->hMax, c.h);
						f->vMax = std::max(f->vMax, c.v);
					}

					f->progressive = marker == 0xC2;
					f->haveFrame = true;

					if (sidesOnly)
					{
						*scanAt = markerAt;
						return ImageDecodeResult::Done;
					}

					f->mcusAcross = (width + 8 * (uint32_t)f->hMax - 1) / (8 * (uint32_t)f->hMax);
					f->mcusDown = (height + 8 * (uint32_t)f->vMax - 1) / (8 * (uint32_t)f->vMax);

					for (int i = 0; i < count; i++)
					{
						Component &c = f->comp[i];

						c.planeWidth = f->mcusAcross * (uint32_t)c.h * 8;
						c.planeHeight = f->mcusDown * (uint32_t)c.v * 8;
						// the component's own blocks: its size is the picture's, taken at its sampling over the biggest (rounded up)
						uint32_t const compWidth = (width * (uint32_t)c.h + (uint32_t)f->hMax - 1) / (uint32_t)f->hMax;
						uint32_t const compHeight = (height * (uint32_t)c.v + (uint32_t)f->vMax - 1) / (uint32_t)f->vMax;

						c.blocksAcross = (compWidth + 7) / 8;
						c.blocksDown = (compHeight + 7) / 8;
					}
				}
				else if (marker == 0xC3 || (marker >= 0xC5 && marker <= 0xC7) || (marker >= 0xC9 && marker <= 0xCB) || (marker >= 0xCD && marker <= 0xCF))
				{
					return Refuse(ImageDecodeResult::NotTaken, "this kind of JPEG (lossless, hierarchical or arithmetic-coded) is not taken: save it as a PNG or a BMP", why);
				}
				else if (marker == 0xC4)   // DHT: several tables
				{
					if (sidesOnly)
					{
						at = next;
						continue;
					}

					size_t used = 0;

					while (used < length)
					{
						if (length - used < 17)
						{
							return Refuse(ImageDecodeResult::BadPicture, "a Huffman table is cut short", why);
						}

						int const tc = b[used] >> 4, th = b[used] & 15;
						uint8_t counts[17] = { 0 };
						size_t total = 0;

						for (int l = 1; l <= 16; l++)
						{
							counts[l] = b[used + (size_t)l];
							total += counts[l];
						}

						if (tc > 1 || th > 3)
						{
							return Refuse(ImageDecodeResult::BadPicture, "a Huffman table has a class or number outside what the format has", why);
						}

						if (total > 256 || length - used - 17 < total)
						{
							return Refuse(ImageDecodeResult::BadPicture, "a Huffman table has more values than the part holds, or than a table can", why);
						}

						HuffmanTable &table = tc == 0 ? f->dc[th] : f->ac[th];

						if (!MakeTable(&table, counts))
						{
							return Refuse(ImageDecodeResult::BadPicture, "a Huffman table has more codes than its lengths allow", why);
						}

						for (size_t i = 0; i < total; i++)
						{
							uint8_t const v = b[used + 17 + i];

							if (tc == 0 && v > 11)
							{
								return Refuse(ImageDecodeResult::BadPicture, "a DC Huffman table has a value over 11", why);
							}

							table.values[i] = v;
						}

						table.defined = true;
						used += 17 + total;
					}
				}
				else if (marker == 0xDB)   // DQT
				{
					if (sidesOnly)
					{
						at = next;
						continue;
					}

					size_t used = 0;

					while (used < length)
					{
						int const precision = b[used] >> 4, id = b[used] & 15;

						if (precision > 1 || id > 3)
						{
							return Refuse(ImageDecodeResult::BadPicture, "a quantisation table has a precision or a number outside what the format has", why);
						}

						size_t const need = 1 + (precision ? 128 : 64);

						if (length - used < need)
						{
							return Refuse(ImageDecodeResult::BadPicture, "a quantisation table is cut short", why);
						}

						for (int i = 0; i < 64; i++)
						{
							uint32_t const v = precision ? Be16(b + used + 1 + 2 * (size_t)i) : b[used + 1 + (size_t)i];

							if (v == 0)
							{
								return Refuse(ImageDecodeResult::BadPicture, "a quantisation table holds a 0", why);
							}

							f->quant[id][kZigzag[i]] = v;
						}

						f->quantDefined[id] = true;
						used += need;
					}
				}
				else if (marker == 0xDD)   // DRI
				{
					if (length != 2)
					{
						return Refuse(ImageDecodeResult::BadPicture, "a restart interval part has the wrong length", why);
					}

					f->restartInterval = Be16(b);
				}
				else if (marker == 0xE0)
				{
					f->haveJfif = f->haveJfif || (length >= 5 && memcmp(b, "JFIF\0", 5) == 0);
				}
				else if (marker == 0xEE)
				{
					if (length >= 12 && memcmp(b, "Adobe", 5) == 0)
					{
						f->haveAdobe = true;
						f->adobeTransform = b[11];
					}
				}
				else if ((marker >= 0xE1 && marker <= 0xEF) || marker == 0xFE)
				{
					// other application parts and comments: skipped, their length having been checked
				}
				else
				{
					return Refuse(ImageDecodeResult::BadPicture, "a part of the picture that is not one a JPEG of this decoder has", why);
				}

				at = next;
			}
		}

		// A stored coefficient: held to what 16 bits hold (the 8-bit format's own are under 2^12; a hostile file may say more, and is refused).
		bool Store(int16_t *at, int64_t value)
		{
			if (value < -32768 || value > 32767)
			{
				return false;
			}

			*at = (int16_t)value;
			return true;
		}

		// ---- ONE BLOCK OF A PROGRESSIVE SCAN (the standard's four kinds, ITU T.81 G.1.2): the DC numbers first (ss = 0, ah = 0), a DC bit more each (ss = 0, ah > 0), the AC numbers of a band first
		// (ss > 0, ah = 0), and a bit more of each AC number (ss > 0, ah > 0). `al` is the bit this scan is about; *eobrun counts the blocks still to be ended by the last "end of band" run.
		// Every number that is made is held to what 16 bits hold, every position to the band, and the bits read are counted by Bits, so a scan that is cut short is refused by the caller.
		bool ProgressiveBlock(Bits *bits, Frame const &f, Component const &c, int16_t *block, int ss, int se, int ah, int al, int32_t *dcPrevious, uint32_t *eobrun, std::string *why)
		{
			char const *const tooBig = "a number in the picture's data is bigger than an 8-bit picture has";

			if (ss == 0)
			{
				if (ah == 0)   // the DC number, as the difference from the one before
				{
					int size = 0;

					if (!DecodeSymbol(bits, f.dc[c.dcTable], &size))
					{
						*why = "a DC code in the picture's data is none of its table's";
						return false;
					}

					int32_t diff = 0;

					if (size > 0)
					{
						diff = Extend(bits->Take(size), size);
					}

					*dcPrevious += diff;

					if (!Store(&block[0], (int64_t)*dcPrevious * ((int64_t)1 << al)))
					{
						*why = tooBig;
						return false;
					}

					return true;
				}

				if (bits->Take(1))   // one more bit of the DC number
				{
					if (!Store(&block[0], (int64_t)block[0] | ((int64_t)1 << al)))
					{
						*why = tooBig;
						return false;
					}
				}

				return true;
			}

			if (ah == 0)   // the AC numbers of the band, first time
			{
				if (*eobrun > 0)
				{
					(*eobrun)--;
					return true;
				}

				for (int k = ss; k <= se; k++)
				{
					int symbol = 0;

					if (!DecodeSymbol(bits, f.ac[c.acTable], &symbol))
					{
						*why = "an AC code in the picture's data is none of its table's";
						return false;
					}

					int const run = symbol >> 4, value = symbol & 15;

					if (value != 0)
					{
						k += run;

						if (k > se || value > 10)
						{
							*why = "a block of the picture's data goes past its band, or has a number of more bits than an 8-bit picture has";
							return false;
						}

						if (!Store(&block[kZigzag[k]], (int64_t)Extend(bits->Take(value), value) * ((int64_t)1 << al)))
						{
							*why = tooBig;
							return false;
						}
					}
					else if (run == 15)
					{
						k += 15;   // sixteen zeros (the loop's own step is the sixteenth)
					}
					else
					{
						*eobrun = (uint32_t)1 << run;   // an end of band for this block and the next 2^run - 1 + the bits that follow, less this one

						if (run > 0)
						{
							*eobrun += bits->Take(run);
						}

						(*eobrun)--;
						break;
					}
				}

				return true;
			}

			// a bit more of each AC number of the band
			int32_t const p1 = 1 << al, m1 = -(1 << al);
			int k = ss;

			auto const correct = [&](int16_t *at) -> bool
			{
				if (bits->Take(1))
				{
					int32_t v = *at;

					if ((v & p1) == 0)
					{
						v += v >= 0 ? p1 : m1;
						return Store(at, v);
					}
				}

				return true;
			};

			if (*eobrun == 0)
			{
				for (; k <= se; k++)
				{
					int symbol = 0;

					if (!DecodeSymbol(bits, f.ac[c.acTable], &symbol))
					{
						*why = "an AC code in the picture's data is none of its table's";
						return false;
					}

					int run = symbol >> 4;
					int32_t newValue = 0;
					int const value = symbol & 15;

					if (value != 0)
					{
						if (value != 1)
						{
							*why = "a refining scan gives a number of more than one bit";
							return false;
						}

						newValue = bits->Take(1) ? p1 : m1;
					}
					else if (run != 15)
					{
						*eobrun = (uint32_t)1 << run;

						if (run > 0)
						{
							*eobrun += bits->Take(run);
						}

						break;   // the rest of the band, and the blocks of the run, only get their correction bits
					}

					// over the numbers there already are (each gets its correction bit) and `run` still-zero places, to the place that is to get the new number (or, for sixteen zeros, past them)
					do
					{
						int16_t *const at = &block[kZigzag[k]];

						if (*at != 0)
						{
							if (!correct(at))
							{
								*why = tooBig;
								return false;
							}
						}
						else if (--run < 0)
						{
							break;
						}

						k++;
					} while (k <= se);

					if (newValue != 0)
					{
						if (k > se)
						{
							*why = "a number in a refining scan lies past its band";
							return false;
						}

						block[kZigzag[k]] = (int16_t)newValue;
					}
				}
			}

			if (*eobrun > 0)
			{
				for (; k <= se; k++)
				{
					int16_t *const at = &block[kZigzag[k]];

					if (*at != 0 && !correct(at))
					{
						*why = tooBig;
						return false;
					}
				}

				(*eobrun)--;
			}

			return true;
		}

		// one scan: the components in it, their tables, the data from the scan header to the next marker. A sequential picture's blocks are made into samples at once (the planes); a progressive picture's
		// coefficients are put together in c.coef, scan after scan, and made into samples when the last scan is read. *after is where the marker after the scan's data is.
		ImageDecodeResult DecodeScan(uint8_t const *bytes, size_t size, size_t scanAt, Frame *f, size_t *after, std::string *why)
		{
			size_t body = 0, length = 0;
			std::string words;

			if (!Segment(bytes, size, scanAt, &body, &length, &words))
			{
				return Refuse(ImageDecodeResult::BadPicture, words, why);
			}

			uint8_t const *b = bytes + body;

			if (length < 1)
			{
				return Refuse(ImageDecodeResult::BadPicture, "a scan header is too short", why);
			}

			int const inScan = b[0];

			if (inScan < 1 || inScan > f->count || length != 4 + 2 * (size_t)inScan)
			{
				return Refuse(ImageDecodeResult::BadPicture, "a scan names a number of components its header cannot hold, or more than the picture has", why);
			}

			Component *scanComps[3] = { nullptr, nullptr, nullptr };

			for (int i = 0; i < inScan; i++)
			{
				int const id = b[1 + 2 * i];
				Component *found = nullptr;

				for (int j = 0; j < f->count; j++)
				{
					if (f->comp[j].id == id)
					{
						found = &f->comp[j];
					}
				}

				if (!found)
				{
					return Refuse(ImageDecodeResult::BadPicture, "a scan names a component the picture does not have", why);
				}

				for (int j = 0; j < i; j++)
				{
					if (scanComps[j] == found)
					{
						return Refuse(ImageDecodeResult::BadPicture, "a scan names a component twice", why);
					}
				}

				if (found->done)
				{
					return Refuse(ImageDecodeResult::BadPicture, "a component has two scans", why);
				}

				found->dcTable = b[2 + 2 * i] >> 4;
				found->acTable = b[2 + 2 * i] & 15;

				if (found->dcTable > 3 || found->acTable > 3)
				{
					return Refuse(ImageDecodeResult::BadPicture, "a scan names a Huffman table number outside what the format has", why);
				}

				scanComps[i] = found;
			}

			int const ss = b[1 + 2 * inScan], se = b[2 + 2 * inScan], ah = b[3 + 2 * inScan] >> 4, al = b[3 + 2 * inScan] & 15;

			if (!f->progressive)
			{
				if (ss != 0 || se != 63 || ah != 0 || al != 0)
				{
					return Refuse(ImageDecodeResult::BadPicture, "a scan that is not a whole sequential one (spectral selection or successive approximation) in a picture that says it is sequential", why);
				}
			}
			else
			{
				// the numbers a progressive scan may have (ITU T.81 G.1.1.1.1): a DC scan is one place (0 to 0), an AC scan one component and a band inside 1 to 63, a refining scan lowers the bit by exactly one
				if (se > 63 || ss > se || (ss == 0 && se != 0) || (ss > 0 && inScan != 1) || ah > 13 || al > 13 || (ah != 0 && al != ah - 1))
				{
					return Refuse(ImageDecodeResult::BadPicture, "a progressive scan's band or bits are not ones the format has", why);
				}

				// the order of the scans of a component: each place gets its first scan once, and each refinement follows the scan that left it at that bit
				for (int i = 0; i < inScan; i++)
				{
					for (int k = ss; k <= se; k++)
					{
						int const last = scanComps[i]->lastAl[k];

						if (ah == 0 ? last != -1 : last != ah)
						{
							return Refuse(ImageDecodeResult::BadPicture, ah == 0 ? "a progressive picture has two first scans of one place" : "a progressive scan refines what no scan before it left at the bit before", why);
						}
					}
				}
			}

			for (int i = 0; i < inScan; i++)
			{
				Component *const c = scanComps[i];
				bool const needDc = ss == 0 && ah == 0, needAc = f->progressive ? ss > 0 : true;

				if ((needDc || !f->progressive) && !f->dc[c->dcTable].defined)
				{
					return Refuse(ImageDecodeResult::BadPicture, "a scan uses a Huffman table the picture did not define", why);
				}

				if (needAc && !f->ac[c->acTable].defined)
				{
					return Refuse(ImageDecodeResult::BadPicture, "a scan uses a Huffman table the picture did not define", why);
				}

				// the component's quantisation table is the one there is when its first scan begins (a table sent again later is for other pictures)
				if (!c->quantLatched)
				{
					if (!f->quantDefined[c->quantTable])
					{
						return Refuse(ImageDecodeResult::BadPicture, "a component uses a quantisation table the picture did not define", why);
					}

					memcpy(c->quantCopy, f->quant[c->quantTable], sizeof c->quantCopy);
					c->quantLatched = true;
				}
			}

			// how many MCUs, and what an MCU is: every block of every component in the scan (interleaved), or one block of the one component (not interleaved)
			uint64_t mcuCount;
			uint32_t mcuColumns;

			if (inScan == 1)
			{
				mcuColumns = scanComps[0]->blocksAcross;
				mcuCount = (uint64_t)scanComps[0]->blocksAcross * scanComps[0]->blocksDown;
			}
			else
			{
				mcuColumns = f->mcusAcross;
				mcuCount = (uint64_t)f->mcusAcross * f->mcusDown;
			}

			if (inScan != 1 && inScan != f->count)
			{
				return Refuse(ImageDecodeResult::NotTaken, "a scan of some but not all of the components, with more than one in it, is not taken", why);
			}

			Bits bits;
			bits.Start(bytes + body + length, bytes + size);

			int32_t previous[3] = { 0, 0, 0 };
			uint32_t eobrun = 0;
			uint32_t untilRestart = f->restartInterval;
			int nextRestart = 0;

			for (uint64_t mcu = 0; mcu < mcuCount; mcu++)
			{
				if (f->restartInterval && untilRestart == 0)
				{
					// an end-of-band run does not go past the end of its interval (ITU T.81 G.1.2.2): one that claims blocks that are not there is a lie, not a picture
					if (eobrun != 0)
					{
						return Refuse(ImageDecodeResult::BadPicture, "an end-of-band run in the picture's data goes past the last block of its restart interval", why);
					}

					// the data of the interval ends, byte aligned, with a restart marker RSTn, n counting up from 0: found where the reader stopped, and the bits it was holding allowed for
					if (bits.Short() || bits.added - bits.taken >= 8)
					{
						return Refuse(ImageDecodeResult::BadPicture, bits.Short() ? "the picture's data is cut short" : "there is more data in a restart interval than its blocks hold", why);
					}

					uint8_t const *at = bits.p;
					uint8_t const *last = bytes + size;

					while (at + 1 < last && at[0] == 0xFF && at[1] == 0xFF)
					{
						at++;   // fill bytes before the marker
					}

					if (at + 1 >= last || at[0] != 0xFF || at[1] != 0xD0 + nextRestart)
					{
						return Refuse(ImageDecodeResult::BadPicture, "a restart marker is not where the picture's restart interval puts it", why);
					}

					nextRestart = (nextRestart + 1) & 7;
					bits.Start(at + 2, last);
					previous[0] = previous[1] = previous[2] = 0;
					eobrun = 0;
					untilRestart = f->restartInterval;
				}

				for (int ci = 0; ci < inScan; ci++)
				{
					Component *c = scanComps[ci];
					int const across = inScan == 1 ? 1 : c->h, down = inScan == 1 ? 1 : c->v;
					int const slot = (int)(c - f->comp);
					uint32_t blockX0, blockY0;

					if (inScan == 1)
					{
						blockX0 = (uint32_t)(mcu % mcuColumns);
						blockY0 = (uint32_t)(mcu / mcuColumns);
					}
					else
					{
						blockX0 = (uint32_t)(mcu % mcuColumns) * (uint32_t)c->h;
						blockY0 = (uint32_t)(mcu / mcuColumns) * (uint32_t)c->v;
					}

					for (int by = 0; by < down; by++)
					{
						for (int bx = 0; bx < across; bx++)
						{
							uint32_t const gx = blockX0 + (uint32_t)bx, gy = blockY0 + (uint32_t)by;

							if ((uint64_t)(gx + 1) * 8 > c->planeWidth || (uint64_t)(gy + 1) * 8 > c->planeHeight)
							{
								return Refuse(ImageDecodeResult::BadPicture, "a block of the picture's data lies outside its picture", why);
							}

							if (f->progressive)
							{
								int16_t *const stored = c->coef.data() + ((size_t)gy * (c->planeWidth / 8) + gx) * 64;

								if (!ProgressiveBlock(&bits, *f, *c, stored, ss, se, ah, al, &previous[slot], &eobrun, &words))
								{
									return Refuse(ImageDecodeResult::BadPicture, words, why);
								}

								if (bits.Short())
								{
									return Refuse(ImageDecodeResult::BadPicture, "the picture's data is cut short", why);
								}

								continue;
							}

							int32_t block[64];

							memset(block, 0, sizeof block);

							// the DC difference
							int size = 0;

							if (!DecodeSymbol(&bits, f->dc[c->dcTable], &size))
							{
								return Refuse(ImageDecodeResult::BadPicture, "a DC code in the picture's data is none of its table's", why);
							}

							int32_t diff = 0;

							if (size > 0)
							{
								diff = Extend(bits.Take(size), size);
							}

							previous[slot] += diff;

							// the DC times its quantiser in 64 bits and held to the 32-bit range: a hostile picture can run the DC sum up (400 blocks of +2047 under a 16-bit quantiser of 65535 is past 2^31), and a
							// 32-bit product would then overflow (undefined, or wrapped to a number of the other sign). Held, such a block is as black or as white as its numbers say.
							int64_t const dc = (int64_t)previous[slot] * (int64_t)c->quantCopy[0];

							block[0] = (int32_t)(std::max)((int64_t)INT32_MIN + 1, (std::min)(dc, (int64_t)INT32_MAX));

							// the AC numbers
							for (int k = 1; k < 64;)
							{
								int symbol = 0;

								if (!DecodeSymbol(&bits, f->ac[c->acTable], &symbol))
								{
									return Refuse(ImageDecodeResult::BadPicture, "an AC code in the picture's data is none of its table's", why);
								}

								int const run = symbol >> 4, value = symbol & 15;

								if (value == 0)
								{
									if (run == 15)
									{
										k += 16;   // sixteen zeros
										continue;
									}

									break;   // the end of the block
								}

								k += run;

								if (k > 63 || value > 10)
								{
									return Refuse(ImageDecodeResult::BadPicture, "a block of the picture's data goes past its 64 numbers, or has a number of more bits than an 8-bit picture has", why);
								}

								block[kZigzag[k]] = Extend(bits.Take(value), value) * (int32_t)c->quantCopy[kZigzag[k]];
								k++;
							}

							if (bits.Short())
							{
								return Refuse(ImageDecodeResult::BadPicture, "the picture's data is cut short", why);
							}

							InverseDct(block, c->plane.data() + (size_t)gy * 8 * c->planeWidth + (size_t)gx * 8, c->planeWidth);
						}
					}
				}

				if (f->restartInterval)
				{
					untilRestart--;
				}
			}

			// and past the end of the scan
			if (eobrun != 0)
			{
				return Refuse(ImageDecodeResult::BadPicture, "an end-of-band run in the picture's data goes past the last block of its scan", why);
			}

			if (!f->progressive)
			{
				for (int ci = 0; ci < inScan; ci++)
				{
					scanComps[ci]->done = true;
				}
			}
			else
			{
				for (int ci = 0; ci < inScan; ci++)
				{
					for (int k = ss; k <= se; k++)
					{
						scanComps[ci]->lastAl[k] = (int8_t)al;
					}
				}
			}

			if (bits.Short())
			{
				return Refuse(ImageDecodeResult::BadPicture, "the picture's data is cut short", why);
			}

			// after the last block: what is left of the byte that holds its last bits is padding (under 8 bits), and the next marker follows at once
			if (bits.added - bits.taken >= 8)
			{
				return Refuse(ImageDecodeResult::BadPicture, "there is more data after the last block of the picture than its blocks hold", why);
			}

			uint8_t const *at = bits.p;
			uint8_t const *last = bytes + size;

			while (at + 1 < last && at[0] == 0xFF && at[1] == 0xFF)
			{
				at++;
			}

			if (at + 1 >= last || at[0] != 0xFF || at[1] == 0x00 || at[1] == 0xFF || (at[1] >= 0xD0 && at[1] <= 0xD7))
			{
				return Refuse(ImageDecodeResult::BadPicture, "the picture's data does not end where its blocks do, or is not followed by a marker", why);
			}

			*after = (size_t)(at - bytes);
			return ImageDecodeResult::Done;
		}

		// A COMPONENT'S SAMPLE AT A PICTURE PLACE. A component sampled at half the luma's rate across and/or down is made as wide as the luma by the standard reference's "fancy" way (a sample's own
		// share is 3/4 and its nearer neighbour's 1/4, across, down, or both with the rounding the reference uses), which is what Windows' own decoder does (measured: tests/host_image_decode_jpeg_wic_test.cpp);
		// every other sampling ratio repeats each sample. The component's real size (not the padded plane's) ends the neighbours: past its last sample the last one is taken again.
		struct Upsampler
		{
			Component const *c = nullptr;
			int ratioAcross = 1, ratioDown = 1;
			uint32_t realWidth = 0, realHeight = 0;

			int At(uint32_t x, uint32_t y) const
			{
				auto const sample = [&](int64_t column, int64_t row) -> int
				{
					column = column < 0 ? 0 : column >= (int64_t)realWidth ? (int64_t)realWidth - 1 : column;
					row = row < 0 ? 0 : row >= (int64_t)realHeight ? (int64_t)realHeight - 1 : row;
					return c->plane[(size_t)row * c->planeWidth + (size_t)column];
				};

				if (ratioAcross == 2 && ratioDown == 1)
				{
					int64_t const i = x / 2;
					int const here = sample(i, y);

					if (x % 2 == 0)
					{
						return i == 0 ? here : (3 * here + sample(i - 1, y) + 1) >> 2;
					}

					return i + 1 >= (int64_t)realWidth ? here : (3 * here + sample(i + 1, y) + 2) >> 2;
				}

				if (ratioAcross == 2 && ratioDown == 2)
				{
					int64_t const i = x / 2, j = y / 2, other = (y % 2 == 0) ? j - 1 : j + 1;
					auto const column = [&](int64_t col) { return 3 * sample(col, j) + sample(col, other); };
					int const here = column(i);

					if (x % 2 == 0)
					{
						return i == 0 ? (here * 4 + 8) >> 4 : (here * 3 + column(i - 1) + 8) >> 4;
					}

					return i + 1 >= (int64_t)realWidth ? (here * 4 + 7) >> 4 : (here * 3 + column(i + 1) + 7) >> 4;
				}

				if (ratioAcross == 1 && ratioDown == 2)
				{
					int64_t const j = y / 2, other = (y % 2 == 0) ? j - 1 : j + 1;

					return (3 * sample(x, j) + sample(x, other) + ((y % 2 == 0) ? 1 : 2)) >> 2;
				}

				return sample((int64_t)((uint64_t)x / (uint32_t)ratioAcross), (int64_t)((uint64_t)y / (uint32_t)ratioDown));
			}
		};

		// 16-bit fixed point of the JFIF colour change (the standard's reference numbers)
		inline int32_t Fix(double x) { return (int32_t)(x * 65536.0 + 0.5); }
	}

	bool ImageDecode_JpegSides(uint8_t const *bytes, size_t size, uint32_t *width, uint32_t *height, std::string *why)
	{
		Frame f;
		size_t at = 0;
		std::string words;

		// no limit asked for here (the caller holds the sides to its own): the most the format has
		ImageDecodeResult const result = ReadHeaders(bytes, size, &f, &at, 65535, (uint64_t)65535 * 65535, true, &words);

		if (result != ImageDecodeResult::Done)
		{
			if (why)
			{
				*why = words;
			}

			return false;
		}

		*width = f.width;
		*height = f.height;
		return true;
	}

	ImageDecodeResult ImageDecode_Jpeg(uint8_t const *bytes, size_t size, uint32_t mostSide, uint64_t mostPixels, ImagePixels *out, std::string *why)
	{
		if (out)
		{
			*out = ImagePixels();
		}

		if (!bytes || !out)
		{
			return Refuse(ImageDecodeResult::BadPicture, "nothing to decode", why);
		}

		// the frame (its tables are big) is made on the heap, with the plain new that says no by throwing
		std::unique_ptr<Frame> frame;

		try
		{
			frame.reset(new Frame());
		}
		catch (std::bad_alloc const &)
		{
			return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
		}

		Frame &f = *frame;
		size_t at = 0;
		ImageDecodeResult result = ReadHeaders(bytes, size, &f, &at, mostSide, mostPixels, false, why);

		if (result != ImageDecodeResult::Done)
		{
			return result;
		}

		if (!f.haveFrame)
		{
			return Refuse(ImageDecodeResult::BadPicture, "the picture has no frame header", why);
		}

		// the scans, one after another, with the parts between them (tables may come again)
		bool planesMade = false;
		int scansRead = 0;

		for (;;)
		{
			if (bytes[at + 1] == 0xD9)
			{
				break;
			}

			// the number of scans is held: each scan visits every block of its component, so a small file of thousands of one-place scans costs seconds (measured: 2,688 scans of a 4096 x 4096 picture, a file of 1.7 MB, 9.2 s;
			// 3.4 ms a scan); the biggest real progressive pictures have 14 scans (the 53 on one machine: 7 to 14; libjpeg's own script for three components has 10)
			if (++scansRead > kMostScans)
			{
				return Refuse(ImageDecodeResult::BadPicture, "the picture has more than " + std::to_string(kMostScans) + " scans, which is more than any picture has any use for (the biggest real ones have 14)", why);
			}

			// the planes, asked for only now, at the FIRST scan (the sides were allowed above): a picture with a header and no scan costs nothing
			if (!planesMade)
			{
				// what the stores hold, worked out in 64 bits and held to a stated cap before any is asked for (a padded plane is at most 31 more across and down than the picture: 4096 x 4096 allows 4127 x 4127 numbers a plane)
				for (int c = 0; c < f.count; c++)
				{
					uint64_t const numbers = (uint64_t)f.comp[c].planeWidth * (uint64_t)f.comp[c].planeHeight;
					uint64_t const most = (uint64_t)mostPixels + 64 * (uint64_t)mostSide + 1024;

					if (numbers > most)
					{
						return Refuse(ImageDecodeResult::TooLarge, "the picture's planes would hold more numbers (" + std::to_string((unsigned long long)numbers) + ") than the limits allow (" + std::to_string((unsigned long long)most) + ")", why);
					}
				}

				try
				{
					for (int i = 0; i < f.count; i++)
					{
						if (f.progressive)
						{
							f.comp[i].coef.assign((size_t)(f.comp[i].planeWidth / 8) * (f.comp[i].planeHeight / 8) * 64, 0);
						}
						else
						{
							f.comp[i].plane.assign((size_t)f.comp[i].planeWidth * f.comp[i].planeHeight, 0);
						}
					}
				}
				catch (std::bad_alloc const &)
				{
					return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
				}

				planesMade = true;
			}

			size_t after = 0;

			result = DecodeScan(bytes, size, at, &f, &after, why);

			if (result != ImageDecodeResult::Done)
			{
				return result;
			}

			// the tables that may come between scans, and the next scan or the end: ReadHeaders reads from the marker found, with the frame already known
			size_t scanAt = 0;
			std::string words;

			// (re-read only what may change between scans: tables and the restart interval; the frame is the one already read)
			size_t cursor = after;

			for (;;)
			{
				if (cursor + 1 >= size || bytes[cursor] != 0xFF)
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture's data is not followed by a part of the picture", why);
				}

				uint8_t const marker = bytes[cursor + 1];

				if (marker == 0xD9 || marker == 0xDA)
				{
					scanAt = cursor;
					break;
				}

				size_t body = 0, length = 0;

				if (!Segment(bytes, size, cursor, &body, &length, &words))
				{
					return Refuse(ImageDecodeResult::BadPicture, words, why);
				}

				uint8_t const *b = bytes + body;

				if (marker == 0xC4)
				{
					size_t used = 0;

					while (used < length)
					{
						if (length - used < 17)
						{
							return Refuse(ImageDecodeResult::BadPicture, "a Huffman table is cut short", why);
						}

						int const tc = b[used] >> 4, th = b[used] & 15;
						uint8_t counts[17] = { 0 };
						size_t total = 0;

						for (int l = 1; l <= 16; l++)
						{
							counts[l] = b[used + (size_t)l];
							total += counts[l];
						}

						if (tc > 1 || th > 3 || total > 256 || length - used - 17 < total)
						{
							return Refuse(ImageDecodeResult::BadPicture, "a Huffman table is not one the format has", why);
						}

						HuffmanTable &table = tc == 0 ? f.dc[th] : f.ac[th];

						if (!MakeTable(&table, counts))
						{
							return Refuse(ImageDecodeResult::BadPicture, "a Huffman table has more codes than its lengths allow", why);
						}

						for (size_t i = 0; i < total; i++)
						{
							if (tc == 0 && b[used + 17 + i] > 11)
							{
								return Refuse(ImageDecodeResult::BadPicture, "a DC Huffman table has a value over 11", why);
							}

							table.values[i] = b[used + 17 + i];
						}

						table.defined = true;
						used += 17 + total;
					}
				}
				else if (marker == 0xDD && length == 2)
				{
					f.restartInterval = Be16(b);
				}
				else if (marker == 0xDB || (marker >= 0xE0 && marker <= 0xEF) || marker == 0xFE)
				{
					if (marker == 0xDB)
					{
						size_t used = 0;

						while (used < length)
						{
							int const precision = b[used] >> 4, id = b[used] & 15;

							if (precision > 1 || id > 3 || length - used < 1 + (precision ? 128u : 64u))
							{
								return Refuse(ImageDecodeResult::BadPicture, "a quantisation table is not one the format has, or is cut short", why);
							}

							for (int i = 0; i < 64; i++)
							{
								uint32_t const v = precision ? Be16(b + used + 1 + 2 * (size_t)i) : b[used + 1 + (size_t)i];

								if (v == 0)
								{
									return Refuse(ImageDecodeResult::BadPicture, "a quantisation table holds a 0", why);
								}

								f.quant[id][kZigzag[i]] = v;
							}

							f.quantDefined[id] = true;
							used += 1 + (precision ? 128u : 64u);
						}
					}
				}
				else
				{
					return Refuse(ImageDecodeResult::BadPicture, "a part of the picture that is not one a JPEG of this decoder has, between its scans", why);
				}

				cursor = body + length;
			}

			at = scanAt;
		}

		if (!f.progressive)
		{
			for (int i = 0; i < f.count; i++)
			{
				if (!f.comp[i].done)
				{
					return Refuse(ImageDecodeResult::BadPicture, "the picture has a component with no scan", why);
				}
			}
		}
		else
		{
			// every place of every component must have had its first scan and every refinement down to the last bit: a picture that stops short of that is a cut one, not a coarser one
			for (int i = 0; i < f.count; i++)
			{
				for (int k = 0; k < 64; k++)
				{
					if (f.comp[i].lastAl[k] != 0)
					{
						return Refuse(ImageDecodeResult::BadPicture, "the progressive picture lacks a scan, or ends before its last refining scan", why);
					}
				}
			}

			// the coefficients are made into samples one component at a time, each one's coefficients let go as its plane is made (so that the most held at once stays under what the baseline has)
			for (int i = 0; i < f.count; i++)
			{
				Component &c = f.comp[i];
				uint32_t const blocksAcross = c.planeWidth / 8, blocksDown = c.planeHeight / 8;

				try
				{
					c.plane.assign((size_t)c.planeWidth * c.planeHeight, 0);
				}
				catch (std::bad_alloc const &)
				{
					return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
				}

				for (uint32_t gy = 0; gy < blocksDown; gy++)
				{
					for (uint32_t gx = 0; gx < blocksAcross; gx++)
					{
						int16_t const *const stored = c.coef.data() + ((size_t)gy * blocksAcross + gx) * 64;
						int32_t block[64];

						for (int k = 0; k < 64; k++)
						{
							// the 16-bit number times its quantiser, in 64 bits and held to the 32-bit range (as the sequential DC is)
							int64_t const product = (int64_t)stored[k] * (int64_t)c.quantCopy[k];

							block[k] = (int32_t)(std::max)((int64_t)INT32_MIN + 1, (std::min)(product, (int64_t)INT32_MAX));
						}

						InverseDct(block, c.plane.data() + (size_t)gy * 8 * c.planeWidth + (size_t)gx * 8, c.planeWidth);
					}
				}

				std::vector<int16_t>().swap(c.coef);
			}
		}

		// ---- the pixels: each sample of each component at the pixel's place (a component sampled less is repeated), then the colour change when the file says it is one
		bool toRgb = false;

		if (f.count == 3)
		{
			if (f.haveAdobe)
			{
				toRgb = f.adobeTransform != 0;   // 0: the samples are RGB already
			}
			else if (f.haveJfif)
			{
				toRgb = true;
			}
			else
			{
				toRgb = !(f.comp[0].id == 'R' && f.comp[1].id == 'G' && f.comp[2].id == 'B');
			}
		}

		if (!MakePixels(out, f.width, f.height))
		{
			return Refuse(ImageDecodeResult::NoMemory, "there is not the memory for the picture", why);
		}

		int32_t crR[256], cbB[256], crG[256], cbG[256];

		for (int i = 0; i < 256; i++)
		{
			int32_t const x = i - 128;

			crR[i] = (Fix(1.40200) * x + 32768) >> 16;
			cbB[i] = (Fix(1.77200) * x + 32768) >> 16;
			crG[i] = -Fix(0.71414) * x;
			cbG[i] = -Fix(0.34414) * x + 32768;
		}

		Upsampler up[3];

		for (int i = 0; i < f.count; i++)
		{
			Component const &c = f.comp[i];

			up[i].c = &c;
			up[i].ratioAcross = (f.hMax % c.h == 0) ? f.hMax / c.h : 0;
			up[i].ratioDown = (f.vMax % c.v == 0) ? f.vMax / c.v : 0;
			up[i].realWidth = (f.width * (uint32_t)c.h + (uint32_t)f.hMax - 1) / (uint32_t)f.hMax;
			up[i].realHeight = (f.height * (uint32_t)c.v + (uint32_t)f.vMax - 1) / (uint32_t)f.vMax;
		}

		for (uint32_t y = 0; y < f.height; y++)
		{
			uint8_t *row = out->bgra.data() + (size_t)y * f.width * 4;

			for (uint32_t x = 0; x < f.width; x++)
			{
				uint8_t s[3] = { 0, 0, 0 };

				for (int i = 0; i < f.count; i++)
				{
					Component const &c = f.comp[i];

					if (up[i].ratioAcross == 0 || up[i].ratioDown == 0)
					{
						// a sampling that is not a whole ratio of the luma's: each sample repeated over the places it covers
						uint32_t const sx = (uint32_t)((uint64_t)x * (uint32_t)c.h / (uint32_t)f.hMax), sy = (uint32_t)((uint64_t)y * (uint32_t)c.v / (uint32_t)f.vMax);

						s[i] = c.plane[(size_t)sy * c.planeWidth + sx];
					}
					else
					{
						s[i] = (uint8_t)up[i].At(x, y);
					}
				}

				uint8_t r, g, b;

				if (f.count == 1)
				{
					r = g = b = s[0];
				}
				else if (toRgb)
				{
					r = Limit(s[0] + crR[s[2]]);
					g = Limit(s[0] + ((cbG[s[1]] + crG[s[2]]) >> 16));
					b = Limit(s[0] + cbB[s[1]]);
				}
				else
				{
					r = s[0];
					g = s[1];
					b = s[2];
				}

				row[x * 4] = b;
				row[x * 4 + 1] = g;
				row[x * 4 + 2] = r;
				row[x * 4 + 3] = 255;
			}
		}

		return ImageDecodeResult::Done;
	}
}
