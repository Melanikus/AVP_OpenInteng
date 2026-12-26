// picture_zero_file.cpp: see picture_zero_file.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "picture_zero_file.h"

#include <stdint.h>
#include <stdlib.h>

#include <memory>

#include "huffman.hpp"             // avpx/avpx/engine/files: the game's own packer (HuffmanCompression)
#include "new_file_save.h"         // NewFile_Save: the one safe way a new file is written
#include "picture_zero.h"          // PictureZero_RepairBytes
#include "shape_extract.h"         // ShapeExtract_MapBytes, kShapeExtractMostMapBytes
#include "shape_extract_files.h"   // ShapeExtract_ReadMapFile: a file read as hostile input

namespace host
{
	PictureZeroFileResult PictureZero_RepairFile(std::string const &in, std::string const &out, std::vector<std::string> *lines, std::string *why)
	{
		std::string notSaid;
		std::vector<std::string> noLines;

		why = why ? why : &notSaid;
		lines = lines ? lines : &noLines;
		why->clear();
		lines->clear();

		// 1. the file, read as hostile input
		std::vector<char> fileBytes;
		std::string sum;
		std::string const readWhy = ShapeExtract_ReadMapFile(in, &fileBytes, &sum);

		if (!readWhy.empty())
		{
			*why = "the file to repair is " + readWhy;
			return PictureZeroFileResult::Refused;
		}

		// 2. unpacked, when it is packed
		std::vector<char> level;
		bool packed = false;
		std::string mapWhy;

		if (!ShapeExtract_MapBytes(fileBytes, &level, &packed, &mapWhy))
		{
			*why = "the file to repair can't be read: " + mapWhy;
			return PictureZeroFileResult::Refused;
		}

		// 3. every picture space mended, or none
		PictureZeroRepair repair;
		std::string mendWhy;

		if (!PictureZero_RepairBytes(&level, &repair, &mendWhy))
		{
			*why = "not repaired: " + mendWhy;
			return PictureZeroFileResult::Refused;
		}

		if (repair.spaces == 0)
		{
			lines->push_back("no picture is numbered 0 in this file: nothing to mend, no file written");
			return PictureZeroFileResult::NothingToMend;
		}

		// 4. packed again when the file was, as the editor's own save packs a level: by the game's packer. Its package is memory of its own (malloc),
		// held here so it is given back on every way out. A packer that gave back nothing, or a size under 0, writes no file.
		// The package is then unpacked by the checked decoder and compared, before anything is written: a file is only made of bytes the game reads
		// back as the mended level.
		std::vector<uint8_t> toWrite;

		if (packed)
		{
			std::unique_ptr<HuffmanPackage, void (*)(void *)> const package(HuffmanCompression((unsigned char *)level.data(), (int)level.size()), free);

			if (!package || package->CompressedDataSize < 0)
			{
				*why = "not repaired: the mended file could not be packed again";
				return PictureZeroFileResult::Refused;
			}

			size_t const packageBytes = (size_t)package->CompressedDataSize + sizeof(HuffmanPackage);
			std::vector<char> const packedBytes((char const *)package.get(), (char const *)package.get() + packageBytes);
			std::vector<char> back;
			bool backPacked = false;
			std::string backWhy;

			if (!ShapeExtract_MapBytes(packedBytes, &back, &backPacked, &backWhy) || !backPacked || back != level)
			{
				*why = "not repaired: the mended file, packed again, doesn't unpack to itself" + (backWhy.empty() ? std::string() : " (" + backWhy + ")");
				return PictureZeroFileResult::Refused;
			}

			toWrite.assign(packedBytes.begin(), packedBytes.end());
		}
		else
		{
			toWrite.assign(level.begin(), level.end());
		}

		if (toWrite.size() > kShapeExtractMostMapBytes)
		{
			*why = "not repaired: the mended file would be larger than 16 MB";
			return PictureZeroFileResult::Refused;
		}

		// 5. written as a NEW file. Its folder is the part before the last slash (this folder when there is none), its name the part after it
		size_t const slash = out.find_last_of("\\/");
		std::string const folder = slash == std::string::npos ? std::string(".") : out.substr(0, slash);
		std::string const name = slash == std::string::npos ? out : out.substr(slash + 1);
		std::string saveWhy;
		NewFileSaved const saved = NewFile_Save(folder, std::vector<std::string>(), name, toWrite, out, kShapeExtractMostMapBytes, "Repair picture 0", &saveWhy);

		if (saved == NewFileSaved::AlreadyThere)
		{
			*why = out + " is there already and is never written over: give the repaired file another name (or move that one away first)";
			return PictureZeroFileResult::Refused;
		}

		if (saved != NewFileSaved::Made)
		{
			*why = saveWhy;
			return PictureZeroFileResult::Refused;
		}

		*lines = repair.lines;
		lines->push_back(std::to_string((unsigned long long)repair.spaces) + (repair.spaces == 1 ? " picture list mended: " : " picture lists mended: ") +
			std::to_string((unsigned long long)repair.entries) + " list entries, " +
			std::to_string((unsigned long long)repair.polygons) + " polygons and " + std::to_string((unsigned long long)repair.frames) + " animation frames named picture 0" +
			(repair.pastTwelveBits == 0 ? std::string() : "; " + std::to_string((unsigned long long)repair.pastTwelveBits) +
				" polygons name a picture past 4095 whose low twelve bits are 0: counted, not changed") +
			(repair.modeLists == 0 ? std::string() : "; " + std::to_string((unsigned long long)repair.modeLists) +
				(repair.modeLists == 1 ? " picture list of a game mode (SHBMPNAM) is left as it is" : " picture lists of game modes (SHBMPNAM) are left as they are")) +
			"; written to " + out + (packed ? " (packed, as the file was)" : ""));

		return PictureZeroFileResult::Written;
	}
}
