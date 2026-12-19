// The test of the rule for the level's own name (openinteng/engine/level/level_own_name.h): the game's rule for a name from a level, or, in the editor's own two folders, the
// game's rule for a custom map's name (the owner, 2026-11-28: "Let Open Inteng open ( )"). Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". No files, no editor.
//   (1) every name that opened before still opens: a stock level, OpenedByEditor/<name>, the view's copy, + and . as level_file_name.h takes them
//   (2) the names the game plays as custom maps open now: base(night), "Kens Co-Op (v2)", 39 letters, in both folders
//   (3) hostile names are still refused: ( ) with no folder or another folder, a folder in the name, going up, a space at either end, a device, 40
//       letters, a '.', nothing after the folder, a folder spelled another way, no name at all
//   (4) THE REASON FOR IT: the old rule alone (LevelFileName_WhyRefused) refuses OpenedByEditor/base(night), which the game lists and plays
//   (5) every letter, one at a time inside a name in OpenedByEditor/: let through exactly when one of the game's two rules takes it
// The double-click open on his path is acceptance-plugin-map's (a copy of a plugin map named base(night)).

#include <stdio.h>
#include <string.h>

#include <string>

#include "level_own_name.h"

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

static void Opens(char const *name)
{
	char const *const refused = LevelOwnName_WhyRefused(name);

	Check(refused == nullptr, std::string("[") + name + "] opens" + (refused ? std::string(" (refused: ") + refused + ")" : ""));
}

static void Refused(char const *name)
{
	Check(LevelOwnName_WhyRefused(name) != nullptr, std::string("[") + name + "] is refused");
}

int main()
{
	setvbuf(stdout, nullptr, _IONBF, 0);

	puts("(1) every name that opened before still opens");
	Opens("Genshd1");
	Opens("OpenedByEditor/Stranded");
	Opens("OpenedByEditor/View/Stranded");
	Opens("OpenedByEditor/hello_sp");
	Opens("OpenedByEditor/a+b.c&d@e");   // not a custom map's name, but level_file_name.h took it, so it opened before and still does

	puts("(2) the game's custom maps' names open now");
	Opens("OpenedByEditor/base(night)");
	Opens("OpenedByEditor/Kens Co-Op (v2)");
	Opens("OpenedByEditor/View/base(night)");
	Opens("OpenedByEditor/(");
	std::string const longest = "OpenedByEditor/" + std::string(kCustomMapNameMost - 2, 'a') + "()";
	Opens(longest.c_str());

	puts("(3) hostile names are still refused");
	Refused("base(night)");                          // ( ) needs one of the editor's own folders: a bare name keeps the old rule
	Refused("Custom/base(night)");                   // not a folder the editor opens from
	Refused("openedbyeditor/base(night)");           // the folder as the editor spells it, and no other way
	Refused("OpenedByEditor/x/base(night)");         // a folder inside the name
	Refused("OpenedByEditor/View/x/base(night)");
	Refused("OpenedByEditor/../base(night)");        // going up
	Refused("OpenedByEditor/..\\base(night)");
	Refused("OpenedByEditor/ base(night)");          // a space at either end, which Windows would take off
	Refused("OpenedByEditor/base(night) ");
	Refused("OpenedByEditor/CON");                   // a device, in any capitals
	Refused("OpenedByEditor/com1");
	Opens("OpenedByEditor/com1(");                   // not a device: Windows keeps COM1 and COM1.<ending>, and the game lists com1( as a custom map
	Refused("OpenedByEditor/base(night).rif");       // a '.' with a ( ): the custom-map rule takes no dot, and the old one no (
	Refused("OpenedByEditor/a:b(");                  // a drive or a stream
	Refused("OpenedByEditor/a*(");
	Refused("OpenedByEditor/a\"(");
	Refused("OpenedByEditor/a\t(");
	Refused("OpenedByEditor/");                      // nothing after the folder
	Refused("OpenedByEditor/View/");
	Refused("");
	Check(LevelOwnName_WhyRefused(nullptr) != nullptr, "no name at all is refused");
	std::string const tooLong = "OpenedByEditor/" + std::string(kCustomMapNameMost - 1, 'a') + "()";
	Refused(tooLong.c_str());                        // 40 letters: more than the game's custom maps take

	puts("(4) the reason for it: the old rule alone refuses what the game plays");
	Check(LevelFileName_WhyRefused("OpenedByEditor/base(night)") != nullptr, "level_file_name.h refuses OpenedByEditor/base(night)");
	Check(CustomMapName_IsSafe("base(night)", kCustomMapNameMost + 1), "and custom_map_name.h takes base(night), as the game lists and plays it");

	puts("(5) every letter inside a name in OpenedByEditor/: through exactly when one of the game's two rules takes it");
	int agreed = 0;

	for (int letter = 1; letter < 256; letter++)
	{
		std::string const map = std::string("a") + (char)letter + "b";
		std::string const name = "OpenedByEditor/" + map;
		bool const through = LevelOwnName_WhyRefused(name.c_str()) == nullptr;
		bool const either = LevelFileName_WhyRefused(name.c_str()) == nullptr || CustomMapName_IsSafe(map.c_str(), kCustomMapNameMost + 1);

		if (through == either)
		{
			agreed++;
		}
		else
		{
			Check(false, "letter " + std::to_string(letter) + ": " + (through ? "let through by neither rule" : "refused though a rule takes it"));
		}
	}

	Check(agreed == 255, "all 255 letters agree (" + std::to_string(agreed) + ")");

	printf("%d checks, %d failed\n", checks, checksFailed);
	puts(checksFailed ? "SOME CHECKS FAILED" : "All checks passed");
	return checksFailed ? 1 : 0;
}
