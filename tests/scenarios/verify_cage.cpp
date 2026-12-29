// verify_cage: Set Parent's storage cube in a level file a scenario saved (openinteng/engine/level/avpx_cage.h). Written 2026-12-08 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE: verify_cage.exe <level.rif> caged <links>     the level holds ONE AVPXCAGE module, its AVPXPRNT holds <links> links, and every linked child is
//                                                    inside the cage's box: the editor's own Cage_Put finds nothing to move (Unchanged)
//      verify_cage.exe <level.rif> uncaged           the level holds no AVPXCAGE module
// PRINTS AND GIVES BACK: "CAGED ..." or "UNCAGED" and 0; "WRONG ..." and 1; "REFUSED <file>: <why>" and 2 for a file it won't read or a call it doesn't take.
// THE LEVEL MAY BE PACKED (REBCRIF1), as every save of the editor's is: it is unpacked first by the game's own checked unpacker (huffman.cpp), the
// size its heading gives asked before it (at least a chunk's heading, at most 256 MB).
// In a scenario: verify verify_cage.exe {copy} caged 4 (run-shards.sh builds it from
// tests/scenarios/verify_cage.args).

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include "avpx_cage.h"
#include "avpx_data_rules.h"
#include "huffman.hpp"      // the game's own packing of a level: HuffmanDecompressChecked, the unpacker its loader uses
#include "given_paths.h"   // GivenFile: the level's path from the command line made whole and checked before it is opened
#include "checker_arguments.h"

// The game's memory call, which its packer (huffman.cpp, built in beside this) names; this program packs nothing, but the packer is in the same file as the
// unpacker, so it is given the game's own plain kind of it (as verify_star_system.cpp gives it)
extern "C" void *AllocMem(size_t size)
{
	return malloc(size);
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

// A packed level (REBCRIF1) made the level it packs, by the game's own unpacker, which refuses a package it can't unpack safely and wholly; the size the
// heading gives is asked first. False: it is packed and doesn't unpack. Bytes that aren't a package are left as they are (true).
static bool UnpackedIfPacked(std::vector<char> *b)
{
	if (b->size() < 8 || memcmp(b->data(), COMPRESSED_RIF_IDENTIFIER, 8) != 0)
	{
		return true;
	}

	int unpackedBytes = 0;

	if (b->size() < sizeof(HuffmanPackage) || b->size() > 256u * 1024u * 1024u)
	{
		return false;
	}

	memcpy(&unpackedBytes, b->data() + offsetof(HuffmanPackage, UncompressedDataSize), sizeof(unpackedBytes));

	if (unpackedBytes < 12 || unpackedBytes > 256 * 1024 * 1024)
	{
		return false;
	}

	char *const unpacked = HuffmanDecompressChecked((HuffmanPackage const *)b->data(), (int)b->size());

	if (!unpacked)
	{
		return false;
	}

	b->assign(unpacked, unpacked + unpackedBytes);
	free(unpacked);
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
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_cage", argc, argv, 3, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	// words it reads by meaning (2026-12-29): a mode word that is none of its words, a number that is none, a group given in part: refused here, before anything is opened (checker_arguments.h)
	for (std::string const &refused : {
		(argc > 2 && (strcmp(argv[2], "caged") == 0) ? checker_arguments::WholeNumber("verify_cage", argc, argv, 3, 0, 1000000) : std::string())
	})
	{
		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc < 3 || (strcmp(argv[2], "caged") == 0 && argc != 4) || (strcmp(argv[2], "uncaged") == 0 && argc != 3) ||
		(strcmp(argv[2], "caged") != 0 && strcmp(argv[2], "uncaged") != 0))
	{
		printf("REFUSED: use verify_cage.exe <level.rif> caged <links> | uncaged\n");
		return 2;
	}

	std::vector<char> b;
	// the level's path made whole and checked by the tests' own GivenFile (given_paths.h): an existing plain file, not a folder or a link, no "..",
	// ending ".rif"; what is opened is the whole path, never the argument
	std::string path, stem;

	if (!GivenFile(argv[1], ".rif", &path, &stem) || !CageLevelBytes(path, &b) || !UnpackedIfPacked(&b) || b.size() < 12 || memcmp(b.data(), "REBINFF2", 8) != 0)
	{
		printf("REFUSED %s: not a level that can be read, packed or plain\n", argv[1]);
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
