// The test of what an update of the outside shapes says on the status line (openinteng/modes/shape-mode/outside_shape_words.h): the shapes brought up to date in the
// words they always had, and every shape the update refused, named with its short reason, so a refusal is never only in the log. Written 2026-12-27 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <stdio.h>

#include <string>
#include <vector>

#include "outside_shape_words.h"

static int checks = 0, failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

static void Same(std::string const &got, std::string const &want, std::string const &what)
{
	Check(got == want, what + (got == want ? std::string() : " (got \"" + got + "\", want \"" + want + "\")"));
}

int main()
{
	std::vector<std::string> const none;
	std::vector<OutsideShapeRefused> const noRefusal;

	puts("1. nothing brought up to date, nothing refused");
	Same(OutsideShapes_Words(none, std::string(), noRefusal), "", "an update that did nothing says nothing");

	puts("2. the shapes brought up to date, in the words they always had");
	Same(OutsideShapes_Words({ "OpenOutsideTest" }, std::string(), noRefusal), "Outside shapes brought up to date from their own files: OpenOutsideTest", "one file");
	Same(OutsideShapes_Words({ "crate", "crate", "door" }, std::string(), noRefusal), "Outside shapes brought up to date from their own files: crate (2 shapes), door",
		"a file of two shapes is named once with its count, in the level's order");
	Same(OutsideShapes_Words({ "a", "b", "c", "d", "e", "f", "g", "h", "i", "j" }, std::string(), noRefusal),
		"Outside shapes brought up to date from their own files: a, b, c, d, e, f, g, h and 2 more files", "at most 8 files, then how many more");
	Same(OutsideShapes_Words({ "crate" }, "; crate.rif: picture 0 moved to 7", noRefusal),
		"Outside shapes brought up to date from their own files: crate; crate.rif: picture 0 moved to 7", "the picture notes follow as given");

	puts("3. a shape refused: named, with its short reason, the level's own copy kept");
	Same(OutsideShapes_Words(none, std::string(), { { "OpenOutsideTest", "the file's shape is not one the game takes" } }),
		"Outside shapes not brought up to date, the level's own copies are kept (the log says why): OpenOutsideTest (the file's shape is not one the game takes)",
		"a refusal alone is said, though nothing was brought up to date");
	Same(OutsideShapes_Words(none, std::string(), { { "crate", "" } }), "Outside shapes not brought up to date, the level's own copies are kept (the log says why): crate",
		"a refusal with no reason is named alone");
	Same(OutsideShapes_Words({ "door" }, "; door.rif: picture 0 moved to 3", { { "crate", "its file can't be read" } }),
		"Outside shapes brought up to date from their own files: door; door.rif: picture 0 moved to 3; Outside shapes not brought up to date, the level's own copies are kept "
		"(the log says why): crate (its file can't be read)",
		"brought up to date and refused in one update: both said, the refused after");
	Same(OutsideShapes_Words(none, std::string(), { { "a", "r" }, { "b", "r" }, { "c", "r" }, { "d", "r" }, { "e", "r" }, { "f", "r" } }),
		"Outside shapes not brought up to date, the level's own copies are kept (the log says why): a (r), b (r), c (r), d (r) and 2 more", "at most 4 named, then how many more");

	puts("4. the whole update refused: every shape keeps the level's own copy, and none is said brought up to date");
	Same(OutsideShapes_Words({ "door" }, "; door.rif: picture 0 moved to 3", { { std::string(), "the level would be too big" } }),
		"Outside shapes not brought up to date, the level's own outside shapes are all kept: the level would be too big (the log says more)",
		"a refusal of the whole update leaves out the shapes made before it");
	Same(OutsideShapes_Words(none, std::string(), { { "crate", "its file can't be read" }, { std::string(), "the game's own loader refused the level with them" } }),
		"Outside shapes not brought up to date, the level's own outside shapes are all kept: the game's own loader refused the level with them (the log says more)",
		"a refusal of the whole update is said in place of the shapes refused before it");

	puts("5. a refusal's short reason: the first clause of the update's own words");
	Same(OutsideShapes_ShortReason("no number from 1 to 4095 is free: each is a picture of the list, or named by a polygon or an animation frame", "the level's shape can't be read"),
		"no number from 1 to 4095 is free", "the words up to their first \": \" (a shape whose pictures cannot be mended is not \"can't be read\")");
	Same(OutsideShapes_ShortReason("the shape's BMNAMEXT is too short; the level's own copy is kept", "fallback"), "the shape's BMNAMEXT is too short", "or up to their first \"; \"");
	Same(OutsideShapes_ShortReason("", "the shape's file isn't one this can read"), "the shape's file isn't one this can read", "no words: the result's own");
	Same(OutsideShapes_ShortReason(": a clause with nothing before it", "the fallback"), "the fallback", "words that begin with the cut: the result's own");
	Same(OutsideShapes_ShortReason(std::string(150, 'x'), "f"), std::string(100, 'x') + "...", "at most 100 letters");
	Same(OutsideShapes_ShortReason("", nullptr), "", "no words and no fallback: nothing");

	// A shape's name is the level's own text (its SHPEXTFN), and a refused one is any bytes the level holds; the reasons can quote what the level holds too. So each is
	// shown made safe by the one rule every status answer has (each letter 32 to 126, any other a '?', ending at a 0), and held to a most of letters
	puts("6. the names and the reasons are the level's own text: shown made safe, and held to a most");
	std::string const refusedHead = "Outside shapes not brought up to date, the level's own copies are kept (the log says why): ";
	Same(OutsideShapes_Words(none, std::string(), { { "cr\x1b[2Jate\x07", "r" } }), refusedHead + "cr?[2Jate? (r)", "a refused name's control bytes are each a '?'");
	Same(OutsideShapes_Words(none, std::string(), { { "\xff\x80name", "r" } }), refusedHead + "??name (r)", "and so is every byte past 126");
	Same(OutsideShapes_Words(none, std::string(), { { std::string("door\0hidden", 11), "r" } }), refusedHead + "door (r)", "a name ends at its first 0, as every answer does");
	Same(OutsideShapes_Words(none, std::string(), { { std::string(5000, 'n'), "r" } }), refusedHead + std::string(63, 'n') + "... (r)", "a long name: its first 63 letters, then \"...\"");
	Same(OutsideShapes_Words(none, std::string(), { { "crate", "bad\nreason\r" } }), refusedHead + "crate (bad?reason?)", "a reason is made safe too");
	Same(OutsideShapes_Words(none, std::string(), { { "crate", std::string(300, 'r') } }), refusedHead + "crate (" + std::string(128, 'r') + "...)", "and held to 128 letters");
	Same(OutsideShapes_Words(none, std::string(), { { std::string(), "too\tbig" } }),
		"Outside shapes not brought up to date, the level's own outside shapes are all kept: too?big (the log says more)", "the whole update's reason is made safe too");
	Same(OutsideShapes_Words({ std::string(70, 'a'), "do\x01or" }, std::string(), noRefusal),
		"Outside shapes brought up to date from their own files: " + std::string(63, 'a') + "..., do?or", "the names brought up to date are shown the same way");
	Same(OutsideShapes_Words({ std::string(70, 'a'), std::string(70, 'a') + "b" }, std::string(), noRefusal),
		"Outside shapes brought up to date from their own files: " + std::string(63, 'a') + "..., " + std::string(63, 'a') + "...",
		"two names that show the same are still two files: counted by their own bytes");
	Same(OutsideShapes_Words({ "crate" }, "; cr\x02" "ate.rif: picture 0 moved to 7", noRefusal),
		"Outside shapes brought up to date from their own files: crate; cr?ate.rif: picture 0 moved to 7", "the picture notes, which name the files, are made safe too");

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
