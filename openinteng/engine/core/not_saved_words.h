// not_saved_words.h: the words the editor says when a save asked for on leaving did not work, so it stays open. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// Two callers say them (editor_main.cpp): the hub's File > Quit, which saves a changed level before it ends, and Yes to the window close's "Save changes?". Both show them
// in a message box, as the hub draws no status line (status_words.h). Hierarchy mode says its own the same way (HierarchyNotSavedWords, below). They are here, on their own, so a test can give them every shape of words a save can say, and the
// hostile ones: the save's words hold a file's name, which comes from a level's path.
#pragma once

#include <string>

namespace host
{
	// The save's own words are said WHOLE, as the save returned them: nothing is looked for in them, taken off or moved (2026-12-21, OURS: so no place in
	// words that come from a file is ever counted). So a refusal reads "...was not saved: Not saved: <reason>". Then the way out, since a save that keeps failing
	// must never shut a person in: the window's close asks "Save changes?", and No closes without saving.
	//
	// THE CAP (2026-12-21, OURS, Tao 3: the words hold whole paths, and a path comes from where a level is): at most kNotSavedMostLetters letters of the save's words are
	// said. The longest words a real save gives are 1,247 letters: a replace that failed partway names four files (level_save.cpp, AfterAFailedReplace), each a whole
	// path at the most the save takes (243 letters: the level's path, its ".saving", its ".bak.saving", the level's path again), with their words and the longest
	// Windows error number. 1,600 leaves 353 letters for words that grow. Longer words are cut at the cap, "... (the rest of the words is in the editor's log)" is said
	// after what is kept, and *cut tells the caller to write the whole words in the log (host_not_saved_words_test has the rows: at the cap, one under, one over, 100,000)
	size_t const kNotSavedMostLetters = 1600;

	// WHERE THE CAP CUTS (2026-12-21, OURS). The words are bytes, and on Linux a path's letters are UTF-8, so byte 1,600 can fall INSIDE a letter of two to four bytes. The editor's
	// text drawers read one byte at a time and decode nothing (a byte over 126 is drawn as a "?" or not at all), so a split letter could not make them read past the words; it would
	// still leave half a letter in what is said and in the log's copy of it. So when the cut falls inside a letter, meaning a letter that starts before the cut and has a second byte after it, the cut moves back to where that letter starts (the bytes before the cut say where it starts; the bytes after it are only looked at for one second byte, not read to the end of the letter).
	// It looks at most three bytes back and only at the bytes round the cut; a first byte that no second byte follows, or a run of second bytes with no first byte, is no letter, and the cut
	// stays at the cap (it never walks back through such a run). Where a letter's bytes are single letters of a code page (Windows' own), this can move the cut back by up to three letters.
	inline size_t NotSavedCutAt(std::string const &saved)
	{
		size_t cut = kNotSavedMostLetters;

		if (saved.size() <= cut)
		{
			return saved.size();
		}

		auto const isSecondByte = [](char c) { return ((unsigned char)c & 0xC0) == 0x80; };

		if (!isSecondByte(saved[cut]))
		{
			return cut;   // the cut falls between letters
		}

		for (size_t back = 1; back <= 3 && back <= cut; back++)
		{
			unsigned char const first = (unsigned char)saved[cut - back];

			if (isSecondByte((char)first))
			{
				continue;   // still inside the letter: look one byte further back
			}

			size_t const length = first >= 0xF0 && first <= 0xF4 ? 4 : first >= 0xE0 && first <= 0xEF ? 3 : first >= 0xC2 && first <= 0xDF ? 2 : 0;

			// a first byte whose letter reaches past the cut is a letter the cut splits: the cut moves to where it starts. Any other byte here (an ordinary letter, a first byte
			// whose letter is already complete) means the second byte after the cut belongs to nothing: the cut stays
			return length > back ? cut - back : cut;
		}

		return cut;
	}

	inline std::string StaysOpenNotSavedWords(std::string const &saved, bool *cut = nullptr)
	{
		bool const overTheCap = saved.size() > kNotSavedMostLetters;
		size_t const keptLetters = overTheCap ? NotSavedCutAt(saved) : saved.size();

		if (cut)
		{
			*cut = overTheCap;
		}

		return "The editor stays open because the level was not saved: " + (overTheCap ? saved.substr(0, keptLetters) + "... (the rest of the words is in the editor's log)" : saved) +
			". To leave without saving: close the window, then No";
	}

	// A SAVE'S WORDS THAT SAY IT HAPPENED. What the editor's save (editor_commands.cpp, SaveTheCopy, and no other function) says after a save that worked starts with "Saved": "Saved: <file> | ...",
	// or a hidden run's "Saved a copy: <file>". EVERYTHING ELSE is a save that did not happen: each of its refusals ("Not saved: <why>", "Not saved (<what>): <why>"), and no words at all too, so a
	// way out of the save that nobody gave words to is never taken for a save. Only the start is looked at: the rest holds a file's name, a stranger's, and nothing is searched for in it
	inline bool SaveWordsSaySaved(std::string const &saved)
	{
		return saved.compare(0, 5, "Saved") == 0;
	}

	// HIERARCHY MODE'S (2026-12-31, GitHub #289). Its screen draws no status line, and neither does the first screen its Exit goes to (as in inteng), so a save asked for there (Return, or Mode > Exit)
	// that did not happen was told to nobody: a mark set on a weapon's movement was simply not in the file. Now a message box says it. The save's own words are said whole, under the same cap
	// and the same cut as above. keptInTheLevel: the mode worked on the level the editor holds (editor_main.cpp, HierarchyModelFile), so the changes are still there, and the words say where to try again.
	inline std::string HierarchyNotSavedWords(std::string const &saved, bool keptInTheLevel, bool *cut = nullptr)
	{
		bool const overTheCap = saved.size() > kNotSavedMostLetters;
		size_t const keptLetters = overTheCap ? NotSavedCutAt(saved) : saved.size();

		if (cut)
		{
			*cut = overTheCap;
		}

		// the save's own words already begin "Not saved": they are not said twice. A save that gave no words is said so
		return "Hierarchy mode: " + (saved.empty() ? std::string("Not saved: the save gave no reason") : overTheCap ? saved.substr(0, keptLetters) + "... (the rest of the words is in the editor's log)" : saved) +
			(keptInTheLevel ? ". The changes are still in the editor: File > Save on the first screen tries again" : "");
	}
}
