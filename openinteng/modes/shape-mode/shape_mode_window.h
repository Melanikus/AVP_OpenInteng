// shape_mode_window.h: SHAPE MODE'S SLICER WINDOW (step 2). Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// Shape > Slice the shape... opens it. It holds the slicer's settings (openinteng/engine/model/shape_pieces.h SliceSettings): how many pieces, the seed that chooses the planes,
// how far off a piece's middle a plane may pass, the thinnest piece a plane may leave, and whether each cut is closed with caps. Its Slice button cuts the shape
// (ShapeMode_Slice) and the cut lines show yellow on the shape; Another seed makes the next seed's cut. The view stays live behind it, as the sky clock's window's does.
//
// THE NUMBERS TYPED ARE HOSTILE INPUT (Tao 3): digits only, a few of them, then the slicer's own ranges (ShapeMode_Slice); a box that can't be read says so and nothing is cut.

#pragma once

#include <functional>
#include <string>

namespace host
{
	// Opens the window (says on the status line why not when no shape is taken, or the shape can't be cut)
	void ShapeModeWindow_Open();

	// Shape > Pieces...: the stack view's window: the numbers (how many pieces, at how many places, how many in one), and a list of them; the one picked in the list is lit on the shape
	void ShapeModeWindow_OpenPieces();

	// Shape > Apply the new pieces...: the question (what it changes, what it replaces), and on Apply the pieces written into the level
	void ShapeModeWindow_OpenApply();

	// Shape > Remove the pieces...: the question (what the shape holds, which objects use it, what the game then does), and on Remove the pieces taken out of the level
	void ShapeModeWindow_OpenRemove();

	// CUT PIECES NOT APPLIED: the question asked before Shape Mode is left or the editor is closed with cut pieces (or hand edits of the shape's own) that are not in the level. In plain words: what is not in the
	// level, what Apply would do (the Apply question's own words, which say what it replaces and which objects it reaches), and the three answers: Apply (puts them in, then goes on), Leave out (throws them away
	// and goes on) and Go back (stays). Nothing is applied without the mapper's yes. then(true): go on with what was asked (after an Apply that worked, or a Leave out); then(false): stay (Go back, Esc, or an Apply
	// that was refused). When nothing is unapplied then(true) is called at once and no window is made. Each answer is one line in the editor's log.
	enum class ShapeModeWhen
	{
		LeavingShapeMode,
		ClosingTheEditor,
	};

	bool ShapeModeWindow_AskUnapplied(ShapeModeWhen when, std::function<void(bool)> const &then);   // false: the question could not be asked (dialogs.h: the window was refused), and then is never called

	// WHAT THE GAME WOULD ALSO DO (Play on a track object): the notes ShapeMode_PlayNotesForWindow gives, one line of reasons to a clause, when they are too long for the status line (which cuts what is wider than
	// its room). A plain message with an OK; the level behind is as it was
	void ShapeModeWindow_OpenPlayNotes(std::string const &notes);
}
