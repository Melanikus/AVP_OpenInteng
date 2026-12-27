// The test for openinteng/engine/files/picture_zero_file.h: the repair of picture 0 on a file writes a mended COPY and never touches a file that is
// there. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Every file here is made by the test, in a folder of its own under the temp folder, and taken away at the end. Each check's words say what it
// proves. The program gives back a non-zero result if any check failed.

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <memory>
#include <string>
#include <vector>

#include <windows.h>

#include "huffman.hpp"
#include "level_pack.h"   // LevelFile_Pack: the one place a level is packed
#include "picture_zero.h"
#include "picture_zero_file.h"
#include "picture_zero_fixtures.h"
#include "shape_extract.h"
#include "shape_import.h"

using namespace host;

// the game's memory code (our_mem.cpp, for the packer and the decoder) calls these: here they only say what happened
void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// A file made new with these bytes (never over one that is there)
static bool WriteNew(std::string const &path, Bytes const &bytes)
{
	HANDLE const file = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);

	if (file == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	DWORD wrote = 0;
	bool const written = bytes.empty() || (WriteFile(file, bytes.data(), (DWORD)bytes.size(), &wrote, nullptr) && wrote == bytes.size());

	return CloseHandle(file) && written;
}

// A file's bytes; false when it can't be read (or is not there)
static bool ReadAll(std::string const &path, Bytes *out)
{
	out->clear();

	HANDLE const file = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

	if (file == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	LARGE_INTEGER size;
	bool good = GetFileSizeEx(file, &size) && size.QuadPart <= 64 * 1024 * 1024;

	if (good)
	{
		out->resize((size_t)size.QuadPart);

		DWORD got = 0;

		good = out->empty() || (ReadFile(file, out->data(), (DWORD)out->size(), &got, nullptr) && got == out->size());
	}

	CloseHandle(file);
	return good;
}

static bool IsThere(std::string const &path)
{
	return GetFileAttributesA(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

// A made level: its own picture list numbers from 0; one shape without a list of its own (two polygons and an animation, by the level's list); one
// outside shape with a list of its own that numbers from 0 too, whose polygon and whose piece's polygon name 0; an object
static Bytes LevelWithPictureZero()
{
	Bytes const ownList = ListPayload({ { 0, "zero.bmp" }, { 1, "one.bmp" } }, nullptr);
	Bytes const outsideList = ListPayload({ { 0, "tree.bmp" }, { 1, "bark.bmp" } }, nullptr);
	Bytes const plainShape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 }, { kTextured, 1 } })),
		Chunk("TEXTANIM", AnimPayload({ 0, 1 }, nullptr)) }));
	Bytes const outsideShape = Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPEXTFL", Joined({ Chunk("SHPEXTFN", Bytes(16, 0)), Chunk("BMPLSTST", outsideList) })),
		Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 }, { kTextured, 1 }, { kPlain, 0 } })),
		Chunk("SHPFRAGS", Chunk("SUBSHAPE", Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })))) }));
	Bytes const env = Chunk("REBENVDT", Joined({ Chunk("RIFFNAME", Bytes(8, 'n')), Chunk("BMPNAMES", ownList) }));

	return Chunk("REBINFF2", Joined({ plainShape, outsideShape, Chunk("RBOBJECT", Bytes(8, 0)), env }));
}

// The picture NAME of every textured polygon of one picture space, in the file's order
static void AddNames(Bytes const &bytes, PictureZeroSpace const &space, std::vector<std::string> *names)
{
	for (PictureZeroSpan const &polygons : space.polygons)
	{
		for (size_t at = polygons.at; at + 36 <= polygons.at + polygons.size; at += 36)
		{
			int32_t const type = At(bytes, at), colour = At(bytes, at + 12);

			if (type == kTextured && !(colour & 0x8000))
			{
				names->push_back(NameOfPicture(bytes, space.list, colour & 0x7fff));
			}
		}
	}
}

// The same for a whole file: the file's own space, then each shape that has a list of its own. False when the file can't be walked
static bool NamesOfFile(Bytes const &bytes, std::vector<std::string> *names)
{
	using namespace shape_chunks;

	PictureZeroSpace own;
	bool hasList = false;
	std::vector<Span> top;
	size_t total = 0;

	names->clear();

	if (!PictureZero_SpaceOfFile(bytes, &own, &hasList, nullptr) || !ChunkSizeAt(bytes, 0, bytes.size(), &total) || !Children(bytes, kHeadingBytes, total, &top))
	{
		return false;
	}

	if (hasList)
	{
		AddNames(bytes, own, names);
	}

	for (Span const &part : top)
	{
		PictureZeroSpace space;
		bool ownList = false;

		if (!NameIs(bytes, part.at, "REBSHAPE"))
		{
			continue;
		}

		if (!PictureZero_SpaceOfShape(bytes, part.at, part.size, &space, &ownList, nullptr))
		{
			return false;
		}

		if (ownList)
		{
			AddNames(bytes, space, names);
		}
	}

	return true;
}

// A level packed by the game's own packer, as the game's own level files are
static Bytes Packed(Bytes level)
{
	std::unique_ptr<HuffmanPackage, void (*)(void *)> const package(HuffmanCompression((unsigned char *)level.data(), (int)level.size()), free);

	return Bytes((char const *)package.get(), (char const *)package.get() + (size_t)package->CompressedDataSize + sizeof(HuffmanPackage));
}

int main()
{
	puts("the repair of picture 0 on a file");

	char temp[MAX_PATH];
	DWORD const length = GetTempPathA(MAX_PATH, temp);

	if (length == 0 || length >= MAX_PATH)
	{
		printf("  FAILED  no temp folder: nothing was tested\n");
		return 1;
	}

	std::string const root = std::string(temp) + "picture_zero_file_test_" + std::to_string((unsigned long)GetCurrentProcessId());
	std::string const in = root + "\\Level.rif", out = root + "\\Mended.rif", other = root + "\\Other.rif", packedIn = root + "\\Packed.rif";
	std::string const packedOut = root + "\\PackedMended.rif", cleanIn = root + "\\Clean.rif", namedIn = root + "\\Named.rif", cutIn = root + "\\Cut.rif";
	std::string const never = root + "\\Never.rif", modesIn = root + "\\Modes.rif", modesOut = root + "\\ModesMended.rif";
	Bytes const level = LevelWithPictureZero();
	Bytes const otherBytes = { 'k', 'e', 'p', 't' };

	// a level with no picture 0, one whose outside shape keeps its own picture names (it can't be mended), and one cut short
	Bytes const clean = Chunk("REBINFF2", Joined({ Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 1 } })) })),
		Chunk("REBENVDT", Chunk("BMPNAMES", ListPayload({ { 1, "one.bmp" } }, nullptr))) }));
	Bytes const named = Chunk("REBINFF2", Joined({ Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)),
		Chunk("SHPEXTFL", Chunk("BMPLSTST", ListPayload({ { 0, "tree.bmp" } }, nullptr))), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })), Chunk("SHPTEXFN", Bytes(8, 0)) })),
		Chunk("REBENVDT", Chunk("BMPNAMES", ListPayload({ { 1, "one.bmp" } }, nullptr))) }));
	Bytes const cut(level.begin(), level.begin() + level.size() / 2);

	if (!CreateDirectoryA(root.c_str(), nullptr) || !WriteNew(in, level) || !WriteNew(other, otherBytes) || !WriteNew(packedIn, Packed(level)) || !WriteNew(cleanIn, clean) ||
		!WriteNew(namedIn, named) || !WriteNew(cutIn, cut))
	{
		printf("  FAILED  the test's own files couldn't be made: nothing was tested\n");
		return 1;
	}

	Bytes plainMended;

	puts("1. a mended copy is written, the file itself stays as it was");
	{
		std::vector<std::string> lines;
		std::string why;
		Bytes inAfter, made;

		Check(PictureZero_RepairFile(in, out, &lines, &why) == PictureZeroFileResult::Written, "a level with a picture 0 in its own list and in an outside shape's list: a copy is written");
		Check(lines.size() == 3, "its words: one line a mended list (two), and the totals");
		Check(ReadAll(in, &inAfter) && inAfter == level, "the file that was read is byte for byte as it was");
		Check(ReadAll(out, &made) && made.size() == level.size(), "the copy is there, of the same size");

		size_t differing = 0, fromZero = 0;

		for (size_t i = 0; i < level.size() && i < made.size(); i++)
		{
			differing += level[i] != made[i] ? 1 : 0;
			fromZero += level[i] != made[i] && level[i] == 0 ? 1 : 0;
		}

		// the level's list entry, the plain shape's polygon and its frame; the outside list's entry, the outside shape's polygon and its piece's polygon
		Check(differing == 6 && fromZero == 6, "the two differ in exactly six bytes, each a 0 in the file: the low byte of the six numbers that were 0");

		std::vector<std::string> before, after;

		Check(NamesOfFile(level, &before) && NamesOfFile(made, &after) && before.size() == 5 && before == after,
			"every textured polygon (five) names a picture of the same NAME in the copy as in the file");

		bool allNamed = !after.empty();

		for (std::string const &name : after)
		{
			allNamed = allNamed && !name.empty();
		}

		Check(allNamed, "and each of those names is one its list holds (the control: a number with no picture reads as no name)");

		Bytes again = made;
		PictureZeroRepair second;

		Check(PictureZero_RepairBytes(&again, &second, nullptr) && second.spaces == 0 && again == made, "the copy holds no picture 0 any more");
		Check(made.size() >= 8 && memcmp(made.data(), "REBINFF2", 8) == 0, "the copy of a file that was not packed is not packed: the form of the file read is kept");

		ShapeExtractMap const scanBefore = ShapeExtract_ScanMap("Level.rif", level), scanAfter = ShapeExtract_ScanMap("Mended.rif", made);

		Check(scanBefore.scanned && scanAfter.scanned && scanBefore.shapes.size() == scanAfter.shapes.size(),
			"the shapes scan takes the file and takes the copy, with as many shapes (" + (scanAfter.scanned ? std::string("scanned") : scanAfter.why) + ")");

		plainMended = made;
	}

	puts("2. a file that is there is never written over");
	{
		std::vector<std::string> lines;
		std::string why;
		Bytes inAfter, outAfter, otherAfter;

		Check(PictureZero_RepairFile(in, out, &lines, &why) == PictureZeroFileResult::Refused && !why.empty() && lines.empty(),
			"the same repair again, its copy already there (with the very bytes it would write): refused");
		Check(ReadAll(in, &inAfter) && inAfter == level && ReadAll(out, &outAfter) && outAfter == plainMended, "both files as they were");
		Check(PictureZero_RepairFile(in, other, &lines, &why) == PictureZeroFileResult::Refused && ReadAll(other, &otherAfter) && otherAfter == otherBytes,
			"a copy named as another file that is there: refused, that file as it was");
		Check(PictureZero_RepairFile(in, in, &lines, &why) == PictureZeroFileResult::Refused && ReadAll(in, &inAfter) && inAfter == level,
			"the copy named as the file itself: refused, the file as it was");
	}

	puts("3. a packed file gives a packed copy (a plain one gave a plain copy above: the copy keeps the form of the file read)");
	{
		std::vector<std::string> lines;
		std::string why;
		Bytes made, unpacked, inAfter;
		bool wasPacked = false;

		Check(PictureZero_RepairFile(packedIn, packedOut, &lines, &why) == PictureZeroFileResult::Written, "the same level, packed: a copy is written");
		Check(ReadAll(packedOut, &made) && made.size() >= 8 && memcmp(made.data(), "REBCRIF1", 8) == 0, "the copy is packed too");
		Check(ShapeExtract_MapBytes(made, &unpacked, &wasPacked, &why) && wasPacked && unpacked == plainMended,
			"unpacked by the game's checked decoder, it is byte for byte the plain file's mended copy");

		Bytes asTheOnePacker;
		bool const packedByIt = LevelFile_Pack(plainMended, &asTheOnePacker);

		Check(packedByIt && made == asTheOnePacker, "and it is the very package the one function that packs a level makes of the mended level (level_pack.h)");
		Check(ReadAll(packedIn, &inAfter) && inAfter == Packed(level), "the packed file that was read is as it was");
	}

	puts("3b. a game mode's own picture list is left as it is, and the words say so");
	{
		// the level again, with a game mode that keeps a picture list for an outside shape (SHBMPNAM): the last chunk of the file's environment
		Bytes const withModes = Chunk("REBINFF2", Joined({ Chunk("REBSHAPE", Joined({ Chunk("SHPHEAD1", Bytes(72, 0)),
			Chunk("SHPEXTFL", Chunk("BMPLSTST", ListPayload({ { 0, "tree.bmp" } }, nullptr))), Chunk("SHPPOLYS", PolygonsPayload({ { kTextured, 0 } })) })),
			Chunk("REBENVDT", Joined({ Chunk("BMPNAMES", ListPayload({ { 1, "one.bmp" } }, nullptr)),
				Chunk("GAMEMODE", Joined({ Chunk("GMODHEAD", Bytes(20, 0)), Chunk("SHBMPNAM", Bytes(16, 0)) })) })) }));
		std::vector<std::string> lines;
		std::string why;
		Bytes made;

		Check(WriteNew(modesIn, withModes) && PictureZero_RepairFile(modesIn, modesOut, &lines, &why) == PictureZeroFileResult::Written && ReadAll(modesOut, &made) && made.size() == withModes.size(),
			"a level whose game mode keeps a picture list, with a shape list to mend: a copy is written");
		Check(!lines.empty() && lines.back().find("1 picture list of a game mode (SHBMPNAM) is left as it is") != std::string::npos, "the totals say the game mode's list is left as it is");
		Check(made.size() == withModes.size() && made.size() >= 28 && std::equal(made.end() - 28, made.end(), withModes.end() - 28), "and that list is byte for byte as it was in the copy");
	}

	puts("4. nothing is written when there is nothing to mend, or when the file is refused");
	{
		std::vector<std::string> lines;
		std::string why;

		Check(PictureZero_RepairFile(cleanIn, never, &lines, &why) == PictureZeroFileResult::NothingToMend && lines.size() == 1 && !IsThere(never),
			"a level with no picture 0: nothing to mend, said in one line, no file made");
		Check(PictureZero_RepairFile(namedIn, never, &lines, &why) == PictureZeroFileResult::Refused && !why.empty() && !IsThere(never),
			"a level with a list that can't be mended: refused in words, no file made");
		Check(PictureZero_RepairFile(cutIn, never, &lines, &why) == PictureZeroFileResult::Refused && !why.empty() && !IsThere(never), "a level cut short: refused in words, no file made");
		Check(PictureZero_RepairFile(root + "\\NotThere.rif", never, &lines, &why) == PictureZeroFileResult::Refused && why.find("missing") != std::string::npos && !IsThere(never),
			"a file that is not there: refused as missing, no file made");
		Check(PictureZero_RepairFile(in, root + "\\no_such_folder\\Mended.rif", &lines, &why) == PictureZeroFileResult::Refused && !why.empty() && !IsThere(root + "\\no_such_folder"),
			"a copy named in a folder that is not there: refused, no folder made");
	}

	for (std::string const &file : { in, out, other, packedIn, packedOut, cleanIn, namedIn, cutIn, never, modesIn, modesOut })
	{
		DeleteFileA(file.c_str());
	}

	Check(RemoveDirectoryA(root.c_str()) != 0, "and the test's folder is taken away (it held nothing but the test's own files)");

	if (checksFailed)
	{
		printf("FAILED host_picture_zero_file_test (%d checks failed)\n", checksFailed);
		return 1;
	}

	printf("passed host_picture_zero_file_test\n");
	return 0;
}
