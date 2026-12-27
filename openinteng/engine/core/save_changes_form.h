// save_changes_form.h: "SAVE CHANGES?" (asked for on 2026-12-08, after an edit in Sky Map was lost: "we should ask user 'Save Changes?' Like strategy
// mode when leaving star map"). The question the editor asks when it is left with changes to the level that are not saved: leaving Sky Map (its
// Mode > Exit), and closing the editor's window. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
//
// WHY IT ASKS: Sky Map's edits (its star system, its home, its pulsar, an air) are kept in the level the editor holds, and the file changes only
// when the level is saved; closing the window saved nothing and asked nothing, so a night's edit could be lost unsaid. Every other mode's Exit
// saves the level itself (inteng's FUN_004719e0), and Strategy Data asks "Would you like to save first?" (inteng's Yes / No box, FUN_00474a40).
// THE THREE ANSWERS, inteng's box with a Cancel as All stock maps asks it (all_stock_maps_ui.h, "Save your level first?"): Yes saves (the
// editor's own save), No goes on without saving and says so, Cancel goes nowhere. Each one is said in the words, so No never loses work unsaid
// (the rule for questions, 2026-11-23: short, plain, one question, what each answer does). The buttons are one word each.

#pragma once

#include <stdint.h>

#include <functional>
#include <string>

#include "dialogs.h"

namespace host
{
	enum class SaveChangesWhen
	{
		LeavingSkyMap,      // Sky Map's Mode > Exit
		ClosingTheEditor,   // the window's close (its X, Alt + F4)
	};

	char const kSaveChangesTitle[] = "Save changes?";

	// The question's words for when it is asked (what each answer does then)
	std::string SaveChanges_Words(SaveChangesWhen when);

	// THE CLOSE'S QUESTION WHEN A SCREEN HOLDS WORK NOT WRITTEN (level_holders.h): the title's line, then `notWritten` (LevelHolders_Words' list: "Not written yet:" and one
	// line for each thing), then what each answer does with them. With nothing held the close asks SaveChanges_Words(ClosingTheEditor) instead, as before
	std::string SaveChanges_HeldWords(std::string const &notWritten);

	// What each answer does with the things held, for LevelHolders_Words (its `answers`)
	std::string SaveChanges_HeldAnswers();

	// The form: the words (SaveChanges_Words' or SaveChanges_HeldWords') wrapped to the box, then Yes (kDialogOk), No (kDialogNo) and Cancel (kDialogEscape): one box
	// and one layout, whatever is asked. widthOf: a letter's width in the dialogs' own letters; fontHeight: their line's height
	DialogFormSpec SaveChanges_FormOf(std::string const &words, std::function<int32_t(unsigned char)> const &widthOf, int32_t fontHeight);
}
