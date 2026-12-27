// The test that keeps the level's identity the one way to know a level (openinteng/engine/files/level_file.h): NO CODE OF THE EDITOR KEEPS THE ADDRESS OF A LEVEL FILE, OR OF
// ITS CHUNKS, TO KNOW THE LEVEL BY. An address does not name a level: the next open can stand where the last one stood, and a level swapped in memory keeps its file object
// and gets new chunks. What outlives a frame keeps a LevelIdentity (or LevelSeen, LevelAsItWas) and is handed the file at hand each time.
// HOW: a rule nothing enforces is not a rule, so this reads every .cpp and .h under openinteng for a variable or a member that is a pointer to OpenLevelFile or File_Chunk
// (a line that declares one and ends there, with or without "= nullptr": a local set from a call, and a function's parameter, are not kept and do not match). Each one found
// has to be on the list below, with its reason; any other fails the test with its file and line. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
// WHICH POINTERS: to OpenLevelFile, and to any chunk of the game's library: Chunk, Chunk_With_Children and every type whose name ends in _Chunk (File_Chunk, Object_Chunk, ...).
// WHAT "KEPT" IS, as this test tells it: a declaration that is NOT inside the body of a function (a member of a struct or class, a variable of a file or a namespace), or one
// marked static, extern or thread_local wherever it stands. A plain local of a function is not kept, though it may be set to nothing and filled later. The test follows the
// braces of each file to know where it is (KeptPointersIn, with its own rows on a made text, below).
// WHAT IT DOES NOT SEE: a pointer inside another type (a std::vector, std::map or unique_ptr of them, a std::pair, an array), a reference, a pointer held as void * or as a
// number, one declared with others on a line or by a macro or a typedef, and a declaration cut over two lines. Those are a reader's to catch in review.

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
	// records and bundles that hold a chunk of the level: types, not variables. What matters is who keeps one, and for how long
	{ "engine/files/level_file.cpp", "before", "the library's own \"file being loaded\", put back when a load ends (ParentFileGuard): it lives for one load" },
	{ "engine/files/level_file.h", "chunk", "the file object's own table of its loaded chunks and their bytes: it is the level, and is made again at every open and swap" },
	{ "engine/level/shape_edit.cpp", "header", "a bundle made and used inside one call (a shape's chunks; an object whose place moves)" },
	{ "engine/level/shape_edit.cpp", "points", "a bundle made and used inside one call" },
	{ "engine/level/shape_edit.cpp", "polygons", "a bundle made and used inside one call" },
	{ "engine/level/shape_edit.cpp", "polyNormals", "a bundle made and used inside one call" },
	{ "engine/level/shape_edit.cpp", "pointNormals", "a bundle made and used inside one call" },
	{ "engine/level/strategy_lookup.h", "chunk", "a record a lookup hands back: who keeps one over a frame keeps the level's identity beside it (an object's strategy)" },
	{ "engine/level/strategy_lookup.h", "viobject", "a record a lookup hands back: who keeps one over a frame keeps the level's identity beside it (a virtual object)" },
	{ "engine/level/strategy_lookup.h", "generator", "a record a lookup hands back: who keeps one over a frame keeps the level's identity beside it (a generator)" },
	{ "engine/level/strategy_lookup.h", "placed", "a record a lookup hands back: who keeps one over a frame keeps the level's identity beside it (a placed hierarchy)" },
	{ "modes/adjacent-modules/entry_recalc.h", "adjacency", "one entry of a recalculation's list, made and written in one command" },
	{ "modes/object-placement/move_rel_poly_edit.cpp", "chunk", "a bundle made and used inside one call (an object's header)" },
	{ "modes/shared/fields/field_adapters.h", "chunk", "one run of an editable record's fields: the record is made again for the level at hand each time it is shown" },
	{ "modes/texture-map/uv_edit.cpp", "polygonsChunk", "a bundle made and used inside one call (one polygon's read or write)" },
	{ "modes/texture-map/uv_edit.cpp", "uvChunk", "a bundle made and used inside one call" },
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

// One kept pointer found in a text: its line (from 1) and its name
struct Kept
{
	size_t line;
	std::string name;
};

// A line of code with what is not code taken out: // comments, the insides of "strings" and 'c' letters, and /* comments */ (inBlock goes from line to line)
static std::string CodeOf(std::string const &line, bool *inBlock)
{
	std::string code;

	for (size_t i = 0; i < line.size(); i++)
	{
		if (*inBlock)
		{
			if (line[i] == '*' && i + 1 < line.size() && line[i + 1] == '/')
			{
				*inBlock = false;
				i++;
			}

			continue;
		}

		if (line[i] == '/' && i + 1 < line.size() && line[i + 1] == '/')
		{
			break;
		}

		if (line[i] == '/' && i + 1 < line.size() && line[i + 1] == '*')
		{
			*inBlock = true;
			i++;
			continue;
		}

		if (line[i] == '"' || line[i] == '\'')
		{
			char const quote = line[i];

			for (i++; i < line.size() && line[i] != quote; i++)
			{
				i += line[i] == '\\' ? 1 : 0;
			}

			code += quote == '"' ? "\"\"" : "' '";
			continue;
		}

		code += line[i];
	}

	return code;
}

// WHAT IS KEPT IN ONE FILE'S TEXT, for a pattern of declaration (`declared`: the marks in its first group, the name in its second). The braces are followed: a brace opened after a function's head, or after a statement's (if, else, for, a lambda ...), opens CODE, where
// a plain declaration is a local and is not kept; a brace opened after struct, class, union, enum or namespace, or one that opens a list of values, does not. A declaration
// marked static, extern or thread_local is kept wherever it stands.
static std::vector<Kept> KeptIn(std::string const &text, std::regex const &declared)
{
	static std::regex const typeHead("\\b(?:struct|class|union|enum|namespace)\\b");
	static std::regex const marked("\\b(?:static|extern|thread_local)\\b");

	std::vector<Kept> found;
	std::vector<bool> scopeIsCode;   // one for each brace that is open: whether it opened code
	std::string head;                // the code since the last ';', '{' or '}': what stands before the next brace
	bool inBlock = false;
	size_t lineNumber = 0, codeDepth = 0;

	for (size_t at = 0; at < text.size(); )
	{
		size_t const end = text.find('\n', at);
		std::string const line = text.substr(at, (end == std::string::npos ? text.size() : end) - at);

		at = end == std::string::npos ? text.size() : end + 1;
		lineNumber++;

		if (line.size() > 4000)
		{
			continue;   // (no declaration is that long; a table's line may be)
		}

		std::string const code = CodeOf(line, &inBlock);
		size_t const first = code.find_first_not_of(" \t\r");

		if (first == std::string::npos || code[first] == '#')
		{
			continue;   // nothing, or a line for the preprocessor
		}

		std::smatch match;

		if (code.size() <= 400 && std::regex_search(code, match, declared) && (codeDepth == 0 || std::regex_search(match[1].first, match[1].second, marked)))
		{
			found.push_back({ lineNumber, match[2].str() });
		}

		for (char const c : code)
		{
			if (c == '{')
			{
				size_t last = head.find_last_not_of(" \t\r");
				bool isCode = false;

				if (last == std::string::npos)
				{
					isCode = codeDepth > 0;   // a brace of its own: what it stands in
				}
				else if (head[last] == '=' || head[last] == ',' || head[last] == '(')
				{
					isCode = codeDepth > 0;   // a list of values
				}
				else if (head[last] == ')' || !std::regex_search(head, typeHead))
				{
					isCode = true;            // a function's head (also one that gives back a struct), a statement's, a lambda's
				}

				scopeIsCode.push_back(isCode);
				codeDepth += isCode ? 1 : 0;
				head.clear();
			}
			else if (c == '}')
			{
				if (!scopeIsCode.empty())
				{
					codeDepth -= scopeIsCode.back() ? 1 : 0;
					scopeIsCode.pop_back();
				}

				head.clear();
			}
			else if (c == ';')
			{
				head.clear();
			}
			else
			{
				head += c;
			}
		}

		head += ' ';
	}

	return found;
}

static std::vector<Kept> KeptPointersIn(std::string const &text)
{
	// [static|extern|thread_local|mutable|const ...] [class|struct] OpenLevelFile|Chunk|Chunk_With_Children|<Name>_Chunk [const] * [const] name [= nullptr|0|NULL];
	static std::regex const declared("^\\s*((?:(?:static|extern|thread_local|mutable|const)\\s+)*)(?:(?:class|struct)\\s+)?(?:OpenLevelFile|Chunk|Chunk_With_Children|[A-Za-z_][A-Za-z0-9_]*_Chunk)"
		"(?:\\s+const)?\\s*\\*\\s*(?:const\\s+)?([A-Za-z_][A-Za-z0-9_]*)\\s*(?:=\\s*(?:nullptr|0|NULL)\\s*)?;");

	return KeptIn(text, declared);
}

// THE LOOKUP'S RECORDS KEPT (strategy_lookup.h: ObjectStrategy, VirtualObjectRef, GeneratorRef, PlacedHierarchyRef). Each holds a chunk of the level; who keeps one past
// a function keeps the level's identity beside it (the list's reason for them, below). Today none is kept: every one is a local of a function. This finds the first
// that is (a member, a variable of a file or a namespace, a static), held as itself or in a container, so its keeping is looked at when it comes.
static std::vector<Kept> KeptRecordsIn(std::string const &text)
{
	static std::regex const declared("^\\s*((?:(?:static|extern|thread_local|mutable|const)\\s+)*)[A-Za-z_:<>, ]*\\b(?:ObjectStrategy|VirtualObjectRef|GeneratorRef|PlacedHierarchyRef)\\b"
		"[A-Za-z_:<>, *&]*?\\s([A-Za-z_][A-Za-z0-9_]*)\\s*(?:=[^;]*)?;");

	return KeptIn(text, declared);
}

static std::string NamesOf(std::vector<Kept> const &kept)
{
	std::string names;

	for (Kept const &one : kept)
	{
		names += (names.empty() ? "" : " ") + one.name + "@" + std::to_string(one.line);
	}

	return names;
}

// The reader's own rows, on a made text: what is kept is found, with its line, and what is not kept is not
static void TheReaderTellsKeptFromLocal()
{
	char const made[] =
		"namespace host\n"                                           // 1
		"{\n"                                                        // 2
		"	Object_Chunk *atNamespace = nullptr;\n"                    // 3  kept: a variable of a namespace
		"	struct Run\n"                                             // 4
		"	{\n"                                                      // 5
		"		OpenLevelFile *member;\n"                               // 6  kept: a member
		"		Shape_Chunk const *constMember = 0;\n"                  // 7  kept: a member
		"		int Count() const { Chunk *inBody = nullptr; return inBody ? 1 : 0; }\n"   // 8  a local of a function written in the struct
		"		Chunk_With_Children *afterBody;\n"                      // 9  kept: the member after it
		"	};\n"                                                     // 10
		"	static int const kTable[] =\n"                            // 11
		"	{\n"                                                      // 12
		"		1, 2,\n"                                                // 13
		"	};\n"                                                     // 14
		"	bool Find(File_Chunk *parameter, Object_Chunk **out)\n"   // 15 a parameter
		"	{\n"                                                      // 16
		"		Object_Chunk *local = nullptr;\n"                       // 17 a local, set to nothing and filled later
		"		static Object_Chunk *keptInAFunction = nullptr;\n"      // 18 kept: static, though inside a function
		"		if (parameter)\n"                                       // 19
		"		{\n"                                                    // 20
		"			Sound_Object_Chunk *deeper;\n"                         // 21 a local, deeper
		"			local = FindIt(parameter); // Object_Chunk *inAComment;\n"   // 22
		"		}\n"                                                    // 23
		"		char const *words = \"File_Chunk *inAString;\";\n"       // 24
		"		auto each = [&](int n) { Light_Chunk *inALambda = nullptr; };\n"   // 25
		"		return local != nullptr;\n"                             // 26
		"	}\n"                                                      // 27
		"	Light_Chunk *afterTheFunction;\n"                         // 28 kept: the namespace's again
		"	int NotAChunk *other;\n"                                  // 29 another type
		"}\n"                                                        // 30
		"extern File_Chunk *declaredElsewhere;\n";                   // 31 kept

	std::string const names = NamesOf(KeptPointersIn(made));

	Check(names == "atNamespace@3 member@6 constMember@7 afterBody@9 keptInAFunction@18 afterTheFunction@28 declaredElsewhere@31",
		"on a made text the reader finds the members, the variables of a namespace and the static one, and no local, parameter, comment or string (" + names + ")");
}

// The records' reader's own row, on a made text
static void TheReaderFindsAKeptRecord()
{
	char const made[] =
		"namespace host\n"                                                  // 1
		"{\n"                                                               // 2
		"	struct ObjectStrategy;\n"                                         // 3  a type named, nothing kept
		"	bool Find(OpenLevelFile *file, ObjectStrategy *out);\n"           // 4  a function's head
		"	struct Cache\n"                                                  // 5
		"	{\n"                                                             // 6
		"		std::vector<GeneratorRef> generators;\n"                       // 7  kept: a member, in a container
		"		host::ObjectStrategy strategy;\n"                              // 8  kept: a member
		"	};\n"                                                            // 9
		"	PlacedHierarchyRef lastPlaced = {};\n"                            // 10 kept: a variable of a namespace
		"	void Use()\n"                                                    // 11
		"	{\n"                                                             // 12
		"		ObjectStrategy local;\n"                                        // 13 a local
		"		std::vector<VirtualObjectRef> refs = List(open);\n"             // 14 a local, filled
		"		static VirtualObjectRef kept;\n"                                // 15 kept: static
		"	}\n"                                                             // 16
		"}\n";                                                              // 17

	std::string const names = NamesOf(KeptRecordsIn(made));

	Check(names == "generators@7 strategy@8 lastPlaced@10 kept@15",
		"on a made text the records' reader finds the members, the namespace's variable and the static one, and no local or function head (" + names + ")");
}

int main()
{
	setvbuf(stdout, NULL, _IONBF, 0);

	TheReaderTellsKeptFromLocal();
	TheReaderFindsAKeptRecord();

	std::vector<std::pair<std::string, std::string> > files;

	Walk("openinteng", "", &files);
	Check(files.size() > 300, "the editor's sources are found from the tree's root (" + std::to_string(files.size()) + " .cpp and .h under openinteng)");

	std::vector<bool> used(sizeof(kAllowed) / sizeof(kAllowed[0]), false);
	size_t foundAll = 0, notAllowed = 0;

	for (std::pair<std::string, std::string> const &file : files)
	{
		for (Kept const &one : KeptPointersIn(FileText(file.first)))
		{
			foundAll++;

			bool allowed = false;

			for (size_t i = 0; i < used.size(); i++)
			{
				if (file.second == kAllowed[i].file && one.name == kAllowed[i].name)
				{
					allowed = true;
					used[i] = true;
				}
			}

			if (!allowed)
			{
				notAllowed++;
				Check(false, file.second + ":" + std::to_string(one.line) + ": the pointer \"" + one.name + "\" is kept: keep the level's identity (level_file.h) and take the file at hand, or put it on this test's list with its reason");
			}
		}
	}

	Check(notAllowed == 0, std::to_string(foundAll) + " kept pointers to a level file or its chunks were found, and every one is on the list");

	// and no lookup record is kept anywhere (KeptRecordsIn): when the first is, this says where, and its keeper is looked at
	size_t records = 0;

	for (std::pair<std::string, std::string> const &file : files)
	{
		for (Kept const &one : KeptRecordsIn(FileText(file.first)))
		{
			records++;
			Check(false, file.second + ":" + std::to_string(one.line) + ": a lookup's record \"" + one.name + "\" is kept past a function: keep the level's identity beside it, and put it here with its reason");
		}
	}

	Check(records == 0, "no lookup record (an object's strategy, a virtual object, a generator, a placed hierarchy) is kept past a function");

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
