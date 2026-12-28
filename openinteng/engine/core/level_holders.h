// level_holders.h: WHAT EACH SCREEN HOLDS OF THE OPEN LEVEL, asked before the level goes (the window's close, and every reopen: level_reopen.h LevelReopen_MayGo). Written 2026-12-27
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no editor state, no game header, no window;
// tests/host_level_holders_test.cpp runs every row of it.
//
// THE RULE: before the editor closes, every screen and sub-mode is asked what it holds that is not yet in the level's bytes (a flown object's new place, a
// track being edited, a changed list). If anything is held, or the bytes changed, ONE question names all of it. Yes writes each thing as its own Exit would,
// then saves; No closes and says what was not written; Cancel keeps the editor open. Each screen answers for itself: the close knows no screen by name, only
// the rows of one table.
//
// A ROW (LevelHolder):
//   who          its name, for the log and the tests ("Track Editing")
//   holds        whether it holds something NOW, and the words for it ("the track you are editing"). Read from the holder's own state, never from which
//                screen is shown: a flight left over on another screen is still found
//   write        how its work goes into the level's bytes: the very function its own Exit calls, never a second way to write it. It may ask its own
//                questions; it calls back exactly once, done or refused with words. A row with no write holds the level without work to write (a run, a
//                loop): the close does not list it, the reopen waits on it
//   tellsOnly    its line is in the question and there is nothing to write: work that cannot be kept, said so that it is never lost without a word
//   asksItself   it has a question of its own with its own answers, asked before the common one (Shape Mode's cut pieces): the common question does not list it
// The table's order is the order of writing: a sub-mode before its screen.
#pragma once

#include <stddef.h>

#include <functional>
#include <string>
#include <vector>

namespace host
{
	// A row's write calls this exactly once: ok, or refused with the words that say why
	using LevelHolderDone = std::function<void(bool ok, std::string const &words)>;

	struct LevelHolder
	{
		char const *who = "";
		std::function<bool(std::string *what)> holds;
		std::function<void(LevelHolderDone const &then)> write;
		bool tellsOnly = false;
		bool asksItself = false;
	};

	// One thing held: its row's place in the table, and the words it gave
	struct LevelHeld
	{
		size_t row = 0;
		std::string what;
	};

	// WHAT THE CLOSE LISTS: the rows that hold now and have work to write or to tell, in the table's order, each with its words. Left out: a row that asks
	// itself (it is asked before), a row with no write that only holds the level, and a row with no holds at all
	std::vector<LevelHeld> LevelHolders_Unwritten(std::vector<LevelHolder> const &rows);

	// WHAT A REOPEN WAITS ON: the first row that holds anything, work or not, in the table's order: its who and its words. False when none holds
	bool LevelHolders_First(std::vector<LevelHolder> const &rows, std::string *who, std::string *what);

	// THE QUESTION'S WORDS. Nothing held: `plain`, as the question is asked today. Else "Not written yet:", one line for each thing held, then a line for the
	// level's own changes when its bytes changed, then `answers` (what each answer does)
	std::string LevelHolders_Words(std::vector<LevelHeld> const &held, bool levelChanged, std::string const &plain, std::string const &answers);

	// YES: each held row written in the table's order, the next only from the callback of the one before (a write may wait for its own question's answer).
	// A row that holds nothing any more by its turn, and a row that only tells, is passed by. The first refusal stops the chain: done(false, its words). All
	// written: done(true, ""). done is called exactly once; a callback a write calls twice is taken once. The rows are COPIED: the caller's table may be gone
	// before the last callback comes
	void LevelHolders_WriteAll(std::vector<LevelHolder> const &rows, std::vector<LevelHeld> const &held, LevelHolderDone const &done);

	// YES AS IT IS MEANT, "write my work": what holds AT THE ANSWER, taken again (LevelHolders_Unwritten) and written as LevelHolders_WriteAll does. A row that began
	// to hold while the question was up (an object Gravity set falling after it was asked) is written too, never lost without a word (the review of 2026-12-27)
	void LevelHolders_WriteWhatHolds(std::vector<LevelHolder> const &rows, LevelHolderDone const &done);
}
