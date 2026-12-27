// shapes_disclaimer_ui.h: THE DISCLAIMER BEFORE A MAP'S SHAPES ARE COPIED, its form (the owner, 2026-11-28, his words: "When the map has new assets we must put
// up a disclaimer during load ... followed by "Continue" or "Don't load this map's shapes""; "All maps not rebellion"; the spec, AvP-docs/director/
// spec-shapes-disclaimer.md, with his answers: "Only when I open it", "Remember per map", "Lightly tidied"). Written 2026-11-29 by Melanikus (Drake) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: the form is made here, the editor opens it
// (shapes_start_screen.cpp), and tests/host_shapes_disclaimer_ui_test.cpp checks it.
//
// THE FORM looks as the editor's other notices do (the FOUND form, first_launch_ui.h; All stock maps' disclaimer, all_stock_maps_ui.h): inteng's title bar,
// the words wrapped to the window, two buttons under them. THE WORDS are only the owner's sentence, tidied as he allowed, and the map's file name above it
// (TAO 3: nothing read from inside the map is shown; the name has passed the open's name rule, and is kept to the editor's safe text rule here too).
#pragma once

#include <stdint.h>

#include <functional>
#include <string>

#include "dialog_box.h"   // DialogFormSpec, kDialogOk, kDialogNo

namespace host
{
	// The owner's sentence, lightly tidied (his allowance)
	extern char const kShapesDisclaimerWords[];

	// What the buttons answer: Continue copies the map's new shapes and keeps the map on [ShapesScanned]; Don't load copies nothing and keeps it on
	// [ShapesDeclined] (shapes_scanned.h). Escape decides nothing for later: nothing is copied and nothing is kept in the ini; the map is not asked again in this sitting, and asks at the next start
	int32_t const kShapesDisclaimerContinue = kDialogOk;
	int32_t const kShapesDisclaimerDontLoad = kDialogNo;

	extern char const kShapesDisclaimerContinueWords[];   // "Continue"
	extern char const kShapesDisclaimerDontLoadWords[];   // "Don't load this map's shapes"

	// The form for the map named mapFile (its file's name: "base(night).rif"; kept to the safe text rule, at most 64 bytes): the title, the name and the owner's
	// sentence wrapped to the window by widthOf (each letter's width in the dialog's font) and fontHeight, and the two buttons; as wide as the screen allows
	// (screenWidth less a margin), between 400 and 760 pixels, as the FOUND form is
	DialogFormSpec ShapesDisclaimer_Form(std::string const &mapFile, std::function<int32_t(unsigned char)> const &widthOf, int32_t fontHeight, int32_t screenWidth);
}
