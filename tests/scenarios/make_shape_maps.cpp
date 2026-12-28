// make_shape_maps.cpp: two maps NOT BY REBELLION made from one of Steam's levels, for the shapes disclaimer's acceptances (the owner, 2026-11-28, director/
// spec-shapes-disclaimer.md: a map not by Rebellion asks before its shapes are copied, only when it holds a shape shape_rifs lacks). Written 2026-11-29 by
// Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". The repository holds no map: these are made
// fresh by the run from the game's own file.
//
// USAGE: make_shape_maps <data folder> <level> <out folder>
//   <data folder>  read only: its avp_rifs\<level> (a stock level, packed as Steam ships it)
//   <level>        the level ("Statue.RIF"): it must place at least one outside shape the editor's extractor takes (shape_extract.h)
//   <out folder>   made when missing, inside the run's own shard: never a shared folder, never the owner's
// It makes, in <out folder>, the level unpacked by the game's own decoder (so its bytes are no longer Steam's), twice:
//   <stem>-stockonly.rif  with one more top-level chunk ("DRAKSAME", 4 bytes of 0) that nothing reads: other bytes than Steam's, the very same shapes
//   <stem>-onenew.rif     with the first point of one copy of its first outside shape moved 1 mm along x: exactly one shape whose bytes stock has nowhere
//   <stem>-onenew2.rif    the same moved 2 mm: "a changed map" (another SHA-256), still one new shape
//   <stem>-onenew-packed.rif  the onenew map packed by the game's own packer (REBCRIF1): the same level in a package, another file with another SHA-256
// FRESH EVERY RUN, NOTHING DELETED: each file is made when it is missing, kept when it is there with the same bytes, and the run is refused (exit 1) when it
// is there with other bytes. It prints what it made.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <cstddef>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <system_error>
#include <vector>

#include <windows.h>

#include "huffman.hpp"
#include "shape_extract.h"
#include "shape_import.h"
#include "checker_arguments.h"

// the game's memory code (our_mem.cpp, for the decoder) calls these: here they only say what happened
void avp_MessageBox(const char *message, int)
{
	printf("the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("FAILED: the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

namespace fs = std::filesystem;

typedef std::vector<char> Bytes;

static uint64_t const kMostBytes = 16ull * 1024 * 1024;   // a level's file at most (shape_extract.h kShapeExtractMostMapBytes)

static int Refuse(std::string const &why)
{
	printf("make_shape_maps: REFUSED: %s\n", why.c_str());
	return 1;
}

static bool ReadAll(fs::path const &file, Bytes *bytes)
{
	std::error_code e;

	if (!fs::is_regular_file(fs::symlink_status(file, e)) || e || fs::file_size(file, e) > kMostBytes || e)
	{
		return false;
	}

	std::ifstream in(file, std::ios::binary);

	bytes->assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
	return !in.bad();
}

// The file made with these bytes when it is missing, kept when it holds them already; false when it holds other bytes or can't be made
static bool PutFile(fs::path const &file, Bytes const &bytes, std::string *why)
{
	std::error_code e;

	if (fs::exists(fs::symlink_status(file, e)))
	{
		Bytes there;

		if (!ReadAll(file, &there) || there != bytes)
		{
			*why = file.string() + " is there already with other bytes";
			return false;
		}

		return true;
	}

	std::ofstream out(file, std::ios::binary);

	out.write(bytes.data(), (std::streamsize)bytes.size());
	out.close();

	if (!out)
	{
		*why = file.string() + " can't be written";
		return false;
	}

	return true;
}

static int32_t Int32At(Bytes const &bytes, size_t at)
{
	int32_t value = 0;

	memcpy(&value, bytes.data() + at, sizeof(value));
	return value;
}

// The level's bytes as the game reads them: a packed (REBCRIF1) one unpacked by the game's own decoder, with the extractor's checks (shape_extract.cpp)
static bool Unpacked(Bytes const &file, Bytes *out, std::string *why)
{
	if (file.size() >= sizeof(HuffmanPackage) && memcmp(file.data(), COMPRESSED_RIF_IDENTIFIER, 8) == 0)
	{
		int32_t const unpackedSize = Int32At(file, offsetof(HuffmanPackage, UncompressedDataSize));
		int32_t const packedSize = Int32At(file, offsetof(HuffmanPackage, CompressedDataSize));

		if (unpackedSize < (int32_t)host::shape_chunks::kHeadingBytes || (uint64_t)unpackedSize > 4 * kMostBytes || packedSize < 0 ||
			(uint64_t)file.size() != (uint64_t)sizeof(HuffmanPackage) + (uint64_t)packedSize)
		{
			*why = "the level's packing isn't a whole package of a map's size";
			return false;
		}

		char *const unpacked = HuffmanDecompressChecked((HuffmanPackage const *)file.data(), (int)file.size());

		if (!unpacked)
		{
			*why = "the level's packing doesn't decode safely and completely";
			return false;
		}

		out->assign(unpacked, unpacked + unpackedSize);
		free(unpacked);
		return true;
	}

	if (file.size() >= host::shape_chunks::kHeadingBytes && memcmp(file.data(), "REBINFF2", 8) == 0)
	{
		*out = file;
		return true;
	}

	*why = "the level is neither packed (REBCRIF1) nor plain (REBINFF2)";
	return false;
}

// The level with its first outside shape's copy's first point moved `by` mm along x (that copy's REBSHAPE, its SHPRAWVT: the hardened chunk walk)
static bool Moved(Bytes const &level, size_t shapeAt, int32_t by, Bytes *out, std::string *why)
{
	using namespace host::shape_chunks;

	size_t size = 0;
	std::vector<Span> parts;

	if (!ChunkSizeAt(level, shapeAt, level.size(), &size) || memcmp(level.data() + shapeAt, "REBSHAPE", 8) != 0 ||
		!Children(level, shapeAt + kHeadingBytes, shapeAt + size, &parts))
	{
		*why = "the shape's copy can't be walked";
		return false;
	}

	size_t const pointsAt = FirstNamed(level, parts, "SHPRAWVT");

	if (pointsAt == parts.size() || parts[pointsAt].size < kHeadingBytes + 12)
	{
		*why = "the shape has no point to move";
		return false;
	}

	size_t const firstX = parts[pointsAt].at + kHeadingBytes;   // the first point's x, a 32-bit whole number of mm

	*out = level;
	PutIntAt(out, firstX, Int32At(level, firstX) + by);
	return true;
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("make_shape_maps", argc, argv, 3, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc != 4)
	{
		printf("usage: make_shape_maps <data folder> <level> <out folder>\n");
		return 2;
	}

	fs::path const data = argv[1];
	std::string const levelName = argv[2];
	fs::path const out = argv[3];
	std::string why;
	Bytes file, level;

	if (levelName.empty() || levelName.find_first_of("\\/:") != std::string::npos || !ReadAll(data / "avp_rifs" / levelName, &file))
	{
		return Refuse("no level " + levelName + " in " + data.string() + "\\avp_rifs (a plain file of at most 16 MB)");
	}

	if (!Unpacked(file, &level, &why))
	{
		return Refuse(why);
	}

	// the first outside shape the extractor takes from this level, and where its first copy's REBSHAPE starts in the unpacked bytes
	host::ShapeExtractMap const map = host::ShapeExtract_ScanMap(levelName, file);

	if (!map.scanned || map.shapes.empty() || map.shapes[0].copies.empty())
	{
		return Refuse(levelName + " holds no outside shape the extractor takes" + (map.why.empty() ? std::string() : " (" + map.why + ")"));
	}

	std::string const shapeName = map.shapes[0].fileName;
	size_t const shapeAt = map.shapes[0].copies[0].second;
	std::error_code e;

	fs::create_directories(out, e);

	if (e || !fs::is_directory(fs::symlink_status(out, e)))
	{
		return Refuse(out.string() + " can't be made a folder");
	}

	std::string const stem = fs::path(levelName).stem().string();
	Bytes const extra = host::shape_chunks::MakeChunk("DRAKSAME", Bytes(4, 0));
	Bytes stockOnly = level;

	stockOnly.insert(stockOnly.end(), extra.begin(), extra.end());
	host::shape_chunks::PutIntAt(&stockOnly, 8, Int32At(level, 8) + (int32_t)extra.size());   // the root's size counts the chunk added

	Bytes oneNew, oneNew2;

	if (!Moved(level, shapeAt, 1, &oneNew, &why) || !Moved(level, shapeAt, 2, &oneNew2, &why))
	{
		return Refuse(shapeName + ": " + why);
	}

	// the onenew map in a package: the packer gives memory of its own (freed here), whose size is the heading and the packed data
	Bytes packed;
	{
		std::unique_ptr<HuffmanPackage, void (*)(void *)> const package(HuffmanCompression((unsigned char *)oneNew.data(), (int)oneNew.size()), free);

		if (!package || package->CompressedDataSize < 0)
		{
			return Refuse("the packer gave no package");
		}

		packed.assign((char const *)package.get(), (char const *)package.get() + sizeof(HuffmanPackage) + (size_t)package->CompressedDataSize);
	}

	if (!PutFile(out / (stem + "-stockonly.rif"), stockOnly, &why) || !PutFile(out / (stem + "-onenew.rif"), oneNew, &why) ||
		!PutFile(out / (stem + "-onenew2.rif"), oneNew2, &why) || !PutFile(out / (stem + "-onenew-packed.rif"), packed, &why))
	{
		return Refuse(why);
	}

	printf("make_shape_maps: made %s-stockonly.rif (%zu bytes), %s-onenew.rif and %s-onenew2.rif (%s's first copy's first point moved 1 and 2 mm) in %s\n",
		stem.c_str(), stockOnly.size(), stem.c_str(), stem.c_str(), shapeName.c_str(), out.string().c_str());
	return 0;
}
