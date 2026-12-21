// entry_answers.h: ONE WINDOW FOR A WHOLE ENTRY-POINT PASS (issue #199). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHAT inteng DOES: its entry-point pass (FUN_00403d50; Adjacent's Recalculate Entry Points, Module Linking's Exit + New / All Adjacencies, Waypoint's
// Recalculate all) puts up one window per entry that needs a word from the mapper: a Yes / No question for each entry between two modules that don't
// touch ("Warning adjacent modules don't touch ... Would you like to delete the adjacency?"), and an Ok box for each entry whose point fell in no part of
// the adjacent module ("Failed to placed entrypoint in adjacent module"). On Genshd1 (Colony) Exit + New Adjacencies puts up 22 of them in a row.
//
// WHAT OURS DOES NOW: when a pass has two or more such entries, it first puts up ONE window that lists every one of them and offers three choices:
//   - Ask one by one: inteng's own windows, one per entry, exactly as before (Return picks this, so a mapper who presses Return keeps inteng's way);
//   - Keep all: every question answered No (nothing is taken out), as Escape on each question did;
//   - Take out all: every question answered Yes (each entry between modules that don't touch is taken out).
// Escape on the window is Keep all, as Escape on each of inteng's questions was No. In every case a failed entry's point is written all the same, as
// inteng writes it. A pass with only one such entry puts up inteng's own window for it, as before: one window is already one window.
// The window, the rows and the choice are worked out here, away from the editor, so a test can read them (tests/host_entry_answers_test.cpp).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "dialog_box.h"   // DialogFormSpec, DialogWidget, kDialogOk, kDialogEscape

namespace host
{
	// One entry that needs the mapper's word: the two modules' names (as inteng's windows give them, "From X To Y") and why
	struct EntryAsk
	{
		std::string mainName;
		std::string adjacentName;
		bool notTouching = false;     // the two modules don't touch: inteng asks whether to take the entry out
		bool failedToPlace = false;   // the worked-out point lies in no part of the adjacent module: inteng says so in an Ok box
	};

	// What the mapper picked in the window
	enum class EntryAnswersChoice
	{
		AskOneByOne,   // inteng's windows, one per entry
		KeepAll,       // nothing taken out
		TakeOutAll,    // every entry between modules that don't touch taken out
	};

	// The buttons' own answers. Ask one by one is kDialogOk (3), so Return picks it; Escape answers kDialogEscape (1), read as Keep all
	int32_t const kEntryAnswersKeepAll = 4;
	int32_t const kEntryAnswersTakeOutAll = 5;

	// The most rows the window lists; past it, one more row says how many are left out (they are in the editor's log all the same)
	size_t const kEntryAnswersMostRows = 24;

	// The most entries written into the editor's log, one line each; past it, one line says how many more there were. A level's names and lists are HOSTILE
	// INPUT: a crafted one could give hundreds of thousands of entries, and one line each would flood the log
	size_t const kEntryAnswersMostLogged = 2000;

	// From two entries on, the one window comes first; one entry keeps inteng's own window, and none puts up nothing
	bool EntryAnswers_OneWindow(size_t asks);

	// An entry's row: "From X To Y: the modules don't touch", "From X To Y: failed to place", or both reasons. Also the editor's log line for it
	std::string EntryAnswers_Row(EntryAsk const &ask);

	// The window's words above the rows: how many entries, how many of each kind, and what each choice does
	std::vector<std::string> EntryAnswers_Lines(std::vector<EntryAsk> const &asks);

	// The window: its words, the rows (at most kEntryAnswersMostRows, then "... and N more"), and the three buttons under them. widthOf gives a letter's
	// width in the editor's font, fontHeight its line's height (15 if 0 or less). The window is at least inteng's 400 x 200 and grows to hold the
	// longest line. Take out all is OFF (drawn darker, a press does nothing) when no entry is between modules that don't touch: there is nothing to take out.
	// HELD TO THE SCREEN (screenWidth x screenHeight, the area the dialogs are put in the middle of; 0 or less: not held). The names come from the level, so a
	// row can be as wide as a crafted level makes it: the window grows no wider than the screen, and a line that doesn't fit is cut with "..." (the log keeps
	// the whole row). When the rows don't fit the screen's height, fewer are listed and the last row says how many more there are. The three buttons always
	// fit, so the window is never narrower than they need, even on a screen narrower than that
	DialogFormSpec EntryAnswers_Form(std::vector<EntryAsk> const &asks, std::function<int32_t(unsigned char)> const &widthOf, int32_t fontHeight, int32_t screenWidth,
		int32_t screenHeight);

	// The editor's log lines for a pass, each starting "<who>: ": the count, then one line for each entry up to kEntryAnswersMostLogged, then, past it, one
	// line "... N more not logged"
	std::vector<std::string> EntryAnswers_LogLines(std::string const &who, std::vector<EntryAsk> const &asks);

	// The window's answer read as a choice: kDialogOk = Ask one by one, kEntryAnswersTakeOutAll = Take out all, anything else (Keep all, Escape) = Keep all
	EntryAnswersChoice EntryAnswers_ChoiceOf(int32_t answer);
}
