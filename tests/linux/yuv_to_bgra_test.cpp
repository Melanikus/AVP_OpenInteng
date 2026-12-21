// yuv_to_bgra_test.cpp: the test of YuvToBgra (openinteng/platform/linux/stand-ins/yuv_to_bgra.h), the sums that turn a decoded film picture's Y, U and V into B, G, R, A.
// Added 2026-12-21 for the AVP port. It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it.
//
// WHAT IT CHECKS:
// 1. EVERY Y, U AND V (256 x 256 x 256), in both matrices (BT.601, BT.709) and both ranges (video, full): each of B, G, R is within 1 of the standard's own sum done in
//    double precision and rounded, and A is 255. The largest difference seen is printed.
// 2. Known colours: video-range black and white, full-range black and white, grey.
// 3. The colour planes' layouts: 4:2:0 on an odd size (each pixel takes the colour of its 2 x 2 block, the last half block too), 4:2:2, rows with padding after them
//    (the padding holds a colour that would show if it were read), and a grey picture with no colour planes.
// 4. HOSTILE PLANES, each refused in words with nothing read (each call is made before its words are read): a stride shorter than the row, a plane one byte short of its last row (and the same plane with that byte
//    there, taken: the positive control), a colour plane missing, no size, a size whose B, G, R, A would not fit in memory's numbers, an unknown colour shape.
// 5. Which matrix a picture is made in: the one it says, else 720 rows or more is BT.709.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "../../openinteng/platform/linux/stand-ins/yuv_to_bgra.h"

static int checksRun = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

// the standard's sum in double precision, rounded and held to 0..255: channel 0 blue, 1 green, 2 red
static int Reference(int channel, int y, int u, int v, bool hd, bool fullRange)
{
	double const kr = hd ? 0.2126 : 0.299;
	double const kb = hd ? 0.0722 : 0.114;
	double const kg = 1.0 - kr - kb;
	double const luma = fullRange ? y : (y - 16) * 255.0 / 219.0;
	double const cb = fullRange ? u - 128.0 : (u - 128) * 255.0 / 224.0;
	double const cr = fullRange ? v - 128.0 : (v - 128) * 255.0 / 224.0;
	double value = 0;

	if (channel == 0)
	{
		value = luma + 2.0 * (1.0 - kb) * cb;
	}
	else if (channel == 1)
	{
		value = luma - (2.0 * kb * (1.0 - kb) / kg) * cb - (2.0 * kr * (1.0 - kr) / kg) * cr;
	}
	else
	{
		value = luma + 2.0 * (1.0 - kr) * cr;
	}

	long const rounded = lround(value);

	return rounded < 0 ? 0 : (rounded > 255 ? 255 : (int)rounded);
}

// a picture over the given planes (4:4:4 unless shifts are given), each plane's bytes exactly its rows
static host::YuvPicture Picture(uint32_t width, uint32_t height, std::vector<uint8_t> const &yPlane, std::vector<uint8_t> const &uPlane, std::vector<uint8_t> const &vPlane,
	size_t yStride, size_t cStride, uint32_t shiftX, uint32_t shiftY, bool fullRange, host::YuvMatrix matrix)
{
	host::YuvPicture picture;

	picture.width = width;
	picture.height = height;
	picture.chromaShiftX = shiftX;
	picture.chromaShiftY = shiftY;
	picture.fullRange = fullRange;
	picture.matrix = matrix;
	picture.planes[0] = yPlane.data();
	picture.planes[1] = uPlane.empty() ? nullptr : uPlane.data();
	picture.planes[2] = vPlane.empty() ? nullptr : vPlane.data();
	picture.strides[0] = yStride;
	picture.strides[1] = cStride;
	picture.strides[2] = cStride;
	picture.planeBytes[0] = yPlane.size();
	picture.planeBytes[1] = uPlane.size();
	picture.planeBytes[2] = vPlane.size();
	return picture;
}

static void EverySum(bool hd, bool fullRange)
{
	// one 256 x 256 picture for each U: Y is the column, V the row
	std::vector<uint8_t> yPlane(256 * 256), uPlane(256 * 256), vPlane(256 * 256), bgra;
	int largest = 0, alphaWrong = 0, refused = 0;

	for (int row = 0; row < 256; row++)
	{
		for (int column = 0; column < 256; column++)
		{
			yPlane[row * 256 + column] = (uint8_t)column;
			vPlane[row * 256 + column] = (uint8_t)row;
		}
	}

	for (int u = 0; u < 256; u++)
	{
		memset(uPlane.data(), u, uPlane.size());

		std::string why;
		host::YuvPicture const picture = Picture(256, 256, yPlane, uPlane, vPlane, 256, 256, 0, 0, fullRange, hd ? host::YuvMatrix::Bt709 : host::YuvMatrix::Bt601);

		if (!host::YuvToBgra(picture, &bgra, &why))
		{
			refused++;
			continue;
		}

		for (int v = 0; v < 256; v++)
		{
			for (int y = 0; y < 256; y++)
			{
				uint8_t const *const pixel = &bgra[((size_t)v * 256 + (size_t)y) * 4];

				for (int channel = 0; channel < 3; channel++)
				{
					int const difference = abs((int)pixel[channel] - Reference(channel, y, u, v, hd, fullRange));

					largest = difference > largest ? difference : largest;
				}

				alphaWrong += pixel[3] == 255 ? 0 : 1;
			}
		}
	}

	std::string const name = std::string(hd ? "BT.709" : "BT.601") + (fullRange ? ", full range" : ", video range");

	Check(refused == 0, name + ": all 256 pictures taken");
	Check(largest <= 1, name + ": every Y, U and V within 1 of the standard's sum (the largest difference: " + std::to_string(largest) + ")");
	Check(alphaWrong == 0, name + ": A is 255 everywhere");
}

static bool Pixel(std::vector<uint8_t> const &bgra, uint32_t width, uint32_t x, uint32_t y, int b, int g, int r)
{
	uint8_t const *const pixel = &bgra[((size_t)y * width + x) * 4];

	return pixel[0] == b && pixel[1] == g && pixel[2] == r && pixel[3] == 255;
}

int main()
{
	puts("yuv_to_bgra_test: a film picture's Y, U and V to B, G, R, A, our own sums against the standards'");

	// ---- 1. every value
	EverySum(false, false);
	EverySum(false, true);
	EverySum(true, false);
	EverySum(true, true);

	// ---- 2. known colours
	{
		std::vector<uint8_t> bgra;
		std::string why;
		std::vector<uint8_t> const yPlane = { 16, 235, 0, 255, 126 }, grey = { 128, 128, 128, 128, 128 };
		bool const video = host::YuvToBgra(Picture(5, 1, yPlane, grey, grey, 5, 5, 0, 0, false, host::YuvMatrix::Bt601), &bgra, &why);

		Check(video && Pixel(bgra, 5, 0, 0, 0, 0, 0) && Pixel(bgra, 5, 1, 0, 255, 255, 255), "video range: Y 16 is black, Y 235 is white");
		Check(video && Pixel(bgra, 5, 2, 0, 0, 0, 0) && Pixel(bgra, 5, 3, 0, 255, 255, 255), "video range: below 16 stays black, above 235 stays white");
		Check(video && Pixel(bgra, 5, 4, 0, 128, 128, 128), "video range: Y 126 is the grey 128");

		bool const full = host::YuvToBgra(Picture(5, 1, yPlane, grey, grey, 5, 5, 0, 0, true, host::YuvMatrix::Bt709), &bgra, &why);

		Check(full && Pixel(bgra, 5, 2, 0, 0, 0, 0) && Pixel(bgra, 5, 3, 0, 255, 255, 255) && Pixel(bgra, 5, 4, 0, 126, 126, 126), "full range: 0 is black, 255 white, 126 the grey 126");
	}

	// ---- 3. the colour planes' layouts
	{
		// 4:2:0 on 5 x 3: the colour planes are 3 x 2; every pixel takes its 2 x 2 block's colour, the last column and row their half block's. Full range, Y 128: blue is
		// 128 + 1.772 (U - 128) in BT.601, so each block's U says which block was read
		uint32_t const width = 5, height = 3;
		std::vector<uint8_t> const yPlane(width * height, 128), vPlane(3 * 2, 128);
		std::vector<uint8_t> const uPlane = { 100, 110, 120, 130, 140, 150 };
		std::vector<uint8_t> bgra;
		std::string why;
		bool const taken = host::YuvToBgra(Picture(width, height, yPlane, uPlane, vPlane, width, 3, 1, 1, true, host::YuvMatrix::Bt601), &bgra, &why);
		int wrongBlock = 0;

		for (uint32_t y = 0; taken && y < height; y++)
		{
			for (uint32_t x = 0; x < width; x++)
			{
				int const u = uPlane[(y >> 1) * 3 + (x >> 1)];

				wrongBlock += abs((int)bgra[((size_t)y * width + x) * 4] - Reference(0, 128, u, 128, false, true)) <= 1 ? 0 : 1;   // blocks 10 apart in U are 17 apart in blue
			}
		}

		Check(taken && wrongBlock == 0, "4:2:0 on an odd size (5 x 3): every pixel takes its own 2 x 2 block's colour, the last half blocks too (" + std::to_string(wrongBlock) + " wrong)");

		// 4:2:2 on 3 x 2: the colour planes are 2 x 2, one colour a row of two pixels
		std::vector<uint8_t> const y422(3 * 2, 128), v422(2 * 2, 128), u422 = { 100, 200, 60, 160 };

		bool const taken422 = host::YuvToBgra(Picture(3, 2, y422, u422, v422, 3, 2, 1, 0, true, host::YuvMatrix::Bt601), &bgra, &why);
		auto const blueNear = [&bgra](size_t pixel, int u) { return abs((int)bgra[pixel * 4] - Reference(0, 128, u, 128, false, true)) <= 1; };

		Check(taken422 && blueNear(0, 100) && blueNear(1, 100) && blueNear(2, 200) && blueNear(3, 60) && blueNear(5, 160),
			"4:2:2 (3 x 2): each row has its own colours, one for two pixels, the last pixel its half pair's");

		// rows with padding: 4 x 2 at a stride of 8, the padding 0 (black, and a strong colour) that would show if it were read
		std::vector<uint8_t> padY(8 * 2, 0), padU(8 * 2, 0), padV(8 * 2, 0);

		for (int row = 0; row < 2; row++)
		{
			for (int column = 0; column < 4; column++)
			{
				padY[row * 8 + column] = 200;
				padU[row * 8 + column] = 128;
				padV[row * 8 + column] = 128;
			}
		}

		bool const padded = host::YuvToBgra(Picture(4, 2, padY, padU, padV, 8, 8, 0, 0, true, host::YuvMatrix::Bt601), &bgra, &why);
		int notGrey = 0;

		for (size_t at = 0; padded && at < bgra.size(); at += 4)
		{
			notGrey += bgra[at] == 200 && bgra[at + 1] == 200 && bgra[at + 2] == 200 ? 0 : 1;
		}

		Check(padded && notGrey == 0, "rows with padding after them: only the picture's own bytes are read (" + std::to_string(notGrey) + " pixels took the padding)");

		// grey: no colour planes at all
		std::vector<uint8_t> const greyBytes = { 16, 235 };
		host::YuvPicture grey = Picture(2, 1, greyBytes, {}, {}, 2, 0, 1, 1, false, host::YuvMatrix::Bt601);

		grey.gray = true;
		Check(host::YuvToBgra(grey, &bgra, &why) && Pixel(bgra, 2, 0, 0, 0, 0, 0) && Pixel(bgra, 2, 1, 0, 255, 255, 255), "a grey picture: Y only, no colour planes needed");
	}

	// ---- 4. hostile planes: refused in words, nothing read
	{
		std::vector<uint8_t> yPlane(4 * 4, 100), cPlane(2 * 2, 128), bgra(7, 9);
		std::string why;
		host::YuvPicture good = Picture(4, 4, yPlane, cPlane, cPlane, 4, 2, 1, 1, false, host::YuvMatrix::Bt601);

		Check(host::YuvToBgra(good, &bgra, &why) && bgra.size() == 4 * 4 * 4, "the unbroken picture is taken (the positive control)");

		host::YuvPicture shortStride = good;

		shortStride.strides[0] = 3;
		why.clear();

		bool const shortStrideRefused = !host::YuvToBgra(shortStride, &bgra, &why);   // called first: C++ leaves the order of a call's arguments open, so the words could be read before it

		Check(shortStrideRefused && bgra.empty() && why.find("rows are not the size it says") != std::string::npos,
			"a stride shorter than the row: refused, \"" + why + "\"");

		// the Y plane one byte short of its last row; then the same plane with that byte there
		std::vector<uint8_t> const cut(yPlane.begin(), yPlane.end() - 1);
		host::YuvPicture shortPlane = Picture(4, 4, cut, cPlane, cPlane, 4, 2, 1, 1, false, host::YuvMatrix::Bt601);

		why.clear();

		bool const shortPlaneRefused = !host::YuvToBgra(shortPlane, &bgra, &why);   // called first: C++ leaves the order of a call's arguments open, so the words could be read before it

		Check(shortPlaneRefused && bgra.empty() && !why.empty(), "a plane one byte short of its last row: refused, \"" + why + "\"");

		std::vector<uint8_t> const colourCut(cPlane.begin(), cPlane.end() - 1);
		host::YuvPicture shortColour = Picture(4, 4, yPlane, cPlane, colourCut, 4, 2, 1, 1, false, host::YuvMatrix::Bt601);

		why.clear();

		bool const shortColourRefused = !host::YuvToBgra(shortColour, &bgra, &why);   // called first: C++ leaves the order of a call's arguments open, so the words could be read before it

		Check(shortColourRefused && bgra.empty() && !why.empty(), "a colour plane one byte short: refused, \"" + why + "\"");

		// a last row that ends exactly at the plane's end, past a padded stride: taken (the check counts the last row's own width, not a whole stride)
		std::vector<uint8_t> exact(6 * 3 + 4, 100);
		host::YuvPicture exactEnd = Picture(4, 4, exact, cPlane, cPlane, 6, 2, 1, 1, false, host::YuvMatrix::Bt601);

		Check(host::YuvToBgra(exactEnd, &bgra, &why), "a padded plane whose last row ends at its very last byte: taken");

		host::YuvPicture noColour = good;

		noColour.planes[2] = nullptr;
		why.clear();

		bool const noColourRefused = !host::YuvToBgra(noColour, &bgra, &why);   // called first: C++ leaves the order of a call's arguments open, so the words could be read before it

		Check(noColourRefused && bgra.empty() && !why.empty(), "a colour plane missing: refused, \"" + why + "\"");

		host::YuvPicture noSize = good;

		noSize.width = 0;
		why.clear();

		bool const noSizeRefused = !host::YuvToBgra(noSize, &bgra, &why);   // called first: C++ leaves the order of a call's arguments open, so the words could be read before it

		Check(noSizeRefused && bgra.empty() && !why.empty(), "no size: refused, \"" + why + "\"");

		host::YuvPicture tooBig = good;

		tooBig.width = 0xffffffffu;
		tooBig.height = 0xffffffffu;
		why.clear();

		bool const tooBigRefused = !host::YuvToBgra(tooBig, &bgra, &why);   // called first: C++ leaves the order of a call's arguments open, so the words could be read before it

		Check(tooBigRefused && bgra.empty() && !why.empty(), "a size whose B, G, R, A no memory could hold: refused before anything is made, \"" + why + "\"");

		host::YuvPicture oddShape = good;

		oddShape.chromaShiftX = 2;
		why.clear();

		bool const oddShapeRefused = !host::YuvToBgra(oddShape, &bgra, &why);   // called first: C++ leaves the order of a call's arguments open, so the words could be read before it

		Check(oddShapeRefused && bgra.empty() && !why.empty(), "a colour shape this editor does not know (a quarter width): refused, \"" + why + "\"");
	}

	// ---- 5. the matrix
	Check(host::YuvMatrix_For(true, false, 480) == host::YuvMatrix::Bt709 && host::YuvMatrix_For(false, true, 1080) == host::YuvMatrix::Bt601,
		"a picture that says its matrix is made in that one, whatever its size");
	Check(host::YuvMatrix_For(false, false, 720) == host::YuvMatrix::Bt709 && host::YuvMatrix_For(false, false, 719) == host::YuvMatrix::Bt601,
		"one that says none: 720 rows or more is BT.709, fewer BT.601");

	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
