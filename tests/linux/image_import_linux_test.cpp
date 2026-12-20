// image_import_linux_test.cpp: the test of a user's picture read for a texture on LINUX (openinteng/platform/linux/stand-ins/image_import.cpp, with the editor's own PNG and BMP decoders,
// openinteng/modes/texture-map/image_decode.cpp). It is the Linux twin of tests/host_image_import_test.cpp (which makes its PNGs with Windows' own encoder, so it can't run here): the same cases,
// the same numbers, the pictures made by the test itself (tests/image_fixtures.h) with the pixels each must read back as worked out beside them.
// Written 2026-12-20 for the Open Inteng Linux release. A program of its own, no window; it works in a folder it makes in the folder it runs in, and takes it away at the end.
//   (1) a 32 x 16 PNG with see-through, half and whole alpha: read back exactly, every byte of BGRA
//   (2) a 20 x 10 24-bit BMP: read back, every pixel's alpha 255
//   (3) a 16 x 8 32-bit BMP: read back as the fixture says (a plain BMP's fourth byte is not alpha, as Windows reads it)
//   (3b) THE WORK BOUNDED: a 400 x 200 BMP asked for at most 100 x 100 pixels is decoded 141 x 70, its halves kept, its own size kept for the words; within the most, as it is
//   (4) refused, and nothing given back: a .gif's name; a .png whose bytes are a BMP's; an empty .png; a .bmp over 16 MiB; a PNG 5000 x 8 (a side over 4096); half a BMP; half a PNG;
//       a PNG with a byte after its end; a folder named like a picture; a file that isn't there; a symbolic link to a picture; a picture with a second name (hard link); a pipe
//   (5) the name's kind, whatever its capitals
//   (6) a JPEG: a baseline one read back within the double-number picture's levels; a cut one, one with a byte after its end, a PNG's bytes under a .jpg name, and a baseline file under a progressive frame header refused in words
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>
#include <sys/wait.h>

#include <string>
#include <vector>

#include "image_import.h"
#include "../image_fixtures.h"
#include "../image_fixtures_jpeg.h"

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

static bool Save(std::string const &path, std::vector<uint8_t> const &bytes)
{
	FILE *file = fopen(path.c_str(), "wb");

	if (!file)
	{
		return false;
	}

	bool const good = bytes.empty() || fwrite(bytes.data(), 1, bytes.size(), file) == bytes.size();

	return fclose(file) == 0 && good;
}

static std::wstring Wide(std::string const &name)
{
	return std::wstring(name.begin(), name.end());   // the test's own names are plain letters
}

// A 24-bit BMP byte by byte (the fixture's random pixels are no use for pictures that must be half red and half blue)
static std::vector<uint8_t> Bmp24(uint32_t width, uint32_t height, std::vector<uint8_t> const &bgra)
{
	uint32_t const rowBytes = (width * 3 + 3) & ~3u;
	std::vector<uint8_t> b = { 'B', 'M' };
	auto put32 = [&](uint32_t v) { for (int i = 0; i < 4; i++) b.push_back((uint8_t)(v >> (8 * i))); };
	auto put16 = [&](uint32_t v) { b.push_back((uint8_t)v); b.push_back((uint8_t)(v >> 8)); };

	put32(14 + 40 + rowBytes * height);
	put32(0);
	put32(14 + 40);
	put32(40);
	put32(width);
	put32(height);
	put16(1);
	put16(24);
	put32(0);
	put32(rowBytes * height);
	put32(2835);
	put32(2835);
	put32(0);
	put32(0);

	for (uint32_t y = height; y-- > 0;)
	{
		size_t const start = b.size();

		for (uint32_t x = 0; x < width; x++)
		{
			uint8_t const *const p = &bgra[((size_t)y * width + x) * 4];

			b.push_back(p[0]);
			b.push_back(p[1]);
			b.push_back(p[2]);
		}

		while (b.size() - start < rowBytes)
		{
			b.push_back(0);
		}
	}

	return b;
}

static void TakeAway(std::string const &folder)
{
	DIR *walk = opendir(folder.c_str());

	if (!walk)
	{
		return;
	}

	std::vector<std::string> names;

	while (struct dirent *entry = readdir(walk))
	{
		if (strcmp(entry->d_name, ".") != 0 && strcmp(entry->d_name, "..") != 0)
		{
			names.push_back(entry->d_name);
		}
	}

	closedir(walk);

	for (std::string const &name : names)
	{
		std::string const path = folder + "/" + name;
		struct stat seen = {};

		if (lstat(path.c_str(), &seen) == 0 && S_ISDIR(seen.st_mode))
		{
			rmdir(path.c_str());   // only empty folders of the test's own (the folder named like a picture)
		}
		else
		{
			unlink(path.c_str());
		}
	}

	rmdir(folder.c_str());
}

// ImageImport_Read of a pipe, in a program of its own with ten seconds: true when it came back (what it gave in *result)
static std::wstring pipePath;

static int ReadThePipe()
{
	ImagePixels got;
	std::string why;

	return ImageImport_Read(pipePath, &got, &why) == ImageImportResult::NotAFile ? 0 : 3;
}

int main()
{
	char folderMade[] = "image_import_linux_test.XXXXXX";

	if (!mkdtemp(folderMade))
	{
		printf("  FAILED  no folder to work in: %s\n", strerror(errno));
		printf("checks 1; failed 1\n");
		return 1;
	}

	std::string const folder = std::string(folderMade);
	ImagePixels got;
	std::string why;

	// ---- (1) a PNG with alpha, exactly
	fixtures::PngOptions pngOptions;
	fixtures::Picture const png = fixtures::MakePng(32, 16, pngOptions);   // colour and alpha, 8 bits, a different alpha in every pixel
	std::string const pngPath = folder + "/picture.png";
	bool const pngSaved = Save(pngPath, png.bytes);
	ImageImportResult const pngRead = ImageImport_Read(Wide(pngPath), &got, &why);

	Check(pngSaved && pngRead == ImageImportResult::Done && got.width == 32 && got.height == 16 && got.fileWidth == 32 && got.fileHeight == 16 && got.bgra == png.bgra,
		std::string("(1) a 32 x 16 PNG with see-through is read back exactly, every byte of BGRA: ") + ImageImport_Words(pngRead) + " " + why);

	// ---- (2) a 24-bit BMP
	fixtures::BmpOptions bmpOptions;
	fixtures::Picture const bmp = fixtures::MakeBmp(20, 10, bmpOptions);
	std::string const bmpPath = folder + "/picture.bmp";
	bool const bmpSaved = Save(bmpPath, bmp.bytes);
	ImageImportResult const bmpRead = ImageImport_Read(Wide(bmpPath), &got, &why);

	Check(bmpSaved && bmpRead == ImageImportResult::Done && got.width == 20 && got.height == 10 && got.bgra == bmp.bgra,
		std::string("(2) a 20 x 10 24-bit BMP is read back, every pixel: ") + ImageImport_Words(bmpRead) + " " + why);

	bool opaque = bmpRead == ImageImportResult::Done;

	for (size_t i = 3; opaque && i < got.bgra.size(); i += 4)
	{
		opaque = got.bgra[i] == 255;
	}

	Check(opaque, "(2) and every pixel's alpha is 255");

	// ---- (3) a 32-bit BMP: the fourth byte is not alpha
	fixtures::BmpOptions bmp32Options;
	bmp32Options.bits = 32;
	fixtures::Picture const bmp32 = fixtures::MakeBmp(16, 8, bmp32Options);
	std::string const bmp32Path = folder + "/thirty-two.bmp";
	bool const bmp32Saved = Save(bmp32Path, bmp32.bytes);
	ImageImportResult const bmp32Read = ImageImport_Read(Wide(bmp32Path), &got, &why);

	Check(bmp32Saved && bmp32Read == ImageImportResult::Done && got.bgra == bmp32.bgra,
		std::string("(3) a 16 x 8 32-bit BMP is read back as the fixture says: ") + ImageImport_Words(bmp32Read) + " " + why);

	// ---- (3b) THE WORK BOUNDED from the picture's own size
	{
		uint32_t const w = 400, h = 200;
		std::vector<uint8_t> halves((size_t)w * h * 4, 255);

		for (uint32_t y = 0; y < h; y++)
		{
			for (uint32_t x = 0; x < w; x++)
			{
				uint8_t *const p = &halves[((size_t)y * w + x) * 4];

				p[0] = x < w / 2 ? 0 : 255;    // blue on the right
				p[1] = 0;
				p[2] = x < w / 2 ? 255 : 0;    // red on the left
			}
		}

		std::string const bigPath = folder + "/big.bmp";
		bool const bigSaved = Save(bigPath, Bmp24(w, h, halves));
		ImageImportResult const scaled = ImageImport_Read(Wide(bigPath), &got, &why, 100 * 100);
		size_t const at = ((size_t)(got.height / 2) * got.width + 5) * 4, atRight = ((size_t)(got.height / 2) * got.width + got.width - 5) * 4;

		Check(bigSaved && scaled == ImageImportResult::Done && (uint64_t)got.width * got.height <= 100 * 100 && got.width == 141 && got.height == 70 &&
			got.bgra.size() == (size_t)got.width * got.height * 4 && got.fileWidth == 400 && got.fileHeight == 200,
			"(3b) 400 x 200 asked for at most 100 x 100 pixels: decoded " + std::to_string(got.width) + " x " + std::to_string(got.height) + " (the same proportion), its own size " +
			std::to_string(got.fileWidth) + " x " + std::to_string(got.fileHeight) + " kept: " + ImageImport_Words(scaled) + " " + why);
		Check(got.bgra.size() > atRight + 3 && got.bgra[at + 2] > 200 && got.bgra[at] < 50 && got.bgra[atRight] > 200 && got.bgra[atRight + 2] < 50,
			"(3b) and it is still red on the left and blue on the right");

		ImageImportResult const within = ImageImport_Read(Wide(bigPath), &got, &why, 400 * 200);
		Check(within == ImageImportResult::Done && got.width == 400 && got.height == 200 && got.bgra == halves, "(3b) a picture within the most is read as it is, every pixel");
	}

	// ---- (4) refusals, with nothing given back
	auto refused = [&](std::string const &path, ImageImportResult want, std::string const &what)
	{
		got.width = 7;
		got.bgra.assign(3, 1);
		ImageImportResult const result = ImageImport_Read(Wide(path), &got, &why);

		Check(result == want && got.width == 0 && got.bgra.empty() && !why.empty(), "(4) " + what + ": " + ImageImport_Words(result) + " (" + why + ")");
	};

	Save(folder + "/picture.gif", bmp.bytes);
	refused(folder + "/picture.gif", ImageImportResult::NotAPictureName, "a .gif's name");

	Save(folder + "/lying.png", bmp.bytes);
	refused(folder + "/lying.png", ImageImportResult::NotThatPicture, "a .png whose bytes are a BMP's");

	Save(folder + "/empty.png", std::vector<uint8_t>());
	refused(folder + "/empty.png", ImageImportResult::Empty, "an empty .png");

	{
		std::vector<uint8_t> huge(16 * 1024 * 1024 + 1, 0);

		huge[0] = 'B';
		huge[1] = 'M';
		Save(folder + "/huge.bmp", huge);
		refused(folder + "/huge.bmp", ImageImportResult::TooBig, "a .bmp of 16 MiB and a byte");
	}

	{
		// a PNG 5000 x 8: a side over 4096, refused from its header (the fixture is a real PNG of that size)
		fixtures::PngOptions wideOptions;
		fixtures::Picture const wide = fixtures::MakePng(5000, 8, wideOptions);

		Save(folder + "/wide.png", wide.bytes);
		refused(folder + "/wide.png", ImageImportResult::TooLarge, "a PNG 5000 x 8 (a side over 4096), refused from its header");
	}

	Save(folder + "/half.png", std::vector<uint8_t>(png.bytes.begin(), png.bytes.begin() + (ptrdiff_t)(png.bytes.size() / 2)));
	refused(folder + "/half.png", ImageImportResult::BadPicture, "half a PNG (no IEND at its end)");

	{
		std::vector<uint8_t> after = png.bytes;

		after.push_back(0);
		Save(folder + "/after.png", after);
		refused(folder + "/after.png", ImageImportResult::BadPicture, "a PNG with a byte after its IEND");
	}

	Save(folder + "/half.bmp", std::vector<uint8_t>(bmp.bytes.begin(), bmp.bytes.begin() + (ptrdiff_t)(bmp.bytes.size() / 2)));
	refused(folder + "/half.bmp", ImageImportResult::BadPicture, "half a BMP: its header says more pixels than the file holds");

	mkdir((folder + "/folder.png").c_str(), 0755);
	refused(folder + "/folder.png", ImageImportResult::NotAFile, "a folder named like a picture");
	refused(folder + "/not-there.png", ImageImportResult::NotAFile, "a file that isn't there");

	// a symbolic link to a picture, a picture with a second name, and a pipe
	{
		bool const linked = symlink("picture.png", (folder + "/linked.png").c_str()) == 0;

		Check(linked, "(4) a symbolic link to the PNG is made");
		refused(folder + "/linked.png", ImageImportResult::NotAFile, "a symbolic link to a picture");

		bool const twice = link(pngPath.c_str(), (folder + "/twice.png").c_str()) == 0;

		Check(twice, "(4) a second name (a hard link) for the PNG is made");
		refused(folder + "/twice.png", ImageImportResult::NotAFile, "a picture with a second name");
		unlink((folder + "/twice.png").c_str());

		std::string const pipeName = folder + "/pipe.png";
		bool const madePipe = mkfifo(pipeName.c_str(), 0644) == 0;

		pipePath = Wide(pipeName);

		pid_t const child = madePipe ? fork() : -1;

		if (child == 0)
		{
			_exit(ReadThePipe());
		}

		bool finished = false;
		int raw = 0;

		for (int tenths = 0; tenths < 100 && child > 0 && !finished; tenths++)
		{
			struct timespec tick = { 0, 100000000 };

			finished = waitpid(child, &raw, WNOHANG) == child;

			if (!finished)
			{
				nanosleep(&tick, nullptr);
			}
		}

		if (!finished && child > 0)
		{
			kill(child, SIGKILL);
			waitpid(child, &raw, 0);
		}

		Check(madePipe && finished && WIFEXITED(raw) && WEXITSTATUS(raw) == 0, "(4) a pipe named like a picture: refused (not a plain file), and the read does not wait for it (10 seconds allowed)");
	}

	// ---- (5) the name's kind
	Check(ImageImport_KindOfName(L"a/wall.PNG") == 1 && ImageImport_KindOfName(L"a/wall.Bmp") == 2 && ImageImport_KindOfName(L"wall.JPG") == 3 && ImageImport_KindOfName(L"wall.jpeg") == 3,
		"(5) the kind by the name's ending, whatever its capitals");
	Check(ImageImport_KindOfName(L".png") == 0 && ImageImport_KindOfName(L"a/.png") == 0 && ImageImport_KindOfName(L"a.png/wall") == 0 && ImageImport_KindOfName(L"wall.gif") == 0 &&
		ImageImport_KindOfName(L"wall") == 0 && ImageImport_KindOfName(L"") == 0, "(5) no kind for \".png\" alone, a folder after the dot, another ending, no ending, no name");

	// ---- (6) a JPEG: a baseline one is read back within the double-number picture's levels; a cut one, one whose bytes are a PNG's, and the kinds not taken are refused in words
	{
		fixtures::JpegOptions o;
		fixtures::Picture const jpeg = fixtures::MakeJpeg(24, 16, o);
		std::string const jpgPath = folder + "/picture.jpg", upperPath = folder + "/PICTURE.JPEG";
		bool const saved = Save(jpgPath, jpeg.bytes) && Save(upperPath, jpeg.bytes);
		ImageImportResult const read = ImageImport_Read(Wide(jpgPath), &got, &why);
		int most = 0;

		for (size_t i = 0; read == ImageImportResult::Done && i < got.bgra.size() && i < jpeg.bgra.size(); i++)
		{
			most = (std::max)(most, abs((int)got.bgra[i] - (int)jpeg.bgra[i]));
		}

		Check(saved && read == ImageImportResult::Done && got.width == 24 && got.height == 16 && got.bgra.size() == jpeg.bgra.size() && most <= fixtures::kJpegAllowed,
			std::string("(6) a 24 x 16 JPEG is read back within ") + std::to_string(fixtures::kJpegAllowed) + " levels (largest " + std::to_string(most) + "): " + ImageImport_Words(read) + " " + why);
		Check(ImageImport_Read(Wide(upperPath), &got, &why) == ImageImportResult::Done, "(6) the same named .JPEG in capitals");

		std::vector<uint8_t> cut(jpeg.bytes.begin(), jpeg.bytes.begin() + (ptrdiff_t)(jpeg.bytes.size() / 2));

		Save(folder + "/half.jpg", cut);
		refused(folder + "/half.jpg", ImageImportResult::BadPicture, "half a JPEG (no end marker)");

		std::vector<uint8_t> after = jpeg.bytes;

		after.push_back(0);
		Save(folder + "/after.jpg", after);
		refused(folder + "/after.jpg", ImageImportResult::BadPicture, "a JPEG with a byte after its end marker");

		Save(folder + "/lying.jpg", png.bytes);
		refused(folder + "/lying.jpg", ImageImportResult::NotThatPicture, "a .jpg whose bytes are a PNG's");

		// a progressive JPEG (a script of scans, libjpeg-like) is read back like a baseline one; one cut to half, and a baseline file whose frame header says progressive, are refused in words
		fixtures::JpegOptions po;

		po.progressive = 1;
		po.components = 3;
		fixtures::Picture const prog = fixtures::MakeJpeg(24, 16, po);
		bool const savedProg = Save(folder + "/progressive.jpg", prog.bytes);
		ImageImportResult const readProg = ImageImport_Read(Wide(folder + "/progressive.jpg"), &got, &why);
		int mostProg = 0;

		for (size_t i = 0; readProg == ImageImportResult::Done && i < got.bgra.size() && i < prog.bgra.size(); i++)
		{
			mostProg = (std::max)(mostProg, abs((int)got.bgra[i] - (int)prog.bgra[i]));
		}

		Check(savedProg && readProg == ImageImportResult::Done && got.width == 24 && got.height == 16 && got.bgra.size() == prog.bgra.size() && mostProg <= fixtures::kJpegAllowed,
			std::string("(6) a 24 x 16 progressive JPEG is read back within ") + std::to_string(fixtures::kJpegAllowed) + " levels (largest " + std::to_string(mostProg) + "): " + ImageImport_Words(readProg) + " " + why);

		std::vector<uint8_t> halfProg(prog.bytes.begin(), prog.bytes.begin() + (ptrdiff_t)(prog.bytes.size() / 2));

		Save(folder + "/half-progressive.jpg", halfProg);
		refused(folder + "/half-progressive.jpg", ImageImportResult::BadPicture, "half a progressive JPEG");

		std::vector<uint8_t> flagged = jpeg.bytes;

		for (size_t i = 0; i + 1 < flagged.size(); i++)
		{
			if (flagged[i] == 0xFF && flagged[i + 1] == 0xC0)
			{
				flagged[i + 1] = 0xC2;
				break;
			}
		}

		Save(folder + "/flagged.jpg", flagged);
		refused(folder + "/flagged.jpg", ImageImportResult::BadPicture, "a baseline JPEG's data under a progressive frame header");
	}

	TakeAway(folder);
	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
