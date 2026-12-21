// image_decode.h: OUR OWN PNG AND BMP DECODERS, for the pictures a map maker brings in as textures (image_import.h). Written 2026-12-20 for the Open Inteng Linux release; no call of any
// operating system in them, so the same code decodes on Windows and on Linux, and a test can lay it beside Windows' own decoder (WIC) and compare every pixel.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE BYTES ARE HOSTILE INPUT (Tao 3). The caller (image_import) has already judged the file: a plain file, at most kImageImportMostBytes, its first bytes the kind its name says, a PNG ending with its
// IEND part. What is done here, in this order, and never otherwise:
//   1. THE HEADER FIRST: the picture's sides are read from the header and held to 1 .. mostSide each and mostPixels in all BEFORE any other byte is read for its pixels, and before any memory for
//      pixels is asked for. A header that says 4096 x 4096 over a few bytes of data asks for nothing until the data proves to be there.
//   2. EVERY LENGTH IS CHECKED against the bytes there are before it is used: a PNG chunk's length against what is left of the file, a BMP's offset and the size of its rows against the file, a run of
//      a BMP's RLE against the row. Nothing is read past the end, and no number read from the file is added or multiplied without a check (checked_size.h's rule, here in the wider type).
//   3. WHAT INFLATES IS BOUNDED BY WHAT THE HEADER SAYS: a PNG's data is inflated into exactly the number of bytes its sides, colour type and depth call for, and one byte more, or less, is refused; a
//      "bomb" (a few bytes that inflate to gigabytes) is stopped at that number.
//   4. NOTHING IS GIVEN BACK ON A REFUSAL: *out is left empty and *why says, in words for the status line, what was wrong.
// What it makes: 32-bit BGRA, the top row first, as image_import.h's ImagePixels says, alpha as the file has it (straight, not multiplied). No colour management, gamma or profile is applied (as the
// Windows decoder does none for this use).
// WHAT IT TAKES: PNG: every colour type (grey, grey and alpha, colour, colour and alpha, palette) at every depth the format has (1, 2, 4, 8, 16), with a palette's see-through (tRNS) and a grey or
// colour's one see-through colour, interlaced (Adam7) or not, one picture only (an animated PNG is refused). BMP: 1, 4, 8, 16, 24 and 32 bits, with a palette, with bit masks (16 and 32 bits),
// run-length coded (RLE4, RLE8), bottom-up or top-down, the old OS/2 header and the Windows ones of 40, 52, 56, 108 and 124 bytes; a BMP that holds a JPEG or a PNG inside is refused.
// JPEG (image_decode_jpeg.cpp): baseline and extended sequential (SOF0, SOF1) and progressive (SOF2), 8 bits, Huffman, grey or three components (YCbCr, or RGB when an Adobe part says so), any sampling the format allows,
// restart intervals, one scan or one a component. REFUSED IN WORDS: CMYK and YCCK, 12 bits, arithmetic-coded, lossless, hierarchical. Its pixels are those of Windows' own decoder, every channel of every
// pixel (5,512 pictures compared, 5,302 of them real files of one machine and 173 progressive: tests/host_image_decode_jpeg_wic_test.cpp); the memory it asks for is at most 7 bytes a pixel besides the file (the planes, then the pixels).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>

#include "image_import.h"

namespace host
{
	// THE MEMORY CAP, measured by tests/host_image_decode_test.cpp section 10 (every new and delete of the program counted while the worst pictures of each kind decode): besides the file's own bytes,
	// a decode holds at most the file's size again (a PNG's compressed data, while it inflates) plus kImageDecodeMostBytesPerPixel bytes for each pixel of the picture: the rows inflated (8 bytes a pixel
	// at most: 16-bit colour and alpha) and the pixels made (4), the compressed data given back before the pixels are made. A BMP holds the pixels only (4). The caller holds the file to at most
	// kImageImportMostBytes and the picture to kImageImportMostPixels, so the biggest decode is 16 MiB + 12 x 16 Mi = about 210 MB.
	uint32_t const kImageDecodeMostBytesPerPixel = 12;

	enum class ImageDecodeResult
	{
		Done,
		BadPicture,    // the bytes are not a picture of that kind, are cut short, or lie about themselves
		TooLarge,      // a side of 0 or over mostSide, or more than mostPixels in all (read from the header, before any pixel)
		NotTaken,      // a picture of a kind this decoder does not take (an animated PNG, a BMP that holds a JPEG ...)
		NoMemory,      // there was not the memory for the picture, the work is undone
	};

	// The picture's sides as its header says them, with nothing decoded. False with *why when the header is not a picture's.
	bool ImageDecode_PngSides(uint8_t const *bytes, size_t size, uint32_t *width, uint32_t *height, std::string *why);
	bool ImageDecode_BmpSides(uint8_t const *bytes, size_t size, uint32_t *width, uint32_t *height, std::string *why);
	bool ImageDecode_JpegSides(uint8_t const *bytes, size_t size, uint32_t *width, uint32_t *height, std::string *why);   // image_decode_jpeg.cpp

	// The picture decoded, all of it, as 32-bit BGRA. mostSide and mostPixels hold as above.
	ImageDecodeResult ImageDecode_Png(uint8_t const *bytes, size_t size, uint32_t mostSide, uint64_t mostPixels, ImagePixels *out, std::string *why);
	ImageDecodeResult ImageDecode_Bmp(uint8_t const *bytes, size_t size, uint32_t mostSide, uint64_t mostPixels, ImagePixels *out, std::string *why);
	ImageDecodeResult ImageDecode_Jpeg(uint8_t const *bytes, size_t size, uint32_t mostSide, uint64_t mostPixels, ImagePixels *out, std::string *why);   // image_decode_jpeg.cpp: sequential and progressive

	// A picture of more than mostPixels made smaller in proportion (each new pixel the average of the old ones it covers, every old pixel counted once), to
	// (width x scale) by (height x scale) with scale = sqrt(mostPixels / (width x height)), each side at least 1; fileWidth and fileHeight stay as they were. A picture within mostPixels (or
	// mostPixels 0) is left as it is. False with the picture left as it was only when the memory is not there.
	bool ImageDecode_ScaleDown(ImagePixels *pixels, uint64_t mostPixels);
}
