// The test for openinteng/modes/shape-mode/shape_mode_help.cpp: Shape Mode's Mode > Help table. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: the help says what each item of the Shape menu does. A help that can fall behind its menu is worse than none (an item with no row; a row for an item that was renamed or taken out).
// So this holds the two together, from the menu's own table (inteng_menus.cpp, made by tools/make-inteng-menus.js): every item of the Shape menu has a row, in the menu's order and by the
// item's exact name; every row names an item that exists; no row is empty; and the Mode menu holds Help beside Exit. An item added to the Shape menu adds its row in the same commit.
// It runs none of the editor.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <set>
#include <string>

#include "inteng_menus.h"
#include "shape_mode_help.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

int main()
{
	// Shape Mode is found by its name, wherever it stands: a screen added after it (Weather was) moves no row of this test
	int shapeAt = -1;

	for (int s = 0; s < kIntengScreenCount; s++)
	{
		if (strcmp(kIntengScreens[s].name, "Shape Mode") == 0)
		{
			shapeAt = s;
		}
	}

	Check(shapeAt >= 0, "a screen is named Shape Mode");

	if (shapeAt < 0)
	{
		printf("SOME CHECKS FAILED\n");
		return 1;
	}

	IntengScreen const &shape = kIntengScreens[shapeAt];

	Check(shape.count == 2 && strcmp(shape.menus[0].title, "Shape") == 0 && strcmp(shape.menus[1].title, "Mode") == 0, "Shape Mode has the Shape menu and the Mode menu");

	IntengMenu const &menu = shape.menus[0];
	std::vector<host::ShapeModeHelpRow> const &rows = host::ShapeModeHelp_Rows();

	printf("  (%d items in the Shape menu, %d rows in the help)\n", (int)menu.count, (int)rows.size());

	// every item has a row, in the menu's order, by its exact name
	for (int i = 0; i < menu.count; i++)
	{
		bool const row = (size_t)i < rows.size() && strcmp(rows[(size_t)i].entry, menu.items[i].name) == 0;

		Check(row, std::string("the Shape menu's item ") + std::to_string(i + 1) + " \"" + menu.items[i].name + "\" has the help row at its place" + (row || (size_t)i >= rows.size() ? "" : (std::string(": the row there is \"") + rows[(size_t)i].entry + "\"")));
	}

	// every row names an item that exists, once
	std::set<std::string> seen;

	for (host::ShapeModeHelpRow const &row : rows)
	{
		bool exists = false;

		for (int i = 0; i < menu.count; i++)
		{
			exists = exists || strcmp(row.entry, menu.items[i].name) == 0;
		}

		Check(exists, std::string("the help row \"") + row.entry + "\" names an item of the Shape menu");
		Check(seen.insert(row.entry).second, std::string("and no other row has that name"));
		Check(row.does && *row.does && row.changes && *row.changes, std::string("and it says what it does and whether it changes the level"));
	}

	Check((size_t)menu.count == rows.size(), "as many rows as items");
	Check(host::ShapeModeHelp_Keys() && *host::ShapeModeHelp_Keys(), "the keys' line is there");

	// Mode > Help beside Exit
	IntengMenu const &mode = shape.menus[1];

	Check(mode.count == 2 && mode.items[0].work == IntengWork::ExitMode && strcmp(mode.items[1].name, "Help") == 0 && mode.items[1].command == 0x736c && mode.items[1].work == IntengWork::ShapeMode,
		"the Mode menu holds Exit and then Help (0x736c), which Shape Mode does");

	printf("%s\n", checksFailed == 0 ? "All checks passed" : "SOME CHECKS FAILED");
	return checksFailed == 0 ? 0 : 1;
}
