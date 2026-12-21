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
	inline std::string StaysOpenNotSavedWords(std::string const &saved)
	{
		static char const kPlain[] = "Not saved: ";
		static char const kNoted[] = "Not saved (";
		std::string reason = saved;
		std::string note;

		if (reason.compare(0, sizeof(kPlain) - 1, kPlain) == 0)
		{
			reason.erase(0, sizeof(kPlain) - 1);
		}
		else if (reason.compare(0, sizeof(kNoted) - 1, kNoted) == 0)
		{
			size_t const noteStart = sizeof(kNoted) - 1;                // right after "Not saved ("
			size_t const noteEnd = reason.find("): ", noteStart);       // where the note's "): " starts: noteStart or later, or npos when there is none

			if (noteEnd != std::string::npos)
			{
				note.assign(reason.begin() + noteStart, reason.begin() + noteEnd);   // the letters from the one place to the other
				reason.erase(0, noteEnd + 3);
			}
		}

		return "The editor stays open because the level was not saved: " + reason + (note.empty() ? std::string() : " (" + note + ")") +
			". To leave without saving: close the window, then No";
	}
}
