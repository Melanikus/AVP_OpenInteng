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
	// ---- the words a save really gives (editor_main.cpp SaveTheCopy)
	Says("Not saved: the folder for copies can't be used: the editor couldn't make AVP_OpenInteng (Windows error 3)",
		"the folder for copies can't be used: the editor couldn't make AVP_OpenInteng (Windows error 3)", "a plain refusal: its \"Not saved: \" goes, the reason is said once");
	Says("Not saved (the file is as it was): the level file was changed on disk by another program",
		"the level file was changed on disk by another program (the file is as it was)", "a refusal with a note: the prefix goes, the note follows the reason");
	Says("Saved a copy: Invasion-edited.rif", "Saved a copy: Invasion-edited.rif", "words of another shape are said as they are");

	// ---- the prefixes alone, cut short, or not quite the prefix
	Says("", "", "no words: the two parts alone");
	Says("Not sav", "Not sav", "words shorter than either prefix are said as they are");
	Says("Not saved: ", "", "the plain prefix and nothing after it: an empty reason");
	Says("Not saved:", "Not saved:", "the plain prefix without its space is not the prefix: said as it is");
	Says("Not saved (", "Not saved (", "the noted prefix alone, with no \"): \" after it: said as it is");

	// ---- the note's end ("): ") missing, empty, twice, or at the very end
	Says("Not saved (the file is as it was", "Not saved (the file is as it was", "HOSTILE: a note with no closing \"): \" is said as it is, nothing cut");
	Says("Not saved (x)", "Not saved (x)", "HOSTILE: a closing bracket with no colon after it is no note's end: said as it is");
	Says("Not saved (): ", "", "an empty note and an empty reason: neither is said");
	Says("Not saved (): x", "x", "an empty note: no empty brackets after the reason");
	Says("Not saved (a): b): c", "b): c (a)", "HOSTILE: two \"): \": the note ends at the first, the rest is the reason");
	Says("Not saved ((the file is as it was)): x", "x ((the file is as it was))", "HOSTILE: a bracket inside the note: the note ends at the first \"): \"");
	Says("Not saved (x): ", " (x)", "the note's end at the very end of the words: an empty reason, then the note");

	// ---- a name from a level's path: a 0 byte, control letters, high bytes, great lengths
	Says(std::string("Not saved (\0): x", 16), "x (" + std::string(1, '\0') + ")", "HOSTILE: a 0 byte inside the note is kept as a letter of it, nothing read past the words");
	Says(std::string("Not sa\0ved (x): y", 17), std::string("Not sa\0ved (x): y", 17), "HOSTILE: a 0 byte inside the prefix makes it no prefix: said as it is");
	Says("Not saved (\x01\x7f\xff): \t\n\xfe", "\t\n\xfe (\x01\x7f\xff)", "HOSTILE: control letters and high bytes are moved as they are, nothing dropped or added");

	// ---- THE CAP: at most kNotSavedMostLetters letters of the save's words are said; a longer one is cut there, its rest is in the log (the caller writes it)
	size_t const most = host::kNotSavedMostLetters;
	size_t const plain = std::string("Not saved: ").size();
	Says("Not saved: " + std::string(most - plain - 1, 'r'), std::string(most - plain - 1, 'r'), "words one letter under the cap: said whole, nothing to the log");
	Says("Not saved: " + std::string(most - plain, 'r'), std::string(most - plain, 'r'), "words exactly at the cap: said whole, nothing to the log");
	Says("Not saved: " + std::string(most - plain + 1, 'r'), std::string(most - plain, 'r') + kRestInLog, "words one letter over the cap: cut at it, the rest is in the log", true);
	Says("Not saved: " + std::string(100000, 'r'), std::string(most - plain, 'r') + kRestInLog, "HOSTILE: a reason of 100,000 letters: cut at the cap, the rest is in the log", true);
	Says("Not saved (" + std::string(100000, 'n') + "): y", "Not saved (" + std::string(most - plain, 'n') + kRestInLog,
		"HOSTILE: a note of 100,000 letters: its end is past the cap, so the words kept are said as they are, cut", true);
	Says("Not saved (" + std::string(100000, 'n'), "Not saved (" + std::string(most - plain, 'n') + kRestInLog, "HOSTILE: 100,000 letters with no note's end: cut at the cap", true);
	// the note's "): " ends one letter before the cap, so one letter of the reason is kept
	std::string const noteInside(most - plain - 3 - 1, 'n');
	Says("Not saved (" + noteInside + "): " + std::string(10, 'y'), "y" + kRestInLog + " (" + noteInside + ")",
		"a note that ends just inside the cap: the note is kept whole, the reason after it is cut", true);
	Says("Not saved (" + std::string(most - plain - 2, 'n') + "): y", "Not saved (" + std::string(most - plain - 2, 'n') + ")" + ":" + kRestInLog,
		"HOSTILE: a note whose end straddles the cap: no note's end in the words kept, they are said as they are, cut", true);

	// ---- THE LONGEST WORDS A REAL SAVE GIVES (the cap's reason, not_saved_words.h): a replace that failed partway names four files (level_save.cpp AfterAFailedReplace),
	// each a whole path at the most the save takes (243 letters), and the longest Windows error number. 1,247 letters: under the cap, said whole
	std::string const path = "C:\\a\\" + std::string(234, 'n') + ".rif";
	std::string const note = "the level file could not be replaced, and nothing was deleted";
	std::string const why = "NOTHING was deleted (Windows error 4294967295): the level file is there, but not as it was: " + path + "; this save is in " + path + ".saving;" +
		" the level as it was before this save is in " + path + ".bak.saving; keep the one you want as " + path;
	std::string const longest = "Not saved (" + note + "): " + why;
	Check(path.size() == 243 && longest.size() == 1247 && longest.size() < most, "the longest real save words are " + std::to_string(longest.size()) + " letters (a path of " +
		std::to_string(path.size()) + "), under the cap of " + std::to_string(most));
	Says(longest, why + " (" + note + ")", "the longest words a real save gives: said whole, nothing to the log");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
