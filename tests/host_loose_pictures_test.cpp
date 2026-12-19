// host_loose_pictures_test.cpp: THE LOOSE PICTURES BELOW A FOLDER (openinteng/engine/files/loose_pictures.h): every file, by its path with '/', in the game's code page; a
// name with a letter that code page hasn't got is left out and never thrown over (Dietrich's MUST 1 on 64e91478: the library's own narrow form threw, and the
// editor ended when a water picker opened); a folder that isn't there gives none; the walk is bounded. The files are made in a folder of its own under the
// user's temp folder, and taken away after. Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
#include <stdio.h>

#include <windows.h>

#include <exception>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "loose_pictures.h"

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok    " : "FAILED", what.c_str());
}

// An empty file made at that path; false when it can't be
static bool MakeFile(std::wstring const &path)
{
	HANDLE const file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);

	if (file == INVALID_HANDLE_VALUE)
	{
		return false;
	}

	CloseHandle(file);
	return true;
}

// One of the paths ends with these letters
static bool Has(std::vector<std::string> const &paths, std::string const &end)
{
	for (std::string const &path : paths)
	{
		if (path.size() >= end.size() && path.compare(path.size() - end.size(), end.size(), end) == 0)
		{
			return true;
		}
	}

	return false;
}

// The walk, with what it threw (if it threw) in *threw
static std::vector<std::string> Walk(std::wstring const &folder, size_t most, std::string *threw)
{
	threw->clear();

	try
	{
		return host::LoosePictures_Below(folder, most);
	}
	catch (std::exception const &e)
	{
		*threw = std::string("it threw: ") + e.what();
	}

	return std::vector<std::string>();
}

int main()
{
	wchar_t temp[MAX_PATH + 1] = L"";
	DWORD const got = GetTempPathW(MAX_PATH + 1, temp);
	std::wstring const root = std::wstring(temp, got > MAX_PATH ? 0 : got) + L"loose_pictures_test_" + std::to_wstring((unsigned long long)GetCurrentProcessId());
	std::error_code ignored;

	std::filesystem::remove_all(std::filesystem::path(root), ignored);

	// two names every code page has, and two that the PC's (1252, Western) hasn't: the Cyrillic zhe, and the Chinese letter for a tree
	bool const made = got > 0 && CreateDirectoryW(root.c_str(), nullptr) && CreateDirectoryW((root + L"\\envrnmts").c_str(), nullptr) &&
		MakeFile(root + L"\\plain.rim") && MakeFile(root + L"\\envrnmts\\wall.rim") && MakeFile(root + L"\\\x0436.rim") &&
		MakeFile(root + L"\\envrnmts\\\x6728.rim");

	Check(made, "the test's own folder made, with its four files");

	printf("Names with a letter the code page hasn't got (Dietrich's MUST 1 on 64e91478):\n");
	{
		std::string threw;
		std::vector<std::string> const paths = Walk(root, 4096, &threw);

		Check(threw.empty(), "the walk returns, never throws (" + (threw.empty() ? std::string("it returned") : threw) + ")");
		Check(Has(paths, "/plain.rim") && Has(paths, "/envrnmts/wall.rim"), "the two names the code page has: both, with '/' between the parts (" +
			std::to_string((unsigned long long)paths.size()) + " in all)");

		if (GetACP() == 1252)
		{
			Check(paths.size() == 2, "code page 1252: the zhe and the Chinese letter are left out, never guessed at (" +
				std::to_string((unsigned long long)paths.size()) + " in all)");
		}
		else
		{
			printf("  (code page %u, not 1252: which of the other two it has is its own; only the returning and the two plain names are checked)\n", GetACP());
		}
	}

	printf("Its bounds:\n");
	{
		std::string threw;

		Check(Walk(root + L"\\not-there", 4096, &threw).empty() && threw.empty(), "a folder that isn't there: none");
		Check(Walk(root, 0, &threw).empty() && threw.empty(), "0 entries to look at: none");
		Check(Walk(root, 1, &threw).size() <= 1 && threw.empty(), "1 entry to look at: at most 1 file");
	}

	std::filesystem::remove_all(std::filesystem::path(root), ignored);
	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
