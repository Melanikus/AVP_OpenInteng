// The words a checker (a verify_*.exe or make_*.exe a scene runs) is given, and the ones it refuses. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// A checker used to read the words it knew and let the rest pass: a stray "--fast", a word typed one place late, a word left over from an older form of the line were all ignored, and the checker
// said "ok" about something it had not been asked. Now each checker's main starts with Refusal(): it names the most words the checker takes and the dash words it knows, and a line that
// breaks either is refused (the checker prints the refusal and exits 2) before any file is opened.
//
// Only counts and dash words are decided here. What a checker's own words mean (the names of its checks, the numbers) stays in the checker, which refuses a name it does not know in its own way.

#pragma once

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <initializer_list>
#include <string>
#include <vector>

namespace checker_arguments
{

// "any number of words" for a checker whose words come in a list (a check and its numbers, again and again)
constexpr size_t kAnyNumber = (size_t)-1;

// A dash word is a word of a dash and a letter ("--fast", "-data"). A lone dash ("-", a place kept for a value left out) and a negative number ("-300", "-0.5") are not: they are values.
inline bool IsDashWord(char const *word)
{
	if (word == nullptr || word[0] != '-' || word[1] == 0)
	{
		return false;
	}

	char const second = word[1];

	return !((second >= '0' && second <= '9') || second == '.');
}

// "" when every word is one the checker takes; else the line to print. program: its name, for the line. argc, argv: main's own, with argv[0] the program. most: the most words after the
// program (kAnyNumber for a list). dashWords: the dash words it knows (none for most of them).
inline std::string Refusal(char const *program, int argc, char const *const *argv, size_t most, std::initializer_list<char const *> dashWords)
{
	if (argc < 1 || argv == nullptr)
	{
		return std::string(program) + ": refused, it was started without its own name, so its words cannot be told";
	}

	size_t const given = (size_t)(argc - 1);

	if (most != kAnyNumber && given > most)
	{
		return std::string(program) + ": refused, it takes at most " + std::to_string(most) + " word(s) and was given " + std::to_string(given);
	}

	for (int at = 1; at < argc; at++)
	{
		if (!IsDashWord(argv[at]))
		{
			continue;
		}

		bool known = false;

		for (char const *dashWord : dashWords)
		{
			known = known || strcmp(argv[at], dashWord) == 0;
		}

		if (!known)
		{
			return std::string(program) + ": refused, it does not know the word " + argv[at];
		}
	}

	return "";
}

// THE WORDS A CHECKER READS BY MEANING (2026-12-29). Refusal() above decides counts and dash words. These three decide the rest of a line before the checker opens anything: a mode word that is
// none of the words it knows, a number that is not a whole number in its range, and an optional group of words given in part. Each gives "" when the line is good, else the line to print (the
// checker prints it and exits 2). A mode word compared with == and everything else taking a default, or a number read with atoi ("x" is 0, "2abc" is 2), reads a typo as something else and says
// "ok" about a line it was not asked.

// The word at argv[at], when there is one (at < argc), must be one of words, as it is written
inline std::string OneOf(char const *program, int argc, char const *const *argv, int at, std::vector<char const *> const &words)
{
	if (at < 1 || at >= argc || argv == nullptr || argv[at] == nullptr)
	{
		return "";
	}

	std::string known;

	for (char const *word : words)
	{
		if (strcmp(argv[at], word) == 0)
		{
			return "";
		}

		known += (known.empty() ? "" : ", ") + std::string(word);
	}

	return std::string(program) + ": " + argv[at] + " is not a word this checker reads (word " + std::to_string(at) + " is one of: " + known + ")";
}

inline std::string OneOf(char const *program, int argc, char const *const *argv, int at, std::initializer_list<char const *> words)
{
	return OneOf(program, argc, argv, at, std::vector<char const *>(words));
}

// The word at argv[at], when there is one, must be a whole decimal number from least to most (strtol, the whole word read: "x", "2abc", "1.5" and "" are not)
inline std::string WholeNumber(char const *program, int argc, char const *const *argv, int at, long least, long most)
{
	if (at < 1 || at >= argc || argv == nullptr || argv[at] == nullptr)
	{
		return "";
	}

	char *end = nullptr;

	errno = 0;

	// strtol skips spaces before a number and takes a plus: neither is a decimal number as written, so the first letter is a digit, or a minus and then a digit
	char const *const first = argv[at][0] == '-' ? argv[at] + 1 : argv[at];
	long const value = strtol(argv[at], &end, 10);
	bool const whole = *first >= '0' && *first <= '9' && end != argv[at] && *end == 0 && errno != ERANGE;

	if (whole && value >= least && value <= most)
	{
		return "";
	}

	return std::string(program) + ": " + argv[at] + " is not a whole number from " + std::to_string(least) + " to " + std::to_string(most) + " (word " + std::to_string(at) + ")";
}

// How many words a mode word takes: one.word at argv[at] means the line holds from least to most words in all (argc, the program counted). A word that is not listed is not asked about here
// (OneOf says whether it is a word at all)
struct WordCount
{
	char const *word;
	int least;
	int most;
};

inline std::string CountFor(char const *program, int argc, char const *const *argv, int at, std::vector<WordCount> const &counts)
{
	if (at < 1 || at >= argc || argv == nullptr || argv[at] == nullptr)
	{
		return "";
	}

	for (WordCount const &one : counts)
	{
		if (strcmp(argv[at], one.word) != 0)
		{
			continue;
		}

		if (argc >= one.least && argc <= one.most)
		{
			return "";
		}

		std::string const words = one.least == one.most ? std::to_string(one.least - 1) : std::to_string(one.least - 1) + " to " + std::to_string(one.most - 1);

		return std::string(program) + ": " + one.word + " takes " + words + " words after the program, the line has " + std::to_string(argc - 1);
	}

	return "";
}

inline std::string CountFor(char const *program, int argc, char const *const *argv, int at, std::initializer_list<WordCount> counts)
{
	return CountFor(program, argc, argv, at, std::vector<WordCount>(counts));
}

// The word at argv[at], when there is one: what follows its first skip letters must be a whole decimal number from least to most. The CALLER has matched those letters (verify_poly's strncmp for "split" of "split2"):
// this function reads only what follows
inline std::string WholeNumberAfter(char const *program, int argc, char const *const *argv, int at, int skip, long least, long most)
{
	if (at < 1 || at >= argc || argv == nullptr || argv[at] == nullptr)
	{
		return "";
	}

	if (strlen(argv[at]) < (size_t)skip)
	{
		return std::string(program) + ": " + argv[at] + " is not a word this checker reads (word " + std::to_string(at) + " is at least " + std::to_string(skip) + " letters)";
	}

	char const *const rest[2] = {program, argv[at] + skip};
	std::string const refused = WholeNumber(program, 2, rest, 1, least, most);

	return refused.empty() ? "" : std::string(program) + ": " + argv[at] + " is not a word this checker reads: what follows its first " + std::to_string(skip) + " letters is not a whole number from " + std::to_string(least) + " to " + std::to_string(most) + " (word " + std::to_string(at) + ")";
}

// The word at argv[at], when there is one, must be a hexadecimal number of 1 to mostDigits digits, as written: no sign, no 0x, no space (strtoul(..., 16) takes all three and reads a letter as 0)
inline std::string HexWord(char const *program, int argc, char const *const *argv, int at, int mostDigits)
{
	if (at < 1 || at >= argc || argv == nullptr || argv[at] == nullptr)
	{
		return "";
	}

	size_t const length = strlen(argv[at]);
	bool whole = length >= 1 && length <= (size_t)mostDigits;

	for (size_t place = 0; whole && place < length; place++)
	{
		char const letter = argv[at][place];

		whole = (letter >= '0' && letter <= '9') || (letter >= 'a' && letter <= 'f') || (letter >= 'A' && letter <= 'F');
	}

	return whole ? "" : std::string(program) + ": " + argv[at] + " is not a hexadecimal number of 1 to " + std::to_string(mostDigits) + " digits (word " + std::to_string(at) + ")";
}

// The word at argv[at], when there is one, must be a decimal number, whole or with a point, from least to most, as written (atof reads "x" as 0 and "1.5abc" as 1.5)
inline std::string DecimalNumber(char const *program, int argc, char const *const *argv, int at, double least, double most)
{
	if (at < 1 || at >= argc || argv == nullptr || argv[at] == nullptr)
	{
		return "";
	}

	// the word as written: an optional minus, then digits with at most one point ("0.5", "-1.25", "2", ".5"); no plus, no space, no exponent, no "nan" or "inf" (strtod and atof take them)
	char const *letter = argv[at][0] == '-' ? argv[at] + 1 : argv[at];
	bool whole = *letter != 0;
	bool anyDigit = false;
	bool point = false;

	for (; whole && *letter != 0; letter++)
	{
		if (*letter >= '0' && *letter <= '9')
		{
			anyDigit = true;
		}
		else if (*letter == '.' && !point)
		{
			point = true;
		}
		else
		{
			whole = false;
		}
	}

	char *end = nullptr;
	errno = 0;

	double const value = whole && anyDigit ? strtod(argv[at], &end) : 0.0;
	// the bounds said as they are given: a whole number as one ("-1000000"), one with a point with it ("0.5"), never cut to a whole number
	auto const bound = [](double number) {
		char text[40];

		snprintf(text, sizeof(text), "%.15g", number);
		return std::string(text);
	};

	if (whole && anyDigit && errno != ERANGE && value >= least && value <= most)
	{
		return "";
	}

	return std::string(program) + ": " + argv[at] + " is not a number from " + bound(least) + " to " + bound(most) + " (word " + std::to_string(at) + ")";
}

// The words from argv[from] on, count of them: given all together or none (a group read only when whole would let a part of it pass unread). argc is the one main gets
inline std::string GroupWhole(char const *program, int argc, int from, int count)
{
	int const given = argc > from ? argc - from : 0;

	if (given == 0 || given == count)
	{
		return "";
	}

	return std::string(program) + ": words " + std::to_string(from) + " to " + std::to_string(from + count - 1) + " go together, all " + std::to_string(count) + " or none: " + std::to_string(given) + " were given";
}

} // namespace checker_arguments
