// editor_window.h: the editor's window, its messages and the keyboard and mouse, the same on every system. Written 2026-12-19 for
// AVP_OpenInteng (the beta.0 plan, piece C: the editor off Windows). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY THIS EXISTS. The editor was a Windows program: it made its windows, read Windows' messages and asked Windows where the mouse is all
// through editor_main.cpp. Those calls are here now, behind names of the editor's own, with one side for each system:
// - editor_window_win32.cpp, Windows: the same calls as before, moved here unchanged.
// - editor_window_x11.cpp, Linux: the game's X11 window (avpx/platform/linux/platform_window_x11.cpp, reused as it is), whose events are made
//   into the same messages, with the same numbers (editor_keys.h), so the editor's code that reads them is the same on both.
//
// TWO WINDOWS, ONE PROCEDURE. The editor has its own window, which holds the panels, and the level's view, a window over the view's box,
// where the game's renderer draws (hWndMain). Both hand their messages to the one procedure given to EditorWindow_Open, which tells them apart
// by the window. The keyboard's messages go to the editor's window; the mouse's to the window the pointer is over, with the place inside it.
// On X11 there is one real window: the view's box is a part of it (EditorWindow_PlaceView), and the X11 side sends the mouse's messages to
// the view or to the editor's window by where the pointer is, as Windows does.
//
// The window types (HWND, UINT, WPARAM, LPARAM, LRESULT, RECT, POINT) are Windows' own names; on Linux they come from the game's stand-in
// windows.h (avpx/platform/linux/include), as for the rest of the game's code, until they get names of the editor's own.

#pragma once

#include <windows.h>

#include <stddef.h>
#include <stdint.h>

// The procedure both windows hand their messages to: editor_main.cpp's EditorWindowProc
typedef LRESULT (CALLBACK *EditorWindowHandler)(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

// A place (x or y) that leaves the window's place to the system
int const kEditorWindowAnyPlace = (int)0x80000000;

// Where the editor's window starts, and how
struct EditorWindowStart
{
	int x, y, width, height;   // the outside of the window, frame and all, on the screen (x and y may be kEditorWindowAnyPlace)
	bool popup;                // a popup with no frame over the whole monitor, else a framed window
	bool hidden;               // nobody at the screen (a -picture run): the window can't take the keyboard, and isn't shown
};

// Tells the system the editor scales its pictures to every screen itself, so the system never stretches them. Before any window is made.
void EditorWindow_NeverStretched();

// The main screen, whole, and the part of it windows may use (without the taskbar). Both empty when the system can't say.
void EditorWindow_MainScreen(RECT *whole, RECT *work);

// A framed window's outside round this inside: the box is made bigger by the frame on each side
void EditorWindow_FramedOutside(RECT *box);

// Makes the editor's window and the view's window inside it (1 x 1 at the top-left until EditorWindow_PlaceView), each handing its messages
// to handler. Files may be dropped on both (Windows). False, with *why saying so in words, if it can't be done; nothing is left open then.
bool EditorWindow_Open(EditorWindowHandler handler, EditorWindowStart const &start, HWND *editorWindow, HWND *viewWindow, char const **why);

// Shows the editor's window (in a -picture run only with -shown)
void EditorWindow_Show(HWND editorWindow);

// Whether the editor's window is on the screen: false in a hidden run (-picture without -shown), whose window is never shown
bool EditorWindow_IsShown(HWND editorWindow);

// Closes the editor's window and the view's with it
void EditorWindow_Close(HWND editorWindow);

// Hands every message that waits to the procedure, and returns when none is left. Never waits.
void EditorWindow_Pump();

// Waits until a message comes or milliseconds have gone, whichever is first
void EditorWindow_Wait(unsigned int milliseconds);

// What the system does with a message the editor doesn't take itself (a close of the window ends it, on Windows; on X11 nothing)
LRESULT EditorWindow_Default(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

// A message for the window, handed to its procedure later, at the next EditorWindow_Pump
void EditorWindow_Post(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

// A key or letter a -keys script posts carries this bit in its lParam (bit 25, one Windows leaves unused in a key's message). Windows' window makes no letter of it
// (TranslateMessage would make a second one from the PC's own keyboard layout: on a Brazilian keyboard the US ] key is [, so a script's ] changed the speed by +3 and
// -3), and while the keyboard is the script's, a key or letter without it came from the keyboard.
LPARAM const kScriptKeyMark = (LPARAM)1 << 25;

// While on, the keyboard's own keys and letters are not handed to the editor, each one left out is counted: a -keys run, whose script holds the keys (a key from the
// keyboard, or another window's, would change what the run shows). On Windows a key's message without kScriptKeyMark is the keyboard's.
void EditorWindow_KeyboardIsTheScripts(bool on);

// The keyboard's keys and letters left out since the last call, and the last one's code (0 for none)
int EditorWindow_KeyboardLeftOut(unsigned int *lastCode);

// A message for the window, handed to its procedure now; what the procedure gave back
LRESULT EditorWindow_Send(HWND window, UINT message, WPARAM wParam, LPARAM lParam);

// The window's inside, from 0, 0 to its width and height. False, with an empty box, when there is no such window.
bool EditorWindow_Inside(HWND window, RECT *inside);

// Where the pointer is now, in the window's own pixels. True only when it is over the window's inside.
bool EditorWindow_PointerOver(HWND window, POINT *at);

// Whether a key (editor_keys.h) is held down now, on the real keyboard
bool EditorWindow_KeyHeld(int key);

// Puts the view's window at x, y in the editor's window, width x height (each at least 1); nothing is done when it is there already
void EditorWindow_PlaceView(HWND viewWindow, int x, int y, int width, int height);

// A point in one window's pixels, made the same point in another's (the view's and the editor's window)
void EditorWindow_MapPoint(HWND from, HWND to, POINT *point);

// Whether the editor's window has the keyboard now
bool EditorWindow_HasKeyboard(HWND editorWindow);

// When the message being handled now was sent, in milliseconds (they wrap round)
uint32_t EditorWindow_MessageTime();

// The double click's rule: the second press is within this many milliseconds of the first, and inside a box this wide and high round it
void EditorWindow_DoubleClickRule(uint32_t *milliseconds, int *boxWidth, int *boxHeight);

// The drag's rule: a press that moves no further than this box (this wide and high, round the press) is a click, not a drag
void EditorWindow_DragRule(int *boxWidth, int *boxHeight);

// The busy pointer (the arrow with the hourglass) over the window, until the pointer moves
void EditorWindow_BusyPointer();

// The window's own pointer again, after EditorWindow_BusyPointer (asked every frame while nothing is busy: it does something only when the pointer was busy). On Windows nothing is done: the window's own
// pointer comes back by itself, as the busy one is only given when the window asks for the pointer's picture (kMsgSetCursor)
void EditorWindow_NormalPointer();
