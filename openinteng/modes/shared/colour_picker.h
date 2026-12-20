// colour_picker.h: THE EDITOR'S OWN COLOUR PICKER, a window the editor draws itself (the form toolkit of dialogs.h), the same on every system. Written 2026-12-19 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. Windows has a colour picker of its own (ChooseColorW) and Linux has none, and a window the system draws can't be driven by -keys or photographed by -picture. So the editor draws one:
// a window with the three numbers of the colour (red, green, blue, 0 to 255 each) and sixteen named colours to press, and Ok and Cancel. No library, no other program.
//
// USE:   host::ColourPicker_Open("the selected light", 255, 128, 0, [](bool picked, int32_t red, int32_t green, int32_t blue) { ... });
// The window opens on the colour given. The callback is called once when it closes: picked is true with the colour typed (each number checked to be a whole number from 0 to 255, Tao 3: a box
// that is anything else says so and the window comes back with what was typed), or false for Cancel and Escape. Pressing one of the named colours puts its numbers in the three boxes (the window
// comes back); nothing is given to the callback until Ok.
// FROM THE KEYS: Tab goes from one box to the next, the digits typed over a box's numbers replace them, Return is Ok and Escape is Cancel (dialogs.h).
#pragma once

#include <stdint.h>

#include <functional>
#include <string>

#include "dialog_box.h"

namespace host
{
	int32_t const kColourPickerPaletteAnswer = 100;   // the answer of the first named colour's button; the others follow it
	size_t const kColourPickerPaletteCount = 16;

	// The named colours' words and numbers, i from 0 to kColourPickerPaletteCount - 1 (null words and no change for a number past the last)
	char const *ColourPicker_PaletteName(size_t i);
	bool ColourPicker_PaletteColour(size_t i, int32_t *red, int32_t *green, int32_t *blue);

	// The three boxes' words as one colour: each a whole number of 1 to 3 digits (spaces around it allowed) from 0 to 255, nothing else (no sign, no hex, no decimals). False, and the numbers as they were, for anything else
	bool ColourPicker_Numbers(std::string const &red, std::string const &green, std::string const &blue, int32_t *redOut, int32_t *greenOut, int32_t *blueOut);

	// The window's form as it opens (the boxes hold the three words given), for the test; what ColourPicker_Open gives to the dialogs
	DialogFormSpec ColourPicker_Form(std::string const &subject, std::string const &red, std::string const &green, std::string const &blue);

	// The box numbers of the three edits in the form's parts, in order: red, green, blue
	size_t ColourPicker_EditPart(int32_t which);

	void ColourPicker_Open(std::string const &subject, int32_t red, int32_t green, int32_t blue, std::function<void(bool, int32_t, int32_t, int32_t)> const &then);
}
