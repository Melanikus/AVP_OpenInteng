// key_script.h: -keys, a picture run's keys and clicks given on the command line, so the same moves are made on every system and the
// pictures taken along the way can be compared pixel by pixel. Written 2026-12-19 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// THE SCRIPT: steps separated by commas, no spaces, run one after the other from the first frame after the level is up.
//   wait:N                  N frames with nothing pressed
//   KEY  or  KEY*N          the key goes down, is held N frames (1 when not given), and is let go
//   shift+KEY*N (ctrl+, alt+, joined: ctrl+shift+s)   the modifiers held with the key; a modifier alone is a key too (ctrl*5)
//   click:X:Y  rclick:X:Y  dclick:X:Y                 a left, right or double click at the window's pixel X,Y, in one frame
//   drag:X1:Y1:X2:Y2*N      the left button down at 1, moved in a straight line over N frames, up at 2
//   type:TEXT               typed one letter a frame: letters, digits, . and -; _ types a space
//   shot                    the frame just drawn is saved as shot-01.png, shot-02.png, ... (takes no frame)
// KEY names: a-z, 0-9, up down left right pageup pagedown home end insert delete space enter escape tab backspace f1-f12, lbracket rbracket
// comma period slash semicolon quote minus equals, numpad0-numpad9 numpadplus numpadminus numpadstar numpadslash, shift ctrl alt.
//
// THE SCRIPT IS INPUT FROM OUTSIDE, read as hostile: at most kKeyScriptMostLetters letters and kKeyScriptMostSteps steps, every number
// in its bounds (N 1 to kKeyScriptMostFrames, a pixel 0 to kKeyScriptMostPixel), every name one of the list. Anything else refuses the
// whole script, and the refusal names the step. Nothing here touches the editor: the editor plays the steps (editor_main.cpp, -keys).

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace host
{
	size_t const kKeyScriptMostLetters = 4096;
	size_t const kKeyScriptMostSteps = 256;
	int const kKeyScriptMostFrames = 3000;
	int const kKeyScriptMostPixel = 16383;   // a window's pixel; whether it is inside the window is the editor's check, when the step runs
	size_t const kKeyScriptMostTyped = 128;

	enum class KeyStepKind
	{
		Wait,
		Key,
		Click,
		RightClick,
		DoubleClick,
		Drag,
		Type,
		Shot
	};

	struct KeyStep
	{
		KeyStepKind kind = KeyStepKind::Wait;
		uint8_t key = 0;          // Key: the editor's key number (editor_keys.h)
		bool shift = false;       // Key: the modifiers held with it
		bool ctrl = false;
		bool alt = false;
		int frames = 1;           // Wait, Key, Drag: how many frames the step takes; Type: one a letter; Click, DoubleClick, Shot: as written below
		int x1 = 0, y1 = 0;       // Click, RightClick, DoubleClick, Drag: the window's pixel
		int x2 = 0, y2 = 0;       // Drag: where the button comes up
		std::string text;         // Type: the letters (a space already put for each _)
	};

	// The script into *steps; false with *why ("step 3 (\"upp*2\"): ...") on anything the format above doesn't allow, and *steps empty
	bool KeyScript_Parse(char const *script, std::vector<KeyStep> *steps, std::string *why);

	// The frames a step takes: Wait / Key / Drag their N, Type one a letter, a click one, a shot none
	int KeyScript_StepFrames(KeyStep const &step);

	// The frames the whole script takes
	long KeyScript_Frames(std::vector<KeyStep> const &steps);

	// The key number of a letter that type: types (a-z, 0-9, ., -, space); 0 for any other
	uint8_t KeyScript_KeyOfLetter(char letter);
}
