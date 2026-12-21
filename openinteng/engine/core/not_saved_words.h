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

	inline std::string StaysOpenNotSavedWords(std::string const &saved, bool *cut = nullptr)
	{
		bool const overTheCap = saved.size() > kNotSavedMostLetters;

		if (cut)
		{
			*cut = overTheCap;
		}

		return "The editor stays open because the level was not saved: " + (overTheCap ? saved.substr(0, kNotSavedMostLetters) + "... (the rest of the words is in the editor's log)" : saved) +
			". To leave without saving: close the window, then No";
	}
}
