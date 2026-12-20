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
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "image_decode.h"
#include "image_fixtures.h"

using namespace host;

static int checksRun = 0, checksFailed = 0;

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

	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
