// editor_compat.h: the Windows names the editor's own code uses that the game's Linux stand-in windows.h (avpx/avpx/platform/linux/include) does not give. CMakeLists.txt forces it into
// every file of the Linux editor (-include), so no editor file changes for the names here. Written 2026-12-19 for the Open Inteng Linux proof of concept.
//
// WHAT IS HERE, in three kinds:
//   1. The C library's "secure" names Microsoft's compiler has (strncpy_s, _snprintf_s, _stricmp ...): written out here, small and plain, with what each means on Windows said beside it.
//   2. Constants and types of the Windows file calls the editor makes (WIN32_FIND_DATAW, FILE_RENAME_INFO ...), so that its files compile.
//   3. Windows calls with a stand-in (linux/stand_ins/): each says in plain words, once, in the log, that it isn't on Linux yet, and gives back a failure. The editor's file functions
//      (piece C of the plan) replace the file ones with a Linux side that does the work, and the key and window names are the window layer's (not here).
// A name that the game's windows.h gives is never given again here.
#ifndef EDITOR_COMPAT_H
#define EDITOR_COMPAT_H

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <stdarg.h>
#include <strings.h>
#include <windows.h>   // the game's Linux stand-in (avpx/avpx/platform/linux/include/windows.h)
#include "platform_text.h"   // the game's own _snprintf, _snprintf_s, _TRUNCATE, _stricmp and _strnicmp, with Microsoft's answers (avpx/avpx/platform/shared)

#ifdef __cplusplus

// ---- 1. the C library's secure and underscore names (the game's platform_text.h has _snprintf, _snprintf_s, _TRUNCATE, _stricmp, _strnicmp; the rest are here) ----
#define _wcsicmp wcscasecmp

// strcpy_s(to, room, from): the text, ended; 0 when it fits, else the text is made empty and an error number is given back
inline int strcpy_s(char *to, size_t room, const char *from)
{
	if (!to || room == 0)
	{
		return 22;
	}

	if (!from || strlen(from) >= room)
	{
		to[0] = 0;
		return 34;
	}

	strcpy(to, from);
	return 0;
}

template <size_t N> inline int strcpy_s(char (&to)[N], const char *from)
{
	return strcpy_s(to, N, from);
}

// strncpy_s(to, room, from, count): at most count characters of from; _TRUNCATE copies what fits, and ends the text
inline int strncpy_s(char *to, size_t room, const char *from, size_t count)
{
	if (!to || room == 0)
	{
		return 22;
	}

	size_t const length = from ? strnlen(from, count == _TRUNCATE ? room : count) : 0;

	if (!from || (length >= room && count != _TRUNCATE))
	{
		to[0] = 0;
		return from ? 34 : 22;
	}

	size_t const copied = length < room - 1 ? length : room - 1;

	memcpy(to, from, copied);
	to[copied] = 0;
	return (length > copied) ? 80 : 0;   // 80 is STRUNCATE
}

template <size_t N> inline int strncpy_s(char (&to)[N], const char *from, size_t count)
{
	return strncpy_s(to, N, from, count);
}

inline int strncat_s(char *to, size_t room, const char *from, size_t count)
{
	size_t const have = to ? strnlen(to, room) : room;

	if (!to || !from || have >= room)
	{
		return 22;
	}

	return strncpy_s(to + have, room - have, from, count);
}

template <size_t N> inline int strncat_s(char (&to)[N], const char *from, size_t count)
{
	return strncat_s(to, N, from, count);
}

// sprintf_s(to, room, format, ...) and _snprintf_s(to, room, count, format, ...): the text cut to fit, always ended; the number of characters, or -1 when it did not fit
inline int sprintf_s(char *to, size_t room, const char *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	int const wrote = vsnprintf(to, room, format, arguments);
	va_end(arguments);
	return (wrote < 0 || (size_t)wrote >= room) ? -1 : wrote;
}

template <size_t N> inline int sprintf_s(char (&to)[N], const char *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	int const wrote = vsnprintf(to, N, format, arguments);
	va_end(arguments);
	return (wrote < 0 || (size_t)wrote >= N) ? -1 : wrote;
}

#define sscanf_s sscanf   // the editor reads numbers with it (no %s with a size argument)
#define swprintf_s(to, room, ...) swprintf((to), (room), __VA_ARGS__)

inline int _wfopen_s(FILE **file, const wchar_t *name, const wchar_t *mode)
{
	char narrow[4096], how[16];

	if (!file || !name || !mode || wcstombs(narrow, name, sizeof narrow) == (size_t)-1 || wcstombs(how, mode, sizeof how) == (size_t)-1)
	{
		return 22;
	}

	*file = fopen(narrow, how);
	return *file ? 0 : 2;
}

// ---- 2. constants and types of the Windows calls ----
#ifndef WC_NO_BEST_FIT_CHARS
#define WC_NO_BEST_FIT_CHARS 0x00000400
#endif
#ifndef FILE_ATTRIBUTE_DEVICE
#define FILE_ATTRIBUTE_DEVICE 0x00000040
#endif
#ifndef ERROR_LOCK_VIOLATION
#define ERROR_LOCK_VIOLATION 33
#endif
#ifndef REPLACEFILE_IGNORE_MERGE_ERRORS
#define REPLACEFILE_IGNORE_MERGE_ERRORS 0x00000002
#endif
#ifndef VOLUME_NAME_DOS
#define VOLUME_NAME_DOS 0x0
#define FILE_NAME_NORMALIZED 0x0
#define FILE_NAME_OPENED 0x8
#endif
#ifndef CSTR_EQUAL
#define CSTR_LESS_THAN 1
#define CSTR_EQUAL 2
#define CSTR_GREATER_THAN 3
#endif
#ifndef MB_ICONERROR
#define MB_ICONERROR 0x10
#endif
#ifndef SM_CXDOUBLECLK
#define SM_CXDOUBLECLK 36
#define SM_CYDOUBLECLK 37
#endif

#ifndef FIND_FIRST_EX_LARGE_FETCH
#define FIND_FIRST_EX_LARGE_FETCH 0x2
#endif

typedef enum { FindExInfoStandard, FindExInfoBasic, FindExInfoMaxInfoLevel } FINDEX_INFO_LEVELS;
typedef enum { FindExSearchNameMatch, FindExSearchLimitToDirectories, FindExSearchLimitToDevices, FindExSearchMaxSearchOp } FINDEX_SEARCH_OPS;

typedef struct _WIN32_FIND_DATAW
{
	DWORD dwFileAttributes;
	FILETIME ftCreationTime, ftLastAccessTime, ftLastWriteTime;
	DWORD nFileSizeHigh, nFileSizeLow, dwReserved0, dwReserved1;
	wchar_t cFileName[MAX_PATH];
	wchar_t cAlternateFileName[14];
} WIN32_FIND_DATAW;

typedef unsigned char BOOLEAN;

typedef enum { FileRenameInfo = 3, FileDispositionInfo = 4, FileIdInfo = 18 } FILE_INFO_BY_HANDLE_CLASS_E;

typedef struct _FILE_ID_INFO { unsigned long long VolumeSerialNumber; unsigned char FileId[16]; } FILE_ID_INFO;

typedef struct _FILE_DISPOSITION_INFO { BOOLEAN DeleteFile; } FILE_DISPOSITION_INFO;

typedef struct _FILE_RENAME_INFO
{
	BOOLEAN ReplaceIfExists;
	HANDLE RootDirectory;
	DWORD FileNameLength;
	wchar_t FileName[1];
} FILE_RENAME_INFO;

// ---- 3. calls with a stand-in (linux/stand_ins/windows_calls.cpp): each says once, in the log, that it isn't on Linux yet ----
unsigned long long GetTickCount64();
DWORD GetTickCount();
void Sleep(DWORD milliseconds);
DWORD GetCurrentProcessId();
UINT GetACP();
void ExitProcess(UINT code);
int GetSystemMetrics(int index);
short GetKeyState(int key);
DWORD GetFullPathNameA(const char *name, DWORD room, char *into, char **filePart);
DWORD GetFullPathNameW(const wchar_t *name, DWORD room, wchar_t *into, wchar_t **filePart);
DWORD GetFinalPathNameByHandleW(HANDLE file, wchar_t *into, DWORD room, DWORD flags);
int CompareStringOrdinal(const wchar_t *first, int firstLength, const wchar_t *second, int secondLength, BOOL ignoreCase);
BOOL ReplaceFileA(const char *replaced, const char *replacement, const char *backup, DWORD flags, void *exclude, void *reserved);
BOOL SetFileInformationByHandle(HANDLE file, int what, void *info, DWORD size);
HANDLE FindFirstFileExW(const wchar_t *name, FINDEX_INFO_LEVELS level, void *data, FINDEX_SEARCH_OPS op, void *filter, DWORD flags);
BOOL FindNextFileW(HANDLE find, WIN32_FIND_DATAW *data);
void OI_NotOnLinuxYet(const char *what);   // says once, in plain words, on the error output, that this part of the editor isn't on Linux yet (linux/stand_ins/windows_calls.cpp)
DWORD GetPrivateProfileStringA(const char *section, const char *key, const char *fallback, char *into, DWORD room, const char *file);
BOOL WritePrivateProfileStringA(const char *section, const char *key, const char *value, const char *file);

#endif   // __cplusplus

#endif
