// stand_ins_handle_test.cpp: the test of the three Linux stand-ins that ask something of an open file through its HANDLE
// (openinteng/platform/linux/stand-ins/windows_calls.cpp): GetFileInformationByHandleEx, GetFinalPathNameByHandleW and SetFileInformationByHandle.
// Written 2026-12-20, after the sanitizer run of the Linux editor found a use of freed memory at every level open. It is a program of its own and
// opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it. It works in a new folder that it makes
// inside the folder it runs in, and it takes that folder away at the end.
//
// WHAT IT CHECKS. On Windows, asking a question about an open file leaves the HANDLE as it was: it is still the caller's, to read with and to close.
// The stand-ins must do the same. For each of the three calls, the file is opened, the call is made, and then:
//   - the call gives the right answer (the file's number, its path, its name taken off the disk),
//   - the HANDLE still works: the file's first bytes are read through it (and the question asked a second time gives the same answer),
//   - CloseHandle closes it and says so (TRUE),
//   - the program holds as many open files (descriptors, counted in /proc/self/fd) after the close as before the open: nothing is left open.
// Built with AddressSanitizer (-fsanitize=address), a stand-in that frees the HANDLE shows at once as a "heap-use-after-free" report.
#include <dirent.h>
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

static void HandleTest_Check(bool holds, const char *what)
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

// How many files this program holds open: the entries of /proc/self/fd, less the one the count itself opens to read that folder
static int HandleTest_OpenDescriptors()
{
	DIR *folder = opendir("/proc/self/fd");
	int count = 0;

	if (!folder)
	{
		return -1;
	}

	while (struct dirent *entry = readdir(folder))
	{
		if (entry->d_name[0] != '.')
		{
			count++;
		}
	}

	closedir(folder);
	return count - 1;
}

static bool HandleTest_MakeFile(const std::string &name, const std::string &text)
{
	FILE *file = fopen(name.c_str(), "wb");

	if (!file)
	{
		return false;
	}

	bool const good = fwrite(text.data(), 1, text.size(), file) == text.size();

	return (fclose(file) == 0) && good;
}

static HANDLE HandleTest_Open(const std::string &name)
{
	return CreateFileA(name.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
}

// The file's first bytes, read through the HANDLE from the start: the HANDLE still works when they are the bytes the file was made with
static bool HandleTest_ReadsTheStart(HANDLE file, const std::string &text)
{
	char got[16] = {};
	DWORD read = 0;

	if (SetFilePointer(file, 0, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER)
	{
		return false;
	}

	return ReadFile(file, got, (DWORD)text.size(), &read, NULL) && read == text.size() && memcmp(got, text.data(), text.size()) == 0;
}

int main()
{
	char folderMade[] = "stand_ins_handle_test.XXXXXX";

	if (!mkdtemp(folderMade))
	{
		printf("  FAILED no folder to work in: %s\n", strerror(errno));
		printf("checks 1; failed 1\n");
		return 1;
	}

	std::string const folder = std::string(folderMade) + "/";
	std::string const name = folder + "handle.rif";
	std::string const text = "RIFFILE-bytes";

	// 1. GetFileInformationByHandleEx, FileIdInfo: the file's disk and number, as stat gives them
	{
		struct stat byName = {};
		bool const made = HandleTest_MakeFile(name, text) && stat(name.c_str(), &byName) == 0;
		int const before = HandleTest_OpenDescriptors();
		HANDLE const file = HandleTest_Open(name);
		FILE_ID_INFO id = {}, again = {};
		BOOL const asked = file != INVALID_HANDLE_VALUE && GetFileInformationByHandleEx(file, FileIdInfo, &id, sizeof id);
		unsigned long long number = 0;

		memcpy(&number, id.FileId, sizeof number);
		HandleTest_Check(made && asked && id.VolumeSerialNumber == (unsigned long long)byName.st_dev && number == (unsigned long long)byName.st_ino, "the file's number: the answer is the file's disk and number");
		HandleTest_Check(asked && GetFileInformationByHandleEx(file, FileIdInfo, &again, sizeof again) && memcmp(&id, &again, sizeof id) == 0, "the file's number: asked again through the same HANDLE, the same answer");
		HandleTest_Check(asked && HandleTest_ReadsTheStart(file, text), "the file's number: the HANDLE still reads the file");
		HandleTest_Check(file != INVALID_HANDLE_VALUE && CloseHandle(file), "the file's number: CloseHandle closes the HANDLE");
		HandleTest_Check(before >= 0 && HandleTest_OpenDescriptors() == before, "the file's number: no file is left open after the close");
		printf("    open files before %d, after %d\n", before, HandleTest_OpenDescriptors());
	}

	// 2. GetFinalPathNameByHandleW: the path of the open file ends with its name
	{
		bool const made = HandleTest_MakeFile(name, text);
		int const before = HandleTest_OpenDescriptors();
		HANDLE const file = HandleTest_Open(name);
		wchar_t path[4096] = {}, again[4096] = {};
		DWORD const length = file != INVALID_HANDLE_VALUE ? GetFinalPathNameByHandleW(file, path, 4096, 0) : 0;
		std::wstring const ends = L"/handle.rif";
		std::wstring const got(path);

		HandleTest_Check(made && length > ends.size() && length < 4096 && got.size() > ends.size() && got.compare(got.size() - ends.size(), ends.size(), ends) == 0, "the file's path: it ends with the file's name");
		HandleTest_Check(length > 0 && GetFinalPathNameByHandleW(file, again, 4096, 0) == length && got == std::wstring(again), "the file's path: asked again through the same HANDLE, the same answer");
		HandleTest_Check(length > 0 && HandleTest_ReadsTheStart(file, text), "the file's path: the HANDLE still reads the file");
		HandleTest_Check(file != INVALID_HANDLE_VALUE && CloseHandle(file), "the file's path: CloseHandle closes the HANDLE");
		HandleTest_Check(before >= 0 && HandleTest_OpenDescriptors() == before, "the file's path: no file is left open after the close");
		printf("    open files before %d, after %d\n", before, HandleTest_OpenDescriptors());
	}

	// 3. SetFileInformationByHandle, FileDispositionInfo: the name is taken off the disk, and the open file stays usable until it is closed
	{
		bool const made = HandleTest_MakeFile(name, text);
		int const before = HandleTest_OpenDescriptors();
		HANDLE const file = HandleTest_Open(name);
		FILE_DISPOSITION_INFO away = {};
		struct stat seen = {};

		away.DeleteFile = TRUE;

		BOOL const done = file != INVALID_HANDLE_VALUE && SetFileInformationByHandle(file, FileDispositionInfo, &away, sizeof away);

		HandleTest_Check(made && done && lstat(name.c_str(), &seen) != 0 && errno == ENOENT, "the file taken away: its name is off the disk");
		HandleTest_Check(done && HandleTest_ReadsTheStart(file, text), "the file taken away: the HANDLE still reads the file");
		HandleTest_Check(file != INVALID_HANDLE_VALUE && CloseHandle(file), "the file taken away: CloseHandle closes the HANDLE");
		HandleTest_Check(before >= 0 && HandleTest_OpenDescriptors() == before, "the file taken away: no file is left open after the close");
		printf("    open files before %d, after %d\n", before, HandleTest_OpenDescriptors());
	}

	unlink(name.c_str());
	rmdir(folderMade);
	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
