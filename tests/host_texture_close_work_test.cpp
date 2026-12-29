// The test for openinteng/modes/texture-map/close_work.h, the words of Texture Map's row in the close's question. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". Pure: no editor.

#include <stdio.h>

#include <string>

#include "close_work.h"

using namespace host;

static int checks = 0;
static int failed = 0;

static void Check(bool good, char const *what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what);
	checks++;
	failed += good ? 0 : 1;
}

static bool Has(std::string const &words, char const *part)
{
	return words.find(part) != std::string::npos;
}

int main()
{
	puts("Texture Map's row in the close's question");
	Check(TextureMap_CloseWords(false, false, false, false).empty(), "nothing to wrap and nothing marked: no words, the row holds nothing");

	std::string const wrap = TextureMap_CloseWords(true, false, false, false);
	std::string const removed = TextureMap_CloseWords(false, true, false, false);
	std::string const splitModule = TextureMap_CloseWords(false, false, true, false);
	std::string const splitPlaced = TextureMap_CloseWords(false, false, false, true);
	std::string const bothSplits = TextureMap_CloseWords(false, false, true, true);
	std::string const wrapAndRemoved = TextureMap_CloseWords(true, true, false, false);
	std::string const all = TextureMap_CloseWords(true, true, true, false);

	Check(!wrap.empty() && Has(wrap, "Texture Map"), "a wrap with work: words, and they name the screen");
	Check(Has(wrap, "onto their picture"), "a wrap with work: the words say the polygons are brought onto their picture");
	Check(!Has(wrap, "taken out") && !Has(wrap, "become a new"), "a wrap alone: nothing is said of polygons taken out or split off");

	Check(!removed.empty() && Has(removed, "Texture Map"), "polygons marked to be taken out: words, and they name the screen");
	Check(Has(removed, "the polygons marked to be taken out"), "polygons marked to be taken out: the words say they are taken out");
	Check(!Has(removed, "onto their picture") && !Has(removed, "become a new"), "marked polygons alone: nothing is said of a wrap or of a new object");

	Check(Has(splitModule, "the polygons marked to become a new module"), "polygons marked to become a new module: the words say so");
	Check(!Has(splitModule, "taken out"), "polygons marked to become a new module: they are not said to be taken out");
	Check(!Has(splitModule, "onto their picture") && !Has(splitModule, "placed object"), "a module split alone: nothing is said of a wrap or of a placed object");

	Check(Has(splitPlaced, "the polygons marked to become a new placed object"), "polygons marked to become a new placed object: the words say so");
	Check(!Has(splitPlaced, "new module") && !Has(splitPlaced, "taken out"), "a placed-object split alone: not called a module, not said to be taken out");

	Check(Has(bothSplits, "new module") && Has(bothSplits, "new placed object"), "both kinds of split: both are said");

	Check(Has(wrapAndRemoved, "onto their picture") && Has(wrapAndRemoved, "taken out"), "a wrap and removals: both pieces are said");
	Check(wrapAndRemoved.find("onto their picture") < wrapAndRemoved.find("taken out"), "a wrap and removals: the wrap is said first, as the leave does it first");

	Check(Has(all, "onto their picture") && Has(all, "taken out") && Has(all, "become a new module"), "a wrap, removals and a split: all three are said");
	Check(all.find("onto their picture") < all.find("taken out") && all.find("taken out") < all.find("become a new module"), "all three: in the order the leave does them (the wrap, the removals, the splits)");

	bool oneLine = true;

	for (int mask = 1; mask < 16; mask++)
	{
		oneLine = oneLine && TextureMap_CloseWords((mask & 1) != 0, (mask & 2) != 0, (mask & 4) != 0, (mask & 8) != 0).find('\n') == std::string::npos;
	}

	Check(oneLine, "the words are one line for every combination (the question puts each holder on its own line)");

	printf("%d checks, %d failed\n", checks, failed);

	return failed == 0 ? 0 : 1;
}
