// verify_hierarchy_marks.cpp: the check program of the scenes that set a mark (a keyframe flag) in Hierarchy mode and then save (GitHub #289): the saved file is read back through the
// game's own loader and the root part's poses of every movement are compared with the original model's. Written 2026-12-31 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// USAGE: verify_hierarchy_marks <the original model .rif> <the saved file> <hierarchy name> <marks>
// <marks> is the number whose bits are the marks wanted: 1 is mark 0, 2 is mark 1, 3 is both, up to 16777215 (all 24).
// It passes (exit 0) when, in the saved file, against the original: (1) the hierarchy has the same movements, each with as many root poses at the same moments; (2) EXACTLY ONE pose's
// flag word differs; (3) that pose has the original's flag word with exactly those marks added. Lines say what was found, and which movement and pose it is.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "hierarchy_edit.h"
#include "checker_arguments.h"

HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	if (access != GENERIC_READ || creation != OPEN_EXISTING)
	{
		return INVALID_HANDLE_VALUE;
	}

	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

using namespace host;

static int failed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok    " : "FAILED", what.c_str());
	failed += good ? 0 : 1;
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_hierarchy_marks", argc, argv, 4, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	// words it reads by meaning (2026-12-29): its number of marks, which must be a whole number in its range: refused here, before anything is opened (checker_arguments.h)
	for (std::string const &refused : {
		checker_arguments::WholeNumber("verify_hierarchy_marks", argc, argv, 4, 1, 16777215)
	})
	{
		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	if (argc == 1)
	{
		// no arguments (the suite runs every .args with none): nothing to check, and it says so, as the other check programs do
		printf("usage: verify_hierarchy_marks <original model> <saved file> <hierarchy> <marks>: no files were named, so nothing was checked here\n");
		printf("All checks passed\n");
		return 0;
	}

	if (argc < 5)
	{
		printf("usage: verify_hierarchy_marks <original model> <saved file> <hierarchy> <marks>\n");
		return 2;
	}

	OpenLevelFile original, saved;

	Check(original.Open(argv[1]) == LevelOpenResult::Opened, "the original model opens");
	Check(saved.Open(argv[2]) == LevelOpenResult::Opened, "the saved file is taken by the game's own loader");

	std::string const hierarchy = argv[3];
	uint32_t const marks = (uint32_t)atoi(argv[4]);

	std::vector<SequenceInfo> before, after;

	Check(HierarchyEdit_Sequences(&original, hierarchy, &before) == HierarchyEditResult::Done && HierarchyEdit_Sequences(&saved, hierarchy, &after) == HierarchyEditResult::Done && !before.empty(),
		"both have the hierarchy's movements");
	Check(before.size() == after.size(), "as many movements in both (" + std::to_string((unsigned long long)before.size()) + " and " + std::to_string((unsigned long long)after.size()) + ")");

	size_t differing = 0, poses = 0;

	for (size_t m = 0; m < before.size() && m < after.size(); m++)
	{
		std::vector<FrameInfo> a, b;
		std::string const which = "movement " + std::to_string(before[m].number) + " sub " + std::to_string(before[m].subNumber);

		if (before[m].number != after[m].number || before[m].subNumber != after[m].subNumber)
		{
			Check(false, which + " is in the same place of the saved file's list");
			continue;
		}

		// a movement with no root poses reads the same way in both, or the files differ
		bool const readA = HierarchyEdit_RootFrames(&original, hierarchy, before[m].number, before[m].subNumber, &a) == HierarchyEditResult::Done;
		bool const readB = HierarchyEdit_RootFrames(&saved, hierarchy, before[m].number, before[m].subNumber, &b) == HierarchyEditResult::Done;

		if (readA != readB || a.size() != b.size())
		{
			Check(false, which + ": the root part's poses read alike in both (" + std::to_string((unsigned long long)a.size()) + " and " + std::to_string((unsigned long long)b.size()) + ")");
			continue;
		}

		for (size_t i = 0; i < a.size(); i++)
		{
			poses++;

			if (a[i].at != b[i].at)
			{
				Check(false, which + ", pose " + std::to_string((unsigned long long)i) + ": at the same moment in both (" + std::to_string(a[i].at) + " and " + std::to_string(b[i].at) + ")");
			}

			if (a[i].flags != b[i].flags)
			{
				differing++;
				Check((a[i].flags & marks) == 0 && b[i].flags == (a[i].flags | marks), which + ", pose " + std::to_string((unsigned long long)i) + ": the saved file has the original's flag word with the marks " +
					std::to_string(marks) + " added (" + std::to_string(a[i].flags) + " -> " + std::to_string(b[i].flags) + ")");
			}
		}
	}

	Check(differing == 1, "exactly one pose's flag word differs, of " + std::to_string((unsigned long long)poses) + " (" + std::to_string((unsigned long long)differing) + " do)");
	printf("%s\n", failed ? "FAILED" : "all passed");
	return failed ? 1 : 0;
}
