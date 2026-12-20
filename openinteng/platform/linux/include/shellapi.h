// shellapi.h on Linux (written 2026-12-19): starting a program or opening a folder from the editor (ShellExecuteW). Linux has the stand-in: it says in the log, once, that it isn't there yet.
#pragma once
#include <windows.h>

HINSTANCE ShellExecuteW(HWND window, const wchar_t *verb, const wchar_t *file, const wchar_t *parameters, const wchar_t *folder, int show);
HINSTANCE ShellExecuteA(HWND window, const char *verb, const char *file, const char *parameters, const char *folder, int show);

// Dropped files: X11's drag and drop (editor_window_x11.cpp) makes a list with OI_DropMake and hands it to the editor's window as kMsgDropFiles, as Windows' Explorer does; DragQueryFileW reads it and
// DragFinish frees it (written 2026-12-20). A handle that is not one OI_DropMake made, or one freed, gives 0.
typedef void *HDROP;

// The list: `names` is the files' plain Linux names, UTF-8, each ended by a new line (an EMPTY line where a name was refused); `why` the words of the first refusal ("" when there was none). nullptr when there
// is no memory. At most 256 names are kept (the window layer never gives more).
HDROP OI_DropMake(const char *names, size_t bytes, const char *why);

// The words of the first refusal a list was made with, "" for none and for a handle that is not a list
const char *OI_DropWhy(HDROP drop);

UINT DragQueryFileW(HDROP drop, UINT index, wchar_t *into, UINT room);
void DragFinish(HDROP drop);
void DragAcceptFiles(HWND window, BOOL accept);

