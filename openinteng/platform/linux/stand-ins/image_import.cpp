// image_import.cpp (Linux): a user's picture read for a texture (openinteng/modes/texture-map/image_import.h), done the Linux way. Windows decodes with its own imaging (WIC) in
// openinteng/modes/texture-map/image_import.cpp; Linux has no such thing, so it decodes with the editor's own PNG and BMP decoders (openinteng/modes/texture-map/image_decode.h), which
// the Windows test lays beside WIC pixel for pixel (tests/host_image_decode_wic_test.cpp). Written 2026-12-20 for the Open Inteng Linux release. It is REAL, not a stand-in.
//
// THE RULES ARE THE WINDOWS ONES, in the same order, with the same words where they can be the same:
//   1. the name's ending says the kind (.png, .bmp, .jpg, .jpeg, capitals or not);
//   2. the file is read by VideoImport_ReadPlainFile (the editor's one reader for a file a user names: openinteng/platform/linux/stand-ins/read_plain_file.cpp), at most kImageImportMostBytes;
//   3. its first bytes must say what its name says (a PNG's eight, a BMP's "BM"), a PNG must end with its IEND part;
//   4. each side is read from the header and held to 1 .. kImageImportMostSide and kImageImportMostPixels in all BEFORE any pixel is decoded (ImageDecode_* does this itself, first);
//   5. the whole picture is decoded to 32-bit BGRA, then scaled down (area average, every pixel counted) to at most mostPixels, its own size kept for the words.
// Every refusal says why, for the status line, and gives nothing back.
// A JPEG (.jpg, .jpeg) is taken when it is a baseline or a progressive one (image_decode_jpeg.cpp); a four-colour, 12-bit, arithmetic-coded or lossless one is refused in words that say so.
#include <ctype.h>
#include <stdint.h>
#include <string.h>

#include <string>
#include <vector>

#include "image_import.h"
#include "image_decode.h"
#include "video_import.h"

namespace host
{
	namespace
	{
		char const kWhat[] = "Import texture";

		ImageImportResult Refuse(ImageImportResult result, std::string const &words, std::string *why)
		{
			if (why)
			{
				*why = std::string(kWhat) + ": " + words;
			}

			return result;
		}

		// The ending of a wide name, looked at as plain letters (a letter over 127 is never part of a picture's ending)
		bool EndingIs(std::wstring const &path, size_t dot, char const *ending)
		{
			size_t const length = strlen(ending);

			if (path.size() - dot != length)
			{
				return false;
			}

			for (size_t i = 0; i < length; i++)
			{
				wchar_t const letter = path[dot + i];

				if (letter > 127 || tolower((int)letter) != (int)(unsigned char)ending[i])
				{
					return false;
				}
			}

			return true;
		}
	}

	char const *ImageImport_Words(ImageImportResult result)
	{
		switch (result)
		{
		case ImageImportResult::Done: return "read";
		case ImageImportResult::BadCall: return "nothing to read it into";
		case ImageImportResult::NotAPictureName: return "a picture's name ends in .png, .bmp, .jpg or .jpeg";
		case ImageImportResult::NotAFile: return "not a plain file";
		case ImageImportResult::Empty: return "the file is empty";
		case ImageImportResult::TooBig: return "the file is too big";
		case ImageImportResult::CantRead: return "the file couldn't be read";
		case ImageImportResult::NotThatPicture: return "its bytes aren't the picture its name says";
		case ImageImportResult::NoWic: return "the picture reader couldn't be started";
		case ImageImportResult::NotWindowsCode: return "the code that would read it isn't the editor's own";
		case ImageImportResult::BadPicture: return "it couldn't be decoded";
		case ImageImportResult::TooLarge: return "the picture is too large";
		}

		return "not read";
	}

	int ImageImport_KindOfName(std::wstring const &path)
	{
		// the ending after the name's last dot, with a name before it (".png" alone is no name) and no folder after it ("/home/me/my.png/wall" is no picture)
		size_t const dot = path.find_last_of(L'.');

		if (dot == std::wstring::npos || dot == 0 || path.find_first_of(L"\\/", dot) != std::wstring::npos || path[dot - 1] == L'\\' || path[dot - 1] == L'/')
		{
			return 0;
		}

		if (EndingIs(path, dot, ".png"))
		{
			return 1;
		}

		if (EndingIs(path, dot, ".bmp"))
		{
			return 2;
		}

		return EndingIs(path, dot, ".jpg") || EndingIs(path, dot, ".jpeg") ? 3 : 0;
	}

	ImageImportResult ImageImport_Read(std::wstring const &path, ImagePixels *out, std::string *why, uint64_t mostPixels)
	{
		if (!out)
		{
			return Refuse(ImageImportResult::BadCall, "no place for the picture", why);
		}

		*out = ImagePixels();

		int const kind = ImageImport_KindOfName(path);

		if (kind == 0)
		{
			return Refuse(ImageImportResult::NotAPictureName, "a picture's name ends in .png, .bmp, .jpg or .jpeg", why);
		}

		// ---- 1. THE FILE, by Video mode's rules (video_import.h), all of it into memory
		std::vector<uint8_t> bytes;
		std::string readWhy;
		VideoImportResult const read = VideoImport_ReadPlainFile(path, &bytes, &readWhy, kImageImportMostBytes, kWhat, "the picture");

		if (read != VideoImportResult::Done)
		{
			if (why)
			{
				*why = readWhy;
			}

			return read == VideoImportResult::Empty ? ImageImportResult::Empty : read == VideoImportResult::TooBig ? ImageImportResult::TooBig :
				read == VideoImportResult::CantRead ? ImageImportResult::CantRead : read == VideoImportResult::BadCall ? ImageImportResult::BadCall : ImageImportResult::NotAFile;
		}

		// its first bytes say what it is, and must agree with its name
		static uint8_t const kPng[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };
		bool const isPng = bytes.size() >= 8 && memcmp(bytes.data(), kPng, 8) == 0;
		bool const isBmp = bytes.size() >= 2 && bytes[0] == 'B' && bytes[1] == 'M';
		bool const isJpeg = bytes.size() >= 3 && bytes[0] == 0xFF && bytes[1] == 0xD8 && bytes[2] == 0xFF;

		if ((kind == 1 && !isPng) || (kind == 2 && !isBmp) || (kind == 3 && !isJpeg))
		{
			return Refuse(ImageImportResult::NotThatPicture, kind == 1 ? "its name ends in .png, but its bytes aren't a PNG's" : kind == 2 ? "its name ends in .bmp, but its "
				"bytes aren't a BMP's" : "its name ends in .jpg or .jpeg, but its bytes aren't a JPEG's", why);
		}

		// A JPEG ends with its end marker (FF D9): one cut short, or with something after it, is refused as a PNG that does not end with its IEND is (the Windows read does the same)
		if (kind == 3 && (bytes.size() < 4 || bytes[bytes.size() - 2] != 0xFF || bytes[bytes.size() - 1] != 0xD9))
		{
			return Refuse(ImageImportResult::BadPicture, "it doesn't end as a JPEG ends (its end marker): cut short, or something added after it", why);
		}

		// A PNG ends with its IEND chunk (no data, and its CRC: twelve fixed bytes): one that doesn't is cut short, or has something after it (the Windows read refuses the same)
		static uint8_t const kIend[12] = { 0, 0, 0, 0, 'I', 'E', 'N', 'D', 0xae, 0x42, 0x60, 0x82 };

		if (kind == 1 && (bytes.size() < 8 + 12 || memcmp(bytes.data() + bytes.size() - 12, kIend, 12) != 0))
		{
			return Refuse(ImageImportResult::BadPicture, "it doesn't end as a PNG ends (its IEND part): cut short, or something added after it", why);
		}

		// ---- 2. THE PICTURE, decoded from the bytes in memory by our own decoder: header first, then the pixels
		ImagePixels picture;
		std::string decodeWhy;
		ImageDecodeResult const decoded = kind == 1 ? ImageDecode_Png(bytes.data(), bytes.size(), kImageImportMostSide, kImageImportMostPixels, &picture, &decodeWhy) :
			kind == 2 ? ImageDecode_Bmp(bytes.data(), bytes.size(), kImageImportMostSide, kImageImportMostPixels, &picture, &decodeWhy) :
			ImageDecode_Jpeg(bytes.data(), bytes.size(), kImageImportMostSide, kImageImportMostPixels, &picture, &decodeWhy);

		if (decoded != ImageDecodeResult::Done)
		{
			return Refuse(decoded == ImageDecodeResult::TooLarge || decoded == ImageDecodeResult::NoMemory ? ImageImportResult::TooLarge : ImageImportResult::BadPicture,
				decodeWhy.empty() ? "it couldn't be decoded" : decodeWhy, why);
		}

		// ---- 3. SCALED DOWN, when it has more pixels than its use needs: its own size is kept for the words
		if (!ImageDecode_ScaleDown(&picture, mostPixels))
		{
			return Refuse(ImageImportResult::TooLarge, "there is not the memory to hold it", why);
		}

		*out = std::move(picture);

		if (why)
		{
			why->clear();
		}

		return ImageImportResult::Done;
	}
}
