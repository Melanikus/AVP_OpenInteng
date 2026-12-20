// The test that a window's words are cut into lines by their WIDTH, not by a count of letters (modes/shared/text_wrap.h). The slicer window cut its result words every 70 letters, and
// 70 wide letters are more than the window's 456 pixels: a line went past the window's right edge, and the last lines were lost with no sign. Here every line is checked against the
// width the caller gives, with a font whose letters are NOT all the same width, and the lines left out are said (the last line ends in "...").
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". The program gives back a non-zero result if any check failed.

#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "text_wrap.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// a font where 'W' and 'M' are 12 pixels wide, 'i' and 'l' and ' ' are 3, every other letter 7
static int32_t Width(std::string const &text)
{
	int32_t w = 0;

	for (char const c : text)
	{
		w += (c == 'W' || c == 'M') ? 12 : (c == 'i' || c == 'l' || c == ' ') ? 3 : 7;
	}

	return w;
}

static std::string Joined(std::vector<std::string> const &lines)
{
	std::string all;

	for (std::string const &line : lines)
	{
		all += (all.empty() ? "" : " ") + line;
	}

	return all;
}

static bool AllFit(std::vector<std::string> const &lines, int32_t width)
{
	for (std::string const &line : lines)
	{
		if (Width(line) > width)
		{
			return false;
		}
	}

	return true;
}

int main()
{
	printf("text_wrap: lines cut by width\n");

	std::string const words = "WARNING: 10 of the 50 pieces have more than 60 polygons (the most 170), 2156 in all, more than 1200: stock's pieces have 12 in the middle, nine in ten 24 or fewer, 60 at the most.";
	bool cut = true;
	std::vector<std::string> lines = host::TextWrap(words, 200, 40, Width, &cut);

	Check(lines.size() > 3 && AllFit(lines, 200), "no line is wider than 200 pixels (" + std::to_string(lines.size()) + " lines)");
	Check(!cut && Joined(lines) == words, "with room enough, every word is kept in order and nothing is said to be cut");

	std::string const wideWords = "WWWW MMMM WWWW MMMM WWWW MMMM";
	lines = host::TextWrap(wideWords, 120, 10, Width, &cut);
	Check(AllFit(lines, 120) && Joined(lines) == wideWords, "wide letters make shorter lines (a count of letters would have let them out past the edge)");

	lines = host::TextWrap(words, 200, 3, Width, &cut);
	Check(lines.size() == 3 && cut, "with 3 lines allowed and more words left, 3 lines are given and the cut is said");
	Check(AllFit(lines, 200) && lines[2].size() >= 3 && lines[2].compare(lines[2].size() - 3, 3, "...") == 0, "the last line ends in ... and still fits the width");

	lines = host::TextWrap(words, 200, 100, Width, &cut);
	Check(!cut && lines.size() < 100, "a line limit above what is needed cuts nothing");

	std::string const longWord = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
	std::string pieces;
	lines = host::TextWrap(longWord, 70, 10, Width, &cut);
	for (std::string const &piece : lines)
	{
		pieces += piece;
	}
	Check(lines.size() > 1 && AllFit(lines, 70) && pieces == longWord && !cut, "one word wider than the width is broken into pieces that fit, none lost");

	lines = host::TextWrap("", 200, 5, Width, &cut);
	Check(lines.empty() && !cut, "no words, no lines");

	lines = host::TextWrap("a b c", 0, 5, Width, &cut);
	Check(lines.size() <= 5, "a width of 0 gives at most the lines allowed (no hang, no overflow of the count)");

	lines = host::TextWrap(words, 200, 0, Width, &cut);
	Check(lines.empty() && cut, "0 lines allowed: none given, the cut is said");

	std::string longText;
	for (int i = 0; i < 20000; i++)
	{
		longText += "word ";
	}
	lines = host::TextWrap(longText, 456, 21, Width, &cut);
	Check(lines.size() == 21 && cut && AllFit(lines, 456), "a hostile 100,000-letter text still gives only the lines allowed, each fitting");

	if (checksFailed != 0)
	{
		printf("text_wrap: %d check(s) FAILED\n", checksFailed);
		return 1;
	}

	printf("text_wrap: every check passed\n");
	return 0;
}
