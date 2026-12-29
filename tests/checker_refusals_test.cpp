// The test for tests/scenarios/checker-refusals.txt: the lines a scene checker refuses by the meaning of a word. Written 2026-12-29 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". No checker is started: the table and the checkers' SOURCE are read (as text, hostile input), and the rule each checker declares is run on the row's line.
//
// Each row names a checker, one of checker_arguments.h's functions, a line (the words after the program) and the words the refusal starts with. A row is TRUE when
//  1. the checker's source calls that function with its own name, and the rule it declares (the word's place and the words or numbers it takes, read from the call) refuses the row's line with
//     those words (the real function from checker_arguments.h is the one that is run);
//  2. the checker's guard block (the line "// words it reads by meaning (2026-12-29)") stands before the first thing main does that opens a file, so a refused line opens nothing.
// The checkers' own runs (each built, started with the row's line, exit 2 and the words) are what a change is handed in with.

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <fstream>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#include "scenarios/checker_arguments.h"

static int checks = 0;
static int failed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failed += good ? 0 : 1;
}

static std::string ReadSourceFile(std::string const &name)
{
	// /FC in this test's settings makes __FILE__ the whole path of this file, so the repository's top is found from it
	std::string path = __FILE__;
	std::string::size_type const tests = path.rfind("tests");

	if (tests == std::string::npos)
	{
		return "";
	}

	std::ifstream file((path.substr(0, tests) + name).c_str(), std::ios::binary);
	std::stringstream all;

	all << file.rdbuf();

	std::string text = all.str();

	text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
	return text;
}

static std::vector<std::string> Split(std::string const &text, std::string const &by)
{
	std::vector<std::string> parts;
	std::string::size_type from = 0;

	for (;;)
	{
		std::string::size_type const at = text.find(by, from);

		parts.push_back(text.substr(from, at == std::string::npos ? std::string::npos : at - from));

		if (at == std::string::npos)
		{
			return parts;
		}

		from = at + by.size();
	}
}

static std::string Trim(std::string text)
{
	while (!text.empty() && (text.back() == ' ' || text.back() == '\t'))
	{
		text.pop_back();
	}

	while (!text.empty() && (text.front() == ' ' || text.front() == '\t'))
	{
		text.erase(text.begin());
	}

	return text;
}

// The words between the quotes of a text: "a", "b" -> a, b
static std::vector<std::string> Quoted(std::string const &text)
{
	std::vector<std::string> words;
	std::regex const quoted("\"([^\"]*)\"");

	for (std::sregex_iterator it(text.begin(), text.end(), quoted), end; it != end; ++it)
	{
		words.push_back((*it)[1].str());
	}

	return words;
}

// What every call of function in the source (with this program's name) says of this line: the refusals, one for each call that refuses it
static std::vector<std::string> Refusals(std::string const &source, std::string const &function, std::string const &program, std::vector<std::string> const &line)
{
	std::vector<std::string> given = {program};

	given.insert(given.end(), line.begin(), line.end());

	std::vector<char const *> argv;

	for (std::string const &word : given)
	{
		argv.push_back(word.c_str());
	}

	int const argc = (int)argv.size();
	std::vector<std::string> refusals;
	std::string const open = "checker_arguments::" + function + "(\"" + program + "\", ";
	std::string::size_type at = source.find(open);

	while (at != std::string::npos)
	{
		std::string::size_type const callEnd = source.find("\n", at);
		std::string const call = source.substr(at + open.size(), callEnd == std::string::npos ? std::string::npos : callEnd - at - open.size());
		std::smatch m;

		if (function == "OneOf" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+), \\{([^}]*)\\}\\)")))
		{
			std::vector<std::string> const words = Quoted(m[2].str());
			std::vector<char const *> list;

			for (std::string const &word : words)
			{
				list.push_back(word.c_str());
			}

			refusals.push_back(checker_arguments::OneOf(program.c_str(), argc, argv.data(), atoi(m[1].str().c_str()), list));
		}
		else if (function == "CountFor" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+), \\{(.*)\\}\\)")))
		{
			std::vector<checker_arguments::WordCount> counts;
			std::string const entries = m[2].str();
			std::regex const entry("\\{\"([^\"]*)\", (\\d+), (\\d+)\\}");
			std::vector<std::string> words;
			std::vector<std::pair<int, int>> numbers;

			for (std::sregex_iterator it(entries.begin(), entries.end(), entry), end; it != end; ++it)
			{
				words.push_back((*it)[1].str());
				numbers.push_back({atoi((*it)[2].str().c_str()), atoi((*it)[3].str().c_str())});
			}

			for (size_t index = 0; index < words.size(); index++)
			{
				counts.push_back({words[index].c_str(), numbers[index].first, numbers[index].second});
			}

			refusals.push_back(checker_arguments::CountFor(program.c_str(), argc, argv.data(), atoi(m[1].str().c_str()), counts));
		}
		else if (function == "WholeNumber" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+), (-?\\d+)L?, (-?\\d+)L?\\)")))
		{
			refusals.push_back(checker_arguments::WholeNumber(program.c_str(), argc, argv.data(), atoi(m[1].str().c_str()), atol(m[2].str().c_str()), atol(m[3].str().c_str())));
		}
		else if (function == "WholeNumberAfter" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+), (\\d+), (-?\\d+), (-?\\d+)\\)")))
		{
			refusals.push_back(checker_arguments::WholeNumberAfter(program.c_str(), argc, argv.data(), atoi(m[1].str().c_str()), atoi(m[2].str().c_str()), atol(m[3].str().c_str()), atol(m[4].str().c_str())));
		}
		else if (function == "GroupWhole" && std::regex_search(call, m, std::regex("^(\\d+), (\\d+)\\)")))
		{
			refusals.push_back(checker_arguments::GroupWhole(program.c_str(), argc, atoi(m[1].str().c_str()), atoi(m[2].str().c_str())));
		}

		at = source.find(open, at + 1);
	}

	return refusals;
}

int main()
{
	std::string const table = ReadSourceFile("tests/scenarios/checker-refusals.txt");

	Check(!table.empty(), "tests/scenarios/checker-refusals.txt is read");

	std::vector<std::string> const lines = Split(table, "\n");
	size_t rows = 0;

	for (std::string const &raw : lines)
	{
		std::string const line = Trim(raw);

		if (line.empty() || line[0] == '#')
		{
			continue;
		}

		rows++;

		std::vector<std::string> const fields = Split(line, " | ");

		if (fields.size() != 4)
		{
			Check(false, "a row has four fields (checker | function | line | words): " + line);
			continue;
		}

		std::string const checker = Trim(fields[0]), function = Trim(fields[1]), words = Trim(fields[3]);
		std::vector<std::string> given;

		for (std::string const &word : Split(Trim(fields[2]), " "))
		{
			if (!word.empty())
			{
				given.push_back(word);
			}
		}

		std::string const name = checker + " " + function + " " + Trim(fields[2]);
		std::string const source = ReadSourceFile("tests/scenarios/" + checker + ".cpp");

		Check(!source.empty() && (function == "OneOf" || function == "CountFor" || function == "WholeNumber" || function == "WholeNumberAfter" || function == "GroupWhole"), name + ": the checker's source is read and the function is one of the header's");
		Check(words.compare(0, checker.size() + 2, checker + ": ") == 0, name + ": the words begin with the checker's name");

		std::vector<std::string> const refusals = Refusals(source, function, checker, given);
		bool said = false;

		for (std::string const &refusal : refusals)
		{
			said = said || (!refusal.empty() && refusal.compare(0, words.size(), words) == 0);
		}

		Check(said, name + ": a call in the source refuses this line, with \"" + words + "\"");

		std::string::size_type const mainAt = source.find("int main(") != std::string::npos ? source.find("int main(") : source.find("int wmain(");
		std::string::size_type const guardAt = source.find("// words it reads by meaning (2026-12-29)");

		Check(mainAt != std::string::npos && guardAt != std::string::npos && guardAt > mainAt, name + ": the checker has the guard block in main");

		bool opensFirst = false;

		for (char const *opens : {".Open(", "fopen(", "fopen_s(", "ReadAll(", "std::ifstream", "CreateFile", "ReadShapes(", "AlienLists(", "write_file(", "fs::directory_iterator"})
		{
			std::string::size_type const at = source.find(opens, mainAt == std::string::npos ? 0 : mainAt);

			opensFirst = opensFirst || (at != std::string::npos && guardAt != std::string::npos && at < guardAt);
		}

		Check(!opensFirst, name + ": nothing in main opens a file before the guard block");
	}

	Check(rows >= 1, "the table holds rows");

	printf("%d checks, %d failed\n", checks, failed);

	return failed == 0 ? 0 : 1;
}
