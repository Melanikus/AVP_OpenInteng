// The test of the name Export map gives a level's tree (openinteng/engine/files/export_map_name.h): the level's own name, kept as the game's custom maps list it, or refused
// saying why (the owner, 2026-11-28: "The game's rule, never rename"). Written 2026-11-28 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code". No files, no editor.
//   (1) KEPT letter for letter: a stock level, an Open-with copy's name, a whole path with ".RIF", spaces, - _ ( ), 39 letters
//   (2) REFUSED, each with its own reason: 40 letters, a space at either end, a '.', a '+', a '&', CON, com1, LPT9, nothing left
//   (3) every answer agrees with the game's own CustomMapName_IsSafe (custom_map_name.h) on the same name
// RED FIRST: on the cut-to-25 code (export_map.cpp ExportMap_LevelPart before 11-28) "Kens Co-Op v2" came back "Kens_Co_Op_v2" and 40 letters came back 25.

#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "custom_map_name.h"
#include "export_map_name.h"

static int checks = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

int main()
{
	setvbuf(stdout, nullptr, _IONBF, 0);
	puts("(1) kept letter for letter");

	struct Kept
	{
		char const *file;
		char const *name;
	};

	std::string const thirtyNine(39, 'k');

	std::vector<Kept> const kept = {
		{ "Invasion", "Invasion" },
		{ "OpenedByEditor/hello_sp", "hello_sp" },
		{ "C:\\maps\\Kens Co-Op v2.RIF", "Kens Co-Op v2" },
		{ "Custom\\Base (night).rif", "Base (night)" },
		{ "x_y-z.Rif", "x_y-z" },
		{ thirtyNine.c_str(), thirtyNine.c_str() },
	};

	for (Kept const &k : kept)
	{
		std::string name, why;
		bool const taken = host::ExportMap_LevelName(k.file, &name, &why);

		Check(taken && name == k.name && why.empty(), std::string("\"") + k.file + "\" -> \"" + name + "\"" + (why.empty() ? "" : " (" + why + ")"));
	}

	puts("(2) refused, each with its reason");

	struct Refused
	{
		std::string file;
		char const *because;
	};

	std::vector<Refused> const refused = {
		{ std::string(40, 'k'), "40 letters, more than the 39" },
		{ " lead", "starts or ends with a space" },
		{ "trail .rif", "starts or ends with a space" },
		{ "v1.2", "holds '.'" },
		{ "a+b", "holds '+'" },
		{ "tom&jerry", "holds '&'" },
		{ "CON", "one Windows keeps for a device" },
		{ "maps/com1.rif", "one Windows keeps for a device" },
		{ "LPT9", "one Windows keeps for a device" },
		{ ".rif", "leaves no name" },
		{ "", "leaves no name" },
	};

	for (Refused const &r : refused)
	{
		std::string name = "left over", why;
		bool const taken = host::ExportMap_LevelName(r.file, &name, &why);

		Check(!taken && name.empty() && why.find(r.because) != std::string::npos, "\"" + r.file + "\": refused (" + why + ")");
	}

	puts("(3) the game's own rule agrees on every name");

	bool agrees = true;

	for (Kept const &k : kept)
	{
		std::string name, why;

		agrees = agrees && host::ExportMap_LevelName(k.file, &name, &why) && CustomMapName_IsSafe(name.c_str(), name.size() + 1);
	}

	for (Refused const &r : refused)
	{
		std::string level = r.file, name, why;
		size_t const slash = level.find_last_of("\\/");

		level = slash == std::string::npos ? level : level.substr(slash + 1);
		level = level.size() >= 4 && _stricmp(level.c_str() + level.size() - 4, ".rif") == 0 ? level.substr(0, level.size() - 4) : level;
		agrees = agrees && !host::ExportMap_LevelName(r.file, &name, &why) && !CustomMapName_IsSafe(level.c_str(), level.size() + 1);
	}

	Check(agrees, "every kept name is one CustomMapName_IsSafe takes, every refused one is one it refuses");
	Check(host::ExportMap_LevelName("x", nullptr, nullptr), "no room for the answers: still answers (\"x\" taken)");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
