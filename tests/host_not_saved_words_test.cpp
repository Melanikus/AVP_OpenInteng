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

	// ---- A CUT NEVER SPLITS A LETTER (2026-12-21): the words are bytes, and on Linux a path's letters are UTF-8, so the cap can fall inside one. What is said keeps whole letters only
	// (the whole words, with every byte, are in the log). Nothing here decodes: the cut looks at the bytes round the cap and never goes past the words
	std::string const fill(most - 1, 'r');
	Says(fill + "\xc3\xa9" + "tail", fill + kRestInLog, "a 2-byte letter that starts one letter before the cap: the cut keeps none of it, so no half letter is said", true);
	Says(fill + "\xe2\x82\xac" + "tail", fill + kRestInLog, "a 3-byte letter split after its first byte: none of it is kept", true);
	Says(std::string(most - 2, 'r') + "\xe2\x82\xac" + "tail", std::string(most - 2, 'r') + kRestInLog, "a 3-byte letter split after its second byte: none of it is kept", true);
	Says(std::string(most - 3, 'r') + "\xf0\x9f\x98\x80" + "tail", std::string(most - 3, 'r') + kRestInLog, "a 4-byte letter split after its third byte: none of it is kept", true);
	Says(std::string(most - 2, 'r') + "\xc3\xa9" + "tail", std::string(most - 2, 'r') + "\xc3\xa9" + kRestInLog, "a 2-byte letter that ends exactly at the cap: kept whole", true);
	Says(std::string(most - 4, 'r') + "\xf0\x9f\x98\x80" + "tail", std::string(most - 4, 'r') + "\xf0\x9f\x98\x80" + kRestInLog, "a 4-byte letter that ends exactly at the cap: kept whole", true);
	Says(fill + "\xc3" + "tail", fill + "\xc3" + kRestInLog, "HOSTILE: a lone first byte that no second byte follows is no letter split by the cut: kept as it is", true);
	Says(std::string(most + 500, '\x80'), std::string(most, '\x80') + kRestInLog, "HOSTILE: 2,100 second bytes in a row: no letter starts, so the cut stays at the cap (it never walks back through them)", true);
	Says(std::string(most - 6, 'r') + std::string(2, '\x80') + "\xe2\x82\xac" + std::string(8, 'r'), std::string(most - 6, 'r') + std::string(2, '\x80') + "\xe2\x82\xac" + std::string(1, 'r') + kRestInLog,
		"HOSTILE: stray second bytes before a letter that fits whole: nothing is dropped", true);

	// ---- A SAVE'S WORDS THAT SAY IT HAPPENED (2026-12-31, GitHub #289): only the start is looked at, and only "Saved", the word the save itself starts with when it worked. Everything else did not happen
	Check(host::SaveWordsSaySaved("Saved: a.rif | the level as you opened it is kept as a.rif.bak") && host::SaveWordsSaySaved("Saved a copy: a-edited.rif"),
		"a save that worked, and a hidden run's copy: saved");
	Check(!host::SaveWordsSaySaved("Not saved: the save did not finish") && !host::SaveWordsSaySaved("Not saved (the file is as it was): x") && !host::SaveWordsSaySaved("Not saved: out of memory"),
		"a refusal, plain, with a note, or for lack of memory: not saved");
	Check(!host::SaveWordsSaySaved(""), "NO WORDS AT ALL: not saved (a way out of the save that gave no words is never taken for a save)");
	Check(!host::SaveWordsSaySaved("Save") && !host::SaveWordsSaySaved(" Saved: x") && !host::SaveWordsSaySaved("saved: x") && !host::SaveWordsSaySaved("Save a copy: not saved"),
		"words shorter than the word, with a space before it, in small letters, or another command's: not the save's own start, so not saved");
	Check(!host::SaveWordsSaySaved("Not saved: Saved.rif") && !host::SaveWordsSaySaved(std::string("\0Saved: x", 9)),
		"HOSTILE: a file named \"Saved.rif\" in a refusal's words, and a 0 byte before the word: not saved (nothing is searched for inside the words)");

	// ---- HIERARCHY MODE'S WORDS for its message box (GitHub #289): the save's words whole, the cap and the cut as above, and where the changes are when the mode worked on the level
	{
		std::string const head = "Hierarchy mode: ";
		std::string const tail = ". The changes are still in the editor: File > Save on the first screen tries again";
		bool cut = true;

		Check(host::HierarchyNotSavedWords("Not saved (the file is read-only; the file is as it was): a.rif", true, &cut) == head + "Not saved (the file is read-only; the file is as it was): a.rif" + tail && !cut,
			"Hierarchy: a refusal with the changes kept in the level: the save's words whole, then where they are and how to try again");
		cut = true;
		Check(host::HierarchyNotSavedWords("Not saved: x", false, &cut) == head + "Not saved: x" && !cut, "Hierarchy: a model beside the level: the save's words, and nothing promised about the changes");
		cut = false;
		Check(host::HierarchyNotSavedWords(std::string(most + 1, 'r'), true, &cut) == head + std::string(most, 'r') + kRestInLog + tail && cut, "Hierarchy: words one letter over the cap are cut at it, and the caller is told");
		cut = false;
		Check(host::HierarchyNotSavedWords(fill + "\xc3\xa9" + "tail", true, &cut) == head + fill + kRestInLog + tail && cut, "Hierarchy: the cut never splits a letter");
		Check(host::HierarchyNotSavedWords(std::string("Not saved (\0): x", 16), true) == head + std::string("Not saved (\0): x", 16) + tail, "HOSTILE: Hierarchy: a 0 byte inside the words is kept as a letter of them");
		Check(host::HierarchyNotSavedWords("", true) == head + "Not saved: the save gave no reason" + tail, "Hierarchy: no words from the save: said so, never a box with nothing between its two parts");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
