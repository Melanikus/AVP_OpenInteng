// shape_mode_help.h: SHAPE MODE'S HELP (Mode > Help): what each item of the Shape menu does, and whether it changes the level. Written 2026-12-18 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. A mapper using Shape Mode asked for "what each option in the menu for shape does" as a table (menu entry and explanation), then: "Put this under mode - help". The table
// is the mapper's: its words were given to the mapper, who pasted them back (AvP-docs/director/shape-mode-help-table-20261218.md, 2026-12-18 09:2x). Mode > Help opens a window with it, a page at a
// time when it does not fit, closed with Esc or its button. It changes nothing.
//
// ONE PLACE FOR THE TEXT. The rows are in shape_mode_help.cpp, one for each item of the Shape menu, in the menu's order, by the item's own name. tests/host_shape_mode_help_test.cpp
// holds the two together: every item of the Shape menu has a row, and every row names an item that exists, so the help can never fall behind the menu. An item added to the Shape menu adds its
// row in the same commit, or that test fails.

#pragma once

#include <vector>

namespace host
{
	// One row of the table: the menu entry's name as the menu holds it, what it does, and whether it changes the level (words)
	struct ShapeModeHelpRow
	{
		char const *entry;
		char const *does;
		char const *changes;
	};

	// The table, in the Shape menu's order
	std::vector<ShapeModeHelpRow> const &ShapeModeHelp_Rows();

	// The line of keys the screen takes (below the table)
	char const *ShapeModeHelp_Keys();

	// The window (shape_mode_help_window.cpp): the table laid out in columns, paged when it is long, Esc or Close shuts it. Says nothing and changes nothing.
	void ShapeModeHelp_Open();
}
