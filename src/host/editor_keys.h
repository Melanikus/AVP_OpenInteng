// editor_keys.h: the editor's own names for the keys it reads and for the things its window is told (a key pressed, the mouse moved, the
// window closed). Written 2026-12-19 for AVP_OpenInteng (the beta.0 plan, piece C: the editor off Windows). AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// WHY THESE NUMBERS. inteng was a Windows program: its key array is indexed by Windows' key numbers (the flag of a key is 0xd87a40 plus its
// number, screen_keys.h), and the editor copies inteng's keys and tables. So the editor keeps those numbers as its OWN numbers, on every
// system. Each window side hands the editor these numbers: the Windows side passes Windows' numbers on unchanged (editor_window_win32.cpp
// checks, at compile time, that every name here is Windows' number), and the X11 side translates X11's keys and events into them
// (editor_window_x11.cpp). Letters are their capital ('A' to 'Z') and digits their character ('0' to '9'), as on Windows.
//
// The things a window is told carry two numbers, as Windows' messages do: wParam and lParam. What they hold for each is written beside it,
// and the X11 side makes them the same way.

#pragma once

#include <stdint.h>

// ---- Keys
uint8_t const kKeyBackspace = 0x08;
uint8_t const kKeyTab = 0x09;
uint8_t const kKeyEnter = 0x0D;
uint8_t const kKeyShift = 0x10;        // either Shift
uint8_t const kKeyCtrl = 0x11;         // either Ctrl
uint8_t const kKeyAlt = 0x12;          // either Alt
uint8_t const kKeyPause = 0x13;
uint8_t const kKeyCapsLock = 0x14;
uint8_t const kKeyEscape = 0x1B;
uint8_t const kKeySpace = 0x20;
uint8_t const kKeyPageUp = 0x21;
uint8_t const kKeyPageDown = 0x22;
uint8_t const kKeyEnd = 0x23;
uint8_t const kKeyHome = 0x24;
uint8_t const kKeyLeft = 0x25;
uint8_t const kKeyUp = 0x26;
uint8_t const kKeyRight = 0x27;
uint8_t const kKeyDown = 0x28;
uint8_t const kKeyPrintScreen = 0x2C;
uint8_t const kKeyInsert = 0x2D;
uint8_t const kKeyDelete = 0x2E;
uint8_t const kKeyPad0 = 0x60;         // the number pad's digits, 0x60 to 0x69
uint8_t const kKeyPad1 = 0x61;
uint8_t const kKeyPad2 = 0x62;
uint8_t const kKeyPad3 = 0x63;
uint8_t const kKeyPad4 = 0x64;
uint8_t const kKeyPad5 = 0x65;
uint8_t const kKeyPad6 = 0x66;
uint8_t const kKeyPad7 = 0x67;
uint8_t const kKeyPad8 = 0x68;
uint8_t const kKeyPad9 = 0x69;
uint8_t const kKeyPadStar = 0x6A;
uint8_t const kKeyPadPlus = 0x6B;
uint8_t const kKeyPadMinus = 0x6D;
uint8_t const kKeyPadPoint = 0x6E;
uint8_t const kKeyPadSlash = 0x6F;
uint8_t const kKeyF1 = 0x70;           // F1 to F12 are 0x70 to 0x7B, in order
uint8_t const kKeyF2 = 0x71;
uint8_t const kKeyF3 = 0x72;
uint8_t const kKeyF4 = 0x73;
uint8_t const kKeyF5 = 0x74;
uint8_t const kKeyF6 = 0x75;
uint8_t const kKeyF7 = 0x76;
uint8_t const kKeyF8 = 0x77;
uint8_t const kKeyF9 = 0x78;
uint8_t const kKeyF10 = 0x79;
uint8_t const kKeyF11 = 0x7A;
uint8_t const kKeyF12 = 0x7B;
uint8_t const kKeyNumLock = 0x90;
uint8_t const kKeyScrollLock = 0x91;
uint8_t const kKeyLeftShift = 0xA0;
uint8_t const kKeyRightShift = 0xA1;
uint8_t const kKeyLeftCtrl = 0xA2;
uint8_t const kKeyRightCtrl = 0xA3;
uint8_t const kKeyLeftAlt = 0xA4;
uint8_t const kKeyRightAlt = 0xA5;
uint8_t const kKeySemicolon = 0xBA;    // ; and : on a US keyboard
uint8_t const kKeyPlus = 0xBB;         // = and +
uint8_t const kKeyComma = 0xBC;        // , and <
uint8_t const kKeyMinus = 0xBD;        // - and _
uint8_t const kKeyPeriod = 0xBE;       // . and >
uint8_t const kKeySlash = 0xBF;        // / and ?
uint8_t const kKeyBackquote = 0xC0;    // ` and ~
uint8_t const kKeyOpenBracket = 0xDB;  // [ and {
uint8_t const kKeyBackslash = 0xDC;    // \ and |
uint8_t const kKeyCloseBracket = 0xDD; // ] and }
uint8_t const kKeyQuote = 0xDE;        // ' and "

// ---- What the window is told
unsigned int const kMsgDestroy = 0x0002;       // the window is gone
unsigned int const kMsgFocusLost = 0x0008;     // the window lost the keyboard
unsigned int const kMsgClose = 0x0010;         // the window's close was asked for (its X, or Alt+F4)
unsigned int const kMsgActivateApp = 0x001C;   // wParam: 1 the editor has the keyboard now, 0 another program has
unsigned int const kMsgSetCursor = 0x0020;     // the pointer's picture may be set (Windows only)
unsigned int const kMsgGetMinMaxInfo = 0x0024; // the window's least size is asked for (Windows only)
unsigned int const kMsgCopyData = 0x004A;      // a block of bytes from another program: the scenario harness (Windows only)
unsigned int const kMsgKeyDown = 0x0100;       // wParam: the key (above); lParam: bit 30 set when the key was down already (a repeat)
unsigned int const kMsgKeyUp = 0x0101;         // wParam: the key; lParam: bits 30 and 31 set
unsigned int const kMsgChar = 0x0102;          // wParam: the letter typed, a byte
unsigned int const kMsgSysKeyDown = 0x0104;    // a key pressed with Alt held, or Alt itself, or F10; as kMsgKeyDown
unsigned int const kMsgSysKeyUp = 0x0105;      // as kMsgKeyUp
unsigned int const kMsgSysChar = 0x0106;       // a letter typed with Alt held
unsigned int const kMsgSysCommand = 0x0112;    // a menu command of the system's (Windows only)
unsigned int const kMsgMouseMove = 0x0200;     // the mouse messages: wParam: the buttons and keys held (MK_...); lParam: x in its low 16 bits, y in
unsigned int const kMsgLeftDown = 0x0201;      // its high 16 bits, each a signed number of pixels from the window's inside top-left corner
unsigned int const kMsgLeftUp = 0x0202;
unsigned int const kMsgRightDown = 0x0204;
unsigned int const kMsgRightUp = 0x0205;
unsigned int const kMsgMiddleDown = 0x0207;
unsigned int const kMsgMiddleUp = 0x0208;
unsigned int const kMsgWheel = 0x020A;         // wParam: the turn in its high 16 bits (120 a notch, away from the person is more), the buttons in its low;
                                               // lParam: the pointer, from the SCREEN's top-left corner
unsigned int const kMsgDropFiles = 0x0233;     // files dropped on the window (Windows only)
unsigned int const kMsgDpiChanged = 0x02E0;    // the window moved to a screen with another scale (Windows only)
unsigned int const kMsgOwn = 0x8000;           // the editor's own messages start here (kMsgOwn + 1 ...)

// kMsgSysCommand's wParam for the menu's key (Alt alone, or F10), its low four bits left out (Windows' own)
unsigned int const kSysCommandMenuKey = 0xF100;

// What a mouse message's wParam says is held (its low 16 bits)
unsigned int const kHeldLeft = 0x0001;
unsigned int const kHeldRight = 0x0002;
unsigned int const kHeldShift = 0x0004;
unsigned int const kHeldCtrl = 0x0008;
unsigned int const kHeldMiddle = 0x0010;

// A mouse message's place (lParam): x and y, each a signed 16-bit number, so a place left of or above the window (while a drag holds the
// mouse) is below 0
inline int MsgX(intptr_t lParam)
{
	return (int)(int16_t)(uint16_t)((uintptr_t)lParam & 0xFFFF);
}

inline int MsgY(intptr_t lParam)
{
	return (int)(int16_t)(uint16_t)(((uintptr_t)lParam >> 16) & 0xFFFF);
}

// A wheel message's turn (wParam's high 16 bits, signed): 120 a notch
inline int MsgWheelTurn(uintptr_t wParam)
{
	return (int)(int16_t)(uint16_t)((wParam >> 16) & 0xFFFF);
}

// A mouse message's place, made from x and y as MsgX and MsgY read it
inline intptr_t MsgPlace(int x, int y)
{
	return (intptr_t)(((uintptr_t)(uint16_t)(int16_t)y << 16) | (uintptr_t)(uint16_t)(int16_t)x);
}
