// The test of how a scenario names a water source or drain on a verify_water_taps or make_water_taps line (tests/scenarios/water_taps_words.h): each field its
// own word of the command line, read whole, and the words refused before anything is made of them. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".

#include <stdio.h>

#include <string>

#include "water_taps_words.h"

static int checks = 0, failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

int main()
{
	puts("1. a whole number, one word");
	{
		int32_t n = 0;

		Check(TapWordNumber("-2147483648", &n) && n == INT_MIN && TapWordNumber("2147483647", &n) && n == INT_MAX && TapWordNumber("+5", &n) && n == 5,
			"the ends of a 32-bit number are read, and a sign");
		Check(!TapWordNumber("2147483648", &n) && !TapWordNumber("-2147483649", &n), "one past either end is refused");
		Check(!TapWordNumber("1234567890123", &n) && !TapWordNumber("", &n) && !TapWordNumber("12a", &n) && !TapWordNumber("-", &n), "13 letters, none, a letter, a sign alone: refused");
		Check(!TapWordNumber(" 1", &n) && !TapWordNumber("1 ", &n) && !TapWordNumber("1|2", &n), "a space before or after, or a '|' inside (an old joined word): refused");
	}

	puts("2. a name, one word");
	{
		std::string name, why;

		Check(TapWordName("", &name, &why) && name.empty(), "no name (\"\") is a name");
		Check(TapWordName(std::string(31, 'a'), &name, &why) && name.size() == 31, "31 letters is the most");
		Check(!TapWordName(std::string(32, 'a'), &name, &why) && why.find("past 31") != std::string::npos, "32 letters is refused, in words: " + why);
		Check(!TapWordName("a\tb", &name, &why), "a byte outside the plain letters is refused: " + why);
	}

	puts("3. a tap, eight words");
	{
		WaterTapRecord::Tap tap;
		std::string why;
		char const *const source[kTapWords] = { "7", "source", "100", "-200", "300", "500", "100000", "pipe" };

		Check(TapFromWords(source, &tap, &why) && tap.id == 7 && tap.kind == WaterTapRecord::kSource && tap.place[0] == 100 && tap.place[1] == -200 && tap.place[2] == 300 &&
			tap.across == 500 && tap.flow == 100000 && tap.name == "pipe" && tap.shape == WaterTapRecord::kCircle, "a source's eight words are the tap they say");

		char const *const kind[kTapWords] = { "7", "pour", "100", "-200", "300", "500", "100000", "pipe" };
		char const *const number[kTapWords] = { "7", "drain", "100", "-200", "3x0", "500", "100000", "pipe" };
		char const *const name[kTapWords] = { "7", "drain", "100", "-200", "300", "500", "100000", "a name of thirty-two letters!!!!" };

		Check(!TapFromWords(kind, &tap, &why), "a kind that is neither source nor drain is refused: " + why);
		Check(!TapFromWords(number, &tap, &why), "a field that is no whole number is refused: " + why);
		Check(!TapFromWords(name, &tap, &why), "a name past 31 letters is refused: " + why);
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
