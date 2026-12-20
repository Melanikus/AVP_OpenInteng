// editor_compat.h: the Windows names the editor's own code uses that the game's Linux stand-in windows.h (avpx/avpx/platform/linux/include) does not give. CMakeLists.txt forces it into
// every file of the Linux editor (-include), so no editor file changes for the names here. Written 2026-12-19 for the Open Inteng Linux proof of concept.
//
// WHAT IS HERE, in three kinds:
//   1. The C library's "secure" names Microsoft's compiler has (strncpy_s, _snprintf_s, _stricmp ...): written out here, small and plain, with what each means on Windows said beside it.
//   2. Constants and types of the Windows file calls the editor makes (WIN32_FIND_DATAW, FILE_RENAME_INFO ...), so that its files compile.
//   3. Windows calls with a stand-in (openinteng/platform/linux/stand-ins/): each says in plain words, once, in the log, that it isn't on Linux yet, and gives back a failure. The editor's file functions
//      (piece C of the plan) replace the file ones with a Linux side that does the work, and the key and window names are the window layer's (not here).
// A name that the game's windows.h gives is never given again here.
#ifndef EDITOR_COMPAT_H
#define EDITOR_COMPAT_H

#ifdef __cplusplus

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <wchar.h>
#include <wctype.h>
#include <locale.h>
#include <stdarg.h>
#include <strings.h>
#include <windows.h>   // the game's Linux stand-in (avpx/avpx/platform/linux/include/windows.h)
#include "platform_text.h"   // the game's own _snprintf, _snprintf_s, _TRUNCATE, _stricmp and _strnicmp, with Microsoft's answers (avpx/avpx/platform/shared)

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
inline int swprintf_s(wchar_t *to, size_t room, const wchar_t *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	int const wrote = vswprintf(to, room, format, arguments);
	va_end(arguments);
	return wrote;
}

template <size_t N> inline int swprintf_s(wchar_t (&to)[N], const wchar_t *format, ...)
{
	va_list arguments;

	va_start(arguments, format);
	int const wrote = vswprintf(to, N, format, arguments);
	va_end(arguments);
	return wrote;
}

inline int _snwprintf_s(wchar_t *to, size_t room, size_t count, const wchar_t *format, ...)
{
	va_list arguments;
	size_t const most = (count == _TRUNCATE || count >= room) ? room : count + 1;

	va_start(arguments, format);
	int const wrote = vswprintf(to, most < room ? most : room, format, arguments);
	va_end(arguments);
	return wrote;
}

inline int wcscpy_s(wchar_t *to, size_t room, const wchar_t *from)
{
	if (!to || !from || wcslen(from) >= room)
	{
		return 34;
	}

	wcscpy(to, from);
	return 0;
}

template <size_t N> inline int wcscpy_s(wchar_t (&to)[N], const wchar_t *from)
{
	return wcscpy_s(to, N, from);
}

#define _wcsnicmp wcsncasecmp
#define _strtoi64 strtoll
#define _wtoi(text) ((int)wcstol((text), nullptr, 10))
#define _wtof(text) (wcstod((text), nullptr))

// locale-neutral number text: the program's own locale is the plain one, so the "C locale" calls are the plain calls
typedef locale_t _locale_t;
inline _locale_t _create_locale(int, const char *name)
{
	return newlocale(LC_ALL_MASK, name, (locale_t)0);
}

inline int _vsnprintf_s_l(char *to, size_t room, size_t count, const char *format, _locale_t, va_list arguments)
{
	size_t const most = (count == _TRUNCATE || count >= room) ? room : count + 1;
	int const wrote = vsnprintf(to, most < room ? most : room, format, arguments);

	return (wrote < 0 || (size_t)wrote >= most) ? -1 : wrote;
}

inline int _wfopen_s(FILE **file, const wchar_t *name, const wchar_t *mode)
{
	char narrow[4096], spelled[4096], how[16];

	if (!file || !name || !mode || wcstombs(narrow, name, sizeof narrow) == (size_t)-1 || wcstombs(how, mode, sizeof how) == (size_t)-1)
	{
		return 22;
	}

	// the path as the game's own file calls take it (backslashes made slashes, the disk's capitals); a name its finder refuses is refused here
	if (!Posix_SpellPath(narrow, spelled, sizeof spelled))
	{
		return 13;
	}

	*file = fopen(spelled, how);
	return *file ? 0 : 2;
}

// _isnan: Microsoft's "is this double not a number" (non-zero when it is), the C library's isnan (openinteng/modes/video/video_make.cpp asks it of a volume and a time)
inline int _isnan(double value)
{
	return __builtin_isnan(value) ? 1 : 0;
}

// ---- 2. constants and types of the Windows calls ----
#ifndef WC_NO_BEST_FIT_CHARS
#define WC_NO_BEST_FIT_CHARS 0x00000400
#endif
#ifndef FILE_ATTRIBUTE_DEVICE
#define FILE_ATTRIBUTE_DEVICE 0x00000040
#endif
#ifndef FILE_ATTRIBUTE_TEMPORARY
#define FILE_ATTRIBUTE_TEMPORARY 0x00000100
#endif
#ifndef FILE_FLAG_DELETE_ON_CLOSE
#define FILE_FLAG_DELETE_ON_CLOSE 0x04000000   // (the game's CreateFileW does not take the file away when it is closed yet: a Video-mode file made with it stays on the disk)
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

enum { FileRenameInfo = 3, FileDispositionInfo = 4, FileAttributeTagInfo = 9, FileIdInfo = 18, FileRenameInfoEx = 22 };

typedef struct _FILE_ID_INFO { unsigned long long VolumeSerialNumber; unsigned char FileId[16]; } FILE_ID_INFO;

typedef struct _FILE_DISPOSITION_INFO { BOOLEAN DeleteFile; } FILE_DISPOSITION_INFO;

typedef struct _FILE_RENAME_INFO
{
	BOOLEAN ReplaceIfExists;
	HANDLE RootDirectory;
	DWORD FileNameLength;
	wchar_t FileName[1];
} FILE_RENAME_INFO;

#define STD_INPUT_HANDLE ((DWORD)-10)
#define STD_OUTPUT_HANDLE ((DWORD)-11)
#define STD_ERROR_HANDLE ((DWORD)-12)
#define OFN_ALLOWMULTISELECT 0x00000200
#define OFN_EXPLORER 0x00080000
#define OFN_NODEREFERENCELINKS 0x00100000
#define OFN_NONETWORKBUTTON 0x00020000
#define OFN_DONTADDTORECENT 0x02000000
#define FNERR_BUFFERTOOSMALL 0x3003
#define MB_OK 0x0
#define MB_YESNO 0x4
#define MB_ICONWARNING 0x30
#define MB_ICONINFORMATION 0x40
#define MB_TASKMODAL 0x2000
#define MB_SETFOREGROUND 0x10000
#define MB_TOPMOST 0x40000
#define IDYES 6
#define DRIVE_UNKNOWN 0
#define DRIVE_NO_ROOT_DIR 1
#define DRIVE_REMOVABLE 2
#define DRIVE_FIXED 3
#define DRIVE_REMOTE 4
#define DRIVE_CDROM 5
#define DRIVE_RAMDISK 6
#define CSIDL_PERSONAL 0x0005
#define SHGFP_TYPE_CURRENT 0
#define WC_ERR_INVALID_CHARS 0x00000080
#define LOCALE_INVARIANT 0x007f
#define NORM_IGNORECASE 0x00000001
#define CP_OEMCP 1
#define WHEEL_DELTA 120
#define HEAP_ZERO_MEMORY 0x00000008
#define ERROR_CALL_NOT_IMPLEMENTED 120
#define ERROR_NOT_SUPPORTED 50
#define ERROR_FILENAME_EXCED_RANGE 206
#define ERROR_UNABLE_TO_REMOVE_REPLACED 1175
#define ERROR_UNABLE_TO_MOVE_REPLACEMENT 1176
#define ERROR_UNABLE_TO_MOVE_REPLACEMENT_2 1177
#ifndef HIWORD
#define HIWORD(value) ((WORD)(((DWORD_PTR)(value) >> 16) & 0xffff))
#define LOWORD(value) ((WORD)((DWORD_PTR)(value) & 0xffff))
#endif
typedef DWORD COLORREF;
#define RGB(r, g, b) ((COLORREF)(((BYTE)(r)) | ((WORD)((BYTE)(g)) << 8) | (((DWORD)(BYTE)(b)) << 16)))
#define GetRValue(rgb) ((BYTE)((rgb) & 0xff))
#define GetGValue(rgb) ((BYTE)(((rgb) >> 8) & 0xff))
#define GetBValue(rgb) ((BYTE)(((rgb) >> 16) & 0xff))
typedef int FILE_INFO_BY_HANDLE_CLASS;

// ---- 3. calls with a stand-in (openinteng/platform/linux/stand-ins/windows_calls.cpp): each says once, in the log, that it isn't on Linux yet ----
unsigned long long GetTickCount64();
BOOL AreFileApisANSI();
BOOL QueryPerformanceCounter(LARGE_INTEGER *count);
BOOL QueryPerformanceFrequency(LARGE_INTEGER *frequency);
HANDLE GetStdHandle(DWORD which);
HANDLE GetProcessHeap();
void *HeapAlloc(HANDLE heap, DWORD flags, size_t bytes);
BOOL HeapFree(HANDLE heap, DWORD flags, void *memory);
UINT GetPrivateProfileIntA(const char *section, const char *key, int fallback, const char *file);
BOOL GetFileInformationByHandleEx(HANDLE file, FILE_INFO_BY_HANDLE_CLASS what, void *info, DWORD size);
// The two copy calls have names of their own here, as the game's Linux stand-ins have (PosixShim_CreateFileA and its #define, avpx/platform/linux/include/windows.h).
// Why: Snyk Code joins functions by NAME across the whole repository, so a function of ours named like a Windows file call would turn every call of the Windows
// one into a call of ours (checks.yml refuses such a name: "Fail on a function of ours named like a Windows file call"). The editor's code still writes CopyFileA
// and CopyFileW; on Linux the two #defines below send those calls to the stand-ins.
BOOL EditorStandIn_CopyFileA(const char *from, const char *to, BOOL failIfExists);
BOOL EditorStandIn_CopyFileW(const wchar_t *from, const wchar_t *to, BOOL failIfExists);
#define CopyFileA EditorStandIn_CopyFileA
#define CopyFileW EditorStandIn_CopyFileW
BOOL SetFileAttributesW(const wchar_t *name, DWORD attributes);
BOOL RemoveDirectoryA(const char *name);
BOOL RemoveDirectoryW(const wchar_t *name);
BOOL SetCurrentDirectoryA(const char *name);
DWORD GetTempPathA(DWORD room, char *into);
DWORD GetTempPathW(DWORD room, wchar_t *into);
HRESULT SHGetFolderPathA(HWND window, int folder, HANDLE token, DWORD flags, char *into);
HANDLE FindFirstFileW(const wchar_t *name, WIN32_FIND_DATAW *data);
UINT GetDriveTypeA(const char *root);
UINT GetDriveTypeW(const wchar_t *root);
int CompareStringA(DWORD locale, DWORD flags, const char *first, int firstLength, const char *second, int secondLength);
DWORD QueryDosDeviceW(const wchar_t *device, wchar_t *into, DWORD room);
DWORD CharUpperBuffW(wchar_t *text, DWORD length);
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
void OI_NotOnLinuxYet(const char *what);   // says once, in plain words, on the error output, that this part of the editor isn't on Linux yet (openinteng/platform/linux/stand-ins/windows_calls.cpp)
DWORD GetPrivateProfileStringA(const char *section, const char *key, const char *fallback, char *into, DWORD room, const char *file);
BOOL WritePrivateProfileStringA(const char *section, const char *key, const char *value, const char *file);

#endif   // __cplusplus

#endif
