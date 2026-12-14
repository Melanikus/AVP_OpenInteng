// verify_cage: Set Parent's storage cube in a level file a scenario saved (src/host/avpx_cage.h). Written 2026-12-08 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: verify_cage.exe <level.rif> caged <links>     the level holds ONE AVPXCAGE module, its AVPXPRNT holds <links> links, and every linked child is
//                                                    inside the cage's box: the editor's own Cage_Put finds nothing to move (Unchanged)
//      verify_cage.exe <level.rif> uncaged           the level holds no AVPXCAGE module
// PRINTS AND GIVES BACK: "CAGED ..." or "UNCAGED" and 0; "WRONG ..." and 1; "REFUSED <file>: <why>" and 2 for a file it won't read (packed: a scenario's
// saved copy of an unpacked level is unpacked) or a call it doesn't take.
// In a scenario: verify C:/Users/Melanikus/source/AvP-builds-excluded/<folder>/verify_cage.exe {copy} caged 4 (run-shards.sh builds it from
// tests/scenarios/verify_cage.args).

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>   // GetFullPathNameA, GetFileAttributesA: the level's path made whole and checked before it is opened

#include "avpx_cage.h"
#include "avpx_data_rules.h"

// The level's path from the command line, made whole (GetFullPathNameA) and checked to be an existing file, not a folder, before anything opens it; one
// that climbs out of a folder ("..") or is longer than a path can be is refused. What is opened is the whole path, not the argument. (Added 2026-12-12
// for the AvP port: Snyk Code, a command line's path read unchecked)
static bool CageLevelWholePath(char const *given, std::string *out)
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

// The whole file's bytes. Its name is its own on purpose: Snyk Code joins functions by name across the whole repository, so a helper named like a
// Windows call (this one was ReadFile until 2026-12-12) turns every one of the editor's Windows ReadFile calls into this fopen, and every test that reads
// a file into a "path traversal"
static bool CageLevelBytes(std::string const &path, std::vector<char> *out)
{
	FILE *f = fopen(path.c_str(), "rb");

	if (!f)
	{
		return false;
	}

	char block[65536];
	size_t got;

	while ((got = fread(block, 1, sizeof(block), f)) > 0)
	{
		out->insert(out->end(), block, block + got);
	}

	fclose(f);
	return true;
}

// How many top-level objects are named name (each RBOBJECT's OBJHEAD1, its name at +60 of its body)
static int ObjectsNamed(std::vector<char> const &b, char const *name)
{
	int found = 0;
	size_t const length = strlen(name);

	for (size_t at = 12; at + 12 <= b.size();)
	{
		uint32_t size = 0;

		memcpy(&size, b.data() + at + 8, 4);

		if (size < 12 || size > b.size() - at)
		{
			break;
		}

		if (memcmp(b.data() + at, "RBOBJECT", 8) == 0)
		{
			for (size_t inside = at + 12; inside + 12 <= at + size;)
			{
				uint32_t inner = 0;

				memcpy(&inner, b.data() + inside + 8, 4);

				if (inner < 12 || inner > at + size - inside)
				{
					break;
				}

				if (memcmp(b.data() + inside, "OBJHEAD1", 8) == 0 && inner >= 12 + 60 + length + 1 && memcmp(b.data() + inside + 12 + 60, name, length + 1) == 0)
				{
					found++;
				}

				inside += inner;
			}
		}

		at += size;
	}

	return found;
}

// How many AVPXPRNT links the first AVPXDATA holds, as the game's walk gives them
static int Links(std::vector<char> const &b)
{
	for (size_t at = 12; at + 12 <= b.size();)
	{
		uint32_t size = 0;

		memcpy(&size, b.data() + at + 8, 4);

		if (size < 12 || size > b.size() - at)
		{
			break;
		}

		if (memcmp(b.data() + at, "AVPXDATA", 8) == 0)
		{
			int links = 0;

			for (AvPxRules::Found const &found : AvPxRules::Walk(b.data() + at + 12, (int)(size - 12)))
			{
				links += (found.kind == 'P' && found.item > 0) ? 1 : 0;
			}

			return links;
		}

		at += size;
	}

	return 0;
}

int main(int argc, char **argv)
{
	if (argc < 3 || (strcmp(argv[2], "caged") == 0 && argc != 4) || (strcmp(argv[2], "uncaged") == 0 && argc != 3) ||
		(strcmp(argv[2], "caged") != 0 && strcmp(argv[2], "uncaged") != 0))
	{
		printf("REFUSED: use verify_cage.exe <level.rif> caged <links> | uncaged\n");
		return 2;
	}

	std::vector<char> b;
	std::string path;

	if (!CageLevelWholePath(argv[1], &path) || !CageLevelBytes(path, &b) || b.size() < 12 || memcmp(b.data(), "REBINFF2", 8) != 0)
	{
		printf("REFUSED %s: not an unpacked level that can be read\n", argv[1]);
		return 2;
	}

	int const cages = ObjectsNamed(b, host::kCageName);

	if (strcmp(argv[2], "uncaged") == 0)
	{
		printf(cages == 0 ? "UNCAGED\n" : "WRONG: %d AVPXCAGE modules, where none was asked for\n", cages);
		return cages == 0 ? 0 : 1;
	}

	int const wanted = atoi(argv[3]);
	int const links = Links(b);
	std::vector<char> out;
	std::string why;
	host::CageResult const put = host::Cage_Put(b, &out, &why);

	if (cages != 1 || links != wanted || put != host::CageResult::Unchanged)
	{
		printf("WRONG: %d AVPXCAGE modules (1 asked for), %d links (%d asked for), the editor's Cage_Put %s%s\n", cages, links, wanted,
		       put == host::CageResult::Unchanged ? "finds nothing to move" : (put == host::CageResult::Changed ? "would move a child into the cage" : "refuses: "),
		       why.c_str());
		return 1;
	}

	printf("CAGED: 1 AVPXCAGE module, %d links, every linked child inside the cage\n", links);
	return 0;
}
