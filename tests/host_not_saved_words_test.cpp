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

static void Says(std::string const &saved, std::string const &reasonSaid, std::string const &what)
{
	std::string const said = host::StaysOpenNotSavedWords(saved);
	bool const ok = said == kHead + reasonSaid + kWayOut;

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
	Says("Not saved (" + std::string(100000, 'n') + "): y", "y (" + std::string(100000, 'n') + ")", "HOSTILE: a note of 100,000 letters, whole");
	Says("Not saved: " + std::string(100000, 'r'), std::string(100000, 'r'), "HOSTILE: a reason of 100,000 letters, whole");
	Says("Not saved (" + std::string(100000, 'n'), "Not saved (" + std::string(100000, 'n'), "HOSTILE: 100,000 letters with no note's end: said as they are");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
