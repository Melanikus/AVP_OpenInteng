// See shape_mode_help.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_mode_help.h"

namespace host
{
	namespace
	{
		// The table as the mapper gave it back, row for row, with the one rename he asked for after (the pieces that overlap: "Display overlapping shapes"). The entry is the Shape menu's
		// item name, exactly (the test holds them together). The slicer's row has one sentence more, ours (2026-12-18): what the window's "Close an open shape's cuts too" box does, kept
		// to one line of the table so the table stays two pages (the slicer's own words say the rest after each slice).
		std::vector<ShapeModeHelpRow> const kRows =
		{
			{ "Reset the view", "Puts the camera back to the starting view of the shape.", "No" },
			{ "Show the pieces in place", "Switches between the whole shape and the pieces it already has in the level, each at its own place.", "No" },
			{ "Slice the shape...", "Opens the slicer's window, where you set how the shape is cut. The cut lines are drawn on the shape. Same numbers and seed always give the same pieces. "
				"Close an open shape's cuts too: fills them where it is solid.", "No" },
			{ "Show the new pieces", "Switches between the shape and the slicer's new pieces, pulled apart a little so you can see them.", "No" },
			{ "Textures", "Textures on, or flat tints so each piece is told apart.", "No" },
			{ "Pieces...", "The list of the shape's own pieces: how many, at how many places, how many share one place, repeated sets. Clicking a row lights that piece.", "No" },
			{ "Display overlapping shapes", "Pieces that share one place are drawn side by side instead of on top of each other (the 95-piece rocket).", "No" },
			{ "Play the break (P)", "Breaks the object as the game does, in its room, with its explosion and the game's own physics. Works on the game's inanimate objects and on destroyable track objects (a plain track object is never destroyed: Play says so). For a track object the status also says what the game would do in a level that Play cannot show: the destruct target it tells (Play does not tell it) and what follows it. If you have sliced, it plays the new pieces as a trial. Afterwards everything is as it was.", "No" },
			{ "Apply the new pieces...", "Asks first, then writes the slicer's pieces into the level as the shape's own. It replaces any pieces or fragment type the shape had, and affects every object using that shape. On an outside shape the level remembers the pieces, so opening it again does not bring the shape file's back.", "Yes" },
			{ "Remove the pieces...", "Asks first, then takes the shape's own pieces (or its link to a fragment type) out of the level, whether they came with the game or from an Apply. The object then breaks with no pieces. It affects every object using that shape. On an outside shape the level remembers the removal.", "Yes" },
			{ "Put the applied pieces back", "Undoes the last Apply or Remove, while nothing else was changed since.", "Yes (undo)" },
			{ "Edit the pieces (gizmo)", "Click a piece to pick it; arrows move its place, rings turn it (Shift snaps to 15 degrees), Esc gives up a drag. Works on the shape's own pieces and on sliced ones. Nothing is written before Apply.", "No, until Apply" },
			{ "Delete the picked piece", "Deletes the piece you picked with the gizmo (the Delete key does the same), from the shape's own pieces or the sliced ones. Nothing is written before Apply; leaving Shape Mode without applying brings it back.", "No, until Apply" },
		};
	}

	std::vector<ShapeModeHelpRow> const &ShapeModeHelp_Rows()
	{
		return kRows;
	}

	char const *ShapeModeHelp_Keys()
	{
		return "Keys on the screen: right mouse drags the camera round, A nearer, Z farther, P plays.";
	}
}
