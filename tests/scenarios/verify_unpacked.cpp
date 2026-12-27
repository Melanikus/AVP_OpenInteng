// verify_unpacked: a scenario's saved copy written out PLAIN (REBINFF2), so a check that reads the level's bytes reads what the level holds. Written 2026-12-27 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: every save packs the level as the original editor does (REBCRIF1, the game's own Huffman package: level_pack.h). A check that looks for a chunk's bytes in the
// saved copy (`indexOf('AVPXSHIP')`) finds none in a packed file, so it failed where it should pass, and one that checks a chunk is GONE passed without looking. The
// copy is unpacked here by the editor's own checked decoder (level_file.h LevelFile_Unpack, the one the level's open uses), never by a second decoder of ours.
//
// USE: verify_unpacked.exe <the saved copy> <the plain file to write>
//   A packed copy is unpacked; a plain one (REBINFF2) is written as it is. Exit 0 when the plain file is written, 1 when the copy is neither or does not unpack whole
//   (the decoder's own refusal, said), 2 when the line is written wrong. The file to write must not be the copy itself.

#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <string>
#include <vector>

#include "level_file.h"

// WHAT THE LEVEL CODE CALLS, as every program built from it gives (verify_objects.cpp): the game's file calls are Windows' own; its stop says FAILED and ends the
// program; its error log and its sound hook have nothing to do here
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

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

static int Refuse(std::string const &why, int code)
{
	printf("verify_unpacked: %s\n", why.c_str());
	return code;
}

int main(int argc, char **argv)
{
	if (argc != 3)
	{
		return Refuse("usage: verify_unpacked <the saved copy> <the plain file to write>", 2);
	}

	if (std::string(argv[1]) == argv[2])
	{
		return Refuse("the plain file to write is the copy itself", 2);
	}

	// the copy, read whole and held to the most a level may be (the decoder holds what it unpacks to the same)
	size_t const kMost = 256u << 20;
	std::ifstream in(argv[1], std::ios::binary);

	if (!in)
	{
		return Refuse(std::string("the copy can't be read: ") + argv[1], 1);
	}

	std::vector<char> file;
	char block[65536];

	while (in.read(block, sizeof(block)) || in.gcount() > 0)
	{
		file.insert(file.end(), block, block + in.gcount());

		if (file.size() > kMost)
		{
			return Refuse(std::string("the copy is past the most a level may be: ") + argv[1], 1);
		}
	}

	std::vector<char> plain;

	if (file.size() >= 8 && memcmp(file.data(), "REBINFF2", 8) == 0)
	{
		plain = file;
	}
	else
	{
		LevelUnpackResult const got = LevelFile_Unpack(file, kMost, &plain);

		if (got != LevelUnpackResult::Done)
		{
			char const *const why = got == LevelUnpackResult::NotPacked ? "it is neither packed (REBCRIF1) nor plain (REBINFF2)" :
				got == LevelUnpackResult::BadSize ? "its heading is cut short, or the size it says is not one" : "the game's decoder refused it: it doesn't unpack whole";

			return Refuse(std::string(argv[1]) + ": " + why, 1);
		}
	}

	std::ofstream out(argv[2], std::ios::binary | std::ios::trunc);

	if (!out || !out.write(plain.data(), (std::streamsize)plain.size()))
	{
		return Refuse(std::string("the plain file can't be written: ") + argv[2], 1);
	}

	printf("verify_unpacked: %s written plain (%llu bytes) from %s\n", argv[2], (unsigned long long)plain.size(), argv[1]);
	return 0;
}
