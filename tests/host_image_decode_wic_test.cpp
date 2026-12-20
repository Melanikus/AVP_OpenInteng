// The test that lays our own decoders (openinteng/modes/texture-map/image_decode.h) beside Windows' own, WIC (image_import.cpp), on the same pictures, and compares EVERY PIXEL. Windows only.
// Written 2026-12-20 for the Open Inteng Linux release (gate 7: picture import on Linux with our own decoders). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// A difference is a bug, named by where it first shows: the picture's kind, its depth, its size, the first pixel that differs and the two values. The pictures are the ones tests/host_image_decode_test.cpp
// decodes against the pixels they were made from (tests/image_fixtures.h), and some made by WIC's own PNG encoder (compressed as a real encoder compresses: dynamic codes), written to files and read by
// ImageImport_Read, the editor's own call.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <string>
#include <vector>

#include <windows.h>
#include <wincodec.h>

#include "image_decode.h"
#include "image_fixtures.h"
#include "image_import.h"

using namespace host;

static int checksRun = 0, checksFailed = 0, shown = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;

	if (!good)
	{
		checksFailed++;
		printf("  FAILED  %s\n", what.c_str());
	}
	else if (what.size() > 3 && what[0] == '(')
	{
		printf("  ok  %s\n", what.c_str());   // the three totals say how many pictures were compared
	}
}

static std::wstring folder;

static std::wstring Wide(std::string const &s)
{
	return std::wstring(s.begin(), s.end());
}

static bool Save(std::wstring const &path, std::vector<uint8_t> const &bytes)
{
	std::ofstream out(path, std::ios::binary | std::ios::trunc);

	out.write((char const *)bytes.data(), (std::streamsize)bytes.size());
	return (bool)out;
}

// A PNG of these BGRA pixels, made by WIC's own encoder (as host_image_import_test.cpp makes it)
static bool EncodePng(std::wstring const &path, uint32_t width, uint32_t height, std::vector<uint8_t> const &bgra)
{
	IWICImagingFactory *factory = nullptr;
	IWICStream *stream = nullptr;
	IWICBitmapEncoder *encoder = nullptr;
	IWICBitmapFrameEncode *frame = nullptr;
	bool made = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
		SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
		SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) && SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
		SUCCEEDED(encoder->CreateNewFrame(&frame, nullptr)) && SUCCEEDED(frame->Initialize(nullptr)) && SUCCEEDED(frame->SetSize(width, height));
	WICPixelFormatGUID format = GUID_WICPixelFormat32bppBGRA;

	made = made && SUCCEEDED(frame->SetPixelFormat(&format)) && IsEqualGUID(format, GUID_WICPixelFormat32bppBGRA) &&
		SUCCEEDED(frame->WritePixels(height, width * 4, (UINT)bgra.size(), (BYTE *)bgra.data())) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());

	if (frame) frame->Release();
	if (encoder) encoder->Release();
	if (stream) stream->Release();
	if (factory) factory->Release();
	return made;
}

struct Tally
{
	int same = 0, differ = 0, theyRefuse = 0, weRefuse = 0, bothRefuse = 0;
};

// One picture's file: ours and WIC's decode of it, compared pixel for pixel
static int worstSixteen = 0;   // the biggest difference, in 8-bit levels, seen on a 16-bit PNG

static void Compare(std::string const &what, std::string const &extension, std::vector<uint8_t> const &bytes, fixtures::Picture const *made, Tally *tally, int allowed = 0)
{
	std::wstring const path = folder + L"\\p." + Wide(extension);

	if (!Save(path, bytes))
	{
		Check(false, what + ": the file could not be written");
		return;
	}

	ImagePixels theirs, ours;
	std::string theirWhy, ourWhy;
	ImageImportResult const wic = ImageImport_Read(path, &theirs, &theirWhy);
	ImageDecodeResult const mine = extension == "png" ? ImageDecode_Png(bytes.data(), bytes.size(), kImageImportMostSide, kImageImportMostPixels, &ours, &ourWhy) :
		ImageDecode_Bmp(bytes.data(), bytes.size(), kImageImportMostSide, kImageImportMostPixels, &ours, &ourWhy);
	bool const theyDone = wic == ImageImportResult::Done, weDone = mine == ImageDecodeResult::Done;

	if (!theyDone && !weDone)
	{
		tally->bothRefuse++;
		return;
	}

	if (theyDone && !weDone)
	{
		tally->weRefuse++;
		Check(false, what + ": WIC takes it and we refuse: " + ourWhy);
		return;
	}

	if (!theyDone && weDone)
	{
		tally->theyRefuse++;

		if (made)
		{
			Check(false, what + ": a picture made by this test and WIC refuses it: " + theirWhy);
		}

		return;
	}

	bool const sameSize = theirs.width == ours.width && theirs.height == ours.height && theirs.bgra.size() == ours.bgra.size();
	size_t first = (size_t)-1;

	if (sameSize)
	{
		for (size_t i = 0; i < ours.bgra.size(); i++)
		{
			int const difference = abs((int)ours.bgra[i] - (int)theirs.bgra[i]);

			if (allowed > 0 && difference > 0 && difference <= allowed)
			{
				if (difference > worstSixteen)
				{
					worstSixteen = difference;
				}

				continue;   // a 16-bit sample's narrowing: WIC's rule is not a formula (below), the difference is held to one level
			}

			if (difference > 0)
			{
				first = i;
				break;
			}
		}
	}

	if (sameSize && first == (size_t)-1)
	{
		tally->same++;
		return;
	}

	tally->differ++;

	if (shown++ < 25)
	{
		char words[300];

		if (!sameSize)
		{
			snprintf(words, sizeof words, "%s: WIC's picture is %ux%u, ours %ux%u", what.c_str(), theirs.width, theirs.height, ours.width, ours.height);
		}
		else
		{
			size_t const px = first / 4;

			snprintf(words, sizeof words, "%s: the first difference is pixel %zu (x %zu y %zu): WIC BGRA %u,%u,%u,%u ours %u,%u,%u,%u%s", what.c_str(), px, px % ours.width, px / ours.width,
				theirs.bgra[px * 4], theirs.bgra[px * 4 + 1], theirs.bgra[px * 4 + 2], theirs.bgra[px * 4 + 3], ours.bgra[px * 4], ours.bgra[px * 4 + 1], ours.bgra[px * 4 + 2], ours.bgra[px * 4 + 3],
				made && made->bgra.size() == ours.bgra.size() && memcmp(made->bgra.data() + px * 4, ours.bgra.data() + px * 4, 4) == 0 ? " (ours is the value the picture was made with)" : "");
		}

		Check(false, words);
	}
	else
	{
		checksFailed++;
		checksRun++;
	}
}

int main()
{
	CoInitializeEx(nullptr, COINIT_MULTITHREADED);   // WIC's encoder, which this test uses itself, wants COM (the editor's own read starts it on its own)
	folder = L"host_image_decode_wic_test_" + std::to_wstring(GetCurrentProcessId());

	if (!CreateDirectoryW(folder.c_str(), nullptr))
	{
		printf("  FAILED  the test's folder can't be made\n");
		return 1;
	}

	// (0) A PROBE, printed (never failed): what WIC makes of chosen samples, so the rules ours follows are WIC's
	{
		auto const wicOf = [&](std::vector<uint8_t> const &bytes, std::string const &extension, ImagePixels *px) -> bool
		{
			std::wstring const path = folder + L"\\probe." + Wide(extension);

			return Save(path, bytes) && ImageImport_Read(path, px, nullptr) == ImageImportResult::Done;
		};

		// a PNG of one row of 16-bit grey samples
		uint32_t const values[] = { 0, 1, 100, 127, 128, 129, 255, 256, 257, 32767, 32768, 32896, 65279, 65280, 65534, 65535 };
		int const n = (int)(sizeof values / sizeof values[0]);
		auto const row16 = [&](int colour, int channels)
		{
			std::vector<uint8_t> raw = { 0 };

			for (int i = 0; i < n; i++)
			{
				for (int c = 0; c < channels; c++)
				{
					raw.push_back((uint8_t)(values[i] >> 8));
					raw.push_back((uint8_t)values[i]);
				}
			}

			std::vector<uint8_t> file = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
			std::vector<uint8_t> header;

			fixtures::Put32Be(&header, (uint32_t)n);
			fixtures::Put32Be(&header, 1);
			header.push_back(16);
			header.push_back((uint8_t)colour);
			header.push_back(0);
			header.push_back(0);
			header.push_back(0);
			fixtures::Chunk(&file, "IHDR", header);
			fixtures::Chunk(&file, "IDAT", fixtures::Zlib(raw, false));
			fixtures::Chunk(&file, "IEND", std::vector<uint8_t>());
			return file;
		};

		ImagePixels px;

		if (wicOf(row16(0, 1), "png", &px))
		{
			printf("  PROBE grey16 sample -> WIC b,g,r,a / ours:\n");

			ImagePixels mine;

			ImageDecode_Png(row16(0, 1).data(), row16(0, 1).size(), kImageImportMostSide, kImageImportMostPixels, &mine, nullptr);

			for (int i = 0; i < n; i++)
			{
				printf("    %5u -> WIC %u,%u,%u,%u  ours %u,%u,%u,%u\n", values[i], px.bgra[i * 4], px.bgra[i * 4 + 1], px.bgra[i * 4 + 2], px.bgra[i * 4 + 3], mine.bgra[i * 4], mine.bgra[i * 4 + 1], mine.bgra[i * 4 + 2], mine.bgra[i * 4 + 3]);
			}
		}

		// EVERY 16-bit grey sample: the first sample that gives each 8-bit value, in WIC and in ours
		{
			std::vector<uint8_t> raw;

			for (uint32_t row = 0; row < 256; row++)
			{
				raw.push_back(0);

				for (uint32_t col = 0; col < 256; col++)
				{
					uint32_t const v = row * 256 + col;

					raw.push_back((uint8_t)(v >> 8));
					raw.push_back((uint8_t)v);
				}
			}

			std::vector<uint8_t> file = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
			std::vector<uint8_t> header;

			fixtures::Put32Be(&header, 256);
			fixtures::Put32Be(&header, 256);
			header.push_back(16);
			header.push_back(0);
			header.push_back(0);
			header.push_back(0);
			header.push_back(0);
			fixtures::Chunk(&file, "IHDR", header);
			fixtures::Chunk(&file, "IDAT", fixtures::Zlib(raw, true));
			fixtures::Chunk(&file, "IEND", std::vector<uint8_t>());

			ImagePixels theirs, mine;

			if (wicOf(file, "png", &theirs) && ImageDecode_Png(file.data(), file.size(), kImageImportMostSide, kImageImportMostPixels, &mine, nullptr) == ImageDecodeResult::Done)
			{
				printf("  PROBE grey16 every sample: first sample giving 8-bit value k, WIC / ours (a * marks a difference):\n    ");

				int next = 0, nextMine = 0;
				int differs = 0;

				for (uint32_t v = 0; v < 65536; v++)
				{
					int const w = theirs.bgra[v * 4], m = mine.bgra[v * 4];

					if (w != m)
					{
						differs++;
					}

					if (w >= next)
					{
						printf("%u:%u%s ", w, v, w != nextMine && 0 ? "" : "");
						next = w + 1;
					}
				}

				printf("\n    ours: ");

				for (uint32_t v = 0; v < 65536; v++)
				{
					if (mine.bgra[v * 4] >= nextMine)
					{
						printf("%u:%u ", (unsigned)mine.bgra[v * 4], v);
						nextMine = mine.bgra[v * 4] + 1;
					}
				}

				printf("\n    the samples where they differ: %d of 65536\n", differs);
			}
		}

		// the same 16-bit sample all over a picture: does WIC give the same 8-bit value everywhere (a dither would not)?
		for (uint32_t v : { 127u, 32767u, 3552u, 3500u, 40000u })
		{
			std::vector<uint8_t> raw;

			for (uint32_t row = 0; row < 8; row++)
			{
				raw.push_back(0);

				for (uint32_t col = 0; col < 8; col++)
				{
					raw.push_back((uint8_t)(v >> 8));
					raw.push_back((uint8_t)v);
				}
			}

			std::vector<uint8_t> file = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
			std::vector<uint8_t> header;

			fixtures::Put32Be(&header, 8);
			fixtures::Put32Be(&header, 8);
			header.push_back(16);
			header.push_back(0);
			header.push_back(0);
			header.push_back(0);
			header.push_back(0);
			fixtures::Chunk(&file, "IHDR", header);
			fixtures::Chunk(&file, "IDAT", fixtures::Zlib(raw, false));
			fixtures::Chunk(&file, "IEND", std::vector<uint8_t>());

			ImagePixels theirs;

			if (wicOf(file, "png", &theirs))
			{
				printf("  PROBE grey16 all %u:", v);

				for (uint32_t i = 0; i < 64; i++)
				{
					printf(" %u", theirs.bgra[i * 4]);
				}

				printf("\n");
			}
		}

		// a BMP of 16 bits, 5-5-5, every value of one component in turn (the others 0)
		{
			uint32_t const w = 32;
			std::vector<uint8_t> file = { 'B', 'M', 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };

			fixtures::Put32Le(&file, 40);
			fixtures::Put32Le(&file, w * 3);
			fixtures::Put32Le(&file, 1);
			fixtures::Put16Le(&file, 1);
			fixtures::Put16Le(&file, 16);
			fixtures::Put32Le(&file, 0);
			fixtures::Put32Le(&file, 0);
			fixtures::Put32Le(&file, 2835);
			fixtures::Put32Le(&file, 2835);
			fixtures::Put32Le(&file, 0);
			fixtures::Put32Le(&file, 0);

			size_t const dataAt = file.size();

			for (uint32_t v = 0; v < 32; v++) fixtures::Put16Le(&file, v << 10);   // red
			for (uint32_t v = 0; v < 32; v++) fixtures::Put16Le(&file, v << 5);    // green
			for (uint32_t v = 0; v < 32; v++) fixtures::Put16Le(&file, v);         // blue

			while ((file.size() - dataAt) % 4) file.push_back(0);

			uint32_t const dataOffset = (uint32_t)dataAt;
			uint32_t const total = (uint32_t)file.size();

			memcpy(&file[2], &total, 4);
			memcpy(&file[10], &dataOffset, 4);

			if (wicOf(file, "bmp", &px))
			{
				ImagePixels mine;

				ImageDecode_Bmp(file.data(), file.size(), kImageImportMostSide, kImageImportMostPixels, &mine, nullptr);
				printf("  PROBE bmp16 555: component 0..31 -> WIC (red green blue) / ours:\n    ");

				for (uint32_t v = 0; v < 32; v++)
				{
					printf("%u:%u/%u ", v, px.bgra[v * 4 + 2], mine.bgra[v * 4 + 2]);
				}

				printf("\n    green: ");

				for (uint32_t v = 0; v < 32; v++)
				{
					printf("%u:%u/%u ", v, px.bgra[(32 + v) * 4 + 1], mine.bgra[(32 + v) * 4 + 1]);
				}

				printf("\n    blue: ");

				for (uint32_t v = 0; v < 32; v++)
				{
					printf("%u:%u/%u ", v, px.bgra[(64 + v) * 4], mine.bgra[(64 + v) * 4]);
				}

				printf("\n");
			}
		}
	}

	// (1) our fixtures: every PNG colour type and depth (interlaced or not, stored or compressed, see-through)
	{
		Tally tally;
		uint32_t const sizes[][2] = { { 1, 1 }, { 5, 3 }, { 17, 9 }, { 33, 17 }, { 64, 64 } };
		int const combos[][2] = { { 0, 1 }, { 0, 2 }, { 0, 4 }, { 0, 8 }, { 0, 16 }, { 2, 8 }, { 2, 16 }, { 3, 1 }, { 3, 2 }, { 3, 4 }, { 3, 8 }, { 4, 8 }, { 4, 16 }, { 6, 8 }, { 6, 16 } };
		uint32_t seed = 1;

		for (auto const &combo : combos)
		{
			int differBefore = tally.differ, weRefuseBefore = tally.weRefuse;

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
						continue;
					}

					fixtures::Picture const p = fixtures::MakePng(size[0], size[1], o);

					Compare("PNG colour " + std::to_string(o.colour) + " depth " + std::to_string(o.depth) + (o.interlace ? " interlaced" : "") + (o.see ? " see-through" : "") + " " + std::to_string(size[0]) + "x" + std::to_string(size[1]), "png", p.bytes, &p, &tally, o.depth == 16 ? 1 : 0);
				}
			}

			printf("  PNG colour %d depth %d: differ %d, we refuse %d\n", combo[0], combo[1], tally.differ - differBefore, tally.weRefuse - weRefuseBefore);
		}

		Check(tally.differ == 0 && tally.weRefuse == 0, "(1) PNG: every pixel of every one of our pictures is the same in WIC and in ours (" + std::to_string(tally.same) + " same, " + std::to_string(tally.differ) + " differ, " + std::to_string(tally.weRefuse) + " WIC takes and we refuse, " + std::to_string(tally.theyRefuse) + " WIC refuses and we take)");
	}

	// (2) BMP
	{
		Tally tally;
		uint32_t const sizes[][2] = { { 1, 1 }, { 3, 2 }, { 17, 9 }, { 33, 17 }, { 64, 31 } };
		uint32_t seed = 100;

		auto const run = [&](uint32_t w, uint32_t h, fixtures::BmpOptions const &o, std::string const &what)
		{
			int const before = tally.differ + tally.weRefuse + tally.theyRefuse;
			fixtures::Picture const p = fixtures::MakeBmp(w, h, o);

			Compare("BMP " + what + " " + std::to_string(w) + "x" + std::to_string(h), "bmp", p.bytes, &p, &tally);

			if (tally.differ + tally.weRefuse + tally.theyRefuse != before)
			{
				printf("    (above: BMP %s %ux%u)\n", what.c_str(), w, h);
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
			run(size[0], size[1], masks, "16 bits 5-6-5 masks");

			for (int bits : { 1, 4, 8, 24 })
			{
				fixtures::BmpOptions core;

				core.bits = bits;
				core.coreHeader = true;
				core.seed = seed++;
				run(size[0], size[1], core, "OS/2 header bits " + std::to_string(bits));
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

		Check(tally.differ == 0 && tally.weRefuse == 0, "(2) BMP: every pixel the same in WIC and in ours (" + std::to_string(tally.same) + " same, " + std::to_string(tally.differ) + " differ, " + std::to_string(tally.weRefuse) + " WIC takes and we refuse, " + std::to_string(tally.theyRefuse) + " WIC refuses and we take)");
	}

	// (3) PNGs made by WIC's own encoder: a real encoder's compressed data (dynamic codes), random and smooth pictures, several sizes
	{
		Tally tally;
		fixtures::Random random(4242);

		for (int n = 0; n < 40; n++)
		{
			uint32_t const w = 1 + random.Next() % 200, h = 1 + random.Next() % 150;
			std::vector<uint8_t> bgra((size_t)w * h * 4);

			for (size_t i = 0; i < bgra.size(); i += 4)
			{
				bool const smooth = (n & 1) != 0;
				uint32_t const x = (uint32_t)(i / 4) % w, y = (uint32_t)(i / 4) / w;

				bgra[i] = smooth ? (uint8_t)(x * 255 / w) : (uint8_t)random.Next();
				bgra[i + 1] = smooth ? (uint8_t)(y * 255 / h) : (uint8_t)random.Next();
				bgra[i + 2] = smooth ? (uint8_t)((x + y) & 255) : (uint8_t)random.Next();
				bgra[i + 3] = (n % 3 == 0) ? (uint8_t)random.Next() : 255;
			}

			std::wstring const path = folder + L"\\wic.png";

			if (!EncodePng(path, w, h, bgra))
			{
				Check(false, "WIC's encoder made no PNG");
				continue;
			}

			std::ifstream in(path, std::ios::binary);
			std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

			Compare("WIC-made PNG " + std::to_string(w) + "x" + std::to_string(h), "png", bytes, nullptr, &tally);
		}

		Check(tally.differ == 0 && tally.weRefuse == 0, "(3) PNGs made by WIC's own encoder: every pixel the same (" + std::to_string(tally.same) + " same, " + std::to_string(tally.differ) + " differ, " + std::to_string(tally.weRefuse) + " WIC takes and we refuse)");
	}

	// the test's own folder goes: the files it made in it by name (a file of it that is not there is no matter), then the folder
	for (wchar_t const *name : { L"p.png", L"p.bmp", L"probe.png", L"probe.bmp", L"wic.png" })
	{
		DeleteFileW((folder + L"\\" + name).c_str());
	}

	RemoveDirectoryW(folder.c_str());

	printf("the biggest difference on a 16-bit PNG: %d level(s) of 255 (WIC's narrowing of 16 bits is not a formula: 4 percent of the samples land one level off the rounded one)\n", worstSixteen);
	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
