// The test that lays our own JPEG decoder (openinteng/modes/texture-map/image_decode_jpeg.cpp) beside Windows' own, WIC (image_import.cpp), on the same JPEGs, and compares EVERY PIXEL. Windows only.
// Written 2026-12-20 for the Open Inteng Linux release. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// THE RULE (the lead's, 2026-12-20, relayed): a baseline picture must be pixel for pixel the same as WIC's where the standard's integer inverse DCT allows it, and where WIC's own rounding differs, no more than 1
// of 255 on any channel of any pixel; and the test says which case each picture is. Here: IDENTICAL (every channel the same), WITHIN 1 (some channels one level off), OVER 1 (a failure, named by the first pixel).
// THE PICTURES: (1) the test's own baseline JPEGs (tests/image_fixtures_jpeg.h), every sampling and table kind; (2) JPEGs made by WIC's own encoder at every chroma subsampling and several qualities, of the same
// pixels; (3) when a file is named on the command line, every JPEG listed in it (one path a line): the real ones of this machine, which are read and never copied. Each picture is written to a file and read by
// ImageImport_Read, the editor's own call (WIC, from the file), and by ImageDecode_Jpeg from the same bytes.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <map>
#include <string>
#include <vector>

#include <windows.h>
#include <wincodec.h>
#include <propidl.h>

#include "image_decode.h"
#include "image_fixtures.h"
#include "image_fixtures_jpeg.h"
#include "image_import.h"

using namespace host;

static int checksRun = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static std::wstring folder;

static std::wstring Wide(std::string const &s) { return std::wstring(s.begin(), s.end()); }

static bool SaveFile(std::wstring const &path, std::vector<uint8_t> const &bytes)
{
	std::ofstream out(path, std::ios::binary | std::ios::trunc);

	out.write((char const *)bytes.data(), (std::streamsize)bytes.size());
	return (bool)out;
}

// A JPEG of these BGRA pixels made by WIC's own encoder: quality 0 to 1, subsampling 0 default, 1 4:2:0, 2 4:2:2, 3 4:4:4, 4 4:4:0
static bool EncodeJpeg(std::wstring const &path, uint32_t width, uint32_t height, std::vector<uint8_t> const &bgra, float quality, int subsampling)
{
	IWICImagingFactory *factory = nullptr;
	IWICStream *stream = nullptr;
	IWICBitmapEncoder *encoder = nullptr;
	IWICBitmapFrameEncode *frame = nullptr;
	IPropertyBag2 *bag = nullptr;
	std::vector<uint8_t> rows;

	for (size_t i = 0; i + 3 < bgra.size(); i += 4)
	{
		rows.push_back(bgra[i]);
		rows.push_back(bgra[i + 1]);
		rows.push_back(bgra[i + 2]);
	}

	bool made = SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&factory))) &&
		SUCCEEDED(factory->CreateStream(&stream)) && SUCCEEDED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) &&
		SUCCEEDED(factory->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &encoder)) && SUCCEEDED(encoder->Initialize(stream, WICBitmapEncoderNoCache)) &&
		SUCCEEDED(encoder->CreateNewFrame(&frame, &bag));

	if (made && bag)
	{
		PROPBAG2 names[2] = {};
		VARIANT values[2];

		names[0].pstrName = const_cast<LPOLESTR>(L"ImageQuality");
		names[1].pstrName = const_cast<LPOLESTR>(L"JpegYCrCbSubsampling");
		VariantInit(&values[0]);
		VariantInit(&values[1]);
		values[0].vt = VT_R4;
		values[0].fltVal = quality;
		values[1].vt = VT_UI1;
		values[1].bVal = (BYTE)subsampling;
		bag->Write(subsampling ? 2 : 1, names, values);   // a property the encoder does not take is not a failure of the picture
	}

	WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;

	made = made && SUCCEEDED(frame->Initialize(bag)) && SUCCEEDED(frame->SetSize(width, height)) && SUCCEEDED(frame->SetPixelFormat(&format)) && IsEqualGUID(format, GUID_WICPixelFormat24bppBGR) &&
		SUCCEEDED(frame->WritePixels(height, width * 3, (UINT)rows.size(), rows.data())) && SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());

	if (bag) bag->Release();
	if (frame) frame->Release();
	if (encoder) encoder->Release();
	if (stream) stream->Release();
	if (factory) factory->Release();
	return made;
}

// the category of a JPEG by its own frame header: "grey", "444", "420", "422", "440", or another sampling as "<comps> <h>x<v>"
static std::string KindOf(std::vector<uint8_t> const &b)
{
	for (size_t i = 2; i + 12 < b.size();)
	{
		if (b[i] != 0xFF)
		{
			return "unreadable";
		}

		uint8_t const m = b[i + 1];
		size_t const len = ((size_t)b[i + 2] << 8) | b[i + 3];

		if (m == 0xC0 || m == 0xC1 || m == 0xC2)
		{
			int const comps = b[i + 9];

			if (comps == 1)
			{
				return "grey";
			}

			int const h = b[i + 11] >> 4, v = b[i + 11] & 15;

			if (comps == 3 && h == 1 && v == 1) return "444";
			if (comps == 3 && h == 2 && v == 2) return "420";
			if (comps == 3 && h == 2 && v == 1) return "422";
			if (comps == 3 && h == 1 && v == 2) return "440";
			return std::to_string(comps) + " comps " + std::to_string(h) + "x" + std::to_string(v);
		}

		if (m == 0xDA)
		{
			break;
		}

		i += 2 + len;
	}

	return "no frame";
}

struct Row
{
	int pictures = 0, identical = 0, within1 = 0, over1 = 0, weRefuse = 0, theyRefuse = 0;
	int worst = 0;
	long long channelsDiffer = 0, channelsTotal = 0;
};

static std::map<std::string, Row> rows;
static int shownFirst = 0;

static void Compare(std::string const &what, std::vector<uint8_t> const &bytes)
{
	std::wstring const path = folder + L"\\p.jpg";
	Row &row = rows[KindOf(bytes)];

	if (!SaveFile(path, bytes))
	{
		Check(false, what + ": the file could not be written");
		return;
	}

	ImagePixels theirs, ours;
	std::string theirWhy, ourWhy;
	ImageImportResult const wic = ImageImport_Read(path, &theirs, &theirWhy);
	ImageDecodeResult const mine = ImageDecode_Jpeg(bytes.data(), bytes.size(), kImageImportMostSide, kImageImportMostPixels, &ours, &ourWhy);

	row.pictures++;

	if (wic != ImageImportResult::Done)
	{
		row.theyRefuse++;
		return;   // WIC will not take it: nothing to lay beside
	}

	if (mine != ImageDecodeResult::Done)
	{
		row.weRefuse++;

		if (shownFirst++ < 12)
		{
			Check(false, what + ": WIC takes it and we refuse: " + ourWhy);
		}

		return;
	}

	if (theirs.width != ours.width || theirs.height != ours.height || theirs.bgra.size() != ours.bgra.size())
	{
		row.over1++;
		Check(false, what + ": the sizes differ");
		return;
	}

	int worst = 0;
	long long differ = 0;
	size_t first = (size_t)-1;

	for (size_t i = 0; i < ours.bgra.size(); i++)
	{
		if ((i & 3) == 3)
		{
			continue;   // alpha: both 255
		}

		int const d = abs((int)ours.bgra[i] - (int)theirs.bgra[i]);

		if (d > 0)
		{
			differ++;
			first = first == (size_t)-1 ? i : first;
		}

		worst = d > worst ? d : worst;
	}

	row.channelsDiffer += differ;
	row.channelsTotal += (long long)ours.bgra.size() / 4 * 3;
	row.worst = worst > row.worst ? worst : row.worst;

	if (worst == 0)
	{
		row.identical++;
	}
	else if (worst == 1)
	{
		row.within1++;
	}
	else
	{
		row.over1++;

		if (shownFirst++ < 12)
		{
			size_t const px = first / 4;

			Check(false, what + ": " + std::to_string(worst) + " levels off; the first difference is pixel " + std::to_string(px) + " (x " + std::to_string(px % ours.width) + " y " + std::to_string(px / ours.width) + "), WIC BGR " +
				std::to_string(theirs.bgra[px * 4]) + "," + std::to_string(theirs.bgra[px * 4 + 1]) + "," + std::to_string(theirs.bgra[px * 4 + 2]) + " ours " + std::to_string(ours.bgra[px * 4]) + "," +
				std::to_string(ours.bgra[px * 4 + 1]) + "," + std::to_string(ours.bgra[px * 4 + 2]));
		}
	}
}

int main(int argc, char **argv)
{
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	folder = L"host_image_decode_jpeg_wic_test_" + std::to_wstring(GetCurrentProcessId());

	if (!CreateDirectoryW(folder.c_str(), nullptr))
	{
		printf("  FAILED  the test's folder can't be made\n");
		return 1;
	}

	// (1) our own baseline JPEGs
	int ownCount = 0;

	uint32_t const ownSizes[][2] = { { 16, 16 }, { 33, 17 }, { 64, 48 } };

	for (auto const &size : ownSizes)
	{
		for (int comps : { 1, 3 })
		{
			for (int across : { 1, 2 })
			{
				for (int down : { 1, 2 })
				{
					if (comps == 1 && (across != 1 || down != 1))
					{
						continue;
					}

					for (int quality : { 40, 90 })
					{
						fixtures::JpegOptions o;

						o.components = comps;
						o.lumaAcross = across;
						o.lumaDown = down;
						o.quality = quality;
						o.tables = quality == 40 ? 0 : 2;
						o.seed = 7000 + (uint32_t)ownCount;
						Compare("our own JPEG " + std::to_string(size[0]) + "x" + std::to_string(size[1]) + " comps " + std::to_string(comps) + " " + std::to_string(across) + "x" + std::to_string(down) + " q" + std::to_string(quality),
							fixtures::MakeJpeg(size[0], size[1], o).bytes);
						ownCount++;
					}
				}
			}
		}
	}

	// (2) JPEGs made by WIC's own encoder
	int wicCount = 0;

	uint32_t const wicSizes[][2] = { { 16, 16 }, { 33, 17 }, { 64, 48 }, { 100, 75 } };

	for (auto const &size : wicSizes)
	{
		fixtures::JpegOptions base;

		base.components = 3;
		base.lumaAcross = base.lumaDown = 1;
		base.quality = 100;
		fixtures::Picture const source = fixtures::MakeJpeg(size[0], size[1], base);

		for (int subsampling = 0; subsampling <= 4; subsampling++)
		{
			for (float quality : { 0.3f, 0.75f, 0.95f })
			{
				std::wstring const path = folder + L"\\wic-made.jpg";

				if (!EncodeJpeg(path, size[0], size[1], source.bgra, quality, subsampling))
				{
					continue;
				}

				std::ifstream in(path, std::ios::binary);
				std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

				Compare("WIC-made JPEG " + std::to_string(size[0]) + "x" + std::to_string(size[1]) + " subsampling " + std::to_string(subsampling) + " q" + std::to_string((int)(quality * 100)), bytes);
				wicCount++;
			}
		}
	}

	// (3) the files a list names, when one is given (the machine's real JPEGs, read only)
	int listed = 0;

	if (argc > 1)
	{
		std::ifstream list(argv[1]);
		std::string line;

		while (std::getline(list, line))
		{
			while (!line.empty() && (line.back() == '\r' || line.back() == '\n'))
			{
				line.pop_back();
			}

			if (line.empty() || line.size() > 400)
			{
				continue;
			}

			std::ifstream in(line, std::ios::binary);

			if (!in)
			{
				continue;
			}

			std::vector<uint8_t> bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());

			if (bytes.size() > 16 * 1024 * 1024 || bytes.size() < 4)
			{
				continue;
			}

			Compare("listed file " + line, bytes);
			listed++;
		}
	}

	printf("\n  kind      pictures  identical  within1  over1  we refuse  WIC refuses  worst  share of channel values that differ\n");

	int totalOver = 0, totalWeRefuse = 0;

	for (auto const &entry : rows)
	{
		Row const &r = entry.second;

		printf("  %-8s  %8d  %9d  %7d  %5d  %9d  %11d  %5d  %.4f%%\n", entry.first.c_str(), r.pictures, r.identical, r.within1, r.over1, r.weRefuse, r.theyRefuse, r.worst,
			r.channelsTotal ? 100.0 * (double)r.channelsDiffer / (double)r.channelsTotal : 0.0);
		totalOver += r.over1;
		totalWeRefuse += r.weRefuse;
	}

	Check(ownCount > 20 && wicCount > 30, "(1) the pictures were made: " + std::to_string(ownCount) + " of ours, " + std::to_string(wicCount) + " by WIC's encoder, " + std::to_string(listed) + " listed files");
	Check(totalOver == 0, "(2) no picture is more than 1 level a channel from WIC's (" + std::to_string(totalOver) + " are)");
	Check(totalWeRefuse == 0, "(3) WIC takes no picture that we refuse (" + std::to_string(totalWeRefuse) + " were)");

	// the test's own folder goes
	DeleteFileW((folder + L"\\p.jpg").c_str());
	DeleteFileW((folder + L"\\wic-made.jpg").c_str());
	RemoveDirectoryW(folder.c_str());
	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
