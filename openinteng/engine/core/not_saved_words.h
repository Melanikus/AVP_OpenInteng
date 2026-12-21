// not_saved_words.h: the words the editor says when a save asked for on leaving did not work, so it stays open. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// Two callers say them (editor_main.cpp): the hub's File > Quit, which saves a changed level before it ends, and Yes to the window close's "Save changes?". Both show them
// in a message box, as the hub draws no status line (status_words.h). They are here, on their own, so a test can give them every shape of words a save can say, and the
// hostile ones: the save's words hold a file's name, which comes from a level's path.
#pragma once

#include <string>

namespace host
{
	// The save's own reason is said once: its "Not saved: " or "Not saved (<note>): " is taken off (else the words nest: "not saved (Not saved: ...)"), and its note
	// follows the reason. Then the way out, since a save that keeps failing must never shut a person in: the window's close asks "Save changes?", and No closes
	// without saving. Words of any other shape are said as they are, between the same two parts.
	//
	// THE CAP (2026-12-21, OURS, Tao 3: the words hold whole paths, and a path comes from where a level is): at most kNotSavedMostLetters letters of the save's words are
	// said. The longest words a real save gives are 1,247 letters: a replace that failed partway names four files (level_save.cpp, AfterAFailedReplace), each a whole
	// path at the most the save takes (243 letters: the level's path, its ".saving", its ".bak.saving", the level's path again), with their words and the longest
	// Windows error number. 1,600 leaves 353 letters for words that grow. Longer words are cut at the cap, "... (the rest of the words is in the editor's log)" is said
	// after what is kept, and *cut tells the caller to write the whole words in the log (host_not_saved_words_test has the rows: at the cap, one under, one over, 100,000)
	size_t const kNotSavedMostLetters = 1600;

	inline std::string StaysOpenNotSavedWords(std::string const &saved, bool *cut = nullptr)
	{
		static char const kPlain[] = "Not saved: ";
		static char const kNoted[] = "Not saved (";
		bool const overTheCap = saved.size() > kNotSavedMostLetters;
		std::string reason = overTheCap ? saved.substr(0, kNotSavedMostLetters) : saved;   // from here on, at most kNotSavedMostLetters letters
		std::string note;

		if (cut)
		{
			*cut = overTheCap;
		}

		if (reason.compare(0, sizeof(kPlain) - 1, kPlain) == 0)
		{
			reason.erase(0, sizeof(kPlain) - 1);
		}
		else if (reason.compare(0, sizeof(kNoted) - 1, kNoted) == 0)
		{
			size_t const noteStart = sizeof(kNoted) - 1;                // right after "Not saved ("
			size_t const noteEnd = reason.find("): ", noteStart);       // where the note's "): " starts: noteStart or later, or npos when there is none

			// a note's end inside the words kept is under the cap (npos, none found, is far above it): every place counted from it below stays under the cap plus 3
			if (noteEnd < kNotSavedMostLetters)
			{
				note.assign(reason.begin() + noteStart, reason.begin() + noteEnd);   // the letters from the one place to the other
				reason.erase(0, noteEnd + 3);
			}
		}

		return "The editor stays open because the level was not saved: " + reason + (overTheCap ? "... (the rest of the words is in the editor's log)" : "") +
			(note.empty() ? std::string() : " (" + note + ")") + ". To leave without saving: close the window, then No";
	}
}
