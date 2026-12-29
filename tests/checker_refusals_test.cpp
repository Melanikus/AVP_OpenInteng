// The test for tests/checker-refusals.txt: the lines a scene checker refuses by the meaning of a word. Written 2026-12-29 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". No checker is started: the table and the checkers' SOURCE are read (as text, hostile input), and the rule each checker declares is run on the row's line.
//
// Each row names a checker, one of checker_arguments.h's functions, a line (the words after the program) and the words the refusal starts with, or "(accepted)" for a line that must NOT be refused.
// A refusing row is TRUE when
//  1. the checker's source calls that function with its own name, the call's own conditions are met by the line (the call stands after `argc > N`, `strcmp(argv[N], "word") == 0` and the like on
//     its source line: it runs only for a line that has that word at that place, as the built checker runs it), and the rule it declares (the word's place and the words or numbers it takes, read from
//     the call) refuses the row's line with those words: the real function from checker_arguments.h is the one that is run;
//  2. the checker's guard block (the line "// words it reads by meaning (2026-12-29)") stands before the first thing main does that opens a file, so a refused line opens nothing.
// An "(accepted)" row is TRUE when no call of the checker's, of any function, whose conditions the line meets, refuses it.
// The checkers' own runs (each built, started with the row's line, exit 2 and the words) are what a change is handed in with.

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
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

// A place in a call: a number, or "argc - N" (the N-th word from the end of the line)
static int Place(std::string const &text, int argc)
{
	return text.compare(0, 4, "argc") == 0 ? argc - atoi(text.c_str() + 7) : atoi(text.c_str());
}

// What a call's own source line says about the line it runs for: the text in front of the call on its source line holds conditions of the forms
//   argc > N,  strcmp(argv[N], "w") == 0 / != 0,  strncmp(argv[N], "w", k) == 0 / != 0.
// A line meets them when it is longer than N words, its word N is one of the "== 0" words (as many as are given for that N, joined by ||), is none of the "!= 0" words, and begins
// with one of the strncmp "== 0" words and with none of the "!= 0" ones. A call with no condition in front of it is for every line.
static bool Met(std::string const &conditions, std::vector<std::string> const &given)
{
	int const argc = (int)given.size();
	auto const word = [&](int at) { return at >= 1 && at < argc ? given[(size_t)at] : std::string(); };
	std::map<int, std::vector<std::string>> equals, differs;
	std::map<int, std::vector<std::pair<std::string, size_t>>> begins, notBegins;
	std::smatch m;
	std::regex const more("argc > (\\d+)"), same("strcmp\\(argv\\[(\\d+|argc - \\d+)\\], \"([^\"]*)\"\\) (==|!=) 0"), prefix("strncmp\\(argv\\[(\\d+|argc - \\d+)\\], \"([^\"]*)\", (\\d+)\\) (==|!=) 0");
	std::string rest = conditions;

	while (std::regex_search(rest, m, more))
	{
		if (argc <= atoi(m[1].str().c_str()))
		{
			return false;
		}

		rest = m.suffix().str();
	}

	rest = conditions;

	while (std::regex_search(rest, m, same))
	{
		(m[3].str() == "==" ? equals : differs)[Place(m[1].str(), argc)].push_back(m[2].str());
		rest = m.suffix().str();
	}

	rest = conditions;

	while (std::regex_search(rest, m, prefix))
	{
		(m[4].str() == "==" ? begins : notBegins)[Place(m[1].str(), argc)].push_back({m[2].str(), (size_t)atoi(m[3].str().c_str())});
		rest = m.suffix().str();
	}

	for (auto const &one : equals)
	{
		if (std::find(one.second.begin(), one.second.end(), word(one.first)) == one.second.end())
		{
			return false;
		}
	}

	for (auto const &one : differs)
	{
		if (std::find(one.second.begin(), one.second.end(), word(one.first)) != one.second.end())
		{
			return false;
		}
	}

	for (auto const &one : begins)
	{
		bool any = false;

		for (auto const &w : one.second)
		{
			any = any || word(one.first).compare(0, w.second, w.first) == 0;
		}

		if (!any)
		{
			return false;
		}
	}

	for (auto const &one : notBegins)
	{
		for (auto const &w : one.second)
		{
			if (word(one.first).compare(0, w.second, w.first) == 0)
			{
				return false;
			}
		}
	}

	return true;
}

// What every call of function in the source (with this program's name) whose conditions the line meets says of this line: the refusals, one for each such call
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
		std::string::size_type const lineStart = source.rfind('\n', at) == std::string::npos ? 0 : source.rfind('\n', at) + 1;
		std::string::size_type const callEnd = source.find("\n", at);
		std::string const conditions = source.substr(lineStart, at - lineStart);
		std::string const call = source.substr(at + open.size(), callEnd == std::string::npos ? std::string::npos : callEnd - at - open.size());
		std::smatch m;

		if (Met(conditions, given))
		{
			if (function == "OneOf" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+|argc - \\d+), \\{([^}]*)\\}\\)")))
			{
				std::vector<std::string> const words = Quoted(m[2].str());
				std::vector<char const *> list;

				for (std::string const &word : words)
				{
					list.push_back(word.c_str());
				}

				refusals.push_back(checker_arguments::OneOf(program.c_str(), argc, argv.data(), Place(m[1].str(), argc), list));
			}
			else if (function == "CountFor" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+|argc - \\d+), \\{(.*)\\}\\)")))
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

				refusals.push_back(checker_arguments::CountFor(program.c_str(), argc, argv.data(), Place(m[1].str(), argc), counts));
			}
			else if (function == "WholeNumber" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+|argc - \\d+), (-?\\d+)L?, (-?\\d+)L?\\)")))
			{
				refusals.push_back(checker_arguments::WholeNumber(program.c_str(), argc, argv.data(), Place(m[1].str(), argc), atol(m[2].str().c_str()), atol(m[3].str().c_str())));
			}
			else if (function == "WholeNumberAfter" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+|argc - \\d+), (\\d+), (-?\\d+)L?, (-?\\d+)L?\\)")))
			{
				refusals.push_back(checker_arguments::WholeNumberAfter(program.c_str(), argc, argv.data(), Place(m[1].str(), argc), atoi(m[2].str().c_str()), atol(m[3].str().c_str()), atol(m[4].str().c_str())));
			}
			else if (function == "DecimalNumber" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+|argc - \\d+), (-?\\d+), (-?\\d+)\\)")))
			{
				refusals.push_back(checker_arguments::DecimalNumber(program.c_str(), argc, argv.data(), Place(m[1].str(), argc), atof(m[2].str().c_str()), atof(m[3].str().c_str())));
			}
			else if (function == "HexWord" && std::regex_search(call, m, std::regex("^argc, argv, (\\d+|argc - \\d+), (\\d+)\\)")))
			{
				refusals.push_back(checker_arguments::HexWord(program.c_str(), argc, argv.data(), Place(m[1].str(), argc), atoi(m[2].str().c_str())));
			}
			else if (function == "GroupWhole" && std::regex_search(call, m, std::regex("^argc, (\\d+), (\\d+)\\)")))
			{
				refusals.push_back(checker_arguments::GroupWhole(program.c_str(), argc, atoi(m[1].str().c_str()), atoi(m[2].str().c_str())));
			}
		}

		at = source.find(open, at + 1);
	}

	return refusals;
}

int main()
{
	// the conditions in front of a call: the rule that decides whether a call runs for a line
	{
		std::vector<std::string> const touch = {"verify_x", "a.rif", "b.rif", "touch", "x", "n2", "n3", "n4"};
		std::string const delOrReorder = "(argc > 3 && (strcmp(argv[3], \"delete\") == 0 || strcmp(argv[3], \"reorder\") == 0) ? ";
		std::string const notModes = "(argc > 3 && strcmp(argv[3], \"any\") != 0 && strcmp(argv[3], \"many\") != 0 && strncmp(argv[3], \"split\", 5) != 0 ? ";

		Check(Met("", touch), "a call with no condition in front of it is for every line");
		Check(!Met(delOrReorder, touch), "a call for delete or reorder is not for a touch line");
		Check(Met(delOrReorder, {"verify_x", "a.rif", "b.rif", "reorder", "1", "2"}), "and is for a reorder line");
		Check(!Met(delOrReorder, {"verify_x", "a.rif"}), "a line shorter than the call's argc > N is not for it");
		Check(Met(notModes, {"verify_x", "a.rif", "b.rif", "x"}), "a call for a word that is none of the modes is for a plain word");
		Check(!Met(notModes, {"verify_x", "a.rif", "b.rif", "many"}), "and not for a mode");
		Check(!Met(notModes, {"verify_x", "a.rif", "b.rif", "split2"}), "and not for a word that begins with one");
	}

	std::string const table = ReadSourceFile("tests/checker-refusals.txt");

	Check(!table.empty(), "tests/checker-refusals.txt is read");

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

		std::string const checker = Trim(fields[0]), words = Trim(fields[3]);
		std::string function = Trim(fields[1]);
		bool const loop = function.size() > 5 && function.compare(function.size() - 5, 5, "+loop") == 0;

		if (loop)
		{
			function.resize(function.size() - 5);
		}

		bool const accepted = words == "(accepted)";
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

		Check(!source.empty() && (function == "LoaderRefusal" || function == "OneOf" || function == "CountFor" || function == "WholeNumber" || function == "WholeNumberAfter" || function == "DecimalNumber" || function == "HexWord" || function == "GroupWhole"), name + ": the checker's source is read and the function is one of the header's");

		if (function == "LoaderRefusal")
		{
			// a word that is no level ends the checker with a refusal and exit 2, not a skip and a 0 (verify_autoplot_measure)
			std::string::size_type const said = source.find(words.substr(words.find(": ") + 2));

			Check(said != std::string::npos && source.find("return 2;", said) != std::string::npos && source.find("return 2;", said) - said < 160, name + ": the checker's source refuses a word the loader does not take with exit 2");
		}
		else if (loop)
		{
			// a loop over the line's words: its call is read (a place of a loop variable cannot be run on a line here), the checker's own runs prove the line
			Check(source.find("checker_arguments::" + function + "(\"" + checker + "\", argc, argv, a") != std::string::npos, name + ": the checker's guard has a loop that calls " + function);
		}
		else if (accepted)
		{
			bool refused = false;

			for (char const *each : {"OneOf", "CountFor", "WholeNumber", "WholeNumberAfter", "DecimalNumber", "HexWord", "GroupWhole"})
			{
				for (std::string const &refusal : Refusals(source, each, checker, given))
				{
					refused = refused || !refusal.empty();
				}
			}

			Check(!refused, name + ": no call in the source whose conditions the line meets refuses it");
		}
		else
		{
			Check(function == "LoaderRefusal" || words.compare(0, checker.size() + 2, checker + ": ") == 0, name + ": the words begin with the checker's name");

			bool said = false;

			for (std::string const &refusal : Refusals(source, function, checker, given))
			{
				said = said || (!refusal.empty() && refusal.compare(0, words.size(), words) == 0);
			}

			Check(said, name + ": a call in the source, whose conditions the line meets, refuses this line with \"" + words + "\"");
		}

		std::string::size_type const mainAt = source.find("int main(") != std::string::npos ? source.find("int main(") : source.find("int wmain(");
		std::string::size_type const guardAt = source.find("// words it reads by meaning (2026-12-29)");

		Check(function == "LoaderRefusal" || (mainAt != std::string::npos && guardAt != std::string::npos && guardAt > mainAt), name + ": the checker has the guard block in main");

		std::string::size_type const cutAt = source.find("argc = at;");

		Check(cutAt == std::string::npos || (guardAt != std::string::npos && guardAt > cutAt), name + ": the guard stands after the line is cut short (verify_texmap takes --baseline and its two words off first)");

		bool opensFirst = false;

		for (char const *opens : {".Open(", "fopen(", "fopen_s(", "ReadAll(", "std::ifstream", "CreateFile", "ReadShapes(", "AlienLists(", "write_file(", "fs::directory_iterator"})
		{
			std::string::size_type const at = source.find(opens, mainAt == std::string::npos ? 0 : mainAt);

			opensFirst = opensFirst || (at != std::string::npos && guardAt != std::string::npos && at < guardAt);
		}

		Check(function == "LoaderRefusal" || !opensFirst, name + ": nothing in main opens a file before the guard block");
	}

	Check(rows >= 1, "the table holds rows");

	// every checker that reads a word of its line with atoi, atol, atoll, atof or strtol/strtoll/strtoul with no end check has the guard block
	{
		std::string path = __FILE__;
		std::string::size_type const tests = path.rfind("tests");
		std::regex const lenient("\\b(atoi|atol|atoll|atof)\\((argv|args)|\\bstrto(l|ll|ul)\\(argv\\[[^\\]]*\\], *(nullptr|0|NULL)|atoi\\(words");
		int seen = 0;

		for (std::filesystem::directory_entry const &file : std::filesystem::directory_iterator(path.substr(0, tests) + "tests/scenarios"))
		{
			std::string const name = file.path().filename().string();

			if (file.path().extension() != ".cpp" || (name.compare(0, 7, "verify_") != 0 && name.compare(0, 5, "make_") != 0))
			{
				continue;
			}

			seen++;

			std::string const source = ReadSourceFile("tests/scenarios/" + name);

			if (std::regex_search(source, lenient))
			{
				Check(source.find("// words it reads by meaning (2026-12-29)") != std::string::npos, name + ": reads a number of its line with a reader that takes \"x\" for 0, and has the guard block");
			}
		}

		Check(seen >= 70, "the scan saw the checkers (" + std::to_string(seen) + " files)");
	}

	printf("%d checks, %d failed\n", checks, failed);

	return failed == 0 ? 0 : 1;
}
