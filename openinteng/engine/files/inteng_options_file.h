// inteng_options_file.h: WHERE IntengOptions.ini IS READ FROM, each place and each file judged before a byte is read (2026-12-12, Tao 1 and Tao 3).
// Written 2026-12-12 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The editor takes its start size from classic inteng's IntengOptions.ini (inteng_options.h): the one beside this program, then the one in the folder that
// AVP_OpenInteng.ini's IntengTools names. Anyone can write that setting into the ini, and until 2026-12-12 the folder it named was opened as it was given:
// - another computer's share ("\\server\share"): Windows opened the file on that computer at every start, signing in to it with the player's account;
// - one of Windows' own device names ("\\.\pipe\..."): the read waited for bytes from whatever program served that name, so the start could wait for ever.
// Now:
// - THE FOLDER IntengTools names goes through the data folder's own rule first (save_folder.h, SaveFolder_WhyNotUsable): a whole path from a drive letter, and
//   a plain folder that is there. A share and a device name are refused by their first letters, so nothing is asked of the network or of a device.
// - THE FILE, in any folder, is opened without following a link and judged on that open handle before a byte is read, as the editor's map reads judge
//   theirs (shape_extract_files.cpp, ShapeExtract_ReadMapFile): a file on a disk (never a pipe or a device), not a link, not a folder, with one name only.
// A refusal comes back as words that never hold the path, and the editor then starts at the size it has with no file.
// Header only, so the editor and its test get the same code with no other file to build.
#pragma once

#include <windows.h>

#include <stdint.h>

#include <string>
#include <vector>

#include "inteng_options.h"
#include "save_folder.h"   // SaveFolder_WhyNotUsable, the data folder's rule (the game's avpx/avpx)

namespace host
{
	// What a read gives back
	enum class IntengOptionsRead
	{
		Read,       // *bytes holds the file
		NotThere,   // no file could be opened there: the editor tries the next place, as it did when an open failed
		Refused,    // there is something there, or the folder is refused, and it isn't read: *why says why, in words that never hold the path
	};

	static char const *const kIntengOptionsFileNotOnADisk = "it is not a file on a disk (a pipe or a device)";
	static char const *const kIntengOptionsFileNotJudged = "Windows couldn't say what it is";
	static char const *const kIntengOptionsFileALink = "it is a link (a junction or a symbolic link), not a plain file";
	static char const *const kIntengOptionsFileAFolder = "it is a folder, not a file";
	static char const *const kIntengOptionsFileTwoNames = "the file has more than one name (a hard link): only a file with one name is read";
	static char const *const kIntengOptionsFileTooBig = "it is bigger than 64 KB";

	// The open's shape: a whole path in, a handle out (INVALID_HANDLE_VALUE when it can't be opened)
	using IntengOptionsOpenStep = HANDLE (*)(char const *path);

	// The test's open (null: Windows' own, IntengOptions_OpenOnDisk). One for the whole program: a static inside an inline function is one object. A test gives
	// its own to see each path that would be opened, so a path that must be refused is never opened, not even by a build without the checks.
	inline IntengOptionsOpenStep &IntengOptions_TestsOpen()
	{
		static IntengOptionsOpenStep step = nullptr;
		return step;
	}

	// Windows' own open: for reading, and only if it is there. Without following a link (FILE_FLAG_OPEN_REPARSE_POINT: a junction or a symbolic link is opened
	// as itself, so it is seen and refused), and a folder can be opened too (FILE_FLAG_BACKUP_SEMANTICS), so a folder named IntengOptions.ini is seen as one.
	// Others may read and write it meanwhile, as when the editor read it with fopen: classic inteng may have its own file open. The bytes are only ever read
	// within their count (inteng_options.h), so a change while they are read can't take the reader past them.
	inline HANDLE IntengOptions_OpenOnDisk(char const *path)
	{
		return CreateFileA(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
			FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
	}

	// Reads IntengOptions.ini from folder into *bytes, at most kIntengOptionsMostBytes. folder ends in a slash, unless it comes from outside: then
	// heldToTheRule is true, the folder goes through SaveFolder_WhyNotUsable first, as it was given, and nothing is opened when that refuses it.
	// *bytes is empty unless the file was read; *why is null unless it is refused.
	inline IntengOptionsRead IntengOptions_ReadFile(std::string const &folder, bool heldToTheRule, std::vector<uint8_t> *bytes, char const **why)
	{
		bytes->clear();
		*why = nullptr;

		std::string path;

		if (heldToTheRule)
		{
			char kept[MAX_PATH];

			*why = SaveFolder_WhyNotUsable(folder.c_str(), kept, sizeof(kept));

			if (*why)
			{
				return IntengOptionsRead::Refused;
			}

			path = std::string(kept) + "IntengOptions.ini";   // kept ends in exactly one '\'
		}
		else
		{
			path = folder + "IntengOptions.ini";
		}

		IntengOptionsOpenStep const step = IntengOptions_TestsOpen();
		HANDLE const file = step ? step(path.c_str()) : IntengOptions_OpenOnDisk(path.c_str());

		if (file == INVALID_HANDLE_VALUE)
		{
			return IntengOptionsRead::NotThere;
		}

		struct Closer
		{
			HANDLE h;
			~Closer() { CloseHandle(h); }
		} const closer = { file };

		// Everything below is judged on THAT HANDLE, never on the name again, so nothing can be swapped in between
		BY_HANDLE_FILE_INFORMATION info = {};

		if (GetFileType(file) != FILE_TYPE_DISK)
		{
			*why = kIntengOptionsFileNotOnADisk;
		}
		else if (!GetFileInformationByHandle(file, &info))
		{
			*why = kIntengOptionsFileNotJudged;
		}
		else if (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
		{
			*why = kIntengOptionsFileALink;
		}
		else if (info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
		{
			*why = kIntengOptionsFileAFolder;
		}
		else if (info.nNumberOfLinks != 1)
		{
			*why = kIntengOptionsFileTwoNames;
		}

		if (*why)
		{
			return IntengOptionsRead::Refused;
		}

		// Read until the file ends, but never more than one byte past the most: that one byte says the file is too big. A read Windows refuses ends it, and
		// what came before is kept, as fread kept it.
		bytes->assign(kIntengOptionsMostBytes + 1, 0);

		size_t got = 0;

		while (got < bytes->size())
		{
			DWORD read = 0;

			if (!ReadFile(file, bytes->data() + got, static_cast<DWORD>(bytes->size() - got), &read, nullptr) || read == 0)
			{
				break;
			}

			got += read;
		}

		if (got > kIntengOptionsMostBytes)
		{
			bytes->clear();
			*why = kIntengOptionsFileTooBig;
			return IntengOptionsRead::Refused;
		}

		bytes->resize(got);
		return IntengOptionsRead::Read;
	}
}
