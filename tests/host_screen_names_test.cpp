// host_screen_names_test.cpp: what the editor draws never shows a full path (openinteng/engine/core/screen_names.h, Bishop's privacy item for alpha.1: Sound Edit's title and "Saved a copy:"
// showed C:\Users\<name>\... in screenshots). Every full path in the words is cut to its file's or folder's name; the rest of the words, relative paths and colons that are not a
// drive's stay as they were; hostile words (a level's names) never read past their end. Written 2026-11-18 by Melanikus (Drake) for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>

#include <string>
#include <vector>

#include "panel_paint.h"
#include "screen_names.h"
#include "status_words.h"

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

static void Cut(char const *given, char const *wanted, char const *why)
{
	std::string const got = host::ScreenNames_Cut(given);

	Check(got == wanted, std::string(why) + ": \"" + got + "\"");
}

int main()
{
	printf("FULL PATHS CUT TO THEIR NAMES\n");
	Cut("Saved a copy: C:\\Users\\bob\\Documents\\AVP_OpenInteng\\Invasion.RIF", "Saved a copy: Invasion.RIF", "a save's words keep the file's name only");
	Cut("Saved a copy: C:/Users/bob/AvP/avp_rifs/Invasion.RIF", "Saved a copy: Invasion.RIF", "forward slashes too (the harness's paths)");
	Cut("c:\\users\\bob\\x.rif", "x.rif", "a lower-case drive");
	Cut("Sound Edit - C:\\Users\\bob\\AvP\\sound\\", "Sound Edit - sound", "a folder ending with \\: its own name (Sound Edit's title)");
	Cut("Sound Edit - C:\\Users\\bob\\AvP\\sound", "Sound Edit - sound", "a folder without one: its name is the last part");
	Cut("C:\\Users\\Bob Smith\\My Documents\\x.rif", "x.rif", "folders with spaces in their names");
	Cut("from C:\\a\\b.rif to D:\\c\\d.rif", "from b.rif to d.rif", "two paths in one line");
	Cut("x.rif and E:\\y\\z.rif", "x.rif and z.rif", "a colon ends a part: the second path is a path of its own");
	Cut("\\\\server\\share\\bob\\x.rif", "x.rif", "a network path");
	Cut("the editor couldn't make C:\\x\\run\\AVP_OpenInteng.exe\\AVP_OpenInteng (Windows error 3)", "the editor couldn't make AVP_OpenInteng (Windows error 3)",
		"a path followed by words: the words stay");
	Cut("\"C:\\Users\\bob\\x.rif\"", "\"x.rif\"", "a path in quotes");
	Cut("C:\\Users\\bob\\My Level.rif", "My Level.rif", "a name with a space: its first word is the name's, the rest are kept words");

	printf("WORDS THAT ARE NOT A FULL PATH STAY\n");
	Cut("Screenshot saved: Documents\\AVP_OpenInteng\\shots\\Invasion-20261118-120000.png", "Screenshot saved: Documents\\AVP_OpenInteng\\shots\\Invasion-20261118-120000.png",
		"a relative path (the screenshot key's own place words)");
	Cut("picture graphics/Envrnmts/Invasion/07 128.RIM put on 1 polygon", "picture graphics/Envrnmts/Invasion/07 128.RIM put on 1 polygon", "a picture's game path");
	Cut("Zoom: in, the view is 150% of the game's own", "Zoom: in, the view is 150% of the game's own", "a colon in words");
	Cut("12:30 Mode: Texture Map", "12:30 Mode: Texture Map", "a time and a label");
	Cut("ABC:\\x", "ABC:\\x", "a drive letter inside a word is not a drive");
	Cut("C:\\", "C:\\", "a drive alone names no one");
	Cut("", "", "empty words");
	Cut("C:", "C:", "a drive letter and a colon only");

	printf("LINUX'S WHOLE PATHS (from the root)\n");
	Cut("Sound Edit - /home/bob/runs/slot-0/data\\Sound\\env\\kens-co-op\\", "Sound Edit - kens-co-op", "Sound Edit's title on Linux as it was seen (mixed separators): its folder's name");
	Cut("Sound Edit - /home/bob/AvP/data/Sound/env/kens-co-op/", "Sound Edit - kens-co-op", "the same title with Linux's own separators");
	Cut("Saved a copy: /home/bob/Documents/AVP_OpenInteng/Invasion.RIF", "Saved a copy: Invasion.RIF", "a save's words on Linux keep the file's name only");
	Cut("\"/home/bob/x.rif\"", "\"x.rif\"", "a Linux path in quotes");
	Cut("(/mnt/c/Users/bob/x.rif)", "(x.rif)", "a Linux path after a bracket");
	Cut("/home/bob/My Level.rif", "My Level.rif", "a Linux name with a space: its first word is the name's, the rest are kept words");
	Cut("/home/Bob Smith/AvP/x.rif", "x.rif", "a later folder with a space in its name");
	Cut("A/Z: nearer and farther", "A/Z: nearer and farther", "a slash between two letters is kept");
	Cut("1/2 of the way", "1/2 of the way", "a slash between two digits is kept");
	Cut("Speed +/- then / again", "Speed +/- then / again", "slashes in words, the name after one starting with '-' or a space: kept");
	Cut("see /help", "see /help", "a lone /name has no second slash: kept");
	Cut("./avp_rifs/x.rif and ../x/y", "./avp_rifs/x.rif and ../x/y", "relative paths are kept");
	Cut("graphics/Envrnmts/x.RIM", "graphics/Envrnmts/x.RIM", "a game path that starts with a name is kept");
	Cut("/", "/", "a slash alone");
	Cut("/a/", "a", "a root folder of one name, ending with a slash: its name");

	printf("THE REVIEW'S RULES (two paths in a sentence, the user's own folder, a run of slashes)\n");
	Cut("Moved /home/bob/a.rif to /home/bob/b.rif", "Moved a.rif to b.rif", "two Linux paths in a sentence: the words between them are kept");
	Cut("/home/bob/x.rif and /tmp/y.rif", "x.rif and y.rif", "a path, words, then a path from another root folder");
	Cut("/home/bob", "~", "privacy: the user's own folder alone shows ~, not the name");
	Cut("/home/bob/", "~", "privacy: the same with a slash at its end");
	Cut("($HOME=/home/bob)", "($HOME=~)", "privacy: the user's own folder in brackets: ~, the bracket kept");
	Cut("Saved in /home/bob.", "Saved in ~.", "privacy: the user's own folder at a sentence's end: ~, the full stop kept");
	Cut("C:\\Users\\me", "~", "privacy: Windows' user folder alone shows ~");
	Cut("C:\\Users\\me\\", "~", "privacy: the same with a backslash at its end");
	Cut("/mnt/c/Users/me/", "~", "privacy: Windows' user folder seen from Linux");
	Cut("C:\\Users\\me\\sound\\", "sound", "a folder under the user's own is shown by its name");
	Cut("file:///home/bob/x.rif", "file:x.rif", "a file: address: its run of slashes is one");
	Cut("//home/bob/x.rif", "x.rif", "a path that starts with two slashes");

	printf("HOSTILE WORDS\n");
	{
		std::string many;

		for (int i = 0; i < 20000; i++)
		{
			many += "bob\\";
		}

		std::string const got = host::ScreenNames_Cut("C:\\" + many + "x.rif");

		Check(got == "x.rif", "20000 folders deep: only the name (" + std::to_string(got.size()) + " letters)");
	}
	{
		std::string slashes = "C:";

		slashes.append(5000, '\\');

		std::string const got = host::ScreenNames_Cut(slashes);

		Check(got.find("bob") == std::string::npos && got.size() <= slashes.size(), "a drive and 5000 separators: ends, nothing added (" + std::to_string(got.size()) + ")");
	}
	{
		std::string repeats;

		for (int i = 0; i < 10000; i++)
		{
			repeats += "C:\\Users\\bob\\x.rif ";
		}

		std::string const got = host::ScreenNames_Cut(repeats);

		Check(got.find("bob") == std::string::npos && got.find("Users") == std::string::npos, "10000 paths in a row: none keeps a folder");
	}
	{
		std::string const ends = std::string("C:\\Users\\bob\\x") + '\0' + "C:\\Users\\bob\\y.rif";
		std::string const got = host::ScreenNames_Cut(ends);

		Check(got.find("bob") == std::string::npos, "a zero byte inside the words: both paths cut, nothing past the end read");
	}

	printf("A BUFFER'S CLIP NEVER LANDS IN A PATH (Adjacent Modules, step 11: the line said \"Saved a copy: tour-runs\", a folder where the copy's file belongs)\n");
	{
		// the words as Module Linking builds them (clauses joined with "; ", the save's the last), for the 240-byte buffer of editor_main.cpp's Answer
		std::string const lead = "Current module: base1b (4 adjacent modules); the one before: 4 adjacent modules written (4 kept as they were, 0 new); Entry points calculated: 4 worked out, 1 changed; Saved a copy: ";
		size_t const size = 240;
		std::string const file = "Stranded-edited.rif";

		// the copy's whole path with the run's folder (the padding) made as long as the clip must fall where it was seen: just after a folder's separator (the log's
		// "tour-runs"), or inside a name (the log's "edite")
		auto const words = [&](std::string const &root, char sep, bool clipAfterSeparator)
		{
			std::string const middle = std::string("AVP_OpenInteng");
			size_t const base = lead.size() + root.size();
			size_t const pad = clipAfterSeparator ? 238 - base : 232 - base - middle.size();

			return lead + root + std::string(pad, 'x') + sep + middle + sep + "edited" + sep + file;
		};

		std::string const windowsAfter = words("C:\\Users\\bob\\", '\\', true);
		std::string const windowsInside = words("C:\\Users\\bob\\", '\\', false);
		std::string const linuxAfter = words("/home/bob/", '/', true);
		std::string const linuxInside = words("/home/bob/", '/', false);

		Check(windowsAfter.size() > size && windowsInside.size() > size && linuxAfter.size() > size && linuxInside.size() > size, "the four paths run past the buffer, as the run's did");
		Check(host::ScreenNames_CutFit(windowsAfter, size) == lead + file, "Windows, the clip just after a folder's separator: the copy's file, not the folder (\"" + host::ScreenNames_CutFit(windowsAfter, size) + "\")");
		Check(host::ScreenNames_CutFit(windowsInside, size) == lead + file, "Windows, the clip inside a name: the copy's file, not half a name (\"" + host::ScreenNames_CutFit(windowsInside, size) + "\")");
		Check(host::ScreenNames_CutFit(linuxAfter, size) == lead + file, "Linux, the clip just after a folder's separator: the copy's file (\"" + host::ScreenNames_CutFit(linuxAfter, size) + "\")");
		Check(host::ScreenNames_CutFit(linuxInside, size) == lead + file, "Linux, the clip inside a name: the copy's file (\"" + host::ScreenNames_CutFit(linuxInside, size) + "\")");
		Check(host::ScreenNames_CutFit("Saved a copy: C:\\Users\\bob\\runs\\tour-runs\\Stranded-edited.rif", size) == "Saved a copy: Stranded-edited.rif", "a level sitting directly in a run folder: the file's name, not the folder's");
		Check(host::ScreenNames_CutFit(lead + "C:\\Users\\bob\\runs\\tour-runs\\", size) == lead + "tour-runs", "a path that ends with a separator is a FOLDER's, and is still named as one (Sound Edit's title): a save never says one, its path ends with the file's name");
	}
	printf("WORDS THAT ARE STILL TOO LONG LOSE THEIR EARLIER CLAUSES, NEVER THE LAST (the newest: a save's)\n");
	{
		std::string const a(100, 'a'), b(100, 'b'), c(100, 'c');

		Check(host::ScreenNames_CutFit(a + "; " + b + "; " + c, 240) == a + "; " + c, "three clauses of 100 for 240: the FIRST (what the line is about) and the newest stay, the one between goes whole (never half of a clause)");
		Check(host::ScreenNames_CutFit(a + "; " + b, 240) == a + "; " + b, "two clauses that fit are kept");
		Check(host::ScreenNames_CutFit(std::string(300, 'x'), 240) == std::string(239, 'x'), "one long clause with no clause end before the limit: cut at the limit (239 and the end mark)");
		Check(host::ScreenNames_CutFit("; " + std::string(300, 'x'), 240) == std::string(239, 'x'), "a clause end at the very start: the empty clause goes, the long one is cut at the limit");
		Check(host::ScreenNames_CutFit(std::string(300, 'x') + "; ", 240) == std::string(239, 'x'), "words that END in \"; \" (an empty last clause): never dropped to nothing, the long clause is cut at the limit");
		Check(host::ScreenNames_CutFit(std::string(100, 'a') + "; " + std::string(100, 'b') + "; " + std::string(100, 'c') + "; ", 240) == std::string(100, 'a') + "; " + std::string(100, 'c'), "three clauses and an empty last one: the first and the third stay, the one between goes, the empty one is no clause");
		Check(host::ScreenNames_CutFit("x; ; ", 4) == "x", "an empty clause between and after: never kept, so the words are \"x\", not \"; \"");
		Check(host::ScreenNames_CutFit(std::string(239, 'x'), 240) == std::string(239, 'x'), "239 letters fit 240 bytes whole");
		Check(host::ScreenNames_CutFit(std::string(240, 'x'), 240) == std::string(239, 'x'), "240 letters do not: 239 and the end mark");
		Check(host::ScreenNames_CutFit("abc", 1).empty() && host::ScreenNames_CutFit("abc", 0).empty() && host::ScreenNames_CutFit("", 240).empty(), "a buffer of one byte or none holds nothing; empty words stay empty");
	}

	printf("THE NEWEST CLAUSE OF HOSTILE WORDS (separators only, empty, at the very start, at the very end)\n");
	{
		Check(host::ScreenNames_NewestClause("").empty(), "no words: no clause");
		Check(host::ScreenNames_NewestClause("; ").empty() && host::ScreenNames_NewestClause("; ; ").empty() && host::ScreenNames_NewestClause("; ; ; ").empty(), "only separators: no clause, nothing read past the end");
		Check(host::ScreenNames_NewestClause("; x") == "x" && host::ScreenNames_NewestClause("; ; x") == "x", "a separator at the very start: the clause after it");
		Check(host::ScreenNames_NewestClause("x; ") == "x" && host::ScreenNames_NewestClause("x; ; ") == "x", "separators at the very end are no clause: the one before them");
		Check(host::ScreenNames_NewestClause("x; ; y") == "y" && host::ScreenNames_NewestClause("a; b; c") == "c" && host::ScreenNames_NewestClause("abc") == "abc", "an empty clause between, three clauses, and one");
		Check(host::ScreenNames_NewestClause(std::string("a; ") + std::string(1, '\0') + "; b") == "b", "a zero byte in the words is an ordinary letter here");
	}

	printf("THE ANSWER'S OWN ORDER (editor_main.cpp Answer: PanelPaint_AnswerText, whose safe text clips at 255 letters too)\n");
	{
		std::string const lead = "Current module: base1b (4 adjacent modules); the one before: 4 adjacent modules written (4 kept as they were, 0 new); Entry points calculated: 4 worked out, 1 changed; Saved a copy: ";
		size_t const size = 240;
		std::string const file = "Stranded-edited.rif";

		// a path of 300 letters in a folder's name: the safe text clips the whole line at 255, inside the path, when it comes first
		std::string const longPath = lead + "C:\\Users\\bob\\" + std::string(300, 'x') + "\\AVP_OpenInteng\\edited\\" + file;
		std::string const got = host::PanelPaint_AnswerText(longPath, size);

		Check(got == lead + file, "a 300-letter path: the copy's file name, whole (\"" + got + "\")");

		// a level named with 50 letters: the line is 243 letters after the cut, past the buffer: the clause between goes, the first (which module) and the save's stay (a run's line once said nothing about the save)
		std::string const level = std::string(50, 'L') + "-edited.rif";
		std::string const gotLevel = host::PanelPaint_AnswerText(lead + "C:\\Users\\bob\\Documents\\AVP_OpenInteng\\edited\\" + level, size);
		std::string const wanted = "Current module: base1b (4 adjacent modules); Entry points calculated: 4 worked out, 1 changed; Saved a copy: " + level;

		Check(gotLevel == wanted && gotLevel.size() < size, "a 50-letter level name: the clause between goes (\"the one before\"), the first (the module) and the newest \"Saved a copy: " + level + "\" stay (" + std::to_string(gotLevel.size()) + " letters)");
		Check(host::PanelPaint_AnswerText("Saved a copy: C:\\Users\\bob\\tour-runs\\Stranded-edited.rif", size) == "Saved a copy: Stranded-edited.rif", "a short line is the cut words, as they were");
		Check(host::PanelPaint_AnswerText(std::string("a") + '\0' + "b", size) == "a" && host::PanelPaint_AnswerText("tab\there", size) == "tab?here", "the safe text's rules stay: the first 0 ends the words, a letter outside the font is a '?'");
	}

	printf("WHAT THE STATUS LINE COULD NOT KEEP GOES TO THE LOG, WHOLE AND SAFE (Answer: PanelPaint_AnswerText's wholeForLog)\n");
	{
		size_t const size = 240;

		// Genshd1, Module Linking's Exit + New Adjacencies: three clauses, 296 letters once the path is cut; the buffer keeps the first and the newest, and the one between (the
		// summary of the 22 windows just answered) goes to the log with the rest, whole
		std::string const made = "Adjacent module data for the new modules: 0 modules made (0 entries), 174 had no module data, 9 found no adjacent module";
		std::string const entry = "Entry points calculated: 768 worked out, 6 changed, 17 pairs of modules do not touch (0 taken out), 5 failed to place in the adjacent module";
		std::string const saved = "Saved a copy: Genshd1-edited.rif";
		std::string whole = "(not set)";
		std::string const shown = host::PanelPaint_AnswerText(made + "; " + entry + "; Saved a copy: C:\\Users\\bob\\Documents\\AVP_OpenInteng\\edited\\Genshd1-edited.rif", size, &whole);

		Check(shown == made + "; " + saved, "Genshd1's Exit + New: the status line keeps the first clause and the newest (\"" + shown + "\")");
		Check(whole == made + "; " + entry + "; " + saved, "the log gets the whole words, the clause between too, with the path cut to its name as on the status line (\"" + whole + "\")");
		Check(host::PanelPaint_AnswerText(made + "; " + entry + "; " + saved, size, nullptr) == shown, "with no place for the log words, the status line's words are the same");

		// words that fit: nothing extra
		std::string const a(100, 'a'), b(100, 'b'), c(100, 'c');

		whole = "(not set)";
		Check(host::PanelPaint_AnswerText(a + "; " + b, size, &whole) == a + "; " + b && whole.empty(), "two clauses that fit: the status line has them all, and nothing goes to the log");
		whole = "(not set)";
		Check(host::PanelPaint_AnswerText("Saved a copy: C:\\Users\\bob\\tour-runs\\Stranded-edited.rif", size, &whole) == "Saved a copy: Stranded-edited.rif" && whole.empty(), "a short line with a path: the path cut to its name is not a loss, nothing goes to the log");
		whole = "(not set)";
		Check(host::PanelPaint_AnswerText("", size, &whole).empty() && whole.empty(), "no words: nothing to the log");

		// one clause longer than the buffer: its end was cut, so the log has it whole
		whole.clear();
		Check(host::PanelPaint_AnswerText(std::string(300, 'x'), size, &whole) == std::string(239, 'x') && whole == std::string(300, 'x'), "one clause of 300: the status line cuts its end at 239, the log has all 300");

		// HOSTILE: a level's name can hold any byte; in the log every letter outside 32..126 is a '?', so a line break can't start a line of its own and nothing moves the log's text
		std::string const odd = std::string("line\r\nbreak \x07 bell \x7f del ") + (char)0xff + " high";

		whole.clear();
		host::PanelPaint_AnswerText(std::string(200, 'a') + "; " + odd + "; " + std::string(100, 'c'), size, &whole);
		Check(whole == std::string(200, 'a') + "; line??break ? bell ? del ? high; " + std::string(100, 'c'), "a line break, a control byte, 127 and 255 in the words: each a '?' in the log (\"" + (whole.size() > 200 ? whole.substr(200, 40) : whole) + "\")");
		Check(whole.find('\n') == std::string::npos && whole.find('\r') == std::string::npos, "the log words hold no line break: they are one line of the log");

		// a zero byte ends the status line's words (the safe text's rule), so what came after it is lost on the screen: the log has it, the zero a '?'
		whole.clear();
		Check(host::PanelPaint_AnswerText(std::string("before") + '\0' + "after", size, &whole) == "before" && whole == "before?after", "a zero byte: the status line ends there, the log has the rest with a '?' for the zero");

		// THE CAP: at most kPaintMostLogLetters letters, and when it cuts, the words say so
		std::string const note = " ... (the words were cut at " + std::to_string(host::kPaintMostLogLetters) + " letters)";

		whole.clear();
		host::PanelPaint_AnswerText(std::string(5000, 'x'), size, &whole);
		Check(whole == std::string(host::kPaintMostLogLetters, 'x') + note, "words of 5000 letters: the log has the first " + std::to_string(host::kPaintMostLogLetters) + " and says they were cut (" + std::to_string(whole.size()) + " letters)");
		whole.clear();
		host::PanelPaint_AnswerText(std::string(host::kPaintMostLogLetters, 'x'), size, &whole);
		Check(whole == std::string(host::kPaintMostLogLetters, 'x'), "words of exactly the cap: all of them, with no note");
	}

	printf("THE SAME LONG ANSWER TWICE IN A ROW GOES TO THE LOG ONCE (Answer: PanelPaint_AnswerLogWanted)\n");
	{
		// A GUARD, written 2026-12-21 for the AvP port: no caller gives the same long answer every frame today, but one that did would write a log line a frame. These rows play
		// answers in order, as Answer() does (the words cut for the status line, then the question whether the whole words go to the log), and count the lines the log would get.
		size_t const size = 240;
		std::string const longA = std::string(200, 'a') + "; " + std::string(100, 'b');
		std::string const longB = std::string(200, 'c') + "; " + std::string(100, 'd');
		std::string const shortOne = "Saved a copy: Genshd1-edited.rif";

		auto linesLogged = [size](std::vector<std::string> const &answers) {
			std::string last;
			int lines = 0;

			for (std::string const &words : answers)
			{
				std::string whole;

				host::PanelPaint_AnswerText(words, size, &whole);
				if (host::PanelPaint_AnswerLogWanted(whole, &last))
				{
					++lines;
				}
			}
			return lines;
		};

		int const twice = linesLogged({longA, longA});
		int const aba = linesLogged({longA, longB, longA});
		int const aShortA = linesLogged({longA, shortOne, longA});
		int const many = linesLogged(std::vector<std::string>(100, longA));
		int const shortOnly = linesLogged({shortOne, shortOne, ""});

		Check(twice == 1, "the same long answer twice: one line in the log (" + std::to_string(twice) + ")");
		Check(aba == 3, "A, B, A: three lines, A goes again after B (" + std::to_string(aba) + ")");
		Check(aShortA == 2, "A, a short answer, A: two lines, the short one in between lets A go again (" + std::to_string(aShortA) + ")");
		Check(many == 1, "the same long answer 100 times, as a caller every frame would: one line (" + std::to_string(many) + ")");
		Check(shortOnly == 0, "short answers and no words: never a line (" + std::to_string(shortOnly) + ")");

		// the kept words are the last answer's, logged or not
		std::string last = "(not set)";

		host::PanelPaint_AnswerLogWanted("", &last);
		Check(last.empty(), "after a short answer the kept words are empty, so the next long one goes");
	}

	printf("A CLAUSE BESIDE THE STATUS LINE'S WORDS, NOT IN THEIR PLACE (status_words.h StatusWords_WithClause: no sound device on Linux)\n");
	{
		// Added 2026-12-21 for the AvP port. With no sound device, the screen's first sound said "no sound device: the editor runs without sound" over the status line, the frame after
		// Mode > Object Placement said the screen's name, and the name was gone (the Construction tour's step 70 on Linux). The sayer now adds its words as a clause
		char const *const noSound = "no sound device: the editor runs without sound";
		std::string const both = StatusWords_WithClause("Object Placement", noSound);

		Check(both.find("Object Placement") != std::string::npos && both.find(noSound) != std::string::npos, "no sound device: the status holds the mode's name and the sound words (\"" + both + "\")");
		Check(both == std::string("Object Placement; ") + noSound, "the sound words come after the mode's, as a clause of their own");
		Check(StatusWords_WithClause(nullptr, noSound) == noSound && StatusWords_WithClause("", noSound) == noSound, "a status line that says nothing: the clause alone, with no \"; \" before it");
		Check(StatusWords_WithClause("Object Placement", nullptr) == "Object Placement" && StatusWords_WithClause("Object Placement", "") == "Object Placement", "no clause: the words as they were");

		// through the status line's own copy, as the sayer sets it
		StatusWords status;

		status = "Object Placement";
		status = StatusWords_WithClause(status, noSound).c_str();
		Check(std::string(status) == std::string("Object Placement; ") + noSound, "the status line itself, after the sayer: the mode's name, then the sound words");

		// a long line: the buffer keeps the first clause and the newest (panel_paint.h), so the mode's words and the sound words both stay
		size_t const size = 240;
		std::string const first(150, 'a'), between(100, 'b');
		std::string const shown = host::PanelPaint_AnswerText(StatusWords_WithClause((first + "; " + between).c_str(), noSound), size);

		Check(shown == first + "; " + noSound, "a line too long for the buffer: its first clause and the sound words are what it shows (" + std::to_string(shown.size()) + " letters)");
	}

	printf("THE STATUS LINE\n");
	{
		StatusWords status;

		status = "Saved a copy: C:\\Users\\bob\\Documents\\AVP_OpenInteng\\Invasion.RIF";

		char const *const now = status;

		Check(now != nullptr && std::string(now) == "Saved a copy: Invasion.RIF", "the status line's copy has the name only");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
