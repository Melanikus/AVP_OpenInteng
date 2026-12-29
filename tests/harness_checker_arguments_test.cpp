// The test for tests/scenarios/checker_arguments.h, the words a checker refuses. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code". Pure: no file, no checker started; the words are given.

#include <stdio.h>

#include <string>
#include <vector>

#include "scenarios/checker_arguments.h"

using namespace checker_arguments;

static int checks = 0;
static int failed = 0;

static void Check(bool good, char const *what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what);
	checks++;
	failed += good ? 0 : 1;
}

// the line as main gets it: the program's name first, then the words
static std::string Run(std::vector<char const *> words, size_t most, std::initializer_list<char const *> dashWords = {})
{
	std::vector<char const *> argv = {"verify_x"};

	argv.insert(argv.end(), words.begin(), words.end());

	return Refusal("verify_x", (int)argv.size(), argv.data(), most, dashWords);
}

int main()
{
	puts("the number of words");
	Check(Run({}, 0).empty(), "no word, none taken: accepted");
	Check(Run({"a", "b", "c"}, 3).empty(), "three words, three taken: accepted");
	Check(!Run({"a", "b", "c", "d"}, 3).empty(), "a fourth word, three taken: refused");
	Check(Run({"a", "b", "c", "d"}, 3).find("at most 3") != std::string::npos, "the refusal says how many words it takes");
	Check(Run({"a", "b", "c", "d"}, 3).find("given 4") != std::string::npos, "the refusal says how many it was given");
	Check(!Run({"a"}, 0).empty(), "one word, none taken: refused");
	Check(Run(std::vector<char const *>(200, "w"), kAnyNumber).empty(), "a list checker takes 200 words");

	puts("a dash word");
	Check(!Run({"a", "--fast"}, kAnyNumber).empty(), "a dash word the checker does not know: refused");
	Check(Run({"a", "--fast"}, kAnyNumber).find("--fast") != std::string::npos, "the refusal names the word");
	Check(Run({"a", "--again"}, kAnyNumber, {"--again", "--fps"}).empty(), "a dash word it knows: accepted");
	Check(!Run({"--fps"}, kAnyNumber, {"--again"}).empty(), "a dash word that is another checker's: refused");
	Check(!Run({"-data"}, kAnyNumber, {"--data"}).empty(), "one dash for two: refused (the whole word is matched)");
	Check(!Run({"--again"}, kAnyNumber, {"--again-more"}).empty(), "a word that only begins like a known one: refused");
	Check(!Run({"--again-more"}, kAnyNumber, {"--again"}).empty(), "a word that only begins with a known one: refused");
	Check(!Run({"--"}, kAnyNumber).empty(), "two dashes alone: refused");

	puts("what only looks like a dash word");
	Check(Run({"-"}, 1).empty(), "a lone dash (a value left out) is a value: accepted");
	Check(Run({"-300"}, 1).empty(), "a negative number is a value: accepted");
	Check(Run({"-0.5"}, 1).empty(), "a negative decimal is a value: accepted");
	Check(Run({"-.5"}, 1).empty(), "a negative decimal with no zero is a value: accepted");
	Check(Run({"5000", "-300", "9000"}, 3).empty(), "a place with a negative height: accepted");

	puts("a mode word that is none of the checker's words (2026-12-29)");
	{
		auto const word = [](std::vector<char const *> words, int at, std::initializer_list<char const *> known) {
			std::vector<char const *> argv = {"verify_x"};

			argv.insert(argv.end(), words.begin(), words.end());

			return OneOf("verify_x", (int)argv.size(), argv.data(), at, known);
		};

		Check(word({"a", "b", "same"}, 3, {"same", "differ"}).empty(), "a word it knows: accepted");
		Check(word({"a", "b", "differ"}, 3, {"same", "differ"}).empty(), "the other word it knows: accepted");
		Check(!word({"a", "b", "sane"}, 3, {"same", "differ"}).empty(), "a typo of a word it knows: refused");
		Check(word({"a", "b", "sane"}, 3, {"same", "differ"}).find("verify_x: sane is not a word this checker reads") == 0, "the refusal begins with the program, the word and 'is not a word this checker reads'");
		Check(word({"a", "b", "sane"}, 3, {"same", "differ"}).find("same, differ") != std::string::npos, "and names the words it does read");
		Check(!word({"a", "b", "Same"}, 3, {"same"}).empty(), "a word in the wrong case: refused (the whole word, as it is written)");
		Check(!word({"a", "b", "sam"}, 3, {"same"}).empty(), "a word that only begins a known one: refused");
		Check(!word({"a", "b", "samey"}, 3, {"same"}).empty(), "a word that only begins with a known one: refused");
		Check(word({"a", "b"}, 3, {"same"}).empty(), "no word at that place (an optional one left out): accepted");
		Check(!word({"a", "b", ""}, 3, {"same"}).empty(), "an empty word: refused");
	}

	puts("a number that is none (2026-12-29)");
	{
		auto const number = [](std::vector<char const *> words, int at, long least, long most) {
			std::vector<char const *> argv = {"verify_x"};

			argv.insert(argv.end(), words.begin(), words.end());

			return WholeNumber("verify_x", (int)argv.size(), argv.data(), at, least, most);
		};

		Check(number({"a", "12"}, 2, 0, 100).empty(), "a whole number in range: accepted");
		Check(number({"a", "-5"}, 2, -10, 10).empty(), "a negative whole number in range: accepted");
		Check(number({"a", "0"}, 2, 0, 100).empty(), "zero: accepted");
		Check(!number({"a", "x"}, 2, 0, 100).empty(), "a word: refused (atoi would read it as 0)");
		Check(!number({"a", "2abc"}, 2, 0, 100).empty(), "a number with a tail: refused (atoi would read it as 2)");
		Check(!number({"a", ""}, 2, 0, 100).empty(), "an empty word: refused");
		Check(!number({"a", "1.5"}, 2, 0, 100).empty(), "a decimal where a whole number is read: refused");
		Check(!number({"a", "+5"}, 2, 0, 100).empty(), "a plus sign: refused (strtol would take it; the word is not a decimal number as written)");
		Check(!number({"a", " 5"}, 2, 0, 100).empty(), "a space before the number: refused (strtol would skip it)");
		Check(!number({"a", "-"}, 2, -10, 10).empty(), "a lone minus: refused");
		Check(!number({"a", "- 5"}, 2, -10, 10).empty(), "a minus and a space: refused");
		Check(number({"a", "-0"}, 2, -10, 10).empty(), "minus zero: accepted");
		Check(!number({"a", "101"}, 2, 0, 100).empty(), "above the most: refused");
		Check(!number({"a", "-1"}, 2, 0, 100).empty(), "under the least: refused");
		Check(!number({"a", "99999999999999999999"}, 2, 0, 100).empty(), "a number too large to read: refused");
		Check(number({"a", "x"}, 3, 0, 100).empty(), "no word at that place: accepted");
		Check(number({"a", "x"}, 2, 0, 100).find("verify_x: x is not a whole number from 0 to 100") == 0, "the refusal begins with the program and the word and says the range");
	}

	puts("a number after a word's own letters (2026-12-29)");
	{
		auto const after = [](char const *word, int skip, long least, long most) {
			char const *argv[] = {"verify_x", "a", "b", word};

			return WholeNumberAfter("verify_x", 4, argv, 3, skip, least, most);
		};

		Check(after("split2", 5, 1, 1000).empty(), "split2: the 2 after 'split' is a whole number: accepted");
		Check(!after("splitx", 5, 1, 1000).empty(), "splitx: refused (atol would read it as 0)");
		Check(!after("split", 5, 1, 1000).empty(), "split with no number: refused");
		Check(!after("split0", 5, 1, 1000).empty(), "split0: under the least: refused");
		Check(!after("split2x", 5, 1, 1000).empty(), "split2x: a tail: refused");
		Check(!after("sp", 5, 1, 1000).empty(), "a word shorter than its own letters: refused");
		Check(after("splitx", 5, 1, 1000).find("verify_x: splitx is not a word this checker reads") == 0, "the refusal begins with the program and the whole word");
		Check(after("splitx", 5, 1, 1000).find("from 1 to 1000") != std::string::npos, "and says the range");
	}

	puts("a decimal number (2026-12-29)");
	{
		auto const dec = [](char const *word) {
			char const *argv[] = {"verify_x", "a", "b", "c", word};

			return DecimalNumber("verify_x", 5, argv, 4, -100, 100);
		};

		Check(dec("0.5").empty(), "a decimal with a point: accepted");
		Check(dec("-1.25").empty(), "a negative decimal: accepted");
		Check(dec("7").empty(), "a whole number: accepted");
		Check(dec(".5").empty(), "a decimal with no zero before the point: accepted");
		Check(dec("-0").empty(), "minus zero: accepted");
		Check(!dec("x").empty(), "a word: refused (atof would read it as 0)");
		Check(!dec("1.5abc").empty(), "a tail: refused (atof would read 1.5)");
		Check(!dec("").empty(), "nothing: refused");
		Check(!dec(".").empty(), "a point alone: refused");
		Check(!dec("1.2.3").empty(), "two points: refused");
		Check(!dec("+1").empty(), "a plus: refused");
		Check(!dec(" 1").empty(), "a space: refused");
		Check(!dec("1e2").empty(), "an exponent: refused");
		Check(!dec("nan").empty(), "nan: refused");
		Check(!dec("inf").empty(), "inf: refused");
		Check(!dec("100.5").empty(), "above the most: refused");
		Check(!dec("-100.5").empty(), "under the least: refused");
		Check(dec("x").find("verify_x: x is not a number from -100 to 100") == 0, "the refusal begins with the program and the word and says the range");

		// bounds that are not whole numbers are said as they are, not cut to whole numbers
		{
			char const *argv[] = {"verify_x", "a", "b", "c", "3"};

			Check(DecimalNumber("verify_x", 5, argv, 4, 0.5, 2.5).find("verify_x: 3 is not a number from 0.5 to 2.5") == 0, "bounds with a point: said with their point");
		}
	}

	puts("a hexadecimal word (2026-12-29)");
	{
		auto const hex = [](char const *word) {
			char const *argv[] = {"verify_x", "a", "b", "c", word};

			return HexWord("verify_x", 5, argv, 4, 8);
		};

		Check(hex("00000000").empty(), "eight digits: accepted");
		Check(hex("95540000").empty(), "another eight: accepted");
		Check(hex("fF0a").empty(), "fewer digits, either case: accepted");
		Check(hex("0").empty(), "one digit: accepted");
		Check(!hex("").empty(), "no digit: refused");
		Check(!hex("123456789").empty(), "nine digits: refused");
		Check(!hex("xyz").empty(), "letters that are no digits: refused (strtoul would read 0)");
		Check(!hex("12g4").empty(), "a tail that is none: refused");
		Check(!hex("0x10").empty(), "a 0x: refused");
		Check(!hex("-1").empty(), "a sign: refused");
		Check(!hex(" 10").empty(), "a space: refused");
		Check(hex("zz").find("verify_x: zz is not a hexadecimal number of 1 to 8 digits") == 0, "the refusal begins with the program and the word and says the digits");
		char const *none[] = {"verify_x", "a"};

		Check(HexWord("verify_x", 2, none, 4, 8).empty(), "no word at that place: accepted");
	}

	puts("how many words a mode word takes (2026-12-29)");
	{
		auto const count = [](std::vector<char const *> words) {
			std::vector<char const *> argv = {"verify_x"};

			argv.insert(argv.end(), words.begin(), words.end());

			return CountFor("verify_x", (int)argv.size(), argv.data(), 3, {{"delete", 6, 6}, {"touch", 8, 9}, {"same", 4, 4}});
		};

		Check(count({"a", "b", "delete", "1", "2"}).empty(), "delete with its two words: accepted");
		Check(!count({"a", "b", "delete", "1"}).empty(), "delete with one word: refused");
		Check(!count({"a", "b", "delete", "1", "2", "3"}).empty(), "delete with three: refused");
		Check(count({"a", "b", "delete", "1", "2"}).empty() && count({"a", "b", "same"}).empty(), "same with none after it: accepted");
		Check(!count({"a", "b", "same", "x"}).empty(), "same with a word after it: refused");
		Check(count({"a", "b", "touch", "1", "2", "3", "4"}).empty(), "touch with its four words: accepted");
		Check(count({"a", "b", "touch", "1", "2", "3", "4", "others-may-change"}).empty(), "touch with an eighth word: accepted (the range is 7 to 8 words)");
		Check(!count({"a", "b", "touch", "1", "2", "3"}).empty(), "touch with three: refused (it would have run another mode)");
		Check(!count({"a", "b", "touch", "1", "2", "3", "4", "x", "y"}).empty(), "touch with six: refused");
		Check(count({"a", "b", "other", "1"}).empty(), "a word it is not asked about: not its business");
		Check(count({"a", "b", "delete", "1"}).find("verify_x: delete takes 5 words after the program, the line has 4") == 0, "the refusal says the word, how many it takes and how many the line has");
		Check(count({"a", "b", "touch", "1"}).find("touch takes 7 to 8 words") != std::string::npos, "a range is said as from to");
		Check(count({"a"}).empty(), "no word at that place: accepted");
	}

	puts("an optional group given in part (2026-12-29)");
	{
		Check(GroupWhole("verify_x", 5, 5, 6).empty(), "none of the group given (the line ends before it): accepted");
		Check(GroupWhole("verify_x", 11, 5, 6).empty(), "all six given: accepted");
		Check(!GroupWhole("verify_x", 6, 5, 6).empty(), "one of the six: refused");
		Check(!GroupWhole("verify_x", 10, 5, 6).empty(), "five of the six: refused");
		Check(GroupWhole("verify_x", 6, 5, 6).find("verify_x: words 5 to 10 go together, all 6 or none: 1 were given") == 0, "the refusal names the words by their place in the line (argv), and how many were given");
		Check(!GroupWhole("verify_x", 12, 5, 6).empty(), "more than the six: refused too");
	}

	puts("the line it is given");
	Check(!Refusal("verify_x", 0, nullptr, 1, {}).empty(), "a line with no program name at all: refused");

	printf("%d checks, %d failed\n", checks, failed);

	return failed == 0 ? 0 : 1;
}
