// scene_copy_paths.h: WHERE A SCENE'S TOOL MAY READ OR WRITE A LEVEL: in the editor's own copy folder only. Written 2026-12-27 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: a tool a scene runs (verify_unpacked, verify_ship) opens the file it is told to; that is its whole job, so the check is WHERE. A scene hands it
// the copy the editor saved and, for a plain copy, a file to write beside it. The editor saves its copies in one folder of its own, "edited" inside
// its "AVP_OpenInteng" folder (openinteng/engine/files/save_copy.cpp). So a path is taken only when, made whole (GetFullPathNameA), it names a file
// directly in such a folder, with a plain name ending ".rif", and no folder on the way is a link or a junction (Windows follows either anywhere).
// What is used is the whole path, never the argument.
//
// THE RULE, as tests/host_scene_copy_paths_test.cpp's rows hold it: refused when the argument is empty, as long as a path can be or longer, or holds
// ".."; when the whole path's folder is not "edited" inside "AVP_OpenInteng" (case not minded, as Windows does not mind it); when the file's name is
// not 1 to 200 letters, digits, spaces and . _ - + ( ), not starting with "." or a space, ending ".rif"; when its folder is not there, or it or a
// folder above it is a link or a junction; and, asked for a file that must be there, when it is not a plain file.

#pragma once

#include <windows.h>

#include <string.h>

#include <string>

namespace SceneCopyPaths
{
	// A name the rule takes: 1 to 200 of the plain letters, not starting with "." or a space, ending ".rif" (any case)
	inline bool PlainRifName(std::string const &name)
	{
		if (name.empty() || name.size() > 200 || name[0] == '.' || name[0] == ' ')
		{
			return false;
		}

		for (char const letter : name)
		{
			bool const plain = (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') || letter == ' ' ||
				letter == '.' || letter == '_' || letter == '-' || letter == '+' || letter == '(' || letter == ')';

			if (!plain)
			{
				return false;
			}
		}

		return name.size() > 4 && _stricmp(name.c_str() + name.size() - 4, ".rif") == 0;
	}

	// The whole path's folder (all before its last '\'), its name, and the names of the folder and the one above it
	inline bool Parts(std::string const &whole, std::string *folder, std::string *name, std::string *folderName, std::string *aboveName)
	{
		size_t const last = whole.find_last_of('\\');

		if (last == std::string::npos || last == 0)
		{
			return false;
		}

		*folder = whole.substr(0, last);
		*name = whole.substr(last + 1);

		size_t const up = folder->find_last_of('\\');

		if (up == std::string::npos || up == 0)
		{
			return false;
		}

		*folderName = folder->substr(up + 1);

		std::string const above = folder->substr(0, up);
		size_t const upAgain = above.find_last_of('\\');

		*aboveName = upAgain == std::string::npos ? above : above.substr(upAgain + 1);
		return true;
	}

	// The path given, made whole and held to the rule above; mustExist: it must be a plain file now (the copy to read), else only its folder must be there (the
	// file to write). True with *whole; false with *why
	inline bool InCopyFolder(char const *given, bool mustExist, std::string *whole, std::string *why)
	{
		if (!given || !given[0] || strlen(given) >= MAX_PATH || strstr(given, "..") != nullptr)
		{
			*why = "a path that is empty, too long or holds \"..\"";
			return false;
		}

		char full[MAX_PATH] = "";
		DWORD const length = GetFullPathNameA(given, MAX_PATH, full, nullptr);

		if (length == 0 || length >= MAX_PATH)
		{
			*why = "a path Windows cannot make whole";
			return false;
		}

		std::string folder, name, folderName, aboveName;

		if (!Parts(full, &folder, &name, &folderName, &aboveName) || _stricmp(folderName.c_str(), "edited") != 0 || _stricmp(aboveName.c_str(), "AVP_OpenInteng") != 0)
		{
			*why = std::string(full) + " is not in the editor's copy folder (AVP_OpenInteng\\edited)";
			return false;
		}

		if (!PlainRifName(name))
		{
			*why = std::string(full) + ": its name is not a plain .rif name";
			return false;
		}

		DWORD const kind = GetFileAttributesA(full);

		if (mustExist ? (kind == INVALID_FILE_ATTRIBUTES || (kind & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0)
		              : (kind != INVALID_FILE_ATTRIBUTES && (kind & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) != 0))
		{
			*why = std::string(full) + (mustExist ? " is not a plain file there" : " is a folder, a link or a junction");
			return false;
		}

		// its folder, and every folder above it: none may be a link or a junction (as verify_all_stock_maps.cpp's WholePath looks)
		for (std::string up = folder; up.size() > 3; )
		{
			DWORD const above = GetFileAttributesA(up.c_str());

			if (above == INVALID_FILE_ATTRIBUTES || (above & FILE_ATTRIBUTE_DIRECTORY) == 0 || (above & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
			{
				*why = up + " is not a plain folder there";
				return false;
			}

			size_t const cut = up.find_last_of('\\');

			if (cut == std::string::npos)
			{
				break;
			}

			up = up.substr(0, cut);
		}

		*whole = full;
		return true;
	}
}
