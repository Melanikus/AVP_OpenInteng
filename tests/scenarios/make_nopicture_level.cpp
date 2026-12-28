// make_nopicture_level.cpp: a scene's level that has NO LIST OF PICTURES. Written 2026-12-28 for AVP_OpenInteng (TM-10). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: make_nopicture_level.exe <a stock level .rif> <the new level .rif>
// Reads the level through the editor's own opener (packed or not), lets go of its BMPNAMES chunk (the level's list of pictures) and writes what is left with the chunk library's own file writer (the editor's save refuses such a level), to a NEW file:
// never over a file that is there, never over the level it read. The polygons keep the picture numbers they had (the editor says such a level has no list of pictures and draws them as white lines).
// Refuses whole, with words and exit 2, when the arguments are not an input and a new output, when the input does not open, when it has no BMPNAMES chunk or has more than one, or when the file cannot be written.
// Exit 0 only when the new level was written and holds no BMPNAMES chunk.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "mishchnk.hpp"
#include "level_chunks.h"
#include "level_file.h"

// what the game's chunk code calls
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
	printf("REFUSED the game's code stopped the program (code %d)\n", code);
	exit(2);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

int main(int argc, char **argv)
{
	if (argc != 3 || !argv[1][0] || !argv[2][0] || strlen(argv[1]) > 260 || strlen(argv[2]) > 260)
	{
		printf("make_nopicture_level: REFUSED, give a stock level and the new level's own path\n");
		return 2;
	}

	if (_stricmp(argv[1], argv[2]) == 0 || GetFileAttributesA(argv[2]) != INVALID_FILE_ATTRIBUTES)
	{
		printf("make_nopicture_level: REFUSED, %s is there already (or is the level read): nothing is written over\n", argv[2]);
		return 2;
	}

	{
		OpenLevelFile level;

		if (level.Open(argv[1]) != LevelOpenResult::Opened || !level.Level())
		{
			printf("make_nopicture_level: REFUSED, the editor's opener does not take %s\n", argv[1]);
			return 2;
		}

		std::vector<Chunk *> lists;

		if (host::FindEnvironmentChildren(level.Level(), "BMPNAMES", &lists) != host::LevelChunkFound::Found || lists.size() != 1 || !lists[0])
		{
			printf("make_nopicture_level: REFUSED, the level has not exactly one BMPNAMES chunk (found %d)\n", (int)lists.size());
			return 2;
		}

		delete lists[0];

		// the editor's own save refuses a level whose polygons name pictures its list does not hold (that guard is why the editor never writes one): this maker writes the library's own file, which is the whole
		// point of the level it makes
		if (!level.Level()->write_file(argv[2]))
		{
			printf("make_nopicture_level: REFUSED, the chunk library could not write %s\n", argv[2]);
			return 2;
		}
	}

	// read back: the new file opens and holds no BMPNAMES
	OpenLevelFile again;
	std::vector<Chunk *> none;

	if (again.Open(argv[2]) != LevelOpenResult::Opened || !again.Level() || (host::FindEnvironmentChildren(again.Level(), "BMPNAMES", &none) == host::LevelChunkFound::Found && !none.empty()))
	{
		printf("make_nopicture_level: REFUSED, the level written does not read back without its list of pictures: it is left at %s for a look\n", argv[2]);
		return 2;
	}

	printf("make_nopicture_level: wrote %s from %s without its list of pictures\n", argv[2], argv[1]);
	return 0;
}
