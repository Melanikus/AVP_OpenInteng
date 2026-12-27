// The test that keeps the level's identity the one way to know a level (openinteng/engine/files/level_file.h): NO CODE OF THE EDITOR KEEPS THE ADDRESS OF A LEVEL FILE, OR OF
// ITS CHUNKS, TO KNOW THE LEVEL BY. An address does not name a level: the next open can stand where the last one stood, and a level swapped in memory keeps its file object
// and gets new chunks. What outlives a frame keeps a LevelIdentity (or LevelSeen, LevelAsItWas) and is handed the file at hand each time.
// HOW: a rule nothing enforces is not a rule, so this reads every .cpp and .h under openinteng for a variable or a member that is a pointer to OpenLevelFile or File_Chunk
// (a line that declares one and ends there, with or without "= nullptr": a local set from a call, and a function's parameter, are not kept and do not match). Each one found
// has to be on the list below, with its reason; any other fails the test with its file and line. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".

#include <windows.h>
#include <stdio.h>

#include <regex>
#include <string>
#include <vector>

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// THE POINTERS THAT MAY BE KEPT, each with why it is not a way to know a level by: the file's path from openinteng, with '/', then the declaration's name
struct Allowed
{
	char const *file;
	char const *name;
	char const *why;
};

static Allowed const kAllowed[] =
{
	{ "engine/files/level_file.h", "level", "the file object's own loaded level" },
	{ "engine/core/editor_main.cpp", "editedLevel", "the editor's own hold of the open level: it IS the file at hand" },
	{ "engine/core/editor_shared.h", "editedLevel", "the same, declared for the other files" },
	{ "engine/level/level_objects.cpp", "theOpenLevel", "the hold handed to the lookups (LevelObjects_Use): the file at hand" },
	{ "engine/level/level_objects.cpp", "theOpenLevelForEdit", "the same, for the edits (LevelObjects_OpenForEdit)" },
	{ "engine/level/level_store.h", "open", "a store handed to one call: it does not outlive it" },
	{ "modes/object-placement/simple_object_edit.cpp", "store", "the save's index is made for one call's store" },
	{ "modes/object-placement/simple_object_edit.cpp", "level", "the same index's loaded level, set with the identity it is known by (madeOn)" },
	{ "modes/waypoint/autoplot_command.cpp", "open", "the file at hand, set by each plot frame after its compare with the level the run began on" },
	{ "modes/waypoint/waypoint_mode.h", "open", "a command's own arguments: one call" },
	{ "modes/waypoint/waypoint_mode.h", "lastOpen", "the level of the last command, for the snap places; let go when the level goes (LevelReopen_Open: waypointMode.Enter)" },
};

static std::string FileText(std::string const &path)
{
	std::string text;
	FILE *file = nullptr;

	if (fopen_s(&file, path.c_str(), "rb") != 0 || !file)
	{
		return text;
	}

	char block[65536];
	size_t got = 0;

	while ((got = fread(block, 1, sizeof(block), file)) > 0 && text.size() < (64u << 20))
	{
		text.append(block, got);
	}

	fclose(file);
	return text;
}

static void Walk(std::string const &folder, std::string const &shown, std::vector<std::pair<std::string, std::string> > *files)
{
	WIN32_FIND_DATAA found;
	HANDLE const find = FindFirstFileA((folder + "\\*").c_str(), &found);

	if (find == INVALID_HANDLE_VALUE)
	{
		return;
	}

	do
	{
		std::string const name = found.cFileName;

		if (name == "." || name == "..")
		{
			continue;
		}

		if (found.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			Walk(folder + "\\" + name, shown + name + "/", files);
		}
		else if ((name.size() > 4 && name.compare(name.size() - 4, 4, ".cpp") == 0) || (name.size() > 2 && name.compare(name.size() - 2, 2, ".h") == 0))
		{
			files->push_back(std::make_pair(folder + "\\" + name, shown + name));
		}
	}
	while (FindNextFileA(find, &found));

	FindClose(find);
}

int main()
{
	setvbuf(stdout, NULL, _IONBF, 0);

	std::vector<std::pair<std::string, std::string> > files;

	Walk("openinteng", "", &files);
	Check(files.size() > 300, "the editor's sources are found from the tree's root (" + std::to_string(files.size()) + " .cpp and .h under openinteng)");

	// a declaration of a kept pointer: [static|extern|thread_local] OpenLevelFile|File_Chunk [const] * [const] name [= nullptr|0|NULL];
	std::regex const kept("^\\s*(?:(?:static|extern|thread_local)\\s+)*(?:OpenLevelFile|File_Chunk)(?:\\s+const)?\\s*\\*\\s*(?:const\\s+)?([A-Za-z_][A-Za-z0-9_]*)\\s*(?:=\\s*(?:nullptr|0|NULL)\\s*)?;");
	std::vector<bool> used(sizeof(kAllowed) / sizeof(kAllowed[0]), false);
	size_t foundAll = 0, notAllowed = 0;

	for (std::pair<std::string, std::string> const &file : files)
	{
		std::string const text = FileText(file.first);
		size_t lineNumber = 0;

		for (size_t at = 0; at < text.size(); )
		{
			size_t const end = text.find('\n', at);
			std::string const line = text.substr(at, (end == std::string::npos ? text.size() : end) - at);

			at = end == std::string::npos ? text.size() : end + 1;
			lineNumber++;

			std::smatch match;

			if (line.size() > 400 || !std::regex_search(line, match, kept))
			{
				continue;
			}

			foundAll++;

			bool allowed = false;

			for (size_t i = 0; i < used.size(); i++)
			{
				if (file.second == kAllowed[i].file && match[1].str() == kAllowed[i].name)
				{
					allowed = true;
					used[i] = true;
				}
			}

			if (!allowed)
			{
				notAllowed++;
				Check(false, file.second + ":" + std::to_string(lineNumber) + ": the pointer \"" + match[1].str() + "\" is kept: keep the level's identity (level_file.h) and take the file at hand, or put it on this test's list with its reason");
			}
		}
	}

	Check(notAllowed == 0, std::to_string(foundAll) + " kept pointers to a level file or its chunks were found, and every one is on the list");

	for (size_t i = 0; i < used.size(); i++)
	{
		Check(used[i], std::string("the list's ") + kAllowed[i].file + " \"" + kAllowed[i].name + "\" is still there (a name that is gone is taken off the list): " + kAllowed[i].why);
	}

	// the old way's own name is gone: no code names it, and no words but the lines that say what it was. Those are old lines kept as they were written, each with the one
	// new line beside it that says what the number is now (kWasWords); a mention anywhere else fails.
	static char const *const kWasWords[] =
	{
		"at each Save a copy (its Generation() until 2026-11-17:",                      // editor_main.cpp: the mode's Exit, as it was until that day
		"(Generation() missed a same-size edit:",                                       // editor_screen_keys.cpp: why the view counts changes
		"// Generation() is one more. The name is not judged here",                     // object_edit.h: a rename is a swap
		"Generation() was the level's count of swaps until 2026-12-26;",                 // the new line beside each of the three
	};
	size_t callers = 0;

	for (std::pair<std::string, std::string> const &file : files)
	{
		std::string const text = FileText(file.first);

		for (size_t at = text.find("Generation()"); at != std::string::npos; at = text.find("Generation()", at + 1))
		{
			bool const others = at >= 13 && text.compare(at - 13, 13, "LevelObjects_") == 0;   // (the count of levels handed to the lookups: another number, 64 bits)
			size_t const lineStart = text.rfind('\n', at) == std::string::npos ? 0 : text.rfind('\n', at) + 1;
			size_t const lineEnd = text.find('\n', at) == std::string::npos ? text.size() : text.find('\n', at);
			std::string const line = text.substr(lineStart, lineEnd - lineStart);
			bool saysWhatItWas = false;

			for (char const *words : kWasWords)
			{
				saysWhatItWas = saysWhatItWas || line.find(words) != std::string::npos;
			}

			if (!others && !saysWhatItWas)
			{
				callers++;
				printf("  names Generation(): %s: %.120s\n", file.second.c_str(), line.c_str());
			}
		}
	}

	Check(callers == 0, "nothing under openinteng names OpenLevelFile's old Generation() any more, in code or in words, but the lines that say what it was (" + std::to_string(callers) + " found)");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
