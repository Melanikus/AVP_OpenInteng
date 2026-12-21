// editor_window_win32.cpp: editor_window.h on Windows. Written 2026-12-19 for AVP_OpenInteng (the beta.0 plan, piece C: the editor off
// Windows), from the calls editor_main.cpp made itself until then, moved here unchanged. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// Windows' own numbers are the editor's (editor_keys.h), so its messages are handed to the editor's procedure as Windows sends them. The
// checks below stop the build if one of the editor's names ever differs from Windows' number.

#include "editor_window.h"

#include "editor_keys.h"

#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>   // DragAcceptFiles

#include <string.h>

static_assert(kKeyBackspace == VK_BACK && kKeyTab == VK_TAB && kKeyEnter == VK_RETURN && kKeyShift == VK_SHIFT && kKeyCtrl == VK_CONTROL &&
	kKeyAlt == VK_MENU && kKeyPause == VK_PAUSE && kKeyCapsLock == VK_CAPITAL && kKeyEscape == VK_ESCAPE && kKeySpace == VK_SPACE,
	"the editor's key numbers are Windows' (editor_keys.h)");
static_assert(kKeyPageUp == VK_PRIOR && kKeyPageDown == VK_NEXT && kKeyEnd == VK_END && kKeyHome == VK_HOME && kKeyLeft == VK_LEFT &&
	kKeyUp == VK_UP && kKeyRight == VK_RIGHT && kKeyDown == VK_DOWN && kKeyPrintScreen == VK_SNAPSHOT && kKeyInsert == VK_INSERT &&
	kKeyDelete == VK_DELETE, "the editor's key numbers are Windows' (editor_keys.h)");
static_assert(kKeyPad0 == VK_NUMPAD0 && kKeyPad1 == VK_NUMPAD1 && kKeyPad2 == VK_NUMPAD2 && kKeyPad3 == VK_NUMPAD3 && kKeyPad4 == VK_NUMPAD4 &&
	kKeyPad5 == VK_NUMPAD5 && kKeyPad6 == VK_NUMPAD6 && kKeyPad7 == VK_NUMPAD7 && kKeyPad8 == VK_NUMPAD8 && kKeyPad9 == VK_NUMPAD9 &&
	kKeyPadStar == VK_MULTIPLY && kKeyPadPlus == VK_ADD && kKeyPadMinus == VK_SUBTRACT && kKeyPadPoint == VK_DECIMAL && kKeyPadSlash == VK_DIVIDE,
	"the editor's key numbers are Windows' (editor_keys.h)");
static_assert(kKeyF1 == VK_F1 && kKeyF2 == VK_F2 && kKeyF3 == VK_F3 && kKeyF4 == VK_F4 && kKeyF5 == VK_F5 && kKeyF6 == VK_F6 && kKeyF7 == VK_F7 &&
	kKeyF8 == VK_F8 && kKeyF9 == VK_F9 && kKeyF10 == VK_F10 && kKeyF11 == VK_F11 && kKeyF12 == VK_F12 && kKeyNumLock == VK_NUMLOCK &&
	kKeyScrollLock == VK_SCROLL, "the editor's key numbers are Windows' (editor_keys.h)");
static_assert(kKeyLeftShift == VK_LSHIFT && kKeyRightShift == VK_RSHIFT && kKeyLeftCtrl == VK_LCONTROL && kKeyRightCtrl == VK_RCONTROL &&
	kKeyLeftAlt == VK_LMENU && kKeyRightAlt == VK_RMENU && kKeySemicolon == VK_OEM_1 && kKeyPlus == VK_OEM_PLUS && kKeyComma == VK_OEM_COMMA &&
	kKeyMinus == VK_OEM_MINUS && kKeyPeriod == VK_OEM_PERIOD && kKeySlash == VK_OEM_2 && kKeyBackquote == VK_OEM_3 &&
	kKeyOpenBracket == VK_OEM_4 && kKeyBackslash == VK_OEM_5 && kKeyCloseBracket == VK_OEM_6 && kKeyQuote == VK_OEM_7,
	"the editor's key numbers are Windows' (editor_keys.h)");
static_assert(kMsgDestroy == WM_DESTROY && kMsgFocusLost == WM_KILLFOCUS && kMsgClose == WM_CLOSE && kMsgActivateApp == WM_ACTIVATEAPP &&
	kMsgSetCursor == WM_SETCURSOR && kMsgGetMinMaxInfo == WM_GETMINMAXINFO && kMsgCopyData == WM_COPYDATA && kMsgKeyDown == WM_KEYDOWN &&
	kMsgKeyUp == WM_KEYUP && kMsgChar == WM_CHAR && kMsgSysKeyDown == WM_SYSKEYDOWN && kMsgSysKeyUp == WM_SYSKEYUP && kMsgSysChar == WM_SYSCHAR &&
	kMsgSysCommand == WM_SYSCOMMAND, "the editor's message numbers are Windows' (editor_keys.h)");
static_assert(kMsgMouseMove == WM_MOUSEMOVE && kMsgLeftDown == WM_LBUTTONDOWN && kMsgLeftUp == WM_LBUTTONUP && kMsgRightDown == WM_RBUTTONDOWN &&
	kMsgRightUp == WM_RBUTTONUP && kMsgMiddleDown == WM_MBUTTONDOWN && kMsgMiddleUp == WM_MBUTTONUP && kMsgWheel == WM_MOUSEWHEEL &&
	kMsgDropFiles == WM_DROPFILES && kMsgDpiChanged == 0x02E0 && kMsgOwn == WM_APP, "the editor's message numbers are Windows' (editor_keys.h)");
static_assert(kHeldLeft == MK_LBUTTON && kHeldRight == MK_RBUTTON && kHeldShift == MK_SHIFT && kHeldCtrl == MK_CONTROL && kHeldMiddle == MK_MBUTTON,
	"the editor's held-button numbers are Windows' (editor_keys.h)");
static_assert(kSysCommandMenuKey == SC_KEYMENU, "the editor's menu key command is Windows' (editor_keys.h)");
static_assert(kEditorWindowAnyPlace == CW_USEDEFAULT, "the editor's any place is Windows' (editor_window.h)");

// DISPLAY SCALING. The editor tells Windows it handles every screen's scaling itself, so Windows never stretches it: its windows, the
// mouse, and the level's and the panels' pictures are then all in the screen's own pixels, on every screen, at any scaling. A program
// that doesn't say so is drawn as if at 100% and stretched by Windows on a screen set to 125% or 150%, such as a laptop's panel.
// Per-monitor awareness (V2) is Windows 10's, from 1703; on an older Windows only the whole system's kind is there, which still stops the
// stretching on the main screen. The newer call is looked up by name, so the editor still starts where it's missing. It has to come
// before any window is made, so it's main's first step. (Added 2026-11-14, F3; moved here from editor_main.cpp 2026-12-19.)
void EditorWindow_NeverStretched()
{
	// SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2): Windows' number for that context is -4 (WinUser.h)
	typedef BOOL (WINAPI *SetAwareness)(HANDLE context);
	HMODULE const user32 = GetModuleHandleA("user32.dll");
	SetAwareness const setAwareness = user32 ? (SetAwareness)(void *)GetProcAddress(user32, "SetProcessDpiAwarenessContext") : nullptr;

	if (setAwareness && setAwareness((HANDLE)(INT_PTR)-4))
	{
		return;
	}

	SetProcessDPIAware();
}

void EditorWindow_MainScreen(RECT *whole, RECT *work)
{
	MONITORINFO monitor;
	POINT const corner = { 0, 0 };
	HMONITOR const primary = MonitorFromPoint(corner, MONITOR_DEFAULTTOPRIMARY);

	*whole = RECT{ 0, 0, 0, 0 };
	*work = RECT{ 0, 0, 0, 0 };
	memset(&monitor, 0, sizeof(monitor));
	monitor.cbSize = sizeof(monitor);

	if (primary && GetMonitorInfoA(primary, &monitor))
	{
		*whole = monitor.rcMonitor;
		*work = monitor.rcWork;
	}
}

void EditorWindow_FramedOutside(RECT *box)
{
	AdjustWindowRectEx(box, WS_OVERLAPPEDWINDOW, FALSE, 0);
}

// The windows (view_surface.h). The editor's own window holds the panels, and the level's view is a child window over the view's box,
// which is the window the game's renderer draws into: hWndMain, as a window of its own (WindowModeSubWindow), never the whole screen. The
// editor's window clips its children, so the panels never draw over the view. Both windows share one window procedure: the keyboard stays
// with the editor's window, and the view only reads the mouse. With nobody at the screen the editor's window is made so that it can't
// become the active one (WS_EX_NOACTIVATE, as the game makes its own for a test run), and it's never shown (editor_main.cpp says why).
bool EditorWindow_Open(EditorWindowHandler handler, EditorWindowStart const &start, HWND *editorWindow, HWND *viewWindow, char const **why)
{
	*editorWindow = NULL;
	*viewWindow = NULL;

	WNDCLASSEXA windowClass;
	memset(&windowClass, 0, sizeof(windowClass));
	windowClass.cbSize = sizeof(windowClass);
	windowClass.lpfnWndProc = handler;
	windowClass.hInstance = GetModuleHandleA(NULL);
	windowClass.hCursor = LoadCursor(NULL, IDC_ARROW);
	windowClass.lpszClassName = "AVP_OpenInteng";
	WNDCLASSEXA viewClass = windowClass;
	viewClass.lpszClassName = "AVP_OpenInteng_View";

	if (!RegisterClassExA(&windowClass) || !RegisterClassExA(&viewClass))
	{
		*why = "Windows wouldn't make the editor's window";
		return false;
	}

	DWORD const style = start.popup ? (WS_POPUP | WS_CLIPCHILDREN) : (WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN);
	HWND const editor = CreateWindowExA(start.hidden ? WS_EX_NOACTIVATE : 0, "AVP_OpenInteng", "AVP_OpenInteng", style, start.x, start.y,
		start.width, start.height, NULL, NULL, windowClass.hInstance, NULL);
	HWND const view = editor ? CreateWindowExA(0, "AVP_OpenInteng_View", "", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, 1, 1, editor, NULL,
		windowClass.hInstance, NULL) : NULL;

	if (!view)
	{
		if (editor)
		{
			DestroyWindow(editor);
		}

		*why = "Windows wouldn't make the editor's window";
		return false;
	}

	// Files dropped on either window go to the Video screen (video_mode_screen.h), which takes them only while it is up and checks every path first (video_drop.h)
	DragAcceptFiles(editor, TRUE);
	DragAcceptFiles(view, TRUE);
	*editorWindow = editor;
	*viewWindow = view;
	return true;
}

void EditorWindow_Show(HWND editorWindow)
{
	ShowWindow(editorWindow, SW_SHOWNORMAL);
}

bool EditorWindow_IsShown(HWND editorWindow)
{
	return IsWindowVisible(editorWindow) != FALSE;
}

void EditorWindow_Close(HWND editorWindow)
{
	DestroyWindow(editorWindow);
}

// EditorWindow_KeyboardIsTheScripts: the keyboard's keys and letters are left out, counted
static bool keyboardIsTheScripts = false;
static int keyboardLeftOut = 0;
static unsigned int keyboardLeftOutLast = 0;

void EditorWindow_Pump()
{
	MSG message;

	while (PeekMessageA(&message, NULL, 0, 0, PM_REMOVE))
	{
		// a -keys script's key or letter (kScriptKeyMark) is handed on as it is, never made into a letter again; while the keyboard is the script's, the keyboard's own
		// are left out and counted
		bool const keyMessage = message.message >= WM_KEYFIRST && message.message <= WM_KEYLAST;
		bool const scripts = keyMessage && (message.lParam & kScriptKeyMark) != 0;

		if (keyMessage && !scripts && keyboardIsTheScripts)
		{
			keyboardLeftOut++;
			keyboardLeftOutLast = (unsigned int)message.wParam;
			continue;
		}

		if (!scripts)
		{
			TranslateMessage(&message);
		}

		DispatchMessageA(&message);
	}
}

void EditorWindow_Wait(unsigned int milliseconds)
{
	MsgWaitForMultipleObjects(0, NULL, FALSE, milliseconds, QS_ALLINPUT);
}

LRESULT EditorWindow_Default(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	return DefWindowProcA(window, message, wParam, lParam);
}

void EditorWindow_Post(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	PostMessageA(window, message, wParam, lParam);
}

void EditorWindow_KeyboardIsTheScripts(bool on)
{
	keyboardIsTheScripts = on;
}

int EditorWindow_KeyboardLeftOut(unsigned int *lastCode)
{
	int const count = keyboardLeftOut;

	*lastCode = keyboardLeftOutLast;
	keyboardLeftOut = 0;
	keyboardLeftOutLast = 0;
	return count;
}

LRESULT EditorWindow_Send(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	return SendMessageA(window, message, wParam, lParam);
}

bool EditorWindow_Inside(HWND window, RECT *inside)
{
	if (GetClientRect(window, inside))
	{
		return true;
	}

	*inside = RECT{ 0, 0, 0, 0 };
	return false;
}

bool EditorWindow_PointerOver(HWND window, POINT *at)
{
	RECT inside = { 0, 0, 0, 0 };

	return GetCursorPos(at) && ScreenToClient(window, at) && GetClientRect(window, &inside) && PtInRect(&inside, *at);
}

bool EditorWindow_KeyHeld(int key)
{
	return (GetKeyState(key) & 0x8000) != 0;
}

void EditorWindow_PlaceView(HWND viewWindow, int x, int y, int width, int height)
{
	HWND const editorWindow = GetParent(viewWindow);
	RECT now = { 0, 0, 0, 0 };

	width = width > 0 ? width : 1;
	height = height > 0 ? height : 1;
	GetWindowRect(viewWindow, &now);
	MapWindowPoints(HWND_DESKTOP, editorWindow, (POINT *)&now, 2);

	if (now.left != x || now.top != y || now.right - now.left != width || now.bottom - now.top != height)
	{
		SetWindowPos(viewWindow, NULL, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
	}
}

void EditorWindow_MapPoint(HWND from, HWND to, POINT *point)
{
	MapWindowPoints(from, to, point, 1);
}

bool EditorWindow_HasKeyboard(HWND editorWindow)
{
	return GetForegroundWindow() == editorWindow;
}

uint32_t EditorWindow_MessageTime()
{
	return (uint32_t)GetMessageTime();
}

void EditorWindow_DoubleClickRule(uint32_t *milliseconds, int *boxWidth, int *boxHeight)
{
	*milliseconds = (uint32_t)GetDoubleClickTime();
	*boxWidth = GetSystemMetrics(SM_CXDOUBLECLK);
	*boxHeight = GetSystemMetrics(SM_CYDOUBLECLK);
}

void EditorWindow_DragRule(int *boxWidth, int *boxHeight)
{
	*boxWidth = GetSystemMetrics(SM_CXDRAG);
	*boxHeight = GetSystemMetrics(SM_CYDRAG);
}

void EditorWindow_BusyPointer()
{
	SetCursor(LoadCursor(NULL, IDC_APPSTARTING));
}

void EditorWindow_NormalPointer()
{
	// nothing: Windows asks the window for the pointer's picture (kMsgSetCursor) each time the pointer moves, and the busy one is only given then, while a step runs
}
