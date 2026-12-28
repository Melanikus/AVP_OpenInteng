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
	Check(TextureMap_CloseWords(false, false).empty(), "nothing to wrap and nothing marked: no words, the row holds nothing");

	std::string const wrap = TextureMap_CloseWords(true, false);
	std::string const flagged = TextureMap_CloseWords(false, true);
	std::string const both = TextureMap_CloseWords(true, true);

	Check(!wrap.empty() && Has(wrap, "Texture Map"), "a wrap with work: words, and they name the screen");
	Check(Has(wrap, "onto their picture"), "a wrap with work: the words say the polygons are brought onto their picture");
	Check(!Has(wrap, "taken out"), "a wrap alone: nothing is said of polygons taken out");
	Check(!flagged.empty() && Has(flagged, "Texture Map"), "polygons marked: words, and they name the screen");
	Check(Has(flagged, "taken out"), "polygons marked: the words say they are taken out");
	Check(!Has(flagged, "onto their picture"), "marked polygons alone: nothing is said of a wrap");
	Check(Has(both, "onto their picture") && Has(both, "taken out"), "both: both pieces are said");
	Check(both.find("onto their picture") < both.find("taken out"), "both: the wrap is said first, as the leave does it first");
	Check(both.find('\n') == std::string::npos, "the words are one line (the question puts each holder on its own line)");

	printf("%d checks, %d failed\n", checks, failed);

	return failed == 0 ? 0 : 1;
}
