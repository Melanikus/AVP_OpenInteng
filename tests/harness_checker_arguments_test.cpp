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

	puts("the line it is given");
	Check(!Refusal("verify_x", 0, nullptr, 1, {}).empty(), "a line with no program name at all: refused");

	printf("%d checks, %d failed\n", checks, failed);

	return failed == 0 ? 0 : 1;
}
