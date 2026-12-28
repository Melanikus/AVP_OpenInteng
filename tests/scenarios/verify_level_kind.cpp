// verify_level_kind: what a level file is made for, single player or multiplayer, by THE GAME'S OWN RULE (avpx avpx/game/levels/level_kind.h LevelKind_Of: a level with at least
// one multiplayer start, a type-0 generator with the multiplayer-start flag, is a multiplayer one; the single-player Custom maps page lists only the others,
// custom_maps.cpp). Written 2026-11-28 by Melanikus (Dietrich) for AVP_OpenInteng, for acceptance-plugin-map.sh: a plugin-made multiplayer map is told apart
// from one the game refuses before the game's half plays it. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: verify_level_kind.exe <level .rif> [single|multi]
// THE FILE IS HOSTILE INPUT: a regular file of at most 16 MB, read whole; a packed one (REBCRIF1) unpacked by the game's own checked decoder (huffman.hpp
// HuffmanDecompressChecked) after its unpacked size is held to 64 MB; then LevelKind_Of walks it with its own checks.
// PRINTS AND GIVES BACK: "kind single (0 multiplayer starts)" or "kind multi (<n> multiplayer starts)" and 0 (with a kind asked for: 0 only when it is that
// kind, else 1); "REFUSED: <why>" and 2 for a path or a file it won't read, or that the game's rule refuses. The path is made whole and checked first,
// and what is opened is that whole path (WholePath, below): the command line's own text is never carried further (Snyk Code, 11-28).

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <memory>
#include <string>
#include <vector>

#include <windows.h>

#include "huffman.hpp"
#include "level_kind.h"
#include "checker_arguments.h"

// The game's memory code (our_mem.cpp, which the decoder uses) calls these: they say what it said
void avp_MessageBox(const char *message, int)
{
	printf("the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("REFUSED: the game's code stopped the program (code %d)\n", code);
	exit(2);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

// The words of a refusal: what was refused, never the command line's own text
static int Refused(std::string const &why)
{
	printf("REFUSED: %s\n", why.c_str());
	return 2;
}

// The level's path from the command line, made whole (GetFullPathNameA) and checked to be an existing file, not a folder, before anything opens it; one that
// climbs out of a folder ("..") or is longer than a path can be is refused. What is opened is the whole path, not the argument (verify_level_same.cpp's
// LevelSameWholePath, Drake 11-18, written for the same Snyk Code note: a command line's text carried into the program unchecked).
static bool WholePath(char const *given, std::string *out)
{
	if (!given || !given[0] || strlen(given) >= MAX_PATH || strstr(given, "..") != nullptr)
	{
		return false;
	}

	char full[MAX_PATH] = "";
	DWORD const length = GetFullPathNameA(given, MAX_PATH, full, nullptr);

	if (length == 0 || length >= MAX_PATH)
	{
		return false;
	}

	DWORD const kind = GetFileAttributesA(full);

	if (kind == INVALID_FILE_ATTRIBUTES || (kind & FILE_ATTRIBUTE_DIRECTORY) != 0)
	{
		return false;
	}

	*out = full;
	return true;
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_level_kind", argc, argv, 2, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	size_t const mostFile = 16 * 1024 * 1024;
	size_t const mostUnpacked = 64 * 1024 * 1024;

	// the kind asked for, if any, as one of two words of the program's own
	bool const askedSingle = argc == 3 && strcmp(argv[2], "single") == 0;
	bool const askedMulti = argc == 3 && strcmp(argv[2], "multi") == 0;

	if (argc < 2 || argc > 3 || (argc == 3 && !askedSingle && !askedMulti))
	{
		printf("USE: verify_level_kind.exe <level .rif> [single|multi]\n");
		return 2;
	}

	std::string path;

	if (!WholePath(argv[1], &path))
	{
		return Refused("not an existing file's path (a folder, \"..\", or longer than a path can be)");
	}

	HANDLE const handle = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);

	if (handle == INVALID_HANDLE_VALUE)
	{
		return Refused("can't be opened (Windows error " + std::to_string((unsigned long)GetLastError()) + ")");
	}

	BY_HANDLE_FILE_INFORMATION facts = {};
	LARGE_INTEGER size = {};
	bool const plain = GetFileType(handle) == FILE_TYPE_DISK && GetFileInformationByHandle(handle, &facts) &&
		!(facts.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_DIRECTORY)) && GetFileSizeEx(handle, &size);
	std::vector<unsigned char> bytes;

	if (plain && size.QuadPart > 0 && (unsigned long long)size.QuadPart <= mostFile)
	{
		DWORD got = 0;

		bytes.resize((size_t)size.QuadPart);

		if (!ReadFile(handle, bytes.data(), (DWORD)bytes.size(), &got, nullptr) || got != bytes.size())
		{
			bytes.clear();
		}
	}

	CloseHandle(handle);

	if (!plain)
	{
		return Refused("not a plain file on a disk (a link, a folder or a device)");
	}

	if (bytes.empty())
	{
		return Refused("empty, over 16 MB, or not read whole");
	}

	// A PACKED LEVEL, unpacked by the game's own checked decoder, its unpacked size held first
	if (bytes.size() >= 8 && memcmp(bytes.data(), COMPRESSED_RIF_IDENTIFIER, 8) == 0)
	{
		int unpackedBytes = 0;

		if (bytes.size() >= sizeof(HuffmanPackage))
		{
			memcpy(&unpackedBytes, bytes.data() + offsetof(HuffmanPackage, UncompressedDataSize), sizeof(unpackedBytes));
		}

		if (bytes.size() < sizeof(HuffmanPackage) || unpackedBytes < (int)kLevelKindHeading || (size_t)unpackedBytes > mostUnpacked)
		{
			return Refused("packed (REBCRIF1), but its heading is short or asks for more than 64 MB unpacked");
		}

		std::unique_ptr<char, void (*)(void *)> const unpacked(HuffmanDecompressChecked((HuffmanPackage const *)bytes.data(), (int)bytes.size()), free);

		if (!unpacked)
		{
			return Refused("packed (REBCRIF1), but the game's decoder refused it");
		}

		bytes.assign((unsigned char const *)unpacked.get(), (unsigned char const *)unpacked.get() + unpackedBytes);
	}

	// THE GAME'S RULE
	LevelKindRefusal why = kLevelRefusedNot;
	int starts = 0;
	LevelKind const kind = LevelKind_Of(bytes.data(), bytes.size(), &why, &starts);

	if (kind == kLevelKindUnreadable)
	{
		return Refused("the game's rule (level_kind.h) refuses it, reason number " + std::to_string((int)why));
	}

	char const *const word = kind == kLevelKindMultiplayer ? "multi" : "single";

	printf("kind %s (%d multiplayer starts)\n", word, starts);
	return (askedSingle && kind != kLevelKindSinglePlayer) || (askedMulti && kind != kLevelKindMultiplayer) ? 1 : 0;
}
