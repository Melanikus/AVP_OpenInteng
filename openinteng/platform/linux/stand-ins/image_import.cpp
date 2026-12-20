// image_import.cpp (Linux): a user's picture read for a texture (openinteng/modes/texture-map/image_import.h), which Windows decodes with its own imaging (WIC) in openinteng/modes/texture-map/image_import.cpp.
// Written 2026-12-19 for the Open Inteng Linux proof of concept. NOT YET (see openinteng/platform/linux/stand-ins/windows_calls.cpp): it says once that picture import isn't on Linux yet, and refuses.
//
// WHAT A REAL ONE MUST DO: read the file by VideoImport_ReadPlainFile (the editor's one reader for a file a user names, real on Linux: openinteng/platform/linux/stand-ins/read_plain_file.cpp), check that
// the name's ending and the file's first bytes agree (a PNG's eight, a BMP's "BM", a JPEG's FF D8 FF; a PNG ending with IEND, a JPEG with FF D9), read each side from the file's header
// and refuse over kImageImportMostSide or kImageImportMostPixels BEFORE any pixel is decoded, then decode to 32-bit BGRA by a decoder built from source (libpng, libjpeg-turbo, a BMP
// read of our own), scaled down to mostPixels as it is decoded. Every refusal says why and gives nothing back.
#include <string>

#include "image_import.h"
#include "editor_compat.h"

host::ImageImportResult host::ImageImport_Read(std::wstring const &, ImagePixels *out, std::string *why, uint64_t)
{
	OI_NotOnLinuxYet("Picture import (Windows' imaging, WIC)");

	if (out)
	{
		*out = ImagePixels();
	}

	if (why)
	{
		*why = "picture import isn't on Linux yet";
	}

	return ImageImportResult::NoWic;
}
