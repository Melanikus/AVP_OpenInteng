// The test of where a scene's tool may read or write a level (tests/scenarios/scene_copy_paths.h: the editor's own copy folder only). Written 2026-12-27 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// HOW: a folder of the test's own under the temporary folder, holding AVP_OpenInteng\edited with one saved copy in it, and folders beside it that are not the
// copy folder; each path below is given as a scene would give it, and the rule's answer is checked. Not tested here: a link or a junction on the way (making one
// needs rights a test run may not have); the rule looks for one at every folder up, as verify_all_stock_maps.cpp's WholePath does.

#include <windows.h>

#include <stdio.h>
#include <string.h>

#include <string>

#include "scene_copy_paths.h"

static int checks = 0, failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

static bool MakeFile(std::string const &path)
{
	HANDLE const file = CreateFileA(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

	if (file == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	DWORD wrote = 0;
	bool const good = WriteFile(file, "REBINFF2", 8, &wrote, nullptr) && wrote == 8;

	CloseHandle(file);
	return good;
}

// The rule's answer for one path: taken (and its whole path) or refused (and why)
static bool Taken(std::string const &given, bool mustExist, std::string *whole)
{
	std::string why;

	return SceneCopyPaths::InCopyFolder(given.c_str(), mustExist, whole, &why);
}

int main()
{
	setvbuf(stdout, NULL, _IONBF, 0);

	char temp[MAX_PATH] = "";
	DWORD const tempLength = GetTempPathA(MAX_PATH, temp);

	if (tempLength == 0 || tempLength >= MAX_PATH)
	{
		Check(false, "the temporary folder is known");
		return 1;
	}

	std::string const top = std::string(temp) + "host_scene_copy_paths_test_" + std::to_string((unsigned long long)GetCurrentProcessId());
	std::string const own = top + "\\AVP_OpenInteng", edited = own + "\\edited", other = own + "\\other", loose = top + "\\edited";
	bool const made = CreateDirectoryA(top.c_str(), nullptr) && CreateDirectoryA(own.c_str(), nullptr) && CreateDirectoryA(edited.c_str(), nullptr) &&
		CreateDirectoryA(other.c_str(), nullptr) && CreateDirectoryA(loose.c_str(), nullptr) && CreateDirectoryA((edited + "\\folder.rif").c_str(), nullptr) &&
		MakeFile(edited + "\\Level-edited-stage1.rif") && MakeFile(other + "\\Level-edited.rif") && MakeFile(loose + "\\Level-edited.rif") && MakeFile(edited + "\\notes.txt");

	Check(made, "the test's folders and files are made under " + top);

	std::string whole;

	puts("1. the copy folder's own files");
	{
		Check(Taken(edited + "\\Level-edited-stage1.rif", true, &whole), "a saved copy there is taken, to be read");

		char full[MAX_PATH] = "";

		Check(GetFullPathNameA((edited + "\\Level-edited-stage1.rif").c_str(), MAX_PATH, full, nullptr) > 0 && whole == full, "and its whole path is what is used (" + whole + ")");
		Check(Taken(edited + "\\plain-later.rif", false, &whole), "a file not there yet is taken, to be written");
		Check(!Taken(edited + "\\plain-later.rif", true, &whole), "the same, asked to be read, is refused: it is not there");
		Check(Taken(top + "\\avp_openinteng\\EDITED\\LEVEL-EDITED-STAGE1.RIF", true, &whole), "case is not minded, as Windows does not mind it");
		Check(Taken(top + "/AVP_OpenInteng/edited/Level-edited-stage1.rif", true, &whole), "forward slashes are made whole as Windows reads them");
	}

	puts("2. anywhere else is refused");
	{
		Check(!Taken(other + "\\Level-edited.rif", true, &whole), "a copy in another folder of the editor's");
		Check(!Taken(loose + "\\Level-edited.rif", true, &whole), "a folder named edited that is not inside AVP_OpenInteng");
		Check(!Taken(edited + "\\..\\other\\Level-edited.rif", true, &whole), "a path that climbs out with \"..\"");
		Check(!Taken(edited + "\\..\\edited\\Level-edited-stage1.rif", true, &whole), "\"..\" even when it comes back to the copy folder");
		Check(!Taken(top + "\\Level-edited.rif", false, &whole), "a file to write outside the copy folder");
	}

	puts("3. names and kinds");
	{
		Check(!Taken(edited + "\\notes.txt", true, &whole), "a name that does not end .rif");
		Check(!Taken(edited + "\\.hidden.rif", false, &whole), "a name starting with a dot");
		Check(!Taken(edited + "\\ space.rif", false, &whole), "a name starting with a space");
		Check(!Taken(edited + "\\a;b.rif", false, &whole), "a name with a letter outside the plain ones");
		Check(!Taken(edited + "\\.rif", false, &whole), "a name that is only the ending");
		Check(!Taken(edited + "\\folder.rif", true, &whole), "a folder with a .rif name, asked to be read");
		Check(!Taken(edited + "\\folder.rif", false, &whole), "and asked to be written over");
		Check(!Taken(edited + "\\" + std::string(201, 'a') + ".rif", false, &whole), "a name longer than 200 letters");
		Check(SceneCopyPaths::PlainRifName("Sulaco_a (2)-edited+1.RIF") && !SceneCopyPaths::PlainRifName("a\tb.rif") && !SceneCopyPaths::PlainRifName("a.rif.txt"),
			"the plain letters, any case of .rif; a tab or another ending is not one");
	}

	puts("4. what the argument itself may not be");
	{
		std::string why;

		Check(!SceneCopyPaths::InCopyFolder(nullptr, true, &whole, &why) && !SceneCopyPaths::InCopyFolder("", true, &whole, &why), "none, or empty");
		Check(!Taken(edited + "\\" + std::string(MAX_PATH, 'b') + ".rif", false, &whole), "as long as a path can be, or longer");
	}

	puts("5. a path given as it stands from the copy folder");
	{
		char before[MAX_PATH] = "";
		DWORD const kept = GetCurrentDirectoryA(MAX_PATH, before);

		char expected[MAX_PATH] = "";

		Check(GetFullPathNameA((edited + "\\Level-edited-stage1.rif").c_str(), MAX_PATH, expected, nullptr) > 0 && kept > 0 && kept < MAX_PATH && SetCurrentDirectoryA(edited.c_str()) &&
			Taken("Level-edited-stage1.rif", true, &whole) && whole == expected,
			"a bare name in the copy folder is made whole there (" + whole + ")");
		Check(kept > 0 && kept < MAX_PATH && SetCurrentDirectoryA(before), "the test's own folder is given back");
	}

	// the test's folders taken away again
	DeleteFileA((edited + "\\Level-edited-stage1.rif").c_str());
	DeleteFileA((edited + "\\notes.txt").c_str());
	DeleteFileA((other + "\\Level-edited.rif").c_str());
	DeleteFileA((loose + "\\Level-edited.rif").c_str());
	RemoveDirectoryA((edited + "\\folder.rif").c_str());
	RemoveDirectoryA(edited.c_str());
	RemoveDirectoryA(other.c_str());
	RemoveDirectoryA(loose.c_str());
	RemoveDirectoryA(own.c_str());
	Check(RemoveDirectoryA(top.c_str()) != 0, "the test's folders are taken away");

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
