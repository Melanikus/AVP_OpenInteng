// rename-window-names.js: gives the editor's code its own key and message names (openinteng/platform/shared/editor_keys.h) in place of Windows' VK_, WM_ and
// MK_ names and its GET_X_LPARAM, GET_Y_LPARAM and GET_WHEEL_DELTA_WPARAM. Written 2026-12-19 for AVP_OpenInteng (the beta.0 plan, piece C: the editor off Windows). AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// It is run again after a merge brings new VK_ or WM_ lines: it changes only what still has a Windows name, so a second run changes nothing.
// A file whose code (not only its comments) got a new name gets #include "editor_keys.h" after its last #include line, once.
// A Windows name with no editor name in the table below stops the run before anything is written: add it to editor_keys.h and here.
// The window's Windows side (editor_window_win32.cpp) and the files that speak to Windows itself are left with Windows' names.
//
//     node tools/rename-window-names.js            (from the repository's top folder; -n: say what would change, write nothing)

'use strict';

const fs = require('fs');
const path = require('path');

const names = {
	VK_BACK: 'kKeyBackspace', VK_TAB: 'kKeyTab', VK_RETURN: 'kKeyEnter', VK_SHIFT: 'kKeyShift', VK_CONTROL: 'kKeyCtrl', VK_MENU: 'kKeyAlt',
	VK_PAUSE: 'kKeyPause', VK_CAPITAL: 'kKeyCapsLock', VK_ESCAPE: 'kKeyEscape', VK_SPACE: 'kKeySpace', VK_PRIOR: 'kKeyPageUp',
	VK_NEXT: 'kKeyPageDown', VK_END: 'kKeyEnd', VK_HOME: 'kKeyHome', VK_LEFT: 'kKeyLeft', VK_UP: 'kKeyUp', VK_RIGHT: 'kKeyRight',
	VK_DOWN: 'kKeyDown', VK_SNAPSHOT: 'kKeyPrintScreen', VK_INSERT: 'kKeyInsert', VK_DELETE: 'kKeyDelete',
	VK_NUMPAD0: 'kKeyPad0', VK_NUMPAD1: 'kKeyPad1', VK_NUMPAD2: 'kKeyPad2', VK_NUMPAD3: 'kKeyPad3', VK_NUMPAD4: 'kKeyPad4',
	VK_NUMPAD5: 'kKeyPad5', VK_NUMPAD6: 'kKeyPad6', VK_NUMPAD7: 'kKeyPad7', VK_NUMPAD8: 'kKeyPad8', VK_NUMPAD9: 'kKeyPad9',
	VK_MULTIPLY: 'kKeyPadStar', VK_ADD: 'kKeyPadPlus', VK_SUBTRACT: 'kKeyPadMinus', VK_DECIMAL: 'kKeyPadPoint', VK_DIVIDE: 'kKeyPadSlash',
	VK_F1: 'kKeyF1', VK_F2: 'kKeyF2', VK_F3: 'kKeyF3', VK_F4: 'kKeyF4', VK_F5: 'kKeyF5', VK_F6: 'kKeyF6', VK_F7: 'kKeyF7', VK_F8: 'kKeyF8',
	VK_F9: 'kKeyF9', VK_F10: 'kKeyF10', VK_F11: 'kKeyF11', VK_F12: 'kKeyF12', VK_NUMLOCK: 'kKeyNumLock', VK_SCROLL: 'kKeyScrollLock',
	VK_LSHIFT: 'kKeyLeftShift', VK_RSHIFT: 'kKeyRightShift', VK_LCONTROL: 'kKeyLeftCtrl', VK_RCONTROL: 'kKeyRightCtrl',
	VK_LMENU: 'kKeyLeftAlt', VK_RMENU: 'kKeyRightAlt', VK_OEM_1: 'kKeySemicolon', VK_OEM_PLUS: 'kKeyPlus', VK_OEM_COMMA: 'kKeyComma',
	VK_OEM_MINUS: 'kKeyMinus', VK_OEM_PERIOD: 'kKeyPeriod', VK_OEM_2: 'kKeySlash', VK_OEM_3: 'kKeyBackquote', VK_OEM_4: 'kKeyOpenBracket',
	VK_OEM_5: 'kKeyBackslash', VK_OEM_6: 'kKeyCloseBracket', VK_OEM_7: 'kKeyQuote',
	WM_DESTROY: 'kMsgDestroy', WM_KILLFOCUS: 'kMsgFocusLost', WM_CLOSE: 'kMsgClose', WM_ACTIVATEAPP: 'kMsgActivateApp',
	WM_SETCURSOR: 'kMsgSetCursor', WM_GETMINMAXINFO: 'kMsgGetMinMaxInfo', WM_COPYDATA: 'kMsgCopyData', WM_KEYDOWN: 'kMsgKeyDown',
	WM_KEYUP: 'kMsgKeyUp', WM_CHAR: 'kMsgChar', WM_SYSKEYDOWN: 'kMsgSysKeyDown', WM_SYSKEYUP: 'kMsgSysKeyUp', WM_SYSCHAR: 'kMsgSysChar',
	WM_SYSCOMMAND: 'kMsgSysCommand', WM_MOUSEMOVE: 'kMsgMouseMove', WM_LBUTTONDOWN: 'kMsgLeftDown', WM_LBUTTONUP: 'kMsgLeftUp',
	WM_RBUTTONDOWN: 'kMsgRightDown', WM_RBUTTONUP: 'kMsgRightUp', WM_MBUTTONDOWN: 'kMsgMiddleDown', WM_MBUTTONUP: 'kMsgMiddleUp',
	WM_MOUSEWHEEL: 'kMsgWheel', WM_DROPFILES: 'kMsgDropFiles', WM_DPICHANGED: 'kMsgDpiChanged', WM_APP: 'kMsgOwn',
	MK_LBUTTON: 'kHeldLeft', MK_RBUTTON: 'kHeldRight', MK_SHIFT: 'kHeldShift', MK_CONTROL: 'kHeldCtrl', MK_MBUTTON: 'kHeldMiddle',
	GET_X_LPARAM: 'MsgX', GET_Y_LPARAM: 'MsgY', GET_WHEEL_DELTA_WPARAM: 'MsgWheelTurn'
};

// The files that speak to Windows itself keep Windows' names
const leftAlone = new Set(['openinteng/platform/shared/editor_keys.h', 'openinteng/platform/windows/editor_window_win32.cpp', 'openinteng/platform/linux/editor_window_x11.cpp']);

const dryRun = process.argv.includes('-n');

function filesUnder(folder, list)
{
	for (const entry of fs.readdirSync(folder, { withFileTypes: true }))
	{
		const where = path.join(folder, entry.name);

		if (entry.isDirectory())
		{
			filesUnder(where, list);
		}
		else if (/\.(cpp|h)$/.test(entry.name))
		{
			list.push(where.split(path.sep).join('/'));
		}
	}

	return list;
}

// A line's code, without what a // comment says (a // inside a string is rare enough here to be counted as code: then the include is added, which is harmless)
function codeOf(line)
{
	const at = line.indexOf('//');
	return at < 0 ? line : line.slice(0, at);
}

const files = filesUnder('openinteng', []).filter((file) => !leftAlone.has(file) && !file.startsWith('openinteng/platform/linux/include/') && !file.startsWith('openinteng/platform/linux/stand-ins/'));
const unknown = [];
const changes = [];

for (const file of files)
{
	const bytes = fs.readFileSync(file, 'latin1');
	const crlf = bytes.includes('\r\n');
	const lines = bytes.replace(/\r\n/g, '\n').split('\n');
	let codeChanged = false;
	let count = 0;

	for (let i = 0; i < lines.length; i++)
	{
		const before = lines[i];
		const after = before.replace(/\b((VK|WM|MK)_[A-Z0-9_]+|GET_[XY]_LPARAM|GET_WHEEL_DELTA_WPARAM)\b/g, (token) =>
		{
			if (!names[token])
			{
				unknown.push(`${file}:${i + 1}: ${token}`);
				return token;
			}

			return names[token];
		});

		if (after !== before)
		{
			count++;
			codeChanged = codeChanged || codeOf(after) !== codeOf(before);
			lines[i] = after;
		}
	}

	if (count === 0)
	{
		continue;
	}

	let included = false;

	if (codeChanged && !lines.some((line) => /^#include "editor_keys\.h"/.test(line)))
	{
		let last = -1;

		for (let i = 0; i < lines.length; i++)
		{
			if (/^#include\s/.test(lines[i]))
			{
				last = i;
			}
		}

		if (last < 0)
		{
			unknown.push(`${file}: has no #include line to put "editor_keys.h" after`);
		}
		else
		{
			lines.splice(last + 1, 0, '#include "editor_keys.h"   // the editor\'s own key and message names');
			included = true;
		}
	}

	changes.push({ file, crlf, text: lines.join('\n'), count, included });
}

if (unknown.length > 0)
{
	console.log('STOPPED, nothing written: Windows names with no editor name:\n' + unknown.join('\n'));
	process.exit(1);
}

for (const change of changes)
{
	console.log(`${change.file}: ${change.count} lines${change.included ? ', include added' : ''}`);

	if (!dryRun)
	{
		fs.writeFileSync(change.file, change.crlf ? change.text.replace(/\n/g, '\r\n') : change.text, 'latin1');
	}
}

console.log(`${changes.length} files${dryRun ? ' would change' : ' changed'}`);
