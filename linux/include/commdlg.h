// commdlg.h on Linux (written 2026-12-19): Windows' file pickers. Linux has none yet: GetOpenFileNameW and GetSaveFileNameW say so in the log, once, and give back "cancelled". The plan (piece D) is one
// picker drawn by the editor itself, used on every system.
#pragma once
#include <windows.h>

struct OPENFILENAMEW
{
	DWORD lStructSize;
	HWND hwndOwner;
	HINSTANCE hInstance;
	const wchar_t *lpstrFilter;
	wchar_t *lpstrCustomFilter;
	DWORD nMaxCustFilter;
	DWORD nFilterIndex;
	wchar_t *lpstrFile;
	DWORD nMaxFile;
	wchar_t *lpstrFileTitle;
	DWORD nMaxFileTitle;
	const wchar_t *lpstrInitialDir;
	const wchar_t *lpstrTitle;
	DWORD Flags;
	WORD nFileOffset;
	WORD nFileExtension;
	const wchar_t *lpstrDefExt;
	LPARAM lCustData;
	void *lpfnHook;
	const wchar_t *lpTemplateName;
};

#define OFN_FILEMUSTEXIST 0x00001000
#define OFN_PATHMUSTEXIST 0x00000800
#define OFN_OVERWRITEPROMPT 0x00000002
#define OFN_NOCHANGEDIR 0x00000008
#define OFN_HIDEREADONLY 0x00000004

BOOL GetOpenFileNameW(OPENFILENAMEW *picked);
BOOL GetSaveFileNameW(OPENFILENAMEW *picked);

DWORD CommDlgExtendedError();

struct CHOOSECOLORW
{
	DWORD lStructSize;
	HWND hwndOwner;
	HWND hInstance;
	COLORREF rgbResult;
	COLORREF *lpCustColors;
	DWORD Flags;
	LPARAM lCustData;
	void *lpfnHook;
	const wchar_t *lpTemplateName;
};

#define CC_RGBINIT 0x00000001
#define CC_FULLOPEN 0x00000002

BOOL ChooseColorW(CHOOSECOLORW *chosen);
