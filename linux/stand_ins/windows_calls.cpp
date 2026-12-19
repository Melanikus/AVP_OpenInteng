// windows_calls.cpp: the Windows calls the editor makes that the game's Linux stand-in (avpx/avpx/platform/linux) does not have, with what they do on Linux (declared in linux/include/editor_compat.h).
// Written 2026-12-19 for the Open Inteng Linux proof of concept. Each is one of three kinds, said beside it:
//   REAL: it does what the Windows call does, with Linux's own calls (a clock, a path, a rename).
//   WIDE: Windows' two-byte names: the editor's code is handed them, and here they are turned to UTF-8 (the editor's own file functions, piece C, will take UTF-8 from the editor itself).
//   NOT YET: says once, in plain words, that it isn't on Linux yet, and gives a failure. These are the file pickers, the settings file calls and starting a program.
#include <errno.h>
#include <fcntl.h>
#include <fnmatch.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

#include <set>
#include <string>

#include <windows.h>
#include "commdlg.h"
#include "shellapi.h"
#include "editor_compat.h"

void OI_NotOnLinuxYet(const char *what)
{
	static std::set<std::string> said;

	if (said.insert(what).second)
	{
		fprintf(stderr, "Open Inteng on Linux: %s isn't on Linux yet.\n", what);
	}
}

// ---- REAL ----
unsigned long long GetTickCount64()
{
	timespec now = {};

	clock_gettime(CLOCK_MONOTONIC, &now);
	return (unsigned long long)now.tv_sec * 1000ULL + (unsigned long long)now.tv_nsec / 1000000ULL;
}

DWORD GetTickCount()
{
	return (DWORD)GetTickCount64();
}

void Sleep(DWORD milliseconds)
{
	usleep((useconds_t)milliseconds * 1000u);
}

DWORD GetCurrentProcessId()
{
	return (DWORD)getpid();
}

UINT GetACP()
{
	return 65001;   // UTF-8 is the code page here: names and text are UTF-8
}

void ExitProcess(UINT code)
{
	exit((int)code);
}

int GetSystemMetrics(int index)
{
	return (index == SM_CXDOUBLECLK || index == SM_CYDOUBLECLK) ? 4 : 0;   // the double click's box; Windows' other measures are the window layer's
}

short GetKeyState(int)
{
	return 0;   // no key is held: the keys are the window layer's (src/host/editor_window.h), which says what is down
}

static std::string Utf8Of(const wchar_t *wide, int length = -1)
{
	if (!wide)
	{
		return std::string();
	}

	int const bytes = WideCharToMultiByte(CP_UTF8, 0, wide, length, nullptr, 0, nullptr, nullptr);

	if (bytes <= 0)
	{
		return std::string();
	}

	std::string text((size_t)bytes, '\0');

	WideCharToMultiByte(CP_UTF8, 0, wide, length, &text[0], bytes, nullptr, nullptr);

	if (length == -1 && !text.empty() && text.back() == '\0')
	{
		text.pop_back();
	}

	return text;
}

static std::wstring WideOf(const std::string &text)
{
	int const chars = MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), nullptr, 0);

	if (chars <= 0)
	{
		return std::wstring();
	}

	std::wstring wide((size_t)chars, L'\0');

	MultiByteToWideChar(CP_UTF8, 0, text.c_str(), (int)text.size(), &wide[0], chars);
	return wide;
}

// The whole path of a name, from the folder the program runs in when it isn't one already; "." and ".." parts are taken out as Windows does. No link is followed (as GetFullPathName).
static std::string FullPathOf(const std::string &name)
{
	std::string path = name;

	if (path.empty() || path[0] != '/')
	{
		char here[PATH_MAX];

		path = std::string(getcwd(here, sizeof here) ? here : ".") + "/" + path;
	}

	std::string out;
	size_t at = 0;

	while (at <= path.size())
	{
		size_t end = path.find('/', at);

		if (end == std::string::npos)
		{
			end = path.size();
		}

		std::string const part = path.substr(at, end - at);

		if (part == "..")
		{
			size_t const slash = out.find_last_of('/');

			out = slash == std::string::npos ? std::string() : out.substr(0, slash);
		}
		else if (!part.empty() && part != ".")
		{
			out += "/" + part;
		}

		at = end + 1;
	}

	return out.empty() ? std::string("/") : out;
}

DWORD GetFullPathNameA(const char *name, DWORD room, char *into, char **filePart)
{
	std::string const full = FullPathOf(name ? name : "");

	if (full.size() + 1 > room)
	{
		return (DWORD)full.size() + 1;   // Windows: the room that is needed
	}

	memcpy(into, full.c_str(), full.size() + 1);

	if (filePart)
	{
		size_t const slash = full.find_last_of('/');

		*filePart = into + (slash == std::string::npos ? 0 : slash + 1);
	}

	return (DWORD)full.size();
}

// WIDE
DWORD GetFullPathNameW(const wchar_t *name, DWORD room, wchar_t *into, wchar_t **filePart)
{
	std::wstring const full = WideOf(FullPathOf(Utf8Of(name)));

	if (full.size() + 1 > room)
	{
		return (DWORD)full.size() + 1;
	}

	memcpy(into, full.c_str(), (full.size() + 1) * sizeof(wchar_t));

	if (filePart)
	{
		size_t const slash = full.find_last_of(L'/');

		*filePart = into + (slash == std::wstring::npos ? 0 : slash + 1);
	}

	return (DWORD)full.size();
}

// REAL (and WIDE): the path of an open file as the system has it, asked of the descriptor itself (/proc/self/fd), never of a name
DWORD GetFinalPathNameByHandleW(HANDLE file, wchar_t *into, DWORD room, DWORD)
{
	int const descriptor = Posix_DescriptorOfHandle(file);
	char link[64], path[PATH_MAX];

	snprintf(link, sizeof link, "/proc/self/fd/%d", descriptor);

	ssize_t const length = descriptor >= 0 ? readlink(link, path, sizeof path - 1) : -1;

	if (length < 0)
	{
		SetLastError(ERROR_INVALID_HANDLE);
		return 0;
	}

	path[length] = 0;

	std::wstring const wide = WideOf(path);

	if (wide.size() + 1 > room)
	{
		return (DWORD)wide.size() + 1;
	}

	memcpy(into, wide.c_str(), (wide.size() + 1) * sizeof(wchar_t));
	return (DWORD)wide.size();
}

int CompareStringOrdinal(const wchar_t *first, int firstLength, const wchar_t *second, int secondLength, BOOL ignoreCase)
{
	size_t const a = firstLength < 0 ? wcslen(first) : (size_t)firstLength;
	size_t const b = secondLength < 0 ? wcslen(second) : (size_t)secondLength;
	size_t const most = a < b ? a : b;

	for (size_t i = 0; i < most; i++)
	{
		wint_t const x = ignoreCase ? towupper((wint_t)first[i]) : (wint_t)first[i];
		wint_t const y = ignoreCase ? towupper((wint_t)second[i]) : (wint_t)second[i];

		if (x != y)
		{
			return x < y ? CSTR_LESS_THAN : CSTR_GREATER_THAN;
		}
	}

	return a == b ? CSTR_EQUAL : (a < b ? CSTR_LESS_THAN : CSTR_GREATER_THAN);
}

// REAL: ReplaceFile puts the new file in the old one's place in one step (rename over it), the old one first kept as the backup when a backup is named
BOOL ReplaceFileA(const char *replaced, const char *replacement, const char *backup, DWORD, void *, void *)
{
	if (backup && *backup && rename(replaced, backup) != 0)
	{
		SetLastError(ERROR_UNABLE_TO_MOVE_REPLACEMENT);
		return FALSE;
	}

	if (rename(replacement, replaced) != 0)
	{
		SetLastError(errno == ENOENT ? ERROR_FILE_NOT_FOUND : ERROR_ACCESS_DENIED);
		return FALSE;
	}

	return TRUE;
}

// REAL, for the two things the editor asks of an open file: that it goes away when closed (FileDispositionInfo: the name is taken off the disk now, the open file stays usable), and that it is
// renamed (FileRenameInfo: to the new name, over an old one only when ReplaceIfExists says so; renameat2 with RENAME_NOREPLACE refuses to overwrite)
BOOL SetFileInformationByHandle(HANDLE file, int what, void *info, DWORD)
{
	int const descriptor = Posix_DescriptorOfHandle(file);
	char link[64], path[PATH_MAX];

	snprintf(link, sizeof link, "/proc/self/fd/%d", descriptor);

	ssize_t const length = descriptor >= 0 ? readlink(link, path, sizeof path - 1) : -1;

	if (length < 0 || !info)
	{
		SetLastError(ERROR_INVALID_HANDLE);
		return FALSE;
	}

	path[length] = 0;

	if (what == FileDispositionInfo)
	{
		if (((FILE_DISPOSITION_INFO *)info)->DeleteFile && unlink(path) != 0)
		{
			SetLastError(ERROR_ACCESS_DENIED);
			return FALSE;
		}

		return TRUE;
	}

	if (what == FileRenameInfo)
	{
		FILE_RENAME_INFO const *const rename = (FILE_RENAME_INFO *)info;
		std::string const to = Utf8Of(rename->FileName, (int)(rename->FileNameLength / sizeof(wchar_t)));
		int const done = rename->ReplaceIfExists ? ::rename(path, to.c_str()) : (int)syscall(316 /* renameat2 */, AT_FDCWD, path, AT_FDCWD, to.c_str(), 1 /* RENAME_NOREPLACE */);

		if (done != 0)
		{
			SetLastError(errno == EEXIST ? ERROR_ALREADY_EXISTS : ERROR_ACCESS_DENIED);
			return FALSE;
		}

		return TRUE;
	}

	OI_NotOnLinuxYet("this kind of change to an open file");
	SetLastError(ERROR_CALL_NOT_IMPLEMENTED);
	return FALSE;
}

// WIDE: a folder's files, by the game's FindFirstFileA / FindNextFileA / FindClose (os_compat_posix.cpp), with each name turned from UTF-8 to wide
static void WideFind(WIN32_FIND_DATAA const &from, WIN32_FIND_DATAW *to)
{
	memset(to, 0, sizeof *to);
	to->dwFileAttributes = from.dwFileAttributes;
	to->ftCreationTime = from.ftCreationTime;
	to->ftLastAccessTime = from.ftLastAccessTime;
	to->ftLastWriteTime = from.ftLastWriteTime;
	to->nFileSizeHigh = from.nFileSizeHigh;
	to->nFileSizeLow = from.nFileSizeLow;

	std::wstring const name = WideOf(from.cFileName);

	wcsncpy(to->cFileName, name.c_str(), MAX_PATH - 1);
}

HANDLE FindFirstFileExW(const wchar_t *name, FINDEX_INFO_LEVELS, void *data, FINDEX_SEARCH_OPS, void *, DWORD)
{
	WIN32_FIND_DATAA found;
	HANDLE const search = FindFirstFileA(Utf8Of(name).c_str(), &found);

	if (search != INVALID_HANDLE_VALUE)
	{
		WideFind(found, (WIN32_FIND_DATAW *)data);
	}

	return search;
}

BOOL FindNextFileW(HANDLE search, WIN32_FIND_DATAW *data)
{
	WIN32_FIND_DATAA found;

	if (!FindNextFileA(search, &found))
	{
		return FALSE;
	}

	WideFind(found, data);
	return TRUE;
}

// ---- NOT YET ----
DWORD GetPrivateProfileStringA(const char *, const char *, const char *fallback, char *into, DWORD room, const char *)
{
	OI_NotOnLinuxYet("reading a settings (.ini) file");

	if (!into || room == 0)
	{
		return 0;
	}

	strncpy(into, fallback ? fallback : "", room - 1);
	into[room - 1] = 0;
	return (DWORD)strlen(into);
}

BOOL WritePrivateProfileStringA(const char *, const char *, const char *, const char *)
{
	OI_NotOnLinuxYet("writing a settings (.ini) file");
	return FALSE;
}

BOOL GetOpenFileNameW(OPENFILENAMEW *)
{
	OI_NotOnLinuxYet("the file picker");
	return FALSE;
}

BOOL GetSaveFileNameW(OPENFILENAMEW *)
{
	OI_NotOnLinuxYet("the file picker");
	return FALSE;
}

HINSTANCE ShellExecuteW(HWND, const wchar_t *, const wchar_t *, const wchar_t *, const wchar_t *, int)
{
	OI_NotOnLinuxYet("starting a program or opening a folder");
	return (HINSTANCE)(uintptr_t)0;   // Windows says 32 or less for a failure
}

HINSTANCE ShellExecuteA(HWND, const char *, const char *, const char *, const char *, int)
{
	OI_NotOnLinuxYet("starting a program or opening a folder");
	return (HINSTANCE)(uintptr_t)0;
}

// ---- NOT YET: dropped files (Linux sends none) ----
UINT DragQueryFileW(HDROP, UINT, wchar_t *, UINT)
{
	return 0;
}

void DragFinish(HDROP)
{
}

void DragAcceptFiles(HWND, BOOL)
{
}
