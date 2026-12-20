// stand_ins_copy_test.cpp: the test of the Linux editor's CopyFileA (openinteng/platform/linux/stand-ins/windows_calls.cpp, CopyTheFile).
// Written 2026-12-20 for the Open Inteng Linux proof of concept. It is a program of its own and opens no window: CMakeLists.txt builds it with
// the editor, and "ctest --test-dir <build folder>" runs it. It works in a new folder that it makes inside the folder it runs in, and it takes
// that folder away at the end.
//
// WHAT IT CHECKS. A copy of a file onto ITSELF must be refused, and the file left whole. Windows' CopyFile refuses it: measured on Windows 11
// on 2026-12-20, a copy of a file onto itself, and onto a second name of the same file (a hard link), both fail with ERROR_SHARING_VIOLATION (32),
// and with "fail if it exists" the copy fails with ERROR_FILE_EXISTS (80). A copy that went ahead would empty the target before reading the
// source, and they are one file, so the file would be lost. "Itself" means the same file on the disk, whatever the path says. The cases:
//   1. the same name, 2. a link to the file, 3. a second name of the file (a hard link), 4. a path through a link to its folder.
// Three controls show that the copy still works when it should: onto another file (written over), to a new name (made), and "fail if it
// exists" onto another file (refused, with ERROR_FILE_EXISTS).
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

#include <string>

#include <windows.h>
#include "file_picker.h"

// windows_calls.cpp hands its file dialogs to the editor's own file picker. This test opens no dialog and has no picker, so a
// picker asked for here answers what the editor's answers when it has no frames to show one in.
host::FilePickerAnswer host::FilePicker_Run(host::FilePickerRequest const &, std::string *, std::string *)
{
	return host::FilePickerAnswer::NoFrames;
}

static int checksRun = 0, checksFailed = 0;

static void CopyTest_Check(bool holds, const char *what)
{
	checksRun++;

	if (holds)
	{
		printf("  ok %s\n", what);
	}
	else
	{
		checksFailed++;
		printf("  FAILED %s\n", what);
	}
}

// The whole of a file, byte for byte; false when it can't be read
static bool CopyTest_TextOfFile(const std::string &name, std::string *text)
{
	FILE *file = fopen(name.c_str(), "rb");

	if (!file)
	{
		return false;
	}

	char chunk[8192];
	size_t got;

	text->clear();

	while ((got = fread(chunk, 1, sizeof chunk, file)) > 0)
	{
		text->append(chunk, got);
	}

	bool const good = !ferror(file);

	fclose(file);
	return good;
}

static bool CopyTest_MakeFile(const std::string &name, const std::string &text)
{
	FILE *file = fopen(name.c_str(), "wb");

	if (!file)
	{
		return false;
	}

	bool const good = fwrite(text.data(), 1, text.size(), file) == text.size();

	return (fclose(file) == 0) && good;
}

// A copy onto the level itself, by the path given: refused with ERROR_SHARING_VIOLATION, and the level still holds every byte.
// The level is made again first, so a case finds it whole even when a case before it was not refused and emptied it.
static void CopyTest_OntoItself(const std::string &level, const std::string &levelBytes, const std::string &target, const char *refused, const char *whole)
{
	bool const made = CopyTest_MakeFile(level, levelBytes);
	BOOL const copied = made && CopyFileA(level.c_str(), target.c_str(), FALSE);
	DWORD const error = GetLastError();
	std::string after;

	CopyTest_Check(made && !copied && error == ERROR_SHARING_VIOLATION, refused);
	CopyTest_Check(CopyTest_TextOfFile(level, &after) && after == levelBytes, whole);
}

int main()
{
	char folderMade[] = "stand_ins_copy_test.XXXXXX";

	if (!mkdtemp(folderMade))
	{
		printf("  FAILED no folder to work in: %s\n", strerror(errno));
		printf("checks 1; failed 1\n");
		return 1;
	}

	std::string const folder = std::string(folderMade) + "/";
	std::string const level = folder + "level.rif";

	// The file the cases copy: 200 KB, more than the copy's 64 KB piece, with bytes that differ along it
	std::string levelBytes;

	for (size_t i = 0; i < 200 * 1024; i++)
	{
		levelBytes += (char)(i * 7 + i / 251);
	}

	if (!CopyTest_MakeFile(level, levelBytes))
	{
		printf("  FAILED the test's level could not be made\n");
		printf("checks 1; failed 1\n");
		return 1;
	}

	// 1. The same name
	CopyTest_OntoItself(level, levelBytes, level, "the same name: the copy is refused, as Windows refuses it", "the same name: the file is whole");

	// 2. A link to the file
	{
		std::string const link = folder + "link_to_level.rif";
		struct stat seen = {};

		symlink("level.rif", link.c_str());
		CopyTest_OntoItself(level, levelBytes, link, "a link to the file: the copy is refused", "a link to the file: the file is whole");
		CopyTest_Check(lstat(link.c_str(), &seen) == 0 && S_ISLNK(seen.st_mode), "a link to the file: the link is still there");
		unlink(link.c_str());
	}

	// 3. A second name of the same file (a hard link)
	{
		std::string const second = folder + "second_name.rif";

		link(level.c_str(), second.c_str());
		CopyTest_OntoItself(level, levelBytes, second, "a second name of the file: the copy is refused", "a second name of the file: the file is whole");
		unlink(second.c_str());
	}

	// 4. A path through a link to the file's folder ("alias" is the work folder itself)
	{
		std::string const alias = folder + "alias";

		symlink(".", alias.c_str());
		CopyTest_OntoItself(level, levelBytes, alias + "/level.rif", "a path through a linked folder: the copy is refused", "a path through a linked folder: the file is whole");
		unlink(alias.c_str());
	}

	// The controls make the level again too, for the same reason
	// 5. The control for a copy onto another file: it is written over with the level's bytes, and the level is untouched
	{
		std::string const other = folder + "other.rif";
		std::string after, levelAfter;
		bool const made = CopyTest_MakeFile(level, levelBytes) && CopyTest_MakeFile(other, "other bytes");
		BOOL const copied = CopyFileA(level.c_str(), other.c_str(), FALSE);

		CopyTest_Check(made && copied, "onto another file: the copy is made");
		CopyTest_Check(CopyTest_TextOfFile(other, &after) && after == levelBytes, "onto another file: it holds the level's bytes");
		CopyTest_Check(CopyTest_TextOfFile(level, &levelAfter) && levelAfter == levelBytes, "onto another file: the level is untouched");
		unlink(other.c_str());
	}

	// 6. The control for a new name: the file is made with the level's bytes
	{
		std::string const fresh = folder + "new_copy.rif";
		std::string after;
		bool const made = CopyTest_MakeFile(level, levelBytes);
		BOOL const copied = made && CopyFileA(level.c_str(), fresh.c_str(), TRUE);

		CopyTest_Check(copied, "to a new name: the copy is made");
		CopyTest_Check(CopyTest_TextOfFile(fresh, &after) && after == levelBytes, "to a new name: it holds the level's bytes");
		unlink(fresh.c_str());
	}

	// 7. The control for "fail if it exists" onto another file: refused with ERROR_FILE_EXISTS, and that file is untouched
	{
		std::string const other = folder + "kept.rif";
		std::string after;
		bool const made = CopyTest_MakeFile(level, levelBytes) && CopyTest_MakeFile(other, "kept bytes");
		BOOL const copied = CopyFileA(level.c_str(), other.c_str(), TRUE);
		DWORD const error = GetLastError();

		CopyTest_Check(made && !copied && error == ERROR_FILE_EXISTS, "fail if it exists, onto another file: refused with ERROR_FILE_EXISTS");
		CopyTest_Check(CopyTest_TextOfFile(other, &after) && after == "kept bytes", "fail if it exists, onto another file: it is untouched");
		unlink(other.c_str());
	}

	unlink(level.c_str());
	rmdir(folderMade);
	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
