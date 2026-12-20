// shellapi.h on Linux (written 2026-12-19): starting a program or opening a folder from the editor (ShellExecuteW). Linux has the stand-in: it says in the log, once, that it isn't there yet.
#pragma once
#include <windows.h>

HINSTANCE ShellExecuteW(HWND window, const wchar_t *verb, const wchar_t *file, const wchar_t *parameters, const wchar_t *folder, int show);
HINSTANCE ShellExecuteA(HWND window, const char *verb, const char *file, const char *parameters, const char *folder, int show);

// Dropped files: Linux never sends a drop (the window layer posts none), so there is nothing to ask. The names are here so the handler compiles.
typedef void *HDROP;
UINT DragQueryFileW(HDROP drop, UINT index, wchar_t *into, UINT room);
void DragFinish(HDROP drop);
void DragAcceptFiles(HWND window, BOOL accept);

