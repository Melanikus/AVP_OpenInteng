// The words a checker (a verify_*.exe or make_*.exe a scene runs) is given, and the ones it refuses. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// A checker used to read the words it knew and let the rest pass: a stray "--fast", a word typed one place late, a word left over from an older form of the line were all ignored, and the checker
// said "ok" about something it had not been asked. Now each checker's main starts with Refusal(): it names the most words the checker takes and the dash words it knows, and a line that
// breaks either is refused (the checker prints the refusal and exits 2) before any file is opened.
//
// Only counts and dash words are decided here. What a checker's own words mean (the names of its checks, the numbers) stays in the checker, which refuses a name it does not know in its own way.

#pragma once

#include <stddef.h>
#include <string.h>

#include <initializer_list>
#include <string>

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

} // namespace checker_arguments
