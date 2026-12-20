// editor_window_x11.cpp: editor_window.h on Linux, with X11. Written 2026-12-19 for AVP_OpenInteng (the beta.0 plan, piece C: the editor
// off Windows). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The window is the game's (avpx/platform/linux/platform_window_x11.cpp, X11 and GLX, reused as it is): it opens one window with an OpenGL
// context and hands over what happened to it as plain events (platform_x11.h). This file makes those events into the editor's messages,
// with the editor's numbers (editor_keys.h), and gives them to the editor's procedure as Windows would have:
// - THE KEYS. X11 says which key by its place on the keyboard (its key code: the Linux key number plus 8, the same on every PC with a
//   Linux keyboard driver). The table below gives each the editor's key, as a US keyboard has it. The letters typed come as X11 makes them
//   from the keyboard's layout, after their key, as Windows' kMsgChar comes after its kMsgKeyDown. A key pressed while Alt is held, Alt
//   itself and F10 are kMsgSysKeyDown, as on Windows. A key that is down already (X11's repeat while it is held) has lParam's bit 30 set.
// - THE MOUSE. The view's window is a box inside the one X11 window (EditorWindow_PlaceView): the mouse's messages go to the view while the
//   pointer is over that box, with the place inside the box, and to the editor's window elsewhere, as Windows sends them to the child
//   window under the pointer. X11's buttons 4 and 5 are the wheel: 120 a notch, as on Windows.
// - THE TWO WINDOWS are two handles of the editor's own (kEditorHandle, kViewHandle): no X11 type ever reaches the editor.
//
// WHAT COMES FROM OUTSIDE IS NOT TRUSTED (Tao 3): platform_window_x11.cpp checked every number of an event before it was made (a key code
// is 8 to 255, a button 1 to 9, a place within 16 bits); this file checks again before it indexes its own tables.
//
// - FILES DROPPED ON THE WINDOW (2026-12-20): the window layer takes X11's drag and drop (XDND) and reads the list; each name is looked at here (a
//   plain file only: no link on the way, no folder, no device or pipe), and the list is handed to the editor's window as kMsgDropFiles, the message
//   Windows' Explorer makes, so the same code takes it (video_mode_screen.h).
//
// NOT DONE YET (the proof of concept's, 2026-12-19): a window placed by x and y. (The busy pointer, the double-click time and the drag distance of the person's own desktop
// are done: 2026-12-20.)

#include "editor_window.h"

#include "double_click_time.h"
#include "drop_plain_file.h"
#include "editor_keys.h"
#include "editor_screen_x11.h"
#include "platform_drop_uri.h"
#include "platform_gl.h"
#include "platform_x11.h"

#include <shellapi.h>   // OI_DropMake (the stand-in's list of dropped files)

#include <deque>
#include <stdio.h>
#include <string.h>
#include <string>
#include <sys/stat.h>
#include <time.h>

namespace
{
	HWND const kEditorHandle = (HWND)(uintptr_t)0xED01;
	HWND const kViewHandle = (HWND)(uintptr_t)0xED02;

	// X11's key codes (the Linux key number plus 8) to the editor's keys, as a US keyboard has them; 0 for a key the editor has no name for
	constexpr uint8_t kKeyOfCode[256] = {
		// 0-7: no key has these
		0, 0, 0, 0, 0, 0, 0, 0,
		// 8: nothing; 9: Esc; 10-19: 1 to 9, 0; 20: -; 21: =; 22: Backspace; 23: Tab
		0, kKeyEscape, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', kKeyMinus, kKeyPlus, kKeyBackspace, kKeyTab,
		// 24-35: Q W E R T Y U I O P [ ]; 36: Enter; 37: left Ctrl; 38-46: A S D F G H J K L; 47: ;
		'Q', 'W', 'E', 'R', 'T', 'Y', 'U', 'I', 'O', 'P', kKeyOpenBracket, kKeyCloseBracket, kKeyEnter, kKeyLeftCtrl,
		'A', 'S', 'D', 'F', 'G', 'H', 'J', 'K', 'L', kKeySemicolon,
		// 48: '; 49: `; 50: left Shift; 51: \; 52-58: Z X C V B N M; 59: ,; 60: .; 61: /; 62: right Shift; 63: the pad's *
		kKeyQuote, kKeyBackquote, kKeyLeftShift, kKeyBackslash, 'Z', 'X', 'C', 'V', 'B', 'N', 'M', kKeyComma, kKeyPeriod, kKeySlash,
		kKeyRightShift, kKeyPadStar,
		// 64: left Alt; 65: Space; 66: Caps Lock; 67-76: F1 to F10; 77: Num Lock; 78: Scroll Lock
		kKeyLeftAlt, kKeySpace, kKeyCapsLock, kKeyF1, kKeyF2, kKeyF3, kKeyF4, kKeyF5, kKeyF6, kKeyF7, kKeyF8, kKeyF9, kKeyF10, kKeyNumLock,
		kKeyScrollLock,
		// 79-91: the pad's 7 8 9 - 4 5 6 + 1 2 3 0 .
		kKeyPad7, kKeyPad8, kKeyPad9, kKeyPadMinus, kKeyPad4, kKeyPad5, kKeyPad6, kKeyPadPlus, kKeyPad1, kKeyPad2, kKeyPad3, kKeyPad0,
		kKeyPadPoint,
		// 92-94: nothing the editor reads; 95: F11; 96: F12; 97-103: nothing
		0, 0, 0, kKeyF11, kKeyF12, 0, 0, 0, 0, 0, 0, 0,
		// 104: the pad's Enter; 105: right Ctrl; 106: the pad's /; 107: Print Screen; 108: right Alt (AltGr); 109: nothing
		kKeyEnter, kKeyRightCtrl, kKeyPadSlash, kKeyPrintScreen, kKeyRightAlt, 0,
		// 110: Home; 111: Up; 112: Page Up; 113: Left; 114: Right; 115: End; 116: Down; 117: Page Down; 118: Insert; 119: Delete
		kKeyHome, kKeyUp, kKeyPageUp, kKeyLeft, kKeyRight, kKeyEnd, kKeyDown, kKeyPageDown, kKeyInsert, kKeyDelete,
		// 120-126: nothing; 127: Pause
		0, 0, 0, 0, 0, 0, 0, kKeyPause
		// 128-255: nothing (the rest of the table is 0)
	};

	// The table's rows are where they should be: one key checked in each
	static_assert(kKeyOfCode[9] == kKeyEscape && kKeyOfCode[23] == kKeyTab && kKeyOfCode[36] == kKeyEnter && kKeyOfCode[47] == kKeySemicolon &&
		kKeyOfCode[63] == kKeyPadStar && kKeyOfCode[78] == kKeyScrollLock && kKeyOfCode[91] == kKeyPadPoint && kKeyOfCode[96] == kKeyF12 &&
		kKeyOfCode[109] == 0 && kKeyOfCode[119] == kKeyDelete && kKeyOfCode[127] == kKeyPause && kKeyOfCode[128] == 0,
		"X11's key codes are in their rows (the Linux key numbers plus 8)");

	struct Message
	{
		HWND window;
		UINT message;
		WPARAM wParam;
		LPARAM lParam;
	};

	struct State
	{
		EditorWindowHandler handler = nullptr;
		bool open = false;
		bool shown = false;                           // opened on the screen (a hidden run's window never is)
		int width = 0, height = 0;                    // the window's inside
		int viewX = 0, viewY = 0, viewWidth = 1, viewHeight = 1;   // the view's box in it
		bool pointerKnown = false;
		int pointerX = 0, pointerY = 0;               // in the window's pixels
		bool held[256] = {};                          // by the editor's key number
		bool leftHeld = false, rightHeld = false, middleHeld = false;
		bool hasKeyboard = false;
		bool keyboardIsTheScripts = false;            // EditorWindow_KeyboardIsTheScripts: the keyboard's keys and letters are left out, counted
		int leftOut = 0;
		unsigned int leftOutLast = 0;
		uint32_t messageTime = 0;
		std::deque<Message> posted;                   // EditorWindow_Post's, handed over at the next pump
	};

	State state;

	uint32_t NowMilliseconds()
	{
		timespec now;

		clock_gettime(CLOCK_MONOTONIC, &now);
		return (uint32_t)((uint64_t)now.tv_sec * 1000u + (uint64_t)now.tv_nsec / 1000000u);
	}

	LRESULT Hand(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
	{
		state.messageTime = NowMilliseconds();
		return state.handler ? state.handler(window, message, wParam, lParam) : 0;
	}

	bool AltHeld()
	{
		return state.held[kKeyLeftAlt] || state.held[kKeyRightAlt];
	}

	// What a mouse message's wParam says is held
	WPARAM HeldWord()
	{
		WPARAM held = 0;

		held |= state.leftHeld ? kHeldLeft : 0;
		held |= state.rightHeld ? kHeldRight : 0;
		held |= state.middleHeld ? kHeldMiddle : 0;
		held |= (state.held[kKeyLeftShift] || state.held[kKeyRightShift]) ? kHeldShift : 0;
		held |= (state.held[kKeyLeftCtrl] || state.held[kKeyRightCtrl]) ? kHeldCtrl : 0;
		return held;
	}

	bool OverTheView(int x, int y)
	{
		return x >= state.viewX && y >= state.viewY && x < state.viewX + state.viewWidth && y < state.viewY + state.viewHeight;
	}

	// A mouse message to the window under the pointer, with the place inside that window
	void Mouse(UINT message, WPARAM extra)
	{
		int const x = state.pointerX;
		int const y = state.pointerY;

		if (OverTheView(x, y))
		{
			Hand(kViewHandle, message, HeldWord() | extra, MsgPlace(x - state.viewX, y - state.viewY));
		}
		else
		{
			Hand(kEditorHandle, message, HeldWord() | extra, MsgPlace(x, y));
		}
	}

	// The generic key (Shift, Ctrl, Alt) a side's key is, or the key itself: Windows' kMsgKeyDown names the generic one
	uint8_t GenericKey(uint8_t key)
	{
		if (key == kKeyLeftShift || key == kKeyRightShift)
		{
			return kKeyShift;
		}

		if (key == kKeyLeftCtrl || key == kKeyRightCtrl)
		{
			return kKeyCtrl;
		}

		if (key == kKeyLeftAlt || key == kKeyRightAlt)
		{
			return kKeyAlt;
		}

		return key;
	}

	void SetHeld(uint8_t key, bool down)
	{
		state.held[key] = down;

		uint8_t const generic = GenericKey(key);

		if (generic != key)
		{
			// either side held holds the generic key
			bool const either = generic == kKeyShift ? (state.held[kKeyLeftShift] || state.held[kKeyRightShift])
				: generic == kKeyCtrl ? (state.held[kKeyLeftCtrl] || state.held[kKeyRightCtrl])
				: (state.held[kKeyLeftAlt] || state.held[kKeyRightAlt]);

			state.held[generic] = either;
		}
	}

	void Key(unsigned int code, bool down)
	{
		if (code > 255 || kKeyOfCode[code] == 0)
		{
			return;
		}

		uint8_t const key = kKeyOfCode[code];
		uint8_t const generic = GenericKey(key);
		bool const wasDown = state.held[key];
		bool const altBefore = AltHeld();

		SetHeld(key, down);

		// Windows' system keys: Alt itself, a key with Alt held, and F10
		bool const system = generic == kKeyAlt || altBefore || key == kKeyF10;

		if (down)
		{
			Hand(kEditorHandle, system ? kMsgSysKeyDown : kMsgKeyDown, generic, (LPARAM)(1 | (wasDown ? (1u << 30) : 0)));
		}
		else
		{
			Hand(kEditorHandle, system ? kMsgSysKeyUp : kMsgKeyUp, generic, (LPARAM)(1u | (1u << 30) | (1u << 31)));
		}
	}

	void LetGoOfEverything()
	{
		memset(state.held, 0, sizeof(state.held));
		state.leftHeld = state.rightHeld = state.middleHeld = false;
	}

	void Translate(X11Event const &event)
	{
		switch (event.kind)
		{
			case kX11Key:
				if (state.keyboardIsTheScripts)
				{
					state.leftOut++;
					state.leftOutLast = event.code;
					break;
				}

				Key(event.code, event.down);
				break;

			case kX11Character:
				if (state.keyboardIsTheScripts)
				{
					state.leftOut++;
					state.leftOutLast = event.code;
					break;
				}

				if (event.code >= 1 && event.code <= 127)
				{
					Hand(kEditorHandle, AltHeld() ? kMsgSysChar : kMsgChar, (WPARAM)event.code, 1);
				}
				break;

			case kX11Motion:
				state.pointerKnown = true;
				state.pointerX = event.x;
				state.pointerY = event.y;
				Mouse(kMsgMouseMove, 0);
				break;

			case kX11PointerLeft:
				state.pointerKnown = false;
				break;

			case kX11Button:
				switch (event.code)
				{
					case 1:
						state.leftHeld = event.down;
						Mouse(event.down ? kMsgLeftDown : kMsgLeftUp, 0);
						break;
					case 2:
						state.middleHeld = event.down;
						Mouse(event.down ? kMsgMiddleDown : kMsgMiddleUp, 0);
						break;
					case 3:
						state.rightHeld = event.down;
						Mouse(event.down ? kMsgRightDown : kMsgRightUp, 0);
						break;
					case 4:
					case 5:
						// the wheel: a notch is a press (and its release, which says nothing). Windows sends it to the window with the keyboard,
						// the editor's, with the place on the screen: the window's own place is used, the window being where the screen starts for it
						if (event.down)
						{
							int const turn = event.code == 4 ? 120 : -120;

							Hand(kEditorHandle, kMsgWheel, (WPARAM)(((uintptr_t)(uint16_t)(int16_t)turn << 16) | HeldWord()), MsgPlace(state.pointerX, state.pointerY));
						}
						break;
					default:
						break;
				}
				break;

			case kX11Focus:
				state.hasKeyboard = event.down;

				if (!event.down)
				{
					LetGoOfEverything();
					Hand(kEditorHandle, kMsgFocusLost, 0, 0);
				}

				Hand(kEditorHandle, kMsgActivateApp, event.down ? 1 : 0, 0);
				break;

			case kX11Resized:
				state.width = event.x;
				state.height = event.y;
				break;

			case kX11CloseAsked:
				Hand(kEditorHandle, kMsgClose, 0, 0);
				break;
		}
	}
}

void EditorWindow_NeverStretched()
{
	// X11 never stretches a window's pictures: nothing to tell it
}

// The whole screen; X11 doesn't say which part of it a desktop's panels take, so the work area is the whole screen too
void EditorWindow_MainScreen(RECT *whole, RECT *work)
{
	int width = 0, height = 0;

	*whole = RECT{ 0, 0, 0, 0 };

	if (PlatformGL_DesktopSize(&width, &height) || EditorScreenX11_Size(&width, &height))
	{
		*whole = RECT{ 0, 0, width, height };
	}

	*work = *whole;
}

void EditorWindow_FramedOutside(RECT *)
{
	// the window manager puts its frame round the window: the size asked for is the inside
}

bool EditorWindow_Open(EditorWindowHandler handler, EditorWindowStart const &start, HWND *editorWindow, HWND *viewWindow, char const **why)
{
	*editorWindow = NULL;
	*viewWindow = NULL;

	int width = start.width;
	int height = start.height;

	if (start.popup)
	{
		EditorScreenX11_Size(&width, &height);
	}

	width = width < kX11LeastWindowSide ? kX11LeastWindowSide : (width > kX11MostWindowSide ? kX11MostWindowSide : width);
	height = height < kX11LeastWindowSide ? kX11LeastWindowSide : (height > kX11MostWindowSide ? kX11MostWindowSide : height);

	if (!X11Window_Open(width, height, !start.hidden, "AVP_OpenInteng"))
	{
		*why = X11Window_Why();
		return false;
	}

	X11Window_AcceptDrops(true);   // files dragged from a file manager and let go over the window (HandTheDrop)
	fprintf(stderr, "[window] X11 window %lu opened (the editor's), %s\n", X11Window_Id(), start.hidden ? "not shown (hidden)" : "shown");   // as the game's says it: a test that drops a file names the window by it

	state = State();
	state.handler = handler;
	state.open = true;
	state.shown = !start.hidden;
	state.width = width;
	state.height = height;
	*editorWindow = kEditorHandle;
	*viewWindow = kViewHandle;
	return true;
}

void EditorWindow_Show(HWND)
{
	// X11Window_Open showed it already, unless the run is hidden
}

bool EditorWindow_IsShown(HWND)
{
	return state.open && state.shown;
}

void EditorWindow_Close(HWND)
{
	X11Window_Close();
	state.open = false;
}

// A drop the window layer has taken (X11's drag and drop: the list's letters were checked there), made into Windows' drop: each name is looked at (NotPlainWhy), a name that is not a plain file is
// an empty place with its words (the first one's words are the list's), and the editor's window gets kMsgDropFiles with the list's handle, which its handler frees (DragFinish)
static void HandTheDrop()
{
	static char names[kDropMostListBytes + kDropMostLines + 8];
	char layerWhy[200];
	size_t bytes = 0;

	if (!X11Window_TakeDrop(names, sizeof(names), &bytes, layerWhy, sizeof(layerWhy)))
	{
		return;
	}

	if (bytes > sizeof(names) - 1)
	{
		bytes = sizeof(names) - 1;   // the editor's own bound at its boundary: the layer's count is not trusted
	}

	std::string why = layerWhy;
	std::string lines;
	size_t at = 0;

	while (at < bytes)
	{
		size_t end = at;

		while (end < bytes && names[end] != '\n')
		{
			end++;
		}

		std::string name(names + at, end - at);
		std::string const plainWhy = name.empty() ? std::string() : (DropWellFormedUtf8(name) ? DropNotPlainWhy(name) : std::string("a dropped name that is not written in UTF-8"));

		if (!plainWhy.empty())
		{
			name.clear();

			if (why.empty())
			{
				why = plainWhy;
			}
		}

		lines += name;
		lines += '\n';
		at = end + 1;
	}

	if (lines.empty() && why.empty())
	{
		return;
	}

	HDROP const drop = OI_DropMake(lines.data(), lines.size(), why.c_str());

	if (drop != nullptr)
	{
		Hand(kEditorHandle, kMsgDropFiles, (WPARAM)drop, 0);

		// THE HANDLER FREES THE LIST (DragFinish), as on Windows. Where no handler took it (the no-file screen's procedure has no case for a drop, a window that is closing hands it to the default one), the
		// list is still alive here and is freed now: no drop leaks a list
		if (OI_DropIsLive(drop))
		{
			DragFinish(drop);
		}
	}
}

// HOW MANY PUMPS ARE RUNNING, one inside another: a handler can run a frame of its own that pumps (the file picker's), and a drop must not be handed into the middle of a handler. A drop that comes
// while a pump is nested stays in the window layer's one place (a second drop is refused there, told "not taken" to its source) and is handed by the outermost pump, once the nested frame has closed:
// HELD, not refused, because a drop is answered when nothing is running inside the editor, and a window that is open and a menu or a prompt (which the editor's own drop code looks for: video_mode_screen.cpp
// DropTakenNow) refuse it in words. Dropping while the picker's frame is up and having the file taken when it closes is what the person dropped it for.
static int pumpDepth = 0;

void EditorWindow_Pump()
{
	struct Depth
	{
		Depth() { pumpDepth++; }
		~Depth() { pumpDepth--; }
	} const depth;

	while (!state.posted.empty())
	{
		Message const message = state.posted.front();

		state.posted.pop_front();
		Hand(message.window, message.message, message.wParam, message.lParam);
	}

	X11Event event;

	while (state.open && X11Window_NextEvent(&event))
	{
		Translate(event);
	}

	if (state.open && pumpDepth == 1)
	{
		HandTheDrop();
	}
}

void EditorWindow_Wait(unsigned int milliseconds)
{
	// X11's window never waits for its events (X11Window_NextEvent): a short sleep, so a frame that has nothing to draw doesn't spin
	unsigned int const most = milliseconds < 5 ? milliseconds : 5;
	timespec const pause = { 0, (long)most * 1000000L };

	nanosleep(&pause, nullptr);
}

LRESULT EditorWindow_Default(HWND, UINT, WPARAM, LPARAM)
{
	return 0;
}

void EditorWindow_Post(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	state.posted.push_back(Message{ window, message, wParam, lParam });
}

void EditorWindow_KeyboardIsTheScripts(bool on)
{
	state.keyboardIsTheScripts = on;
}

int EditorWindow_KeyboardLeftOut(unsigned int *lastCode)
{
	int const count = state.leftOut;

	*lastCode = state.leftOutLast;
	state.leftOut = 0;
	state.leftOutLast = 0;
	return count;
}

LRESULT EditorWindow_Send(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
{
	return Hand(window, message, wParam, lParam);
}

bool EditorWindow_Inside(HWND window, RECT *inside)
{
	if (state.open && window == kEditorHandle)
	{
		*inside = RECT{ 0, 0, state.width, state.height };
		return true;
	}

	if (state.open && window == kViewHandle)
	{
		*inside = RECT{ 0, 0, state.viewWidth, state.viewHeight };
		return true;
	}

	*inside = RECT{ 0, 0, 0, 0 };
	return false;
}

bool EditorWindow_PointerOver(HWND window, POINT *at)
{
	if (!state.open || !state.pointerKnown)
	{
		return false;
	}

	if (window == kViewHandle)
	{
		*at = POINT{ state.pointerX - state.viewX, state.pointerY - state.viewY };
		return OverTheView(state.pointerX, state.pointerY);
	}

	*at = POINT{ state.pointerX, state.pointerY };
	return state.pointerX >= 0 && state.pointerY >= 0 && state.pointerX < state.width && state.pointerY < state.height;
}

bool EditorWindow_KeyHeld(int key)
{
	return key >= 0 && key <= 255 && state.held[key];
}

void EditorWindow_PlaceView(HWND, int x, int y, int width, int height)
{
	state.viewX = x;
	state.viewY = y;
	state.viewWidth = width > 0 ? width : 1;
	state.viewHeight = height > 0 ? height : 1;
}

void EditorWindow_MapPoint(HWND from, HWND to, POINT *point)
{
	if (from == kViewHandle && to == kEditorHandle)
	{
		point->x += state.viewX;
		point->y += state.viewY;
	}
	else if (from == kEditorHandle && to == kViewHandle)
	{
		point->x -= state.viewX;
		point->y -= state.viewY;
	}
}

bool EditorWindow_HasKeyboard(HWND)
{
	return state.open && state.hasKeyboard;
}

uint32_t EditorWindow_MessageTime()
{
	return state.messageTime;
}

void EditorWindow_DoubleClickRule(uint32_t *milliseconds, int *boxWidth, int *boxHeight)
{
	// The time is the person's desktop's where it gives one (XSETTINGS: Net/DoubleClickTime, else the X resource "multiClickTime"), held to the range Windows' own setting has (double_click_time.h: it comes from
	// outside); the box is Windows' default
	X11DesktopSettings desk;

	X11Window_DesktopSettings(&desk);
	*milliseconds = host::DoubleClickTime_Held(desk.doubleClickMilliseconds > 0 ? desk.doubleClickMilliseconds : X11Window_MultiClickMilliseconds());
	*boxWidth = 4;
	*boxHeight = 4;
}

void EditorWindow_DragRule(int *boxWidth, int *boxHeight)
{
	// The desktop's distance (XSETTINGS: Net/DndDragThreshold) as a box round the press, held (double_click_time.h); Windows' default where the desktop gives none
	X11DesktopSettings desk;

	X11Window_DesktopSettings(&desk);
	*boxWidth = host::DragBox_Held(desk.dragThreshold);
	*boxHeight = *boxWidth;
}

void EditorWindow_BusyPointer()
{
	X11Window_SetBusyPointer(true);
}

void EditorWindow_NormalPointer()
{
	X11Window_SetBusyPointer(false);   // does something only when the pointer was busy
}
