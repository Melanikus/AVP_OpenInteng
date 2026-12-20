// The test of our own PNG and BMP decoders (openinteng/modes/texture-map/image_decode.h). Written 2026-12-20 for the Open Inteng Linux release; it runs on Windows and on Linux, from the same file.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// The pictures are made by the test (tests/image_fixtures.h) from pixels it chose, with the BGRA each must decode to worked out beside them by the plainest sums:
//   (1) PNG: every colour type at every depth it has, interlaced or not, with stored and with fixed-Huffman compressed data, with a palette's and a colour key's see-through, in several sizes (1 x 1 to 64 x 64),
//       the filters of every row in turn: every pixel back exactly;
//   (2) BMP: 1, 4, 8, 16 (555 and 565 masks), 24 and 32 bits, bottom-up and top-down, the old OS/2 header, run-length RLE8 and RLE4: every pixel back exactly;
//   (3) the header first: a side over the most, or more pixels than the most, is refused as too large and no pixel memory is asked for; a header that says 4096 x 4096 over a few bytes is refused;
//   (4) hostile: a PNG whose data inflates to more than its header says, to less, a wrong check number (of a part and of the data), a part longer than the file, a palette index past the palette, an animated
//       one, a part the format needs and this does not know; a BMP with fewer pixels than its header says, a run that goes past its row, a palette cut short, a JPEG inside;
//   (5) EVERY SINGLE-BYTE CHANGE and EVERY CUT of small pictures of each kind is decoded: each ends Done or refused in words, never a crash (the run under AddressSanitizer is the proof) and never a hang;
//   (6) a picture of more pixels than asked for is made smaller in proportion.
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <new>
#include <chrono>
#include <string>
#include <vector>

#include "image_decode.h"
#include "image_fixtures.h"
#include "image_fixtures_jpeg.h"

using namespace host;

static int checksRun = 0, checksFailed = 0;

// THE LIVE BYTES OF THIS PROGRAM, counted: every new and delete goes through here (a header of 16 bytes holds the size), so section (10) can say how much memory a decode asks for at most.
// Counting starts at ImageDecodeMemory_Arm and the peak is what was live above that start; nothing else of the test changes.
static size_t liveBytes = 0, armedAt = 0, peakBytes = 0;
static bool armed = false;

static void ImageDecodeMemory_Arm() { armedAt = liveBytes; peakBytes = 0; armed = true; }
static size_t ImageDecodeMemory_Peak() { return peakBytes; }
static void ImageDecodeMemory_Disarm() { armed = false; }

void *operator new(size_t size)
{
	size_t *const block = (size_t *)malloc(size + 16);

	if (!block)
	{
		throw std::bad_alloc();
	}

	block[0] = size;
	liveBytes += size;

	if (armed && liveBytes > armedAt && liveBytes - armedAt > peakBytes)
	{
		peakBytes = liveBytes - armedAt;
	}

	return (char *)block + 16;
}

void operator delete(void *p) noexcept
{
	if (p)
	{
		size_t *const block = (size_t *)((char *)p - 16);

		liveBytes -= block[0];
		free(block);
	}
}

void operator delete(void *p, size_t) noexcept
{
	operator delete(p);
}

static void Check(bool good, std::string const &what)
{
	checksRun++;

	if (!good)
	{
		printf("  FAILED  %s\n", what.c_str());
		checksFailed++;
	}
}

static uint32_t const kSide = 4096;
static uint64_t const kPixels = 16ull * 1024 * 1024;

static ImageDecodeResult DecodePng(std::vector<uint8_t> const &bytes, ImagePixels *out, std::string *why = nullptr)
{
	return ImageDecode_Png(bytes.data(), bytes.size(), kSide, kPixels, out, why);
}

static ImageDecodeResult DecodeBmp(std::vector<uint8_t> const &bytes, ImagePixels *out, std::string *why = nullptr)
{
	return ImageDecode_Bmp(bytes.data(), bytes.size(), kSide, kPixels, out, why);
}

static std::string Words(int colour, int depth, bool interlace, bool compress, bool see, uint32_t w, uint32_t h)
{
	return "PNG colour " + std::to_string(colour) + " depth " + std::to_string(depth) + (interlace ? " interlaced" : "") + (compress ? " compressed" : " stored") + (see ? " see-through" : "") + " " + std::to_string(w) + "x" + std::to_string(h);
}

static bool Same(ImagePixels const &px, fixtures::Picture const &want)
{
	return px.width == want.width && px.height == want.height && px.bgra == want.bgra;
}

static void SetCrcOfHeader(std::vector<uint8_t> *c)
{
	uint32_t const crc = fixtures::Crc(&(*c)[12], 17);

	(*c)[29] = (uint8_t)(crc >> 24);
	(*c)[30] = (uint8_t)(crc >> 16);
	(*c)[31] = (uint8_t)(crc >> 8);
	(*c)[32] = (uint8_t)crc;
}

int main()
{
	// ---- (1) PNG
	{
		int made = 0, wrong = 0;
		uint32_t const sizes[][2] = { { 1, 1 }, { 5, 3 }, { 8, 8 }, { 17, 9 }, { 33, 17 }, { 64, 64 }, { 1, 40 }, { 40, 1 } };
		int const combos[][2] = { { 0, 1 }, { 0, 2 }, { 0, 4 }, { 0, 8 }, { 0, 16 }, { 2, 8 }, { 2, 16 }, { 3, 1 }, { 3, 2 }, { 3, 4 }, { 3, 8 }, { 4, 8 }, { 4, 16 }, { 6, 8 }, { 6, 16 } };
		uint32_t seed = 1;

		for (auto const &combo : combos)
		{
			for (auto const &size : sizes)
			{
				for (int variant = 0; variant < 8; variant++)
				{
					fixtures::PngOptions o;

					o.colour = combo[0];
					o.depth = combo[1];
					o.interlace = (variant & 1) != 0;
					o.compress = (variant & 2) != 0;
					o.see = (variant & 4) != 0;
					o.seed = seed++;

					if (o.see && (o.colour == 4 || o.colour == 6))
					{
						continue;   // those have their own alpha
					}

					fixtures::Picture const picture = fixtures::MakePng(size[0], size[1], o);
					ImagePixels px;
					std::string why;
					ImageDecodeResult const result = DecodePng(picture.bytes, &px, &why);

					made++;

					if (result != ImageDecodeResult::Done || !Same(px, picture))
					{
						wrong++;

						if (wrong <= 10)
						{
							Check(false, Words(o.colour, o.depth, o.interlace, o.compress, o.see, size[0], size[1]) + ": " + (result == ImageDecodeResult::Done ? "the pixels are not the ones made" : why));
						}
					}
				}
			}
		}

		Check(wrong == 0 && made > 500, "(1) PNG: every colour type and depth, " + std::to_string(made) + " pictures, " + std::to_string(wrong) + " not decoded to the pixels they were made from");
	}

	// ---- (2) BMP
	{
		int made = 0, wrong = 0;
		uint32_t const sizes[][2] = { { 1, 1 }, { 3, 2 }, { 8, 8 }, { 17, 9 }, { 33, 17 }, { 64, 31 } };
		uint32_t seed = 100;

		auto const run = [&](uint32_t w, uint32_t h, fixtures::BmpOptions const &o, std::string const &what)
		{
			fixtures::Picture const picture = fixtures::MakeBmp(w, h, o);
			ImagePixels px;
			std::string why;
			ImageDecodeResult const result = DecodeBmp(picture.bytes, &px, &why);

			made++;

			if (result != ImageDecodeResult::Done || !Same(px, picture))
			{
				wrong++;

				if (wrong <= 10)
				{
					Check(false, "BMP " + what + " " + std::to_string(w) + "x" + std::to_string(h) + ": " + (result == ImageDecodeResult::Done ? "the pixels are not the ones made" : why));
				}
			}
		};

		for (auto const &size : sizes)
		{
			for (int bits : { 1, 4, 8, 16, 24, 32 })
			{
				for (int down = 0; down < 2; down++)
				{
					fixtures::BmpOptions o;

					o.bits = bits;
					o.topDown = down != 0;
					o.seed = seed++;
					run(size[0], size[1], o, "bits " + std::to_string(bits) + (down ? " top-down" : ""));
				}
			}

			fixtures::BmpOptions masks;

			masks.bits = 16;
			masks.compression = 3;
			masks.seed = seed++;
			run(size[0], size[1], masks, "16 bits with 5-6-5 masks");

			for (int bits : { 1, 4, 8, 24 })
			{
				fixtures::BmpOptions core;

				core.bits = bits;
				core.coreHeader = true;
				core.seed = seed++;
				run(size[0], size[1], core, "with the old OS/2 header, bits " + std::to_string(bits));
			}

			fixtures::BmpOptions rle8, rle4;

			rle8.bits = 8;
			rle8.compression = 1;
			rle8.seed = seed++;
			run(size[0], size[1], rle8, "RLE8");
			rle4.bits = 4;
			rle4.compression = 2;
			rle4.seed = seed++;
			run(size[0], size[1], rle4, "RLE4");
		}

		Check(wrong == 0 && made > 100, "(2) BMP: every depth, direction and packing, " + std::to_string(made) + " pictures, " + std::to_string(wrong) + " not decoded to the pixels they were made from");
	}

	// ---- (3) the header first
	{
		fixtures::PngOptions o;
		fixtures::Picture const small = fixtures::MakePng(64, 64, o);
		ImagePixels px;
		std::string why;

		Check(ImageDecode_Png(small.bytes.data(), small.bytes.size(), 63, kPixels, &px, &why) == ImageDecodeResult::TooLarge && px.bgra.empty(), "(3) a side over the most side: TooLarge, nothing made");
		Check(ImageDecode_Png(small.bytes.data(), small.bytes.size(), kSide, 4095, &px, &why) == ImageDecodeResult::TooLarge && px.bgra.empty(), "(3) more pixels than the most: TooLarge, nothing made");
		Check(ImageDecode_Png(small.bytes.data(), small.bytes.size(), kSide, 4096, &px, &why) == ImageDecodeResult::Done, "(3) exactly the most pixels: taken");

		// a header that says 4096 x 4096 over a few bytes: its sides pass, the data is not there, and nothing is trusted
		std::vector<uint8_t> big = small.bytes;
		uint8_t const sides[8] = { 0, 0, 16, 0, 0, 0, 16, 0 };

		memcpy(&big[16], sides, 8);
		SetCrcOfHeader(&big);
		Check(DecodePng(big, &px, &why) == ImageDecodeResult::BadPicture, "(3) a header of 4096 x 4096 over the data of 64 x 64: refused, the data is short (" + why + ")");

		uint8_t const huge[8] = { 0x7F, 0xFF, 0xFF, 0xFF, 0x7F, 0xFF, 0xFF, 0xFF };

		memcpy(&big[16], huge, 8);
		SetCrcOfHeader(&big);
		Check(DecodePng(big, &px, &why) == ImageDecodeResult::TooLarge && px.bgra.empty(), "(3) a header of 2 billion by 2 billion: TooLarge before anything else");

		fixtures::BmpOptions bo;
		fixtures::Picture bmp = fixtures::MakeBmp(8, 8, bo);

		Check(ImageDecode_Bmp(bmp.bytes.data(), bmp.bytes.size(), 7, kPixels, &px, &why) == ImageDecodeResult::TooLarge, "(3) a BMP side over the most: TooLarge");

		uint32_t const bigWidth = 40000;

		memcpy(&bmp.bytes[18], &bigWidth, 4);
		Check(ImageDecode_Bmp(bmp.bytes.data(), bmp.bytes.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::TooLarge, "(3) a BMP header of 40000 wide over 8 x 8 of data: TooLarge, nothing made");
	}

	// ---- (4) hostile
	{
		fixtures::PngOptions o;

		o.colour = 2;
		o.compress = true;

		fixtures::Picture const good = fixtures::MakePng(16, 16, o);
		ImagePixels px;
		std::string why;

		Check(DecodePng(good.bytes, &px) == ImageDecodeResult::Done, "(4) the picture the hostile ones are made from decodes");

		// a wrong check number of a part (the header's)
		std::vector<uint8_t> b = good.bytes;

		b[29] ^= 1;
		Check(DecodePng(b, &px, &why) == ImageDecodeResult::BadPicture, "(4) a part's wrong check number: refused (" + why + ")");

		// a part longer than the file
		b = good.bytes;
		b[8] = 0x7F;
		Check(DecodePng(b, &px, &why) == ImageDecodeResult::BadPicture, "(4) a part that says it is longer than the file: refused");

		// the data's own check number (Adler): the last four bytes of the last IDAT, with that part's check number made right again
		b = good.bytes;
		{
			size_t at = 8;
			size_t lastData = 0, lastLength = 0;

			while (at + 12 <= b.size())
			{
				uint32_t const length = ((uint32_t)b[at] << 24) | ((uint32_t)b[at + 1] << 16) | ((uint32_t)b[at + 2] << 8) | b[at + 3];

				if (memcmp(&b[at + 4], "IDAT", 4) == 0)
				{
					lastData = at;
					lastLength = length;
				}

				at += length + 12;
			}

			b[lastData + 8 + lastLength - 1] ^= 1;

			uint32_t const crc = fixtures::Crc(&b[lastData + 4], lastLength + 4);

			b[lastData + 8 + lastLength] = (uint8_t)(crc >> 24);
			b[lastData + 8 + lastLength + 1] = (uint8_t)(crc >> 16);
			b[lastData + 8 + lastLength + 2] = (uint8_t)(crc >> 8);
			b[lastData + 8 + lastLength + 3] = (uint8_t)crc;
			Check(DecodePng(b, &px, &why) == ImageDecodeResult::BadPicture, "(4) the data's own wrong check number: refused (" + why + ")");
		}

		// a PNG whose header says a smaller picture than its data holds, and a bigger one (the data inflates to more, or to less)
		for (int delta : { -1, 1 })
		{
			fixtures::PngOptions p;

			p.colour = 6;
			p.compress = delta < 0;

			fixtures::Picture const made = fixtures::MakePng(10, 10, p);
			std::vector<uint8_t> c = made.bytes;

			c[19] = (uint8_t)(10 + delta);   // the height
			SetCrcOfHeader(&c);
			Check(DecodePng(c, &px, &why) == ImageDecodeResult::BadPicture, std::string("(4) a header that says ") + (delta < 0 ? "fewer" : "more") + " rows than the data holds: refused (" + why + ")");
		}

		// a palette index past the palette
		{
			fixtures::PngOptions p;

			p.colour = 3;
			p.depth = 8;

			fixtures::Picture const made = fixtures::MakePng(8, 8, p);
			std::vector<uint8_t> c = made.bytes;
			size_t at = 8;
			bool cut = false;

			// the palette part is made shorter (its length, its check number): the pixels name colours it no longer has
			while (at + 12 <= c.size() && !cut)
			{
				uint32_t const length = ((uint32_t)c[at] << 24) | ((uint32_t)c[at + 1] << 16) | ((uint32_t)c[at + 2] << 8) | c[at + 3];

				if (memcmp(&c[at + 4], "PLTE", 4) == 0)
				{
					std::vector<uint8_t> shorter(c.begin() + (std::ptrdiff_t)at + 8, c.begin() + (std::ptrdiff_t)at + 8 + 3);   // one colour
					std::vector<uint8_t> rebuilt(c.begin(), c.begin() + (std::ptrdiff_t)at);

					fixtures::Chunk(&rebuilt, "PLTE", shorter);
					rebuilt.insert(rebuilt.end(), c.begin() + (std::ptrdiff_t)(at + length + 12), c.end());
					c = rebuilt;
					cut = true;
				}
				else
				{
					at += length + 12;
				}
			}

			Check(cut && DecodePng(c, &px, &why) == ImageDecodeResult::BadPicture, "(4) a pixel that names a colour past a short palette: refused (" + why + ")");
		}

		// an animated one, and a critical part this decoder does not know
		for (char const *type : { "acTL", "XYZW" })
		{
			std::vector<uint8_t> c(good.bytes.begin(), good.bytes.begin() + 33);   // signature and header

			fixtures::Chunk(&c, type, std::vector<uint8_t>(8, 0));
			c.insert(c.end(), good.bytes.begin() + 33, good.bytes.end());
			Check(DecodePng(c, &px, &why) == ImageDecodeResult::NotTaken, std::string("(4) a part ") + type + ": not taken (" + why + ")");
		}

		// something after the last part
		b = good.bytes;
		b.push_back(0);
		Check(DecodePng(b, &px, &why) == ImageDecodeResult::BadPicture, "(4) a byte after the last part: refused");

		// a bomb: a few KB that inflate to 10 MB (the data's check number is right, so only the size is wrong)
		{
			fixtures::PngOptions p;

			p.colour = 0;
			p.depth = 8;
			p.compress = true;

			fixtures::Picture const tiny = fixtures::MakePng(4, 4, p);
			std::vector<uint8_t> raw(100 * 1000, 0);
			std::vector<uint8_t> const z = fixtures::Zlib(raw, true);
			std::vector<uint8_t> c(tiny.bytes.begin(), tiny.bytes.begin() + 33);

			fixtures::Chunk(&c, "IDAT", z);
			fixtures::Chunk(&c, "IEND", std::vector<uint8_t>());
			Check(DecodePng(c, &px, &why) == ImageDecodeResult::BadPicture, "(4) a bomb: data that inflates to 100 KB over a 4 x 4 header: refused at the header's size (" + why + ")");
		}

		// a BMP with fewer pixels than its header says, a palette cut short, a run past its row, a JPEG inside
		fixtures::BmpOptions bo;
		fixtures::Picture const bmp = fixtures::MakeBmp(16, 16, bo);
		std::vector<uint8_t> cutBmp(bmp.bytes.begin(), bmp.bytes.end() - 10);

		Check(DecodeBmp(cutBmp, &px, &why) == ImageDecodeResult::BadPicture, "(4) a BMP with fewer pixels than its header says: refused (" + why + ")");

		fixtures::BmpOptions p8;

		p8.bits = 8;

		fixtures::Picture const pal = fixtures::MakeBmp(8, 8, p8);
		std::vector<uint8_t> shortPalette(pal.bytes.begin(), pal.bytes.begin() + 14 + 40 + 100);

		Check(DecodeBmp(shortPalette, &px, &why) == ImageDecodeResult::BadPicture, "(4) a BMP whose palette is cut short: refused (" + why + ")");

		fixtures::BmpOptions r8;

		r8.bits = 8;
		r8.compression = 1;

		fixtures::Picture rle = fixtures::MakeBmp(8, 8, r8);
		size_t const dataAt = rle.bytes[10] | ((size_t)rle.bytes[11] << 8) | ((size_t)rle.bytes[12] << 16);

		rle.bytes[dataAt] = 200;   // the first run says 200 pixels in a row of 8
		rle.bytes[dataAt + 1] = 1;
		Check(DecodeBmp(rle.bytes, &px, &why) == ImageDecodeResult::BadPicture, "(4) a run that goes past its row: refused (" + why + ")");

		std::vector<uint8_t> jpegInside = bmp.bytes;

		jpegInside[30] = 4;
		Check(DecodeBmp(jpegInside, &px, &why) == ImageDecodeResult::NotTaken, "(4) a BMP that holds a JPEG: not taken (" + why + ")");
	}

	// ---- (5) every single-byte change and every cut of small pictures
	{
		int tried = 0, wholeButCut = 0, odd = 0;
		std::vector<fixtures::Picture> pictures;

		for (int kind = 0; kind < 4; kind++)
		{
			fixtures::PngOptions o;

			o.colour = kind == 0 ? 6 : kind == 1 ? 3 : kind == 2 ? 0 : 2;
			o.depth = kind == 2 ? 4 : 8;
			o.interlace = kind == 3;
			o.compress = kind == 1 || kind == 3;
			o.see = kind == 1;
			o.seed = 500 + kind;
			pictures.push_back(fixtures::MakePng(7, 5, o));
		}

		size_t const pngCount = pictures.size();

		for (int kind = 0; kind < 4; kind++)
		{
			fixtures::BmpOptions o;

			o.bits = kind == 0 ? 8 : kind == 1 ? 24 : kind == 2 ? 4 : 8;
			o.compression = kind == 2 ? 2 : kind == 3 ? 1 : 0;
			o.seed = 600 + kind;
			pictures.push_back(fixtures::MakeBmp(9, 6, o));
		}

		for (size_t k = 0; k < pictures.size(); k++)
		{
			bool const isPng = k < pngCount;
			std::vector<uint8_t> const &original = pictures[k].bytes;

			for (size_t at = 0; at < original.size(); at++)
			{
				for (int how = 0; how < 3; how++)
				{
					std::vector<uint8_t> changed = original;

					changed[at] = how == 0 ? (uint8_t)(changed[at] ^ 0xFF) : how == 1 ? (uint8_t)(changed[at] ^ 1) : (uint8_t)0x7F;

					ImagePixels px;
					std::string why;
					ImageDecodeResult const result = isPng ? DecodePng(changed, &px, &why) : DecodeBmp(changed, &px, &why);

					tried++;

					if (result != ImageDecodeResult::Done && (!px.bgra.empty() || why.empty()))
					{
						odd++;   // a refusal gives nothing back and says why
					}
				}

				// the cut: the first `at` bytes
				std::vector<uint8_t> const cutOff(original.begin(), original.begin() + (std::ptrdiff_t)at);
				ImagePixels px;
				std::string why;
				ImageDecodeResult const result = isPng ? DecodePng(cutOff, &px, &why) : DecodeBmp(cutOff, &px, &why);

				tried++;

				if (result == ImageDecodeResult::Done && isPng)
				{
					wholeButCut++;   // a PNG cut short must never be taken whole
				}

				if (result != ImageDecodeResult::Done && (!px.bgra.empty() || why.empty()))
				{
					odd++;
				}
			}
		}

		Check(odd == 0, "(5) " + std::to_string(tried) + " changed or cut pictures: every refusal gave nothing back and said why (" + std::to_string(odd) + " did not)");
		Check(wholeButCut == 0, "(5) a PNG cut short is never taken as whole (" + std::to_string(wholeButCut) + " were)");
	}

	// ---- (6) made smaller
	{
		fixtures::PngOptions o;
		fixtures::Picture const p = fixtures::MakePng(400, 200, o);
		ImagePixels px;

		DecodePng(p.bytes, &px);

		bool const done = ImageDecode_ScaleDown(&px, 100 * 100);

		Check(done && px.width == 141 && px.height == 70 && px.fileWidth == 400 && px.fileHeight == 200 && px.bgra.size() == 141u * 70 * 4, "(6) a 400 x 200 picture asked for at most 100 x 100 pixels: 141 x 70, its own size kept");

		ImagePixels same;

		DecodePng(p.bytes, &same);
		ImageDecode_ScaleDown(&same, 400 * 200);
		Check(same.width == 400 && same.bgra == p.bgra, "(6) a picture within the most is left as it is");

		// a picture of one colour stays that colour
		ImagePixels flatPx;

		flatPx.width = flatPx.fileWidth = 64;
		flatPx.height = flatPx.fileHeight = 64;
		flatPx.bgra.assign(64 * 64 * 4, 0);

		for (size_t i = 0; i < flatPx.bgra.size(); i += 4)
		{
			flatPx.bgra[i] = 10;
			flatPx.bgra[i + 1] = 20;
			flatPx.bgra[i + 2] = 30;
			flatPx.bgra[i + 3] = 255;
		}

		ImageDecode_ScaleDown(&flatPx, 100);

		bool allSame = (uint64_t)flatPx.width * flatPx.height <= 100;

		for (size_t i = 0; i < flatPx.bgra.size(); i += 4)
		{
			allSame = allSame && flatPx.bgra[i] == 10 && flatPx.bgra[i + 1] == 20 && flatPx.bgra[i + 2] == 30 && flatPx.bgra[i + 3] == 255;
		}

		Check(allSame, "(6) a picture of one colour made smaller stays that colour, every pixel");
	}

	// ---- (7) header fields of a PNG, every combination of the ones a hostile file can lie about, over the data of a real 7 x 5 picture (the part's check number made right again each time, so the
	// decode gets as far as the header's words allow): colour type, depth, interlace, the two method bytes, and the sides, zero among them. Each ends Done or refused in words with nothing given back.
	{
		fixtures::PngOptions o;
		o.seed = 700;
		fixtures::Picture const good = fixtures::MakePng(7, 5, o);
		int tried = 0, odd = 0, zeroTaken = 0;
		uint32_t const sides[][2] = { { 7, 5 }, { 0, 5 }, { 7, 0 }, { 0, 0 }, { 1, 1 }, { 8, 8 }, { 100, 3 }, { 4097, 1 }, { 1, 4097 } };

		for (int colour = 0; colour <= 7; colour++)
		{
			for (int depth : { 0, 1, 2, 3, 4, 8, 15, 16, 17, 255 })
			{
				for (int interlace = 0; interlace <= 2; interlace++)
				{
					for (int method = 0; method <= 1; method++)
					{
						for (int filter = 0; filter <= 1; filter++)
						{
							for (auto const &side : sides)
							{
								std::vector<uint8_t> b = good.bytes;

								b[16] = (uint8_t)(side[0] >> 24); b[17] = (uint8_t)(side[0] >> 16); b[18] = (uint8_t)(side[0] >> 8); b[19] = (uint8_t)side[0];
								b[20] = (uint8_t)(side[1] >> 24); b[21] = (uint8_t)(side[1] >> 16); b[22] = (uint8_t)(side[1] >> 8); b[23] = (uint8_t)side[1];
								b[24] = (uint8_t)depth;
								b[25] = (uint8_t)colour;
								b[26] = (uint8_t)method;
								b[27] = (uint8_t)filter;
								b[28] = (uint8_t)interlace;
								SetCrcOfHeader(&b);

								ImagePixels px;
								std::string why;
								ImageDecodeResult const result = DecodePng(b, &px, &why);

								tried++;

								if (result == ImageDecodeResult::Done)
								{
									zeroTaken += (side[0] == 0 || side[1] == 0) ? 1 : 0;
									odd += (px.width != side[0] || px.height != side[1] || px.bgra.size() != (size_t)px.width * px.height * 4 || px.width > kSide || px.height > kSide) ? 1 : 0;
								}
								else
								{
									odd += (!px.bgra.empty() || px.width != 0 || why.empty()) ? 1 : 0;
								}
							}
						}
					}
				}
			}
		}

		Check(odd == 0, "(7) " + std::to_string(tried) + " PNGs with their header's fields all ways over a real picture's data: each Done within the limits or refused in words with nothing given back (" + std::to_string(odd) + " did not)");
		Check(zeroTaken == 0, "(7) a PNG with a side of 0 is never taken (" + std::to_string(zeroTaken) + " were)");
	}

	// ---- (8) a BMP's header fields, every one of the ones a hostile file can lie about, over a real picture's data: the header's own size (0 to 200), the sides (zero, negative, the
	// most a 32-bit number holds), planes, depth, packing, colours used, and where the pixels start. Never a crash or a hang; a header size the decoder does not take is refused.
	{
		int tried = 0, odd = 0, wrongSize = 0, zeroTaken = 0;

		for (int kind = 0; kind < 3; kind++)
		{
			fixtures::BmpOptions o;
			o.bits = kind == 0 ? 24 : kind == 1 ? 8 : 4;
			o.compression = kind == 2 ? 2 : 0;
			o.topDown = kind == 0;
			o.seed = 800 + kind;
			fixtures::Picture const good = fixtures::MakeBmp(9, 6, o);

			auto const put32 = [](std::vector<uint8_t> *b, size_t at, uint32_t v) { for (int i = 0; i < 4; i++) (*b)[at + (size_t)i] = (uint8_t)(v >> (8 * i)); };
			auto const put16 = [](std::vector<uint8_t> *b, size_t at, uint32_t v) { (*b)[at] = (uint8_t)v; (*b)[at + 1] = (uint8_t)(v >> 8); };
			auto const judge = [&](std::vector<uint8_t> const &b, bool sizeIsTaken, uint32_t w, bool w0, bool h0)
			{
				ImagePixels px;
				std::string why;
				ImageDecodeResult const result = DecodeBmp(b, &px, &why);

				tried++;

				if (result == ImageDecodeResult::Done)
				{
					zeroTaken += (w0 || h0) ? 1 : 0;
					wrongSize += sizeIsTaken ? 0 : 1;
					odd += (px.bgra.size() != (size_t)px.width * px.height * 4 || px.width == 0 || px.height == 0 || px.width > kSide || px.height > kSide || (uint64_t)px.width * px.height > kPixels) ? 1 : 0;
				}
				else
				{
					odd += (!px.bgra.empty() || px.width != 0 || why.empty()) ? 1 : 0;
				}

				(void)w;
			};

			// the header's own size, 0 to 200 (the data stays where it was)
			for (uint32_t dib = 0; dib <= 200; dib++)
			{
				std::vector<uint8_t> b = good.bytes;

				put32(&b, 14, dib);
				judge(b, dib == 12 || dib == 40 || dib == 52 || dib == 56 || dib == 108 || dib == 124, 9, false, false);
			}

			// the other fields one at a time, and then seeded random pairs of them
			struct Field { size_t at; int bytes; std::vector<uint32_t> values; };
			std::vector<Field> const fields = {
				{ 18, 4, { 0, 1, 7, 9, 0xffffffffu, 0x80000000u, 65536, 4097, 0x7fffffffu } },                  // width (as a signed number: -1, the most negative ...)
				{ 22, 4, { 0, 1, 6, 0xfffffffau, 0xffffffffu, 0x80000000u, 0x7fffffffu, 4097, 0x80000001u } },    // height: negative is top-down
				{ 26, 2, { 0, 1, 2, 65535 } },                                                                    // planes
				{ 28, 2, { 0, 1, 2, 3, 4, 5, 8, 15, 16, 24, 32, 33, 64, 65535 } },                                // bits
				{ 30, 4, { 0, 1, 2, 3, 4, 5, 6, 13, 0xffffffffu } },                                              // packing
				{ 34, 4, { 0, 1, 100, 0xffffffffu } },                                                            // size of the pixel data
				{ 46, 4, { 0, 1, 2, 256, 257, 0xffffffffu, 0x80000000u } },                                       // colours used
				{ 10, 4, { 0, 13, 14, 53, 54, 55, 100, 0xffffffffu, 0x80000000u } },                              // where the pixels start
				{ 2, 4, { 0, 1, 0xffffffffu } },                                                                  // the file's own size field
			};

			for (Field const &f : fields)
			{
				for (uint32_t v : f.values)
				{
					std::vector<uint8_t> b = good.bytes;

					if (f.bytes == 4) put32(&b, f.at, v); else put16(&b, f.at, v);
					judge(b, true, 9, f.at == 18 && v == 0, f.at == 22 && v == 0);
				}
			}

			fixtures::Random random(900 + (uint64_t)kind);

			for (int round = 0; round < 6000; round++)
			{
				std::vector<uint8_t> b = good.bytes;
				bool w0 = false, h0 = false;

				for (int pick = 0; pick < 3; pick++)
				{
					Field const &f = fields[random.Next() % fields.size()];
					uint32_t const v = f.values[random.Next() % f.values.size()];

					if (f.bytes == 4) put32(&b, f.at, v); else put16(&b, f.at, v);
					w0 = w0 || (f.at == 18 && v == 0);
					h0 = h0 || (f.at == 22 && v == 0);
				}

				judge(b, true, 9, false, false);
				(void)w0; (void)h0;
			}
		}

		Check(odd == 0, "(8) " + std::to_string(tried) + " BMPs with their header's fields lied about: each Done within the limits or refused in words with nothing given back (" + std::to_string(odd) + " did not)");
		Check(wrongSize == 0, "(8) a header size of none of 12, 40, 52, 56, 108 and 124 is never taken (" + std::to_string(wrongSize) + " were)");
		Check(zeroTaken == 0, "(8) a BMP with a side of 0 is never taken (" + std::to_string(zeroTaken) + " were)");
	}

	// ---- (9) seeded random damage to whole pictures of every kind: 1 to 6 edits each (a byte set, a bit turned, a stretch cut out, a stretch repeated, a stretch of 0s or 255s put in). The PNG's part check
	// numbers are made right again afterwards in half of them, so the damage reaches the decode and is not turned back at the first check number. Each ends Done within the limits or refused in words.
	{
		std::vector<std::vector<uint8_t>> corpus;
		std::vector<bool> isPng;

		for (int kind = 0; kind < 8; kind++)
		{
			fixtures::PngOptions o;

			o.colour = kind == 0 ? 6 : kind == 1 ? 3 : kind == 2 ? 0 : kind == 3 ? 2 : kind == 4 ? 4 : kind == 5 ? 6 : kind == 6 ? 0 : 3;
			o.depth = kind == 2 ? 4 : kind == 5 ? 16 : kind == 6 ? 1 : kind == 7 ? 2 : 8;
			o.interlace = kind % 2 == 1;
			o.compress = kind % 3 == 0 || kind == 1 || kind == 7;
			o.see = kind == 1 || kind == 6;
			o.seed = 1000 + (uint32_t)kind;
			corpus.push_back(fixtures::MakePng(11, 9, o).bytes);
			isPng.push_back(true);
		}

		for (int kind = 0; kind < 8; kind++)
		{
			fixtures::BmpOptions o;

			o.bits = kind == 0 ? 1 : kind == 1 ? 4 : kind == 2 ? 8 : kind == 3 ? 16 : kind == 4 ? 24 : kind == 5 ? 32 : kind == 6 ? 8 : 4;
			o.compression = kind == 6 ? 1 : kind == 7 ? 2 : 0;
			o.topDown = kind == 2 || kind == 4;
			o.seed = 1100 + (uint32_t)kind;
			corpus.push_back(fixtures::MakeBmp(13, 7, o).bytes);
			isPng.push_back(false);
		}

		fixtures::Random random(31337);
		int tried = 0, odd = 0, took = 0;

		for (int round = 0; round < 40000; round++)
		{
			size_t const which = random.Next() % corpus.size();
			std::vector<uint8_t> b = corpus[which];
			int const edits = 1 + (int)(random.Next() % 6);

			for (int e = 0; e < edits && !b.empty(); e++)
			{
				size_t const at = random.Next() % b.size();
				size_t const length = 1 + random.Next() % 12;

				switch (random.Next() % 6)
				{
				case 0: b[at] = (uint8_t)random.Next(); break;
				case 1: b[at] = (uint8_t)(b[at] ^ (1u << (random.Next() % 8))); break;
				case 2: b.erase(b.begin() + (std::ptrdiff_t)at, b.begin() + (std::ptrdiff_t)(std::min)(b.size(), at + length)); break;
				case 3: { std::vector<uint8_t> part(b.begin() + (std::ptrdiff_t)at, b.begin() + (std::ptrdiff_t)(std::min)(b.size(), at + length)); b.insert(b.begin() + (std::ptrdiff_t)at, part.begin(), part.end()); break; }
				case 4: b.insert(b.begin() + (std::ptrdiff_t)at, length, (uint8_t)0); break;
				default: b.insert(b.begin() + (std::ptrdiff_t)at, length, (uint8_t)255); break;
				}
			}

			if (isPng[which] && random.Next() % 2 == 0)
			{
				// each part's check number made right again (a part's length that runs past the file ends the walk)
				for (size_t at = 8; at + 12 <= b.size();)
				{
					size_t const length = ((size_t)b[at] << 24) | ((size_t)b[at + 1] << 16) | ((size_t)b[at + 2] << 8) | b[at + 3];

					if (length > b.size() || at + 12 + length > b.size())
					{
						break;
					}

					uint32_t const crc = fixtures::Crc(&b[at + 4], length + 4);

					b[at + 8 + length] = (uint8_t)(crc >> 24);
					b[at + 9 + length] = (uint8_t)(crc >> 16);
					b[at + 10 + length] = (uint8_t)(crc >> 8);
					b[at + 11 + length] = (uint8_t)crc;
					at += 12 + length;
				}
			}

			ImagePixels px;
			std::string why;
			ImageDecodeResult const result = isPng[which] ? DecodePng(b, &px, &why) : DecodeBmp(b, &px, &why);

			tried++;

			if (result == ImageDecodeResult::Done)
			{
				took++;
				odd += (px.bgra.size() != (size_t)px.width * px.height * 4 || px.width == 0 || px.height == 0 || px.width > kSide || px.height > kSide || (uint64_t)px.width * px.height > kPixels) ? 1 : 0;
			}
			else
			{
				odd += (!px.bgra.empty() || px.width != 0 || why.empty()) ? 1 : 0;
			}
		}

		Check(odd == 0, "(9) " + std::to_string(tried) + " randomly damaged pictures (" + std::to_string(took) + " still decoded): each Done within the limits or refused in words with nothing given back (" + std::to_string(odd) + " did not)");
	}

	// ---- (10) THE MEMORY CAP. image_decode.h says what a decode asks for besides the file's own bytes: at most kImageDecodeMostBytesPerPixel for each pixel of the picture. Here the live bytes
	// (every new and delete of this program counted) are watched while the worst pictures of each kind decode: the PNG kinds that inflate to most (16-bit colour and alpha, interlaced 8-bit colour
	// and alpha, a 1-bit grey that makes 32 bytes of output for each byte of rows) and the BMP ones (32-bit, 24-bit top-down). The pictures are made of zeros (the cap does not depend on the pixels).
	{
		auto const zeroPng = [](uint32_t w, uint32_t h, int colour, int depth, bool interlace)
		{
			int const channels = fixtures::PngChannels(colour);
			size_t const bitsPerPixel = (size_t)channels * (size_t)depth;
			size_t rawSize = 0;

			if (!interlace)
			{
				rawSize = (size_t)h * (1 + ((size_t)w * bitsPerPixel + 7) / 8);
			}
			else
			{
				uint32_t const pass[7][4] = { { 0, 0, 8, 8 }, { 4, 0, 8, 8 }, { 0, 4, 4, 8 }, { 2, 0, 4, 4 }, { 0, 2, 2, 4 }, { 1, 0, 2, 2 }, { 0, 1, 1, 2 } };

				for (auto const &p : pass)
				{
					size_t const pw = w > p[0] ? (w - p[0] + p[2] - 1) / p[2] : 0, ph = h > p[1] ? (h - p[1] + p[3] - 1) / p[3] : 0;

					rawSize += (pw && ph) ? ph * (1 + (pw * bitsPerPixel + 7) / 8) : 0;
				}
			}

			std::vector<uint8_t> file = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
			std::vector<uint8_t> header(13, 0);

			header[0] = (uint8_t)(w >> 24); header[1] = (uint8_t)(w >> 16); header[2] = (uint8_t)(w >> 8); header[3] = (uint8_t)w;
			header[4] = (uint8_t)(h >> 24); header[5] = (uint8_t)(h >> 16); header[6] = (uint8_t)(h >> 8); header[7] = (uint8_t)h;
			header[8] = (uint8_t)depth;
			header[9] = (uint8_t)colour;
			header[12] = interlace ? 1 : 0;
			fixtures::Chunk(&file, "IHDR", header);

			{
				std::vector<uint8_t> const z = fixtures::Zlib(std::vector<uint8_t>(rawSize, 0), false);

				for (size_t at = 0; at < z.size(); at += 60000)
				{
					fixtures::Chunk(&file, "IDAT", std::vector<uint8_t>(z.begin() + (std::ptrdiff_t)at, z.begin() + (std::ptrdiff_t)(std::min)(z.size(), at + 60000)));
				}
			}

			fixtures::Chunk(&file, "IEND", std::vector<uint8_t>());
			return file;
		};

		auto const zeroBmp = [](uint32_t w, uint32_t h, int bits, bool topDown)
		{
			size_t const stride = (((size_t)w * (size_t)bits + 31) / 32) * 4;
			std::vector<uint8_t> b(54 + stride * h, 0);
			auto const put32 = [&](size_t at, uint32_t v) { for (int i = 0; i < 4; i++) b[at + (size_t)i] = (uint8_t)(v >> (8 * i)); };

			b[0] = 'B'; b[1] = 'M';
			put32(2, (uint32_t)b.size());
			put32(10, 54);
			put32(14, 40);
			put32(18, w);
			put32(22, topDown ? (uint32_t)(0u - h) : h);
			b[26] = 1;
			b[28] = (uint8_t)bits;
			return b;
		};

		// a JPEG of one flat grey (every block: DC difference 0, end of block), made without the encoder's cosine sums: the cap does not depend on the pixels. across x down: the luma's sampling
		auto const zeroJpeg = [](uint32_t w, uint32_t h, int comps, int across, int down)
		{
			using namespace fixtures::jpeg;
			std::vector<uint8_t> f = { 0xFF, 0xD8, 0xFF, 0xDB, 0x00, 0x43, 0x00 };

			f.insert(f.end(), 64, (uint8_t)16);
			f.insert(f.end(), { 0xFF, 0xC0 });
			Put16(&f, 8 + 3u * (uint32_t)comps);
			f.push_back(8);
			Put16(&f, h);
			Put16(&f, w);
			f.push_back((uint8_t)comps);

			for (int c = 0; c < comps; c++)
			{
				f.push_back((uint8_t)(c + 1));
				f.push_back((uint8_t)(c == 0 ? (across << 4 | down) : 0x11));
				f.push_back(0);
			}

			EncTable const dc = DcTable(0), ac = AcTable(0);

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

			f.insert(f.end(), { 0xFF, 0xDA });
			Put16(&f, 6 + 2u * (uint32_t)comps);
			f.push_back((uint8_t)comps);

			for (int c = 0; c < comps; c++)
			{
				f.push_back((uint8_t)(c + 1));
				f.push_back(0x00);
			}

			f.insert(f.end(), { 0, 63, 0 });

			uint32_t const mcusAcross = (w + 8u * (uint32_t)across - 1) / (8u * (uint32_t)across), mcusDown = (h + 8u * (uint32_t)down - 1) / (8u * (uint32_t)down);
			Bits bits(&f);

			for (uint64_t m = 0; m < (uint64_t)mcusAcross * mcusDown; m++)
			{
				for (int c = 0; c < comps; c++)
				{
					for (int b = 0; b < (c == 0 ? across * down : 1); b++)
					{
						bits.Put(dc.code[0], dc.length[0]);
						bits.Put(ac.code[0], ac.length[0]);
					}
				}
			}

			bits.Flush();
			f.push_back(0xFF);
			f.push_back(0xD9);
			return f;
		};

		// the same flat grey as a PROGRESSIVE file: the DC scan of every component (every block: difference 0), then each component's AC scan (every block end-of-band, as runs of up to 32,767 blocks)
		auto const zeroProgressiveJpeg = [](uint32_t w, uint32_t h, int comps, int across, int down)
		{
			using namespace fixtures::jpeg;
			std::vector<uint8_t> f = { 0xFF, 0xD8, 0xFF, 0xDB, 0x00, 0x43, 0x00 };

			f.insert(f.end(), 64, (uint8_t)16);
			f.insert(f.end(), { 0xFF, 0xC2 });
			Put16(&f, 8 + 3u * (uint32_t)comps);
			f.push_back(8);
			Put16(&f, h);
			Put16(&f, w);
			f.push_back((uint8_t)comps);

			for (int c = 0; c < comps; c++)
			{
				f.push_back((uint8_t)(c + 1));
				f.push_back((uint8_t)(c == 0 ? (across << 4 | down) : 0x11));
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

			uint32_t const mcusAcross = (w + 8u * (uint32_t)across - 1) / (8u * (uint32_t)across), mcusDown = (h + 8u * (uint32_t)down - 1) / (8u * (uint32_t)down);

			// the DC scan: every component
			f.insert(f.end(), { 0xFF, 0xDA });
			Put16(&f, 6 + 2u * (uint32_t)comps);
			f.push_back((uint8_t)comps);

			for (int c = 0; c < comps; c++)
			{
				f.push_back((uint8_t)(c + 1));
				f.push_back(0x00);
			}

			f.insert(f.end(), { 0, 0, 0 });

			{
				Bits bits(&f);

				for (uint64_t m = 0; m < (uint64_t)mcusAcross * mcusDown; m++)
				{
					for (int c = 0; c < comps; c++)
					{
						for (int b = 0; b < (c == 0 ? across * down : 1); b++)
						{
							bits.Put(dc.code[0], dc.length[0]);
						}
					}
				}

				bits.Flush();
			}

			// each component's AC scan: its blocks (its own size) are all "end of band"
			for (int c = 0; c < comps; c++)
			{
				int const hc = c == 0 ? across : 1, vc = c == 0 ? down : 1;
				uint32_t const compWidth = (w * (uint32_t)hc + (uint32_t)across - 1) / (uint32_t)across, compHeight = (h * (uint32_t)vc + (uint32_t)down - 1) / (uint32_t)down;
				uint64_t left = (uint64_t)((compWidth + 7) / 8) * ((compHeight + 7) / 8);

				f.insert(f.end(), { 0xFF, 0xDA });
				Put16(&f, 6 + 2);
				f.push_back(1);
				f.push_back((uint8_t)(c + 1));
				f.push_back(0x00);
				f.insert(f.end(), { 1, 63, 0 });

				Bits bits(&f);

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

				bits.Flush();
			}

			f.push_back(0xFF);
			f.push_back(0xD9);
			return f;
		};

		struct Case { std::string name; std::vector<uint8_t> bytes; bool png; uint32_t w, h; bool jpeg = false; };
		uint32_t const side = 2048;   // 4 million pixels: the cap is per pixel, so what holds here holds at 16 million (the biggest legal picture is run below on a 64-bit program)
		std::vector<Case> cases;

		cases.push_back({ "PNG 16-bit colour and alpha", zeroPng(side, side, 6, 16, false), true, side, side });
		cases.push_back({ "PNG 8-bit colour and alpha, interlaced", zeroPng(side, side, 6, 8, true), true, side, side });
		cases.push_back({ "PNG 16-bit colour and alpha, interlaced", zeroPng(side, side, 6, 16, true), true, side, side });
		cases.push_back({ "PNG 1-bit grey", zeroPng(side, side, 0, 1, false), true, side, side });
		cases.push_back({ "PNG 1-bit grey, interlaced", zeroPng(side, side, 0, 1, true), true, side, side });
		cases.push_back({ "BMP 32-bit", zeroBmp(side, side, 32, false), false, side, side });
		cases.push_back({ "BMP 24-bit top-down", zeroBmp(side, side, 24, true), false, side, side });
		cases.push_back({ "JPEG 4:4:4", zeroJpeg(side, side, 3, 1, 1), false, side, side, true });
		cases.push_back({ "JPEG 4:2:0", zeroJpeg(side, side, 3, 2, 2), false, side, side, true });
		cases.push_back({ "JPEG grey", zeroJpeg(side, side, 1, 1, 1), false, side, side, true });
		cases.push_back({ "JPEG progressive 4:4:4", zeroProgressiveJpeg(side, side, 3, 1, 1), false, side, side, true });
		cases.push_back({ "JPEG progressive 4:2:0", zeroProgressiveJpeg(side, side, 3, 2, 2), false, side, side, true });
		cases.push_back({ "JPEG progressive grey", zeroProgressiveJpeg(side, side, 1, 1, 1), false, side, side, true });

		if (sizeof(void *) >= 8)
		{
			cases.push_back({ "the biggest legal picture: PNG 4096 x 4096 8-bit colour and alpha", zeroPng(4096, 4096, 6, 8, false), true, 4096, 4096 });
			cases.push_back({ "the biggest legal picture: BMP 4096 x 4096 32-bit", zeroBmp(4096, 4096, 32, false), false, 4096, 4096 });
			cases.push_back({ "the biggest legal picture: JPEG 4096 x 4096 4:4:4", zeroJpeg(4096, 4096, 3, 1, 1), false, 4096, 4096, true });
			cases.push_back({ "the biggest legal picture: JPEG progressive 4096 x 4096 4:4:4", zeroProgressiveJpeg(4096, 4096, 3, 1, 1), false, 4096, 4096, true });
		}

		for (Case const &c : cases)
		{
			ImagePixels px;
			std::string why;

			ImageDecodeMemory_Arm();
			ImageDecodeResult const result = c.jpeg ? ImageDecode_Jpeg(c.bytes.data(), c.bytes.size(), kSide, kPixels, &px, &why) : c.png ? DecodePng(c.bytes, &px, &why) : DecodeBmp(c.bytes, &px, &why);
			size_t const peak = ImageDecodeMemory_Peak();
			ImageDecodeMemory_Disarm();

			double const perPixel = (double)peak / ((double)c.w * (double)c.h);

			printf("    %s: %s, file %.1f MB, peak %.1f MB, %.2f bytes a pixel (the file's size taken off: %.2f)\n", c.name.c_str(), result == ImageDecodeResult::Done ? "decoded" : why.c_str(), (double)c.bytes.size() / (1024.0 * 1024.0), (double)peak / (1024.0 * 1024.0), perPixel, ((double)peak - (double)c.bytes.size()) / ((double)c.w * (double)c.h));
			Check(result == ImageDecodeResult::Done && px.width == c.w && px.height == c.h, "(10) " + c.name + ": decoded");
			Check(peak <= c.bytes.size() + (size_t)kImageDecodeMostBytesPerPixel * c.w * c.h + 65536, "(10) " + c.name + ": its peak memory is within the file's size and " + std::to_string(kImageDecodeMostBytesPerPixel) + " bytes a pixel");
		}
	}

	// ---- (11) JPEG, baseline: pictures made by the test (tests/image_fixtures_jpeg.h) in every sampling, with the three kinds of Huffman tables, restart intervals, one scan or one a component, grey, YCbCr and RGB;
	// each decoded and laid beside the picture made from the coefficients the file holds, in double numbers. A channel may differ by kJpegAllowed levels (the integer maths against double ones); the largest seen is printed.
	{
		int made = 0, wrong = 0, worst = 0;
		uint32_t const sizes[][2] = { { 1, 1 }, { 7, 5 }, { 8, 8 }, { 16, 16 }, { 17, 9 }, { 33, 17 }, { 64, 48 } };
		struct Sampling { int across, down; };
		Sampling const samplings[] = { { 1, 1 }, { 2, 1 }, { 1, 2 }, { 2, 2 }, { 4, 1 } };

		for (auto const &size : sizes)
		{
			for (int comps : { 1, 3 })
			{
				for (Sampling const &sm : samplings)
				{
					if (comps == 1 && (sm.across != 1 || sm.down != 1))
					{
						continue;
					}

					for (int tables = 0; tables < 3; tables++)
					{
						for (uint32_t restart : { 0u, 1u, 3u })
						{
							for (bool separate : { false, true })
							{
								if (separate && (restart == 3 || comps == 1))
								{
									continue;
								}

								fixtures::JpegOptions o;

								o.components = comps;
								o.lumaAcross = sm.across;
								o.lumaDown = sm.down;
								o.quality = (tables == 0) ? 30 : (tables == 1) ? 75 : 95;
								o.restart = restart;
								o.tables = tables;
								o.separateScans = separate;
								o.seed = 3000 + (uint32_t)made;

								fixtures::Picture const picture = fixtures::MakeJpeg(size[0], size[1], o);
								ImagePixels px;
								std::string why;
								ImageDecodeResult const result = ImageDecode_Jpeg(picture.bytes.data(), picture.bytes.size(), kSide, kPixels, &px, &why);
								int most = 0;

								made++;

								if (result != ImageDecodeResult::Done || px.width != size[0] || px.height != size[1] || px.bgra.size() != picture.bgra.size())
								{
									wrong++;
									printf("  not decoded: JPEG %ux%u comps %d sampling %dx%d tables %d restart %u separate %d: %s\n", size[0], size[1], comps, sm.across, sm.down, tables, restart, separate ? 1 : 0, why.c_str());
									continue;
								}

								for (size_t i = 0; i < px.bgra.size(); i++)
								{
									int const d = abs((int)px.bgra[i] - (int)picture.bgra[i]);

									most = d > most ? d : most;
								}

								worst = most > worst ? most : worst;

								if (most > fixtures::kJpegAllowed)
								{
									wrong++;
									printf("  differs by %d: JPEG %ux%u comps %d sampling %dx%d tables %d restart %u separate %d\n", most, size[0], size[1], comps, sm.across, sm.down, tables, restart, separate ? 1 : 0);
								}
							}
						}
					}
				}
			}
		}

		fixtures::JpegOptions rgb;

		rgb.rgbAdobe = true;
		rgb.quality = 90;
		fixtures::Picture const rgbPicture = fixtures::MakeJpeg(21, 13, rgb);
		ImagePixels rgbPx;
		std::string rgbWhy;
		bool rgbSame = ImageDecode_Jpeg(rgbPicture.bytes.data(), rgbPicture.bytes.size(), kSide, kPixels, &rgbPx, &rgbWhy) == ImageDecodeResult::Done && rgbPx.bgra.size() == rgbPicture.bgra.size();

		for (size_t i = 0; rgbSame && i < rgbPx.bgra.size(); i++)
		{
			rgbSame = abs((int)rgbPx.bgra[i] - (int)rgbPicture.bgra[i]) <= fixtures::kJpegAllowed;
		}

		printf("    JPEG baseline: %d pictures, the largest difference from the double-number picture: %d level(s)\n", made, worst);
		Check(wrong == 0 && made > 300, "(11) JPEG baseline: every sampling, table kind, restart interval and scan layout, " + std::to_string(made) + " pictures, " + std::to_string(wrong) + " not decoded within " + std::to_string(fixtures::kJpegAllowed) + " levels");
		Check(rgbSame, "(11) JPEG baseline: three components marked RGB by an Adobe part are taken as they are (no colour change): " + rgbWhy);
	}

	// ---- (12) JPEG: what is refused in words, and the sides held to the limits before any memory is asked for
	{
		fixtures::JpegOptions o;
		fixtures::Picture const good = fixtures::MakeJpeg(16, 16, o);
		ImagePixels px;
		std::string why;

		auto const with = [&](size_t at, uint8_t value) { std::vector<uint8_t> b = good.bytes; b[at] = value; return b; };
		auto const sofAt = [&]() { for (size_t i = 0; i + 1 < good.bytes.size(); i++) { if (good.bytes[i] == 0xFF && good.bytes[i + 1] == 0xC0) return i; } return (size_t)0; };
		size_t const sof = sofAt();

		Check(sof > 0 && ImageDecode_Jpeg(good.bytes.data(), good.bytes.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::Done, "(12) the picture the refusals are made from decodes");
		std::vector<uint8_t> b = with(sof + 1, 0xC3);
		Check(ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::NotTaken && px.bgra.empty(), "(12) a lossless JPEG (SOF3): not taken (" + why + ")");
		b = with(sof + 1, 0xC9);
		Check(ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::NotTaken, "(12) an arithmetic-coded JPEG (SOF9): not taken (" + why + ")");
		b = with(sof + 4, 12);
		Check(ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::NotTaken && why.find("12 bits") != std::string::npos, "(12) 12 bits a sample: not taken (" + why + ")");
		b = with(sof + 9, 4);
		Check(ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::NotTaken && why.find("CMYK") != std::string::npos, "(12) four components (CMYK): not taken, and the words say CMYK (" + why + ")");
		b = with(sof + 5, 0);
		b[sof + 6] = 0;
		Check(ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::NotTaken, "(12) a height of 0 (left to a later DNL part): not taken (" + why + ")");
		b = with(sof + 7, 0xFF);
		b[sof + 8] = 0xFF;
		b[sof + 5] = 0xFF;
		b[sof + 6] = 0xFF;
		Check(ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::TooLarge && px.bgra.empty(), "(12) 65535 x 65535: TooLarge from the header, no memory asked for (" + why + ")");
		Check(ImageDecode_Jpeg(good.bytes.data(), good.bytes.size(), 15, kPixels, &px, &why) == ImageDecodeResult::TooLarge, "(12) a side over the most side: TooLarge");
		Check(ImageDecode_Jpeg(good.bytes.data(), good.bytes.size(), kSide, 255, &px, &why) == ImageDecodeResult::TooLarge, "(12) more pixels than the most: TooLarge");
		uint32_t w = 0, h2 = 0;
		Check(ImageDecode_JpegSides(good.bytes.data(), good.bytes.size(), &w, &h2, &why) && w == 16 && h2 == 16, "(12) the sides from the header alone: 16 x 16");
		std::vector<uint8_t> noEnd(good.bytes.begin(), good.bytes.begin() + (ptrdiff_t)(good.bytes.size() / 2));
		Check(ImageDecode_Jpeg(noEnd.data(), noEnd.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::BadPicture && px.bgra.empty() && !why.empty(), "(12) half a JPEG: refused in words, nothing given back (" + why + ")");
	}

	// ---- (13) JPEG: the fields of the frame header, the scan header and the tables, every one of them lied about over real pictures' data; each ends Done within the limits or refused in words with nothing given back
	{
		int tried = 0, odd = 0;

		for (int kind = 0; kind < 3; kind++)
		{
			fixtures::JpegOptions o;

			o.components = kind == 0 ? 1 : 3;
			o.lumaAcross = kind == 2 ? 2 : 1;
			o.lumaDown = kind == 2 ? 2 : 1;
			o.restart = kind == 1 ? 2 : 0;
			o.seed = 4000 + (uint32_t)kind;
			fixtures::Picture const good = fixtures::MakeJpeg(16, 16, o);
			fixtures::Random random(4100 + (uint64_t)kind);

			// each byte of the header part of the file (up to the first scan's data) set to a handful of numbers
			size_t headerEnd = 0;

			for (size_t i = 0; i + 1 < good.bytes.size(); i++)
			{
				if (good.bytes[i] == 0xFF && good.bytes[i + 1] == 0xDA)
				{
					headerEnd = i + 2 + (((size_t)good.bytes[i + 2] << 8) | good.bytes[i + 3]);
					break;
				}
			}

			for (size_t at = 0; at < headerEnd; at++)
			{
				for (int value : { 0, 1, 2, 3, 4, 7, 8, 11, 12, 15, 16, 17, 63, 64, 100, 127, 128, 200, 254, 255 })
				{
					std::vector<uint8_t> b = good.bytes;

					b[at] = (uint8_t)value;

					ImagePixels px;
					std::string why;
					ImageDecodeResult const result = ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why);

					tried++;

					if (result == ImageDecodeResult::Done)
					{
						odd += (px.bgra.size() != (size_t)px.width * px.height * 4 || px.width == 0 || px.height == 0 || px.width > kSide || px.height > kSide) ? 1 : 0;
					}
					else
					{
						odd += (!px.bgra.empty() || px.width != 0 || why.empty()) ? 1 : 0;
					}
				}
			}
		}

		Check(odd == 0, "(13) " + std::to_string(tried) + " JPEGs with one byte of their headers set to 20 numbers: each Done within the limits or refused in words with nothing given back (" + std::to_string(odd) + " did not)");
	}

	// ---- (14) JPEG: every cut of small pictures, and 40,000 seeded damages to pictures of every layout (a byte set, a bit turned, a stretch cut, repeated, or filled with 0 or 255): never a crash or a hang
	{
		std::vector<std::vector<uint8_t>> corpus;

		for (int kind = 0; kind < 12; kind++)   // 0 to 5 baseline, 6 to 11 the same layouts progressive (scripts 1 to 4)
		{
			fixtures::JpegOptions o;
			int const layout = kind % 6;

			o.components = layout == 0 ? 1 : 3;
			o.lumaAcross = (layout == 2 || layout == 4) ? 2 : layout == 3 ? 4 : 1;
			o.lumaDown = layout == 4 ? 2 : 1;
			o.restart = (layout == 1 || layout == 5) ? 3 : 0;
			o.tables = layout % 3;
			o.separateScans = layout == 5 && kind < 6;
			o.progressive = kind < 6 ? 0 : 1 + (kind % 4);
			o.seed = 5000 + (uint32_t)kind;
			corpus.push_back(fixtures::MakeJpeg(layout == 3 ? 33 : 19, 11, o).bytes);
		}

		int tried = 0, odd = 0, cutWhole = 0, took = 0;

		auto const judge = [&](std::vector<uint8_t> const &b)
		{
			ImagePixels px;
			std::string why;
			ImageDecodeResult const result = ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why);

			tried++;

			if (result == ImageDecodeResult::Done)
			{
				took++;
				odd += (px.bgra.size() != (size_t)px.width * px.height * 4 || px.width == 0 || px.height == 0 || px.width > kSide || px.height > kSide) ? 1 : 0;
				return true;
			}

			odd += (!px.bgra.empty() || px.width != 0 || why.empty()) ? 1 : 0;
			return false;
		};

		for (auto const &whole : corpus)
		{
			for (size_t cut = 0; cut < whole.size(); cut++)
			{
				std::vector<uint8_t> const b(whole.begin(), whole.begin() + (ptrdiff_t)cut);

				cutWhole += judge(b) ? 1 : 0;   // a cut JPEG taken as whole: it must never be
			}
		}

		fixtures::Random random(60606);

		for (int round = 0; round < 40000; round++)
		{
			std::vector<uint8_t> b = corpus[random.Next() % corpus.size()];
			int const edits = 1 + (int)(random.Next() % 5);

			for (int e = 0; e < edits && !b.empty(); e++)
			{
				size_t const at = random.Next() % b.size();
				size_t const length = 1 + random.Next() % 10;

				switch (random.Next() % 6)
				{
				case 0: b[at] = (uint8_t)random.Next(); break;
				case 1: b[at] = (uint8_t)(b[at] ^ (1u << (random.Next() % 8))); break;
				case 2: b.erase(b.begin() + (std::ptrdiff_t)at, b.begin() + (std::ptrdiff_t)(std::min)(b.size(), at + length)); break;
				case 3: { std::vector<uint8_t> part(b.begin() + (std::ptrdiff_t)at, b.begin() + (std::ptrdiff_t)(std::min)(b.size(), at + length)); b.insert(b.begin() + (std::ptrdiff_t)at, part.begin(), part.end()); break; }
				case 4: b.insert(b.begin() + (std::ptrdiff_t)at, length, (uint8_t)0); break;
				default: b.insert(b.begin() + (std::ptrdiff_t)at, length, (uint8_t)255); break;
				}
			}

			judge(b);
		}

		Check(odd == 0, "(14) " + std::to_string(tried) + " cut or damaged JPEGs (" + std::to_string(took) + " still decoded): each Done within the limits or refused in words with nothing given back (" + std::to_string(odd) + " did not)");
		Check(cutWhole == 0, "(14) a JPEG cut anywhere is never taken as whole (" + std::to_string(cutWhole) + " were)");
	}

	// ---- (15) JPEG: two things a hostile file must not be able to make the decoder do (found by a reader of the decoder's source, then written here first and shown red on the old code)
	{
		ImagePixels px;
		std::string why;

		// (a) A DC number that does not fit in 32 bits once the quantiser is applied. A grey 8 x 3200 picture (400 blocks), every quantiser 65535 (16-bit table), every block's DC difference +2047: the
		// running DC reaches 400 * 2047, times 65535 is 5e10, far past 2^31. The mathematically right picture is white everywhere (the DC is enormous and positive); a number that wrapped at 32 bits would
		// make some blocks black and others grey, and in a build without -fwrapv it is a signed overflow (undefined). The sums are in 64 bits and held to the 32-bit range.
		{
			std::vector<uint8_t> f = { 0xFF, 0xD8 };
			auto const put16 = [&](uint32_t v) { f.push_back((uint8_t)(v >> 8)); f.push_back((uint8_t)v); };

			f.insert(f.end(), { 0xFF, 0xDB });
			put16(2 + 1 + 128);
			f.push_back(0x10);   // 16-bit precision, table 0
			f.insert(f.end(), 128, 0xFF);
			f.insert(f.end(), { 0xFF, 0xC0 });
			put16(8 + 3);
			f.push_back(8);
			put16(3200);   // height
			put16(8);      // width
			f.insert(f.end(), { 1, 1, 0x11, 0 });
			f.insert(f.end(), { 0xFF, 0xC4 });   // the DC table: one code of one bit (0), for the symbol 11
			put16(2 + 1 + 16 + 1);
			f.push_back(0x00);
			f.push_back(1);
			f.insert(f.end(), 15, 0);
			f.push_back(11);
			f.insert(f.end(), { 0xFF, 0xC4 });   // the AC table: one code of one bit (0), for the symbol 0 (end of block)
			put16(2 + 1 + 16 + 1);
			f.push_back(0x10);
			f.push_back(1);
			f.insert(f.end(), 15, 0);
			f.push_back(0);
			f.insert(f.end(), { 0xFF, 0xDA });
			put16(6 + 2);
			f.insert(f.end(), { 1, 1, 0x00, 0, 63, 0 });

			uint32_t buffer = 0;
			int held = 0;
			auto const putBit = [&](uint32_t bit)
			{
				buffer = (buffer << 1) | bit;

				if (++held == 8)
				{
					f.push_back((uint8_t)buffer);

					if ((buffer & 0xFF) == 0xFF)
					{
						f.push_back(0);
					}

					buffer = 0;
					held = 0;
				}
			};

			for (int block = 0; block < 400; block++)
			{
				putBit(0);   // the DC code: size 11

				for (int bit = 0; bit < 11; bit++)
				{
					putBit(1);   // the value 2047
				}

				putBit(0);   // the AC code: end of block
			}

			while (held != 0)
			{
				putBit(1);
			}

			f.insert(f.end(), { 0xFF, 0xD9 });

			ImageDecodeResult const result = ImageDecode_Jpeg(f.data(), f.size(), kSide, kPixels, &px, &why);
			size_t notWhite = 0;

			for (size_t k = 0; k < px.bgra.size(); k++)
			{
				notWhite += (k % 4 == 3) ? 0 : (px.bgra[k] != 255 ? 1 : 0);
			}

			Check(result == ImageDecodeResult::Done && px.width == 8 && px.height == 3200, "(15) a DC that overflows 32 bits once its quantiser is applied: still a picture (" + why + ")");
			Check(notWhite == 0, "(15) and that picture is white everywhere, as the numbers say (" + std::to_string(notWhite) + " channels of " + std::to_string(px.bgra.size()) + " are not)");
		}

		// (b) A header that says 4096 x 4096 and then no scan at all costs nothing: no plane is made before the first scan begins
		{
			fixtures::JpegOptions o;

			o.components = 3;
			o.lumaAcross = o.lumaDown = 1;
			fixtures::Picture const good = fixtures::MakeJpeg(16, 16, o);
			std::vector<uint8_t> b = good.bytes;
			size_t sof = 0, sos = 0;

			for (size_t k = 0; k + 1 < b.size(); k++)
			{
				if (b[k] == 0xFF && b[k + 1] == 0xC0 && sof == 0)
				{
					sof = k;
				}

				if (b[k] == 0xFF && b[k + 1] == 0xDA && sos == 0)
				{
					sos = k;
				}
			}

			Check(sof > 0 && sos > sof, "(15) the picture the header-only file is made from has a frame header and a scan");

			b.resize(sos);
			b[sof + 5] = 0x10; b[sof + 6] = 0x00;   // height 4096
			b[sof + 7] = 0x10; b[sof + 8] = 0x00;   // width 4096
			b.push_back(0xFF);
			b.push_back(0xD9);

			ImageDecodeMemory_Arm();
			ImageDecodeResult const result = ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why);
			size_t const peak = ImageDecodeMemory_Peak();
			ImageDecodeMemory_Disarm();

			Check(result == ImageDecodeResult::BadPicture && px.bgra.empty() && !why.empty(), "(15) a 4096 x 4096 header with no scan: refused in words, nothing given back (" + why + ")");
			Check(peak < 1024 * 1024, "(15) and refused without making the pictures' planes (it asked for " + std::to_string(peak) + " bytes; a plane set is 48 MiB)");
		}
	}

	// ---- (16) JPEG, progressive: the same pictures sent as scripts of scans (tests/image_fixtures_jpeg.h: JpegOptions::progressive 1 to 4: a libjpeg-like script with successive approximation, bands only,
	// three bits of approximation with every refinement, one component a scan), in every sampling, with the three kinds of Huffman tables and restart intervals. Each is decoded and (a) laid beside the picture
	// made from the coefficients the file holds, in double numbers, as the baseline ones are, and (b) compared with the decode of the BASELINE file of the same coefficients: the same numbers have to give
	// the same bytes, exactly (a progressive file only sends the coefficients in another order).
	{
		int made = 0, wrong = 0, notSame = 0, worst = 0;
		uint32_t const sizes[][2] = { { 1, 1 }, { 7, 5 }, { 8, 8 }, { 16, 16 }, { 17, 9 }, { 33, 17 }, { 64, 48 } };
		struct Sampling { int across, down; };
		Sampling const samplings[] = { { 1, 1 }, { 2, 1 }, { 1, 2 }, { 2, 2 }, { 4, 1 } };
		uint32_t seed = 5000;

		for (auto const &size : sizes)
		{
			for (int comps : { 1, 3 })
			{
				for (Sampling const &sm : samplings)
				{
					if (comps == 1 && (sm.across != 1 || sm.down != 1))
					{
						continue;
					}

					for (int tables = 0; tables < 3; tables++)
					{
						fixtures::JpegOptions base;

						base.components = comps;
						base.lumaAcross = sm.across;
						base.lumaDown = sm.down;
						base.quality = (tables == 0) ? 30 : (tables == 1) ? 75 : 95;
						base.tables = tables;
						base.seed = seed++;

						fixtures::Picture const baseline = fixtures::MakeJpeg(size[0], size[1], base);
						ImagePixels baselinePx;
						std::string baselineWhy;

						if (ImageDecode_Jpeg(baseline.bytes.data(), baseline.bytes.size(), kSide, kPixels, &baselinePx, &baselineWhy) != ImageDecodeResult::Done)
						{
							wrong++;
							printf("  the baseline picture is not decoded: %s\n", baselineWhy.c_str());
							continue;
						}

						for (uint32_t restart : { 0u, 3u })
						{
							for (int script = 1; script <= 4; script++)
							{
								fixtures::JpegOptions o = base;

								o.restart = restart;
								o.progressive = script;

								fixtures::Picture const picture = fixtures::MakeJpeg(size[0], size[1], o);
								ImagePixels px;
								std::string why;
								ImageDecodeResult const result = ImageDecode_Jpeg(picture.bytes.data(), picture.bytes.size(), kSide, kPixels, &px, &why);

								made++;

								if (result != ImageDecodeResult::Done || px.width != size[0] || px.height != size[1] || px.bgra.size() != picture.bgra.size())
								{
									wrong++;
									printf("  not decoded: progressive %d JPEG %ux%u comps %d sampling %dx%d tables %d restart %u: %s\n", script, size[0], size[1], comps, sm.across, sm.down, tables, restart, why.c_str());
									continue;
								}

								int most = 0;

								for (size_t k = 0; k < px.bgra.size(); k++)
								{
									int const d = abs((int)px.bgra[k] - (int)picture.bgra[k]);

									most = d > most ? d : most;
								}

								worst = most > worst ? most : worst;

								if (most > fixtures::kJpegAllowed)
								{
									wrong++;
									printf("  differs by %d: progressive %d JPEG %ux%u comps %d sampling %dx%d tables %d restart %u\n", most, script, size[0], size[1], comps, sm.across, sm.down, tables, restart);
								}

								if (px.bgra != baselinePx.bgra)
								{
									notSame++;
									printf("  not the baseline's bytes: progressive %d JPEG %ux%u comps %d sampling %dx%d tables %d restart %u\n", script, size[0], size[1], comps, sm.across, sm.down, tables, restart);
								}
							}
						}
					}
				}
			}
		}

		printf("    JPEG progressive: %d pictures, the largest difference from the double-number picture: %d level(s)\n", made, worst);
		Check(wrong == 0 && made > 400, "(16) JPEG progressive: every script, sampling, table kind and restart interval, " + std::to_string(made) + " pictures, " + std::to_string(wrong) + " not decoded within " + std::to_string(fixtures::kJpegAllowed) + " levels");
		Check(notSame == 0, "(16) every progressive picture is byte for byte the decode of the baseline file of the same coefficients (" + std::to_string(notSame) + " are not)");
	}

	// ---- (17) JPEG, progressive: every scan header lied about, the order of the scans broken, and what the scan script must hold. Each ends Done within the limits or refused in words with nothing given back;
	// a script with a scan dropped or sent twice is never taken
	{
		int tried = 0, odd = 0, brokenTaken = 0, brokenTried = 0;

		auto const judge = [&](std::vector<uint8_t> const &b)
		{
			ImagePixels px;
			std::string why;
			ImageDecodeResult const result = ImageDecode_Jpeg(b.data(), b.size(), kSide, kPixels, &px, &why);

			tried++;

			if (result == ImageDecodeResult::Done)
			{
				odd += (px.bgra.size() != (size_t)px.width * px.height * 4 || px.width == 0 || px.height == 0 || px.width > kSide || px.height > kSide) ? 1 : 0;
				return true;
			}

			odd += (!px.bgra.empty() || px.width != 0 || why.empty()) ? 1 : 0;
			return false;
		};

		for (int script = 1; script <= 4; script++)
		{
			for (int layout = 0; layout < 2; layout++)
			{
				fixtures::JpegOptions o;

				o.components = layout == 0 ? 1 : 3;
				o.lumaAcross = o.lumaDown = layout == 0 ? 1 : 2;
				o.restart = script == 2 ? 2 : 0;
				o.progressive = script;
				o.seed = 7000 + (uint32_t)(script * 10 + layout);

				std::vector<uint8_t> const good = fixtures::MakeJpeg(16, 16, o).bytes;
				std::vector<size_t> sos;   // where each scan's marker is

				for (size_t k = 0; k + 1 < good.size(); k++)
				{
					if (good[k] == 0xFF && good[k + 1] == 0xDA)
					{
						sos.push_back(k);
					}
				}

				std::vector<size_t> bounds = sos;

				bounds.push_back(good.size() - 2);   // the end marker

				// (a) every byte of every scan header (the marker's own length, the components and tables, and the four numbers) set to a handful of numbers
				for (size_t n = 0; n < sos.size(); n++)
				{
					size_t const headerEnd = sos[n] + 2 + (((size_t)good[sos[n] + 2] << 8) | good[sos[n] + 3]);

					for (size_t at = sos[n] + 2; at < headerEnd; at++)
					{
						for (int value : { 0, 1, 2, 3, 4, 5, 6, 7, 14, 15, 16, 17, 31, 32, 62, 63, 64, 65, 100, 127, 128, 200, 254, 255 })
						{
							std::vector<uint8_t> b = good;

							b[at] = (uint8_t)value;
							judge(b);
						}
					}

					// (b) the band and the bits of this scan: every Ss, Se and Ah/Al of a coarse grid
					for (int ss : { 0, 1, 2, 5, 6, 62, 63, 64, 65 })
					{
						for (int se : { 0, 1, 2, 5, 62, 63, 64, 65 })
						{
							for (int ah = 0; ah <= 14; ah += 1)
							{
								for (int al : { 0, 1, 2, 3, 13, 14, 15 })
								{
									std::vector<uint8_t> b = good;

									b[headerEnd - 3] = (uint8_t)ss;
									b[headerEnd - 2] = (uint8_t)se;
									b[headerEnd - 1] = (uint8_t)(ah << 4 | al);
									judge(b);
								}
							}
						}
					}
				}

				// (c) the script broken: each scan dropped, each scan sent twice, each pair of neighbours swapped; the first two must never be taken
				for (size_t n = 0; n < sos.size(); n++)
				{
					std::vector<uint8_t> dropped(good.begin(), good.begin() + (ptrdiff_t)sos[n]);

					dropped.insert(dropped.end(), good.begin() + (ptrdiff_t)bounds[n + 1], good.end());
					brokenTried++;
					brokenTaken += judge(dropped) ? 1 : 0;

					std::vector<uint8_t> twice(good.begin(), good.begin() + (ptrdiff_t)bounds[n + 1]);

					twice.insert(twice.end(), good.begin() + (ptrdiff_t)sos[n], good.end());
					brokenTried++;
					brokenTaken += judge(twice) ? 1 : 0;

					if (n + 1 < sos.size())
					{
						std::vector<uint8_t> swapped(good.begin(), good.begin() + (ptrdiff_t)sos[n]);

						swapped.insert(swapped.end(), good.begin() + (ptrdiff_t)sos[n + 1], good.begin() + (ptrdiff_t)bounds[n + 2]);
						swapped.insert(swapped.end(), good.begin() + (ptrdiff_t)sos[n], good.begin() + (ptrdiff_t)bounds[n + 1]);
						swapped.insert(swapped.end(), good.begin() + (ptrdiff_t)bounds[n + 2], good.end());
						judge(swapped);   // the order of two scans may or may not matter: only the usual rule (a picture or words)
					}
				}
			}
		}

		Check(odd == 0, "(17) " + std::to_string(tried) + " progressive JPEGs with a scan header lied about, or the scan script broken: each Done within the limits or refused in words with nothing given back (" + std::to_string(odd) + " did not)");
		Check(brokenTried > 20 && brokenTaken == 0, "(17) a progressive script with a scan dropped, or one scan sent twice, is never taken (" + std::to_string(brokenTaken) + " of " + std::to_string(brokenTried) + " were)");
	}

	// ---- (18) JPEG, progressive: the work a small file can ask for is held. Each scan visits every block of its component, so thousands of one-place scans were seconds of work (measured on the PC this was written on,
	// before the cap: 2,688 scans of a 4096 x 4096 picture, a file of 1.7 MB, 9.2 s). The scans are held to kMostScans (64; the biggest real progressive pictures have 14); an end-of-band run is held to its scan and
	// to its restart interval.
	{
		ImagePixels px;
		std::string why;

		fixtures::WorstProgressiveOptions worst;
		std::vector<uint8_t> const bomb = fixtures::WorstProgressiveJpeg(4096, 4096, worst);   // 3 components, 14 scans a place: 2,688 scans
		auto const started = std::chrono::steady_clock::now();
		ImageDecodeResult const refused = ImageDecode_Jpeg(bomb.data(), bomb.size(), kSide, kPixels, &px, &why);
		double const seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - started).count();

		printf("    the worst small progressive file (4096 x 4096, %zu bytes, 2,688 scans): %s in %.2f s\n", bomb.size(), why.c_str(), seconds);
		Check(refused == ImageDecodeResult::BadPicture && px.bgra.empty() && why.find("more than 64 scans") != std::string::npos, "(18) 2,688 scans over a 4096 x 4096 picture: refused in words, nothing given back (" + why + ")");
		Check(seconds < 5.0, "(18) and refused in under 5 seconds (it is " + std::to_string(seconds) + "; uncapped it was 9.2)");

		fixtures::WorstProgressiveOptions atCap;

		atCap.components = 1;
		atCap.scansPerPlace = 1;   // 1 DC scan and 63 first scans of one place each: 64 scans
		std::vector<uint8_t> const sixtyFour = fixtures::WorstProgressiveJpeg(64, 64, atCap);

		Check(ImageDecode_Jpeg(sixtyFour.data(), sixtyFour.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::Done && px.width == 64 && px.height == 64, "(18) a picture of exactly 64 scans still decodes (" + why + ")");

		atCap.scansPerPlace = 2;   // 128 scans
		std::vector<uint8_t> const oneTwentyEight = fixtures::WorstProgressiveJpeg(64, 64, atCap);

		Check(ImageDecode_Jpeg(oneTwentyEight.data(), oneTwentyEight.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::BadPicture && why.find("more than 64 scans") != std::string::npos, "(18) 128 scans: refused in words (" + why + ")");

		fixtures::WorstProgressiveOptions run;

		run.components = 1;
		run.scansPerPlace = 1;
		run.runExtra = 1;
		std::vector<uint8_t> const longRun = fixtures::WorstProgressiveJpeg(16, 16, run);

		Check(ImageDecode_Jpeg(longRun.data(), longRun.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::BadPicture && why.find("past the last block of its scan") != std::string::npos && px.bgra.empty(),
			"(18) an end-of-band run one block past the last: refused in words (" + why + ")");

		run.runExtra = 0;
		run.restart = 2;
		std::vector<uint8_t> const restarted = fixtures::WorstProgressiveJpeg(16, 16, run);

		Check(ImageDecode_Jpeg(restarted.data(), restarted.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::Done, "(18) the same picture with restart intervals, every run inside its interval: decodes (" + why + ")");

		run.runExtra = 1;
		std::vector<uint8_t> const acrossRestart = fixtures::WorstProgressiveJpeg(16, 16, run);

		Check(ImageDecode_Jpeg(acrossRestart.data(), acrossRestart.size(), kSide, kPixels, &px, &why) == ImageDecodeResult::BadPicture && why.find("restart interval") != std::string::npos,
			"(18) an end-of-band run that goes over a restart marker: refused in words (" + why + ")");
	}

	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
