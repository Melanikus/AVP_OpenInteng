// The test for the pictures the texture pickers keep (openinteng/engine/model/picture_keep.h; a mapper's report, 2026-12-12: the picker "reloads the textures and locks
// everything up as I scroll up and down, instead of loading and keeping them cached"). Written 2026-12-12 for the AvP port. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//   (1) the way back: every picture kept is found again by its name, with its texture, and one never kept isn't
//   (2) THE CAP: three pictures of 40 bytes under a most of 100: the third pushes out the one used longest ago, and never more than 100 are kept
//   (3) a picture used again since (scrolled back onto the screen) stays; the one used longest ago goes instead
//   (4) never one on the screen now: two of 60 used in one frame under a most of 100: the second isn't kept (it is given back itself), the first stays
//   (5) a picture handed on (a pick the level keeps) leaves the list without being given back; forgetting all gives back every other one
// RED FIRST: on a stand-in Keep that keeps everything and gives nothing back, (2), (3) and (4) fail.

#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "picture_keep.h"

using namespace model;

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;
	checksFailed += ok ? 0 : 1;
	printf("  %s  %s\n", ok ? "ok    " : "FAILED", what.c_str());
}

// The names given back, in one line
static std::string Names(std::vector<PictureGone> const &gone)
{
	std::string words;

	for (PictureGone const &one : gone)
	{
		words += (words.empty() ? "" : " ") + one.name + "=" + std::to_string((long long)one.texture);
	}

	return words.empty() ? "(none)" : words;
}

int main()
{
	printf("(1) the way back\n");
	{
		PictureKeep keep(1000);

		Check(Names(keep.Keep("graphics/a.rim", 11, 100, 1)) == "(none)", "a kept, nothing given back");
		Check(Names(keep.Keep("graphics/b.rim", 12, 100, 2)) == "(none)", "b kept, nothing given back");
		Check(keep.Find("graphics/a.rim", 3) == 11 && keep.Find("graphics/b.rim", 3) == 12, "both found again with their textures");
		Check(keep.Find("graphics/c.rim", 3) == -1, "one never kept isn't found");
		Check(keep.Count() == 2 && keep.Bytes() == 200, "2 kept, 200 bytes");
	}

	printf("(2) the cap\n");
	{
		PictureKeep keep(100);

		keep.Keep("a", 1, 40, 1);
		keep.Keep("b", 2, 40, 2);

		std::vector<PictureGone> const gone = keep.Keep("c", 3, 40, 3);

		Check(Names(gone) == "a=1", "the third pushes out the one used longest ago: " + Names(gone));
		Check(keep.Bytes() == 80 && keep.Count() == 2, "80 bytes kept, at most 100: " + std::to_string((unsigned long long)keep.Bytes()));
		Check(keep.Find("a", 4) == -1 && keep.Find("c", 4) == 3, "a is gone, c is kept");
	}

	printf("(3) used again since\n");
	{
		PictureKeep keep(100);

		keep.Keep("a", 1, 40, 1);
		keep.Keep("b", 2, 40, 2);
		keep.Find("a", 3);   // a on the screen again

		std::vector<PictureGone> const gone = keep.Keep("c", 3, 40, 4);

		Check(Names(gone) == "b=2", "b, used longest ago now, goes instead of a: " + Names(gone));
		Check(keep.Find("a", 5) == 1, "a stays");
	}

	printf("(4) never one on the screen now\n");
	{
		PictureKeep keep(100);

		keep.Keep("a", 1, 60, 7);

		std::vector<PictureGone> const gone = keep.Keep("b", 2, 60, 7);

		Check(Names(gone) == "b=2", "b can't fit beside a, on the screen in this frame: b itself is given back: " + Names(gone));
		Check(keep.Find("a", 7) == 1 && keep.Count() == 1 && keep.Bytes() == 60, "a stays, alone");
		Check(Names(keep.Keep("big", 3, 101, 8)) == "big=3", "one larger than the most is never kept");
	}

	printf("(5) handed on, and forgotten\n");
	{
		PictureKeep keep(1000);

		keep.Keep("a", 1, 10, 1);
		keep.Keep("b", 2, 10, 1);
		Check(keep.Hand("a") && keep.Find("a", 2) == -1 && keep.Bytes() == 10, "a handed on: out of the list, nothing given back");
		Check(!keep.Hand("a"), "handed twice: the second time says it wasn't kept");
		Check(Names(keep.ForgetAll()) == "b=2" && keep.Count() == 0 && keep.Bytes() == 0, "forgetting all gives back b");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
