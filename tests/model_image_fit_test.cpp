// The test for a picture made a square texture's size (openinteng/engine/model/image_fit.h: the RIM import's step 3). Written 2026-11-23 by Melanikus (Vasquez) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//   (1) Fit, 300 x 200 of one colour into 128: the picture 128 x 85 in the middle (rows 21 to 105), that colour exactly; the bars black and opaque, or
//       see-through when asked
//   (2) Crop, the same picture: the whole square that colour
//   (3) Stretch, 64 x 32 red on the left and blue on the right, into 128: the left columns red, the right ones blue, only the middle ones mixed
//   (4) shrinking averages: a 256 x 256 board of single black and white pixels into 128 is grey 128 everywhere (each new pixel the mean of four)
//   (5) a see-through pixel's colour never bleeds: red at alpha 0 beside green at 255, shrunk, gives green only (half alpha at the edge)
//   (6) the same picture twice gives the same bytes; 256 and 512 are taken
//   (7) refused, nothing given back: a side of 100, a picture of 0 x 0, a side over 4096, no picture
// ImageFit_Rect, a texture of any shape (2026-11-27, Texture Map's Replace texture at an entry's own size):
//   (8) Fit, the height ruling (300 x 200 into 128 x 64: columns 16 to 111) and the width ruling (400 x 100 into 128 x 64: rows 16 to 47)
//   (9) Crop keeps the middle: red, green and blue stripes, 200 x 200 into 128 x 64, are all green
//   (10) Stretch into 128 x 121, the one stock texture that isn't square; a square through ImageFit_Rect is ImageFit_Square's bytes
//   (11) refused, nothing given back: a texture 0 wide or over 4096 tall, a picture 0 wide, no picture, no room
// RED FIRST: on a stand-in that refuses every picture, (1) to (6) fail; before ImageFit_Rect, (8) to (11) don't build.

#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "image_fit.h"

using namespace model;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static std::vector<uint8_t> Solid(uint32_t w, uint32_t h, uint8_t b, uint8_t g, uint8_t r, uint8_t a)
{
	std::vector<uint8_t> px;

	for (uint32_t i = 0; i < w * h; i++)
	{
		px.push_back(b);
		px.push_back(g);
		px.push_back(r);
		px.push_back(a);
	}

	return px;
}

static bool PixelIs(std::vector<uint8_t> const &px, uint32_t side, uint32_t x, uint32_t y, uint8_t b, uint8_t g, uint8_t r, uint8_t a)
{
	size_t const at = ((size_t)y * side + x) * 4;

	return px.size() >= at + 4 && px[at] == b && px[at + 1] == g && px[at + 2] == r && px[at + 3] == a;
}

// every pixel of the square's rows [y0, y1) and columns [x0, x1) is that one
static bool AreaIs(std::vector<uint8_t> const &px, uint32_t side, uint32_t x0, uint32_t x1, uint32_t y0, uint32_t y1, uint8_t b, uint8_t g, uint8_t r, uint8_t a)
{
	for (uint32_t y = y0; y < y1; y++)
	{
		for (uint32_t x = x0; x < x1; x++)
		{
			if (!PixelIs(px, side, x, y, b, g, r, a))
			{
				return false;
			}
		}
	}

	return true;
}

int main()
{
	std::vector<uint8_t> out;
	std::string why;

	// ---- (1) Fit: 300 x 200 of one colour (blue 10, green 200, red 30) into 128: 128 x 85 in the middle, rows 21..105
	std::vector<uint8_t> const wide = Solid(300, 200, 10, 200, 30, 255);
	bool const fitted = ImageFit_Square(wide.data(), 300, 200, 128, ImageFitMode::Fit, false, &out, &why);

	Check(fitted && out.size() == 128 * 128 * 4, "(1) Fit makes a 128 x 128 texture: " + why);
	Check(AreaIs(out, 128, 0, 128, 21, 106, 10, 200, 30, 255), "(1) rows 21 to 105 are the picture's colour, exactly");
	Check(AreaIs(out, 128, 0, 128, 0, 21, 0, 0, 0, 255) && AreaIs(out, 128, 0, 128, 106, 128, 0, 0, 0, 255), "(1) the bars above and below are black and opaque");

	bool const fittedClear = ImageFit_Square(wide.data(), 300, 200, 128, ImageFitMode::Fit, true, &out, &why);

	Check(fittedClear && AreaIs(out, 128, 0, 128, 0, 21, 0, 0, 0, 0) && AreaIs(out, 128, 0, 128, 21, 106, 10, 200, 30, 255),
		"(1) asked for see-through bars: the bars alpha 0, the picture as before");

	// ---- (2) Crop: the whole square the colour
	bool const cropped = ImageFit_Square(wide.data(), 300, 200, 128, ImageFitMode::Crop, false, &out, &why);

	Check(cropped && AreaIs(out, 128, 0, 128, 0, 128, 10, 200, 30, 255), "(2) Crop fills the whole square with the picture's colour: " + why);

	// ---- (3) Stretch: red left half, blue right half, 64 x 32 into 128 x 128
	std::vector<uint8_t> halves;

	for (uint32_t y = 0; y < 32; y++)
	{
		for (uint32_t x = 0; x < 64; x++)
		{
			std::vector<uint8_t> const p = x < 32 ? std::vector<uint8_t>{ 0, 0, 255, 255 } : std::vector<uint8_t>{ 255, 0, 0, 255 };

			halves.insert(halves.end(), p.begin(), p.end());
		}
	}

	bool const stretched = ImageFit_Square(halves.data(), 64, 32, 128, ImageFitMode::Stretch, false, &out, &why);

	Check(stretched && AreaIs(out, 128, 0, 62, 0, 128, 0, 0, 255, 255) && AreaIs(out, 128, 66, 128, 0, 128, 255, 0, 0, 255),
		"(3) Stretch: columns 0 to 61 red, 66 to 127 blue, over every row (only the middle ones mixed): " + why);

	// ---- (4) shrinking averages: a board of single black and white pixels, 256 into 128, is grey 128 (the mean of 0, 0, 255, 255 is 127.5, rounded up)
	std::vector<uint8_t> board;

	for (uint32_t y = 0; y < 256; y++)
	{
		for (uint32_t x = 0; x < 256; x++)
		{
			uint8_t const v = ((x + y) & 1) ? 255 : 0;

			board.insert(board.end(), { v, v, v, 255 });
		}
	}

	bool const shrunk = ImageFit_Square(board.data(), 256, 256, 128, ImageFitMode::Stretch, false, &out, &why);

	Check(shrunk && AreaIs(out, 128, 0, 128, 0, 128, 128, 128, 128, 255), "(4) a 1-pixel board shrunk 2:1 is grey 128 everywhere: " + why);

	// ---- (5) a see-through pixel's colour never bleeds: columns 0..127 red at alpha 0, 128..255 green opaque, 256 x 256 into 128
	std::vector<uint8_t> edge;

	for (uint32_t y = 0; y < 256; y++)
	{
		for (uint32_t x = 0; x < 256; x++)
		{
			if (x < 128) edge.insert(edge.end(), { 0, 0, 255, 0 }); else edge.insert(edge.end(), { 0, 255, 0, 255 });
		}
	}

	bool const edged = ImageFit_Square(edge.data(), 256, 256, 128, ImageFitMode::Stretch, false, &out, &why);
	bool noRed = edged;

	for (size_t i = 0; noRed && i < out.size(); i += 4)
	{
		noRed = out[i + 2] == 0 && (out[i + 3] == 0 || out[i + 1] == 255);
	}

	Check(noRed && AreaIs(out, 128, 64, 128, 0, 128, 0, 255, 0, 255) && AreaIs(out, 128, 0, 64, 0, 128, 0, 0, 0, 0),
		"(5) no red anywhere: the see-through half stays clear, the opaque half pure green: " + why);

	// ---- (6) the same bytes twice; the other sides
	std::vector<uint8_t> first, second;
	bool const once = ImageFit_Square(wide.data(), 300, 200, 256, ImageFitMode::Fit, false, &first, &why);
	bool const twice = ImageFit_Square(wide.data(), 300, 200, 256, ImageFitMode::Fit, false, &second, &why);
	bool const big = ImageFit_Square(wide.data(), 300, 200, 512, ImageFitMode::Crop, false, &out, &why);

	Check(once && twice && first == second && first.size() == 256 * 256 * 4, "(6) the same picture twice gives the same bytes (256)");
	Check(big && out.size() == 512 * 512 * 4 && AreaIs(out, 512, 0, 512, 0, 512, 10, 200, 30, 255), "(6) 512 is taken: " + why);

	// ---- (7) refusals
	auto refused = [&](uint8_t const *px, uint32_t w, uint32_t h, uint32_t side, std::string const &what)
	{
		out.assign(3, 1);
		bool const made = ImageFit_Square(px, w, h, side, ImageFitMode::Fit, false, &out, &why);

		Check(!made && out.empty() && !why.empty(), "(7) " + what + " (" + why + ")");
	};

	refused(wide.data(), 300, 200, 100, "a side of 100");
	refused(wide.data(), 0, 0, 128, "a picture of 0 x 0");
	refused(wide.data(), 5000, 2, 128, "a side over 4096");
	refused(nullptr, 300, 200, 128, "no picture");

	// ---- (8) to (11): ImageFit_Rect, a texture of any shape (Replace texture, at an entry's own size). The row width below is the texture's width
	puts("Rectangles:");

	// (8) Fit, the height rules: 300 x 200 (1.5 : 1) into 128 x 64 (2 : 1): 96 x 64 in the middle, columns 16 to 111
	bool const fitTall = ImageFit_Rect(wide.data(), 300, 200, 128, 64, ImageFitMode::Fit, false, &out, &why);

	Check(fitTall && out.size() == 128 * 64 * 4 && AreaIs(out, 128, 16, 112, 0, 64, 10, 200, 30, 255) && AreaIs(out, 128, 0, 16, 0, 64, 0, 0, 0, 255) &&
		AreaIs(out, 128, 112, 128, 0, 64, 0, 0, 0, 255), "(8) Fit 300 x 200 into 128 x 64: columns 16 to 111 the picture, the bars either side black: " + why);

	// (8) Fit, the width rules: 400 x 100 (4 : 1) into 128 x 64: 128 x 32 in the middle, rows 16 to 47
	std::vector<uint8_t> const band = Solid(400, 100, 10, 200, 30, 255);
	bool const fitWide = ImageFit_Rect(band.data(), 400, 100, 128, 64, ImageFitMode::Fit, true, &out, &why);

	Check(fitWide && AreaIs(out, 128, 0, 128, 16, 48, 10, 200, 30, 255) && AreaIs(out, 128, 0, 128, 0, 16, 0, 0, 0, 0) && AreaIs(out, 128, 0, 128, 48, 64, 0, 0, 0, 0),
		"(8) Fit 400 x 100 into 128 x 64: rows 16 to 47 the picture, the see-through bars above and below: " + why);

	// (9) Crop keeps the middle: 200 x 200, rows 0..49 red, 50..149 green, 150..199 blue, into 128 x 64: only rows 50..149 are kept, so all green
	std::vector<uint8_t> stripes;

	for (uint32_t y = 0; y < 200; y++)
	{
		for (uint32_t x = 0; x < 200; x++)
		{
			std::vector<uint8_t> const p = y < 50 ? std::vector<uint8_t>{ 0, 0, 255, 255 } : (y < 150 ? std::vector<uint8_t>{ 0, 255, 0, 255 } : std::vector<uint8_t>{ 255, 0, 0, 255 });

			stripes.insert(stripes.end(), p.begin(), p.end());
		}
	}

	bool const cropWide = ImageFit_Rect(stripes.data(), 200, 200, 128, 64, ImageFitMode::Crop, false, &out, &why);

	Check(cropWide && out.size() == 128 * 64 * 4 && AreaIs(out, 128, 0, 128, 0, 64, 0, 255, 0, 255),
		"(9) Crop 200 x 200 into 128 x 64 keeps the middle 200 x 100: all green, no red or blue edge: " + why);

	// (10) Stretch into the one stock size that isn't square, 128 x 121 (ccamain survey 2026-11-27): every pixel the colour
	bool const odd = ImageFit_Rect(wide.data(), 300, 200, 128, 121, ImageFitMode::Stretch, false, &out, &why);

	Check(odd && out.size() == 128 * 121 * 4 && AreaIs(out, 128, 0, 128, 0, 121, 10, 200, 30, 255), "(10) Stretch into 128 x 121: every pixel the colour: " + why);

	// (10) a square through ImageFit_Rect is the square's own bytes
	std::vector<uint8_t> asSquare, asRect;

	Check(ImageFit_Square(wide.data(), 300, 200, 128, ImageFitMode::Fit, false, &asSquare, &why) &&
		ImageFit_Rect(wide.data(), 300, 200, 128, 128, ImageFitMode::Fit, false, &asRect, &why) && asSquare == asRect, "(10) ImageFit_Rect 128 x 128 gives ImageFit_Square's bytes");

	// (11) refused, nothing given back
	auto refusedRect = [&](uint8_t const *px, uint32_t w, uint32_t h, uint32_t outW, uint32_t outH, std::string const &what)
	{
		out.assign(3, 1);
		bool const made = ImageFit_Rect(px, w, h, outW, outH, ImageFitMode::Crop, false, &out, &why);

		Check(!made && out.empty() && !why.empty(), "(11) " + what + " (" + why + ")");
	};

	refusedRect(wide.data(), 300, 200, 0, 64, "a texture 0 wide");
	refusedRect(wide.data(), 300, 200, 128, 5000, "a texture over 4096 tall");
	refusedRect(wide.data(), 0, 200, 128, 64, "a picture 0 wide");
	refusedRect(nullptr, 300, 200, 128, 64, "no picture");

	why.clear();
	Check(!ImageFit_Rect(wide.data(), 300, 200, 128, 64, ImageFitMode::Fit, false, nullptr, &why) && !why.empty(), "(11) no room for the texture");

	printf("%d checks failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
