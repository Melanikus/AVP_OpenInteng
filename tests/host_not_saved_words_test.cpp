// host_not_saved_words_test.cpp: the words the editor says when a save asked for on leaving did not work (openinteng/engine/core/not_saved_words.h), for every shape of
// words a save can give and for HOSTILE ones (Tao 3: the save's words hold a file's name, which comes from a level's path, so any letters and any length can be in them).
// Each row gives the exact words that come out. Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>

#include <string>

#include "not_saved_words.h"

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

// The two parts every answer has, around the reason
static std::string const kHead = "The editor stays open because the level was not saved: ";
static std::string const kWayOut = ". To leave without saving: close the window, then No";

// The words said after a reason cut at the cap (not_saved_words.h kNotSavedMostLetters)
static std::string const kRestInLog = "... (the rest of the words is in the editor's log)";

// cutWanted: the words are longer than the cap, so the caller is told to write the whole words in the log
static void Says(std::string const &saved, std::string const &reasonSaid, std::string const &what, bool cutWanted = false)
{
	bool cut = !cutWanted;   // the opposite of the answer wanted, so an answer never given fails the row
	std::string const said = host::StaysOpenNotSavedWords(saved, &cut);
	bool const ok = said == kHead + reasonSaid + kWayOut && cut == cutWanted;

	Check(ok, what + (ok ? std::string() : " (said " + std::to_string(said.size()) + " letters: \"" + said.substr(0, 200) + "\")"));
}

int main()
{
	// ---- the words a save really gives (editor_main.cpp SaveTheCopy): said whole, as the save returned them, between the two parts
	Says("Not saved: the folder for copies can't be used: the editor couldn't make AVP_OpenInteng (Windows error 3)",
		"Not saved: the folder for copies can't be used: the editor couldn't make AVP_OpenInteng (Windows error 3)", "a plain refusal: the save's words whole, its \"Not saved: \" too");
	Says("Not saved (the file is as it was): the level file was changed on disk by another program",
		"Not saved (the file is as it was): the level file was changed on disk by another program", "a refusal with a note: the save's words whole, the note where the save put it");
	Says("Saved a copy: Invasion-edited.rif", "Saved a copy: Invasion-edited.rif", "words of another shape are said as they are");

	// ---- no words, short words, the prefixes alone: nothing is looked for in them, nothing taken off
	Says("", "", "no words: the two parts alone");
	Says("Not sav", "Not sav", "words shorter than a prefix are said as they are");
	Says("Not saved: ", "Not saved: ", "the plain prefix alone is said as it is");
	Says("Not saved (", "Not saved (", "the noted prefix alone is said as it is");
	Says("Not saved (a): b): c", "Not saved (a): b): c", "HOSTILE: two \"): \" in the words: said as they are");
	Says("Not saved (x): ", "Not saved (x): ", "words that end with \"): \": said as they are");

	// ---- a name from a level's path: a 0 byte, control letters, high bytes
	Says(std::string("Not saved (\0): x", 16), std::string("Not saved (\0): x", 16), "HOSTILE: a 0 byte inside the words is kept as a letter of them, nothing read past the words");
	Says("Not saved (\x01\x7f\xff): \t\n\xfe", "Not saved (\x01\x7f\xff): \t\n\xfe", "HOSTILE: control letters and high bytes are said as they are, nothing dropped or added");

	// ---- THE CAP: at most kNotSavedMostLetters letters of the save's words are said; a longer one is cut there, its rest is in the log (the caller writes it)
	size_t const most = host::kNotSavedMostLetters;
	Says(std::string(most - 1, 'r'), std::string(most - 1, 'r'), "words one letter under the cap: said whole, nothing to the log");
	Says(std::string(most, 'r'), std::string(most, 'r'), "words exactly at the cap: said whole, nothing to the log");
	Says(std::string(most + 1, 'r'), std::string(most, 'r') + kRestInLog, "words one letter over the cap: cut at it, the rest is in the log", true);
	Says("Not saved: " + std::string(100000, 'r'), ("Not saved: " + std::string(100000, 'r')).substr(0, most) + kRestInLog,
		"HOSTILE: words of 100,000 letters: cut at the cap, the rest is in the log", true);

	// ---- THE LONGEST WORDS A REAL SAVE GIVES (the cap's reason, not_saved_words.h): a replace that failed partway names four files (level_save.cpp AfterAFailedReplace),
	// each a whole path at the most the save takes (243 letters), and the longest Windows error number. 1,247 letters: under the cap, said whole
	std::string const path = "C:\\a\\" + std::string(234, 'n') + ".rif";
	std::string const note = "the level file could not be replaced, and nothing was deleted";
	std::string const why = "NOTHING was deleted (Windows error 4294967295): the level file is there, but not as it was: " + path + "; this save is in " + path + ".saving;" +
		" the level as it was before this save is in " + path + ".bak.saving; keep the one you want as " + path;
	std::string const longest = "Not saved (" + note + "): " + why;
	Check(path.size() == 243 && longest.size() == 1247 && longest.size() < most, "the longest real save words are " + std::to_string(longest.size()) + " letters (a path of " +
		std::to_string(path.size()) + "), under the cap of " + std::to_string(most));
	Says(longest, longest, "the longest words a real save gives: said whole, nothing to the log");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
