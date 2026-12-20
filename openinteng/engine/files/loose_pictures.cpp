// See loose_pictures.h. Written 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <windows.h>

#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include "loose_pictures.h"

namespace
{
	// The wide name in the game's code page, letter for letter: false (and *narrow untouched) when a letter isn't in it. Under a UTF-8 code page every
	// letter is, and only a broken name (half of a pair) is refused; under any other, a letter the code page hasn't got is never replaced by a "best fit"
	// one or a default character (as the program's -options reading, editor_main.cpp)
	bool ToGameCodePage(std::wstring const &wide, std::string *narrow)
	{
		if (wide.empty() || wide.size() > 0x7fffffff)
		{
			return false;
		}

		UINT const page = GetACP();
		bool const utf8 = page == CP_UTF8;
		DWORD const flags = utf8 ? WC_ERR_INVALID_CHARS : WC_NO_BEST_FIT_CHARS;
		BOOL lost = FALSE;
		int const length = WideCharToMultiByte(page, flags, wide.c_str(), (int)wide.size(), nullptr, 0, nullptr, utf8 ? nullptr : &lost);

		if (length <= 0 || lost)
		{
			return false;
		}

		std::string made((size_t)length, '\0');

		lost = FALSE;

		if (WideCharToMultiByte(page, flags, wide.c_str(), (int)wide.size(), &made[0], length, nullptr, utf8 ? nullptr : &lost) != length || lost)
		{
			return false;
		}

		*narrow = made;
		return true;
	}
}

std::vector<std::string> host::LoosePictures_Below(std::wstring const &folder, size_t most)
{
	std::vector<std::string> paths;
	std::error_code error;
	std::filesystem::recursive_directory_iterator walk(std::filesystem::path(folder), std::filesystem::directory_options::skip_permission_denied, error);
	size_t looked = 0;

	for (; !error && walk != std::filesystem::recursive_directory_iterator() && looked < most; walk.increment(error))
	{
		looked++;

		// what it is, asked apart from the walk's own error, so an entry that can't be asked is passed over and the walk goes on
		std::error_code asked;

		if (!walk->is_regular_file(asked) || asked || walk->is_symlink(asked) || asked)
		{
			continue;
		}

		// the name as Windows gives it (wide: the library's own narrow form throws on a letter the code page hasn't got), with '/' between the parts
		std::wstring wide = walk->path().wstring();   // (.native() is a wide text on Windows only: .wstring() is one on every system)
		std::string narrow;

		for (wchar_t &letter : wide)
		{
			letter = letter == L'\\' ? L'/' : letter;
		}

		if (ToGameCodePage(wide, &narrow))
		{
			paths.push_back(narrow);
		}
	}

	return paths;
}
