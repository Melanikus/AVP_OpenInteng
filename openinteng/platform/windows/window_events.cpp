// See window_events.h. Written 2026-11-14 by Melanikus (Dietrich) for AVP_OpenInteng (F3). AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "window_events.h"
#include "editor_keys.h"   // the editor's own key and message names

// The key a kMsgKeyDown's virtual key is, for the keys that aren't letters, or Key::None
static ui::Key KeyFor(WPARAM virtualKey)
{
	switch (virtualKey)
	{
		case kKeyLeft: return ui::Key::Left;
		case kKeyRight: return ui::Key::Right;
		case kKeyUp: return ui::Key::Up;
		case kKeyDown: return ui::Key::Down;
		case kKeyHome: return ui::Key::Home;
		case kKeyEnd: return ui::Key::End;
		case kKeyPageUp: return ui::Key::PageUp;
		case kKeyPageDown: return ui::Key::PageDown;
		case kKeyBackspace: return ui::Key::Backspace;
		case kKeyDelete: return ui::Key::Delete;
		case kKeyEnter: return ui::Key::Enter;
		case kKeyEscape: return ui::Key::Escape;
		case kKeyTab: return ui::Key::Tab;
		default: return ui::Key::None;
	}
}

bool WindowEvents_FromMessage(UINT message, WPARAM wParam, bool shiftHeld, bool ctrlHeldAsReported, bool altHeld, ui::Event *event)
{
	// AltGr comes as Ctrl and Alt together, and it's typing, so Ctrl with Alt is no Ctrl
	bool const ctrlHeld = ctrlHeldAsReported && !altHeld;

	if (message == kMsgKeyDown)
	{
		// Ctrl and a letter key: that letter, with Ctrl, in small letters (Windows' virtual keys for letters are the capitals)
		if (ctrlHeld && wParam >= 'A' && wParam <= 'Z')
		{
			*event = ui::LetterEvent((unsigned char)(wParam - 'A' + 'a'), true);
			event->shift = shiftHeld;
			return true;
		}

		ui::Key const key = KeyFor(wParam);

		if (key == ui::Key::None)
		{
			return false;
		}

		*event = ui::KeyEvent(key, shiftHeld, ctrlHeld);
		return true;
	}

	// F10 is no menu key: in inteng it is camera slot 9 (F-keys restore, Shift+F-keys save), and Windows sends it as a system key, which the editor's window handles as the F key it is (Bishop 11-16)

	if (message == kMsgChar)
	{
		// Only a byte is a letter: an ANSI window's kMsgChar is one, and anything larger isn't one of its letters. Control codes (below
		// 32, and 127) come with a kMsgKeyDown already, or are Ctrl's codes for its letters, so they're left out.
		if (wParam > 255 || wParam < 32 || wParam == 127 || ctrlHeld)
		{
			return false;
		}

		*event = ui::LetterEvent((unsigned char)wParam, false);
		event->shift = shiftHeld;
		return true;
	}

	return false;
}

bool WindowEvents_AltTapEnds(AltTap *tap, UINT message, WPARAM wParam)
{
	bool const isAlt = wParam == kKeyAlt;

	switch (message)
	{
		case kMsgSysKeyDown:
			// Alt's own press starts a tap (its repeats while held change nothing); any other key while Alt is down spoils it
			if (isAlt && !tap->down)
			{
				tap->down = true;
				tap->alone = true;
			}
			else if (!isAlt)
			{
				tap->alone = false;
			}
			return false;

		case kMsgKeyDown:
		case kMsgLeftDown:
		case kMsgRightDown:
		case kMsgMiddleDown:
			tap->alone = false;
			return false;

		case kMsgSysKeyUp:
		case kMsgKeyUp:
		{
			if (!isAlt)
			{
				return false;
			}

			// Only a system key's letting go is a tap: AltGr's Alt comes back as a kMsgKeyUp. (A tap is only ever alone while Alt is down:
			// both start together, and both end together.)
			bool const ends = message == kMsgSysKeyUp && tap->alone;

			tap->down = false;
			tap->alone = false;
			return ends;
		}

		case kMsgFocusLost:
			tap->down = false;
			tap->alone = false;
			return false;

		default:
			return false;
	}
}

bool WindowEvents_SwallowSysCommand(WPARAM wParam, LPARAM lParam)
{
	// The low four bits of a system command are Windows' own, so they're left out before it's compared (Microsoft's documentation)
	return (wParam & 0xFFF0) == kSysCommandMenuKey && lParam == 0;
}
