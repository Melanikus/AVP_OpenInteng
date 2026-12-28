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

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
