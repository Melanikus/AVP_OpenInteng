// verify_unpacked: a scenario's saved copy written out PLAIN (REBINFF2), so a check that reads the level's bytes reads what the level holds. Written 2026-12-27 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: every save packs the level as the original editor does (REBCRIF1, the game's own Huffman package: level_pack.h). A check that looks for a chunk's bytes in the
// saved copy (`indexOf('AVPXSHIP')`) finds none in a packed file, so it failed where it should pass, and one that checks a chunk is GONE passed without looking. The
// copy is unpacked here by the editor's own checked decoder (level_file.h LevelFile_Unpack, the one the level's open uses), never by a second decoder of ours.
//
// USE: verify_unpacked.exe <the saved copy> <the plain file to write>
//   A packed copy is unpacked; a plain one (REBINFF2) is written as it is. Exit 0 when the plain file is written, 1 when the copy is neither or does not unpack whole
//   (the decoder's own refusal, said), 2 when the line is written wrong. WHERE (scene_copy_paths.h): both are files of the editor's copy folder
//   (AVP_OpenInteng\edited, made whole, plain .rif names, no link or junction on the way), the plain file in the copy's own folder and not the copy itself.

#include <windows.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <string>
#include <vector>

#include "level_file.h"
#include "scene_copy_paths.h"
#include "checker_arguments.h"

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
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_unpacked", argc, argv, 2, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc != 3)
	{
		return Refuse("usage: verify_unpacked <the saved copy> <the plain file to write>", 2);
	}

	// WHERE IT MAY READ AND WRITE: the copy and the file beside it, in the editor's own copy folder, as whole paths; never the arguments themselves
	std::string copyPath, plainPath, why;

	if (!SceneCopyPaths::InCopyFolder(argv[1], true, &copyPath, &why) || !SceneCopyPaths::InCopyFolder(argv[2], false, &plainPath, &why))
	{
		return Refuse("refused: " + why, 2);
	}

	if (_stricmp(copyPath.substr(0, copyPath.find_last_of('\\')).c_str(), plainPath.substr(0, plainPath.find_last_of('\\')).c_str()) != 0)
	{
		return Refuse("refused: the plain file is to be written in the copy's own folder: " + plainPath, 2);
	}

	if (_stricmp(copyPath.c_str(), plainPath.c_str()) == 0)
	{
		return Refuse("refused: the plain file to write is the copy itself", 2);
	}

	// the copy, read whole and held to the most a level may be (the decoder holds what it unpacks to the same)
	size_t const kMost = 256u << 20;
	std::ifstream in(copyPath, std::ios::binary);

	if (!in)
	{
		return Refuse("the copy can't be read: " + copyPath, 1);
	}

	std::vector<char> file;
	char block[65536];

	while (in.read(block, sizeof(block)) || in.gcount() > 0)
	{
		file.insert(file.end(), block, block + in.gcount());

		if (file.size() > kMost)
		{
			return Refuse("the copy is past the most a level may be: " + copyPath, 1);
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
			char const *const words = got == LevelUnpackResult::NotPacked ? "it is neither packed (REBCRIF1) nor plain (REBINFF2)" :
				got == LevelUnpackResult::BadSize ? "its heading is cut short, or the size it says is not one" : "the game's decoder refused it: it doesn't unpack whole";

			return Refuse(copyPath + ": " + words, 1);
		}
	}

	std::ofstream out(plainPath, std::ios::binary | std::ios::trunc);

	if (!out || !out.write(plain.data(), (std::streamsize)plain.size()))
	{
		return Refuse("the plain file can't be written: " + plainPath, 1);
	}

	printf("verify_unpacked: %s written plain (%llu bytes) from %s\n", plainPath.c_str(), (unsigned long long)plain.size(), copyPath.c_str());
	return 0;
}
