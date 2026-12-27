// The test for the AutoLink run's hold on its level (openinteng/modes/module-linking/autolink_runner.cpp): THE RUN KEEPS THE LEVEL AS IT WAS AT ITS START, NEVER THE FILE'S
// ADDRESS. Its record numbers are that level's. So each frame's step compares the level at hand with the one kept (level_file.h LevelAsItWas) before it reads the level, and
// its end compares before it writes; a level that was changed, or another level opened, ends the run with nothing written, and the end never falls back on a file the run
// kept. The compare itself is level_file_test's (TestTheLevelAsItWas).
// HOW: the runner owns a worker thread and a renderer with a Direct3D device of its own, which no unit test links. So, as host_autoplot_begin_guard_test does for the plot's
// start, this reads the source: what the run keeps, and the order of the compare and the read in Step, and of the compare and the write in End. Written 2026-12-26 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <stdio.h>

#include <string>

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static std::string FileText(char const *path)
{
	std::string text;
	FILE *file = nullptr;

	if (fopen_s(&file, path, "rb") != 0 || !file)
	{
		return text;
	}

	char block[4096];
	size_t got = 0;

	while ((got = fread(block, 1, sizeof(block), file)) > 0 && text.size() < (8u << 20))
	{
		text.append(block, got);
	}

	fclose(file);
	return text;
}

// The text from `from` to the next line that is exactly "\t}" (the end of a function one tab in), or "" when either is missing
static std::string Body(std::string const &text, std::string const &from)
{
	size_t const start = text.find(from);

	if (start == std::string::npos)
	{
		return std::string();
	}

	size_t const end = text.find("\n\t}\n", start);

	return end == std::string::npos ? std::string() : text.substr(start, end - start);
}

static size_t Count(std::string const &text, std::string const &words)
{
	size_t count = 0;

	for (size_t at = text.find(words); at != std::string::npos; at = text.find(words, at + words.size()))
	{
		count++;
	}

	return count;
}

int main()
{
	std::string const source = FileText("openinteng/modes/module-linking/autolink_runner.cpp");

	Check(!source.empty(), "openinteng/modes/module-linking/autolink_runner.cpp is read (" + std::to_string(source.size()) + " bytes)");

	// what the run keeps
	Check(source.find("LevelAsItWas startedOn;") != std::string::npos, "the run keeps the level as it was at its start (LevelAsItWas startedOn)");
	Check(source.find("OpenLevelFile *open = nullptr;") == std::string::npos && source.find("p.open") == std::string::npos, "and keeps no file: no member holds one, and nothing reads p.open");
	Check(Count(source, "p.startedOn.Take(open);") == 2, "both starts (AutoLink, Load from file) take the level");

	// the frame's step: the compare, then the read
	std::string const step = Body(source, "\tvoid AutoLinkRunner::Step(OpenLevelFile *open, Frame *out)\n\t{\n");
	size_t const compareAt = step.find("!p.startedOn.Still(open)");
	size_t const readAt = step.find("ReadModuleLinks(");

	Check(!step.empty(), "Step is found, and takes the level file at hand");
	Check(compareAt != std::string::npos && readAt != std::string::npos && compareAt < readAt, "Step compares the level at hand with the one kept before it reads the level");
	Check(step.find("p.wentWhy.empty() && ReadModuleLinks(open->Level()") != std::string::npos, "and reads a module's links only from the level at hand, and only while the run's level is still there");
	Check(step.find("p.cancel.store(true);") != std::string::npos, "a level that is not the run's tells the worker to stop");

	// the end: the compare (Step's, just made), then the write
	std::string const end = Body(source, "\tAutoLinkResult AutoLinkRunner::End(OpenLevelFile *open, AutoLinkRunCounts *counts, std::string *why)\n\t{\n");
	size_t const lastStepAt = end.find("Step(open, &rest);");
	size_t const refuseAt = end.find("return AutoLinkResult::LevelChanged;");
	size_t const writeAt = end.find("AutoLink_WriteTrees(open, ");

	Check(!end.empty(), "End is found");
	Check(lastStepAt != std::string::npos && refuseAt != std::string::npos && writeAt != std::string::npos && lastStepAt < refuseAt && refuseAt < writeAt,
		"End makes the step's compare, gives LevelChanged when the level is not the run's, and only after that writes the trees");
	Check(end.find("open ? open :") == std::string::npos, "and writes into the file at hand alone: no falling back on a file the run kept");

	printf("%s: %d failed\n", checksFailed ? "FAILED" : "ok", checksFailed);
	return checksFailed ? 1 : 0;
}
