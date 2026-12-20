// editor_screen_x11.cpp: the size of the X11 screen, asked before the editor's window is opened. Written 2026-12-19 for AVP_OpenInteng
// (the beta.0 plan, piece C: the editor off Windows). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The editor chooses its window's size from the screen's before it makes the window (editor_main.cpp's ChooseTheStartPlace), and the
// game's X11 window (platform_window_x11.cpp) can only say the screen's size once its window is open. So this asks X11 itself, on a
// connection of its own that is closed at once. It is a file of its own because X11's names (Bool, Status, None, Window ...) clash with
// the Windows names the editor's other files use (platform_x11.h says the same of the game's).
//
// What the X server says is not trusted (Tao 3): a size outside 1 to 16384 (what X11's 16-bit sizes hold, kX11MostWindowSide) is no size.

#include "editor_screen_x11.h"

#include <X11/Xlib.h>

bool EditorScreenX11_Size(int *width, int *height)
{
	Display *const display = XOpenDisplay(NULL);

	if (display == NULL)
	{
		return false;
	}

	int const screen = DefaultScreen(display);
	int const wide = DisplayWidth(display, screen);
	int const high = DisplayHeight(display, screen);

	XCloseDisplay(display);

	if (wide < 1 || wide > 16384 || high < 1 || high > 16384)
	{
		return false;
	}

	*width = wide;
	*height = high;
	return true;
}
