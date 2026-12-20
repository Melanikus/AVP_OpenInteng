// editor_game_window_x11.cpp: the game's window names, for the editor on Linux. Written 2026-12-19 for AVP_OpenInteng (the beta.0 plan,
// piece C: the editor off Windows). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY THIS EXISTS. The game's code that the editor compiles names a few things of the game's own window: hWndMain, whether the game is
// the window in front (bActive), the wheel's turn, and the calls that make, size, pump and close that window. On Windows the editor takes
// them from the game's win_proj.cpp, where the pump hands every message to the editor's own window procedure. On Linux the game's own
// side of its X11 window (avpx/platform/linux/platform_window_x11_game.cpp) can't be used: it opens a window of its own and takes X11's
// events for the game's keyboard, so the editor would never see them. This file gives the same names instead, for the editor's window
// (editor_window.h): the window is the editor's, made by EditorWindow_Open, and the pump is the editor's, so a message pumped from the
// game's code reaches the editor's procedure, as on Windows.
//
// Built on Linux only, with avpx/platform/linux/platform_window_x11.cpp (the X11 window) and platform_input_headless.cpp (the game's
// keyboard, which the editor never reads: it reads its own keys from its messages). Its types are platform_window_x11_game.cpp's.

#include "3dc.h"
#include "platform.h"

#include "editor_window.h"

#include <stdint.h>

HWND hWndMain = NULL;           // the view's window, which the game's renderer draws into: editor_main.cpp sets it from EditorWindow_Open
bool bActive = true;            // the window has the keyboard (the editor goes on drawing while it has not, as on Windows)
bool bRunning = true;           // cleared when the editor closes
int16_t MouseWheelStatus = 0;   // the game's wheel, which the editor never reads: it reads its own messages' (kMsgWheel)
long xPosRelative = 0;          // the game's mouse movement, which the editor never reads
long yPosRelative = 0;
bool mouseMoved = false;
int inpcalls = 0;

// The editor made its window before the game's start (EditorWindow_Open): nothing more to make
bool InitialiseWindowsSystem(HINSTANCE, int, int)
{
	return true;
}

// The game asks for its picture's size. The view's box in the editor's window is the editor's to place (editor_main.cpp's PlaceTheView, every
// frame), as on Windows, where the editor's layout puts the view back after the game has moved it.
void ChangeWindowsSize(uint32_t, uint32_t)
{
}

void InitialiseRawInput()
{
}

// The editor closes its own window at its end (EditorWindow_Close)
BOOL ExitWindowsSystem(void)
{
	return TRUE;
}

// The game's code waits on the window's messages here and there: they go to the editor's procedure, as Windows' pump sends them there
void CheckForWindowsMessages(void)
{
	MouseWheelStatus = 0;
	EditorWindow_Pump();
}
