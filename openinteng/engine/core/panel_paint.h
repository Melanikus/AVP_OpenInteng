// What the editor's panels show, and where: each panel's text, made safe and cut to fit its box, worked out as plain sums. Written
// 2026-11-14 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The panels are drawn once a frame, after the level, into their own swap chain (view_surface.h). This file works out the text that goes
// on them: for each panel, its line of text at its top left, inside a margin, cut to fit its box. The drawing itself is the game's own
// menu text, done by the panel pass with what this gives back. Nothing here draws, so a test can check every place.
//
// TEXT IS HOSTILE. A panel's text can come from a level (an object's name, say), and anything from a level is hostile. So every text goes
// through the game's own rules for a name from outside, in AvPx's online_screens.cpp, the same ones the game's online pages and the
// editor's fields use, so there's one rule for safe text:
// - OnlineScreens_SafeName: at most kPaintMostLetters letters, ending at the first 0, and every letter outside the font's printable ones
//   (the space to the tilde, 32 to 126) a '?', so no letter outside the font's picture is ever looked up, and nothing moves the text;
// - OnlineScreens_FitToWidth: cut until it fits its box's width, by the font's own letter widths, ending with two dots when it was cut.
// Nothing in the text is ever read as a format: "%s" or "%n" is just the letters it is.

#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>

#include "panel_layout.h"

namespace host
{
	// The most letters one panel's text keeps
	size_t const kPaintMostLetters = 255;

	// The room left inside a panel's box, in pixels: at its left and right, and at its top and bottom. The status line is 20 pixels tall
	// as built, and the game's small menu font's lines are 15 (HUD_FONT_HEIGHT, hud_layout.h), so its top and bottom can spare 2 each.
	int32_t const kPaintMarginAcross = 4;
	int32_t const kPaintMarginDown = 2;

	// The tallest a line of text is counted as, whatever the font says
	int32_t const kPaintTallestLine = 256;

	// The status line's words when the window is too small for every panel to have the room it asks for
	char const *const kPaintTooSmall = "The window is too small for every panel";

	// How wide the font draws a letter, given as a number from 0 to 255, in pixels: the game's own convention (OnlineScreens_FitToWidth)
	typedef int (*PaintLetterWidth)(int letter);

	// One line of text, ready to draw: its safe, cut letters, and where its top left goes, in the window's pixels
	struct PaintText
	{
		std::string text;
		int32_t x;
		int32_t y;
		uint32_t colour = 0xFFFFFFFFu;   // ARGB the letters are drawn in: white unless a part asks otherwise (an "on" menu item is yellow, H-5e)
		bool menuFont = false;           // a menu's line: its letters 0 to 127 as they are (glyph 1 a tick, 2 a sub-menu's mark); any other line is made safe first. Every line is drawn in inteng's font once it was read (panel_pass.h PanelPass_SetMenuFont; view-state-table.md H-1i), solid in the colour
		bool overlay = false;            // drawn after every box and line of the screen itself (the bar, its drop-downs, the pop-up, a dialog: see PaintBox)
		bool top = false;                // drawn after the overlay's words too: a dialog's open drop-down list (see PaintBox)
		int32_t scale = 1;               // each of inteng's font pixels drawn as a block this many times its size, on top of the text scale: 1 for every line but the
		                                 // auto-plot's start message (2: the owner's pick 11-22, "big letters on a black box"). The game's small font, used only when
		                                 // inteng's isn't found, has one size and takes no scale
	};

	// A plain box of one colour on the panels, such as an open menu's background: its top left and size in the window's pixels, and its
	// colour as ARGB. overlay: drawn after every box and line of the screen itself, with the overlay's own lines over it. inteng's bar, drop-downs and pop-up are OPAQUE
	// blits over the frame (reassess/dialog-look-drake.md BAR-6: FUN_004b6a00 / FUN_004b6ab0, DDBLT_WAIT with no colour key), and a dialog is drawn over everything (DL-2), so no
	// word of the screen under them shows through
	struct PaintBox
	{
		int32_t x;
		int32_t y;
		int32_t width;
		int32_t height;
		uint32_t colour;
		bool overlay = false;
		bool top = false;   // drawn after the overlay's boxes AND words: an open drop-down list of a dialog, which covers its window's words as the real list does (Vasquez 11-18, the owner's screenshot)
		int32_t texture = -1;   // added 2026-12-18 for the AvP port (the Fast Files window's two pictures): the game's texture number drawn in the box in place of the colour (-1: the colour). A picture is drawn only whole: a box cut by the window's edge would stretch it, so it is left out
	};

	// THE PAINT ORDER (panel_pass.cpp): layer 0, the screen's own, then 1, the overlay, then 2, the top; in each layer every box, then every word, in the order given. So a word is over a box
	// when its layer is the box's or a later one. Layer: 2 for top, else 1 for overlay, else 0.
	int PanelPaint_LayerOf(const PaintBox &box);
	int PanelPaint_LayerOf(const PaintText &text);

	// The part of box inside a window of width by height pixels, in *out. Gives back false, with nothing in *out, when no part of it is
	// inside: a box of no size or of a size below 0, one wholly outside, or a window of no size. Every sum is done in 64 bits.
	bool PanelPaint_CutBox(const PaintBox &box, int32_t width, int32_t height, PaintBox *out);

	// The text each panel shows
	struct PanelTexts
	{
		std::string toolbar;
		std::string list;
		std::string fields;
		std::string status;
	};

	// The letters of text as they'll be shown, by OnlineScreens_SafeName: at most kPaintMostLetters, up to its first 0, each letter outside
	// 32..126 a '?'
	std::string PanelPaint_SafeText(const std::string &text);

	// The words of the status line's Answer (editor_main.cpp), for a buffer of `size` bytes: every full path in them cut to its name and the words made to fit FIRST (screen_names.h,
	// ScreenNames_CutFit), and only then made safe. The safe text is clipped at kPaintMostLetters too, so made safe first it would clip a long line before the paths were cut, and a clip
	// that lands in a path is read as a folder or half a name ("Saved a copy: A").
	std::string PanelPaint_AnswerText(const std::string &words, size_t size);

	// The most letters of a status line's whole words that go to the editor's log. The words are the editor's own with names from a level in them (a level's name is at most 63
	// letters), so a real line is far shorter; longer words are cut here, and the log line says so.
	size_t const kPaintMostLogLetters = 2000;

	// The same words for the status line as above; and, when they are NOT the whole words (a clause between the first and the newest went, or the end was cut, to fit the buffer),
	// the whole words for the editor's log in *wholeForLog, so what the screen could not keep is not lost ("Entry points calculated: ..." between "Adjacent module data ..." and
	// "Saved a copy: ..."). They are made safe the way the status line's are, since they can hold a level's names (hostile text): every full path cut to its name, and every
	// letter outside 32..126 a '?' (a zero byte, a line break or a control byte too, so the words stay ONE line of the log). At most kPaintMostLogLetters letters, and when that
	// cuts them they end with " ... (the words were cut at <n> letters)". Empty when the words were kept whole: nothing extra goes to the log. wholeForLog may be null.
	std::string PanelPaint_AnswerText(const std::string &words, size_t size, std::string *wholeForLog);

	// Whether the whole words of an answer (wholeForLog above) go to the log, given the whole words of the answer before it in *last, which this then keeps for the next. Empty words
	// (kept whole on the status line) never go; the very words of the answer before do not go again, so a caller that gave the same long answer every frame would write one line, not
	// one a frame. Any other answer in between, logged or not, lets the same words go again: A, B, A gives three lines; A, a short answer, A gives two. last may not be null.
	bool PanelPaint_AnswerLogWanted(const std::string &whole, std::string *last);

	// text, made safe and cut to fit inside box, at its top left inside the margin, for a font whose letters are widthOf wide and whose
	// lines are lineHeight tall. Gives back false, with nothing in *out, when the box has no room for one line, there's no font measure,
	// or nothing of the text is left to show.
	bool PanelPaint_FitText(const std::string &text, const ui::Box &box, PaintLetterWidth widthOf, int32_t lineHeight, PaintText *out);

	// The status line's words made to fit `room` pixels BEFORE the width fit cuts them at their end: the clauses go to the byte cap first (PanelPaint_AnswerText: the safe text clips at
	// 255 letters, which would take the newest clause), then, while the words are wider than the room, the clauses BETWEEN the first and the newest go, whole (screen_names.h
	// ScreenNames_ClausesThatFit): the first says what the line is about ("Current module: X"), the newest is what just happened ("Saved a copy: <file>"). Only a newest clause wider than
	// the room on its own is left to the width fit. With no room or no font measure the words come back made safe and to the byte cap.
	std::string PanelPaint_StatusFit(const std::string &text, int64_t room, PaintLetterWidth widthOf);

	// Every line the panels show this frame, in this order: the toolbar's, the list's, the field panel's, then the status line's, which
	// says kPaintTooSmall instead when the layout isn't roomy. The level's view shows none: the level is drawn there. Gives back how many
	// it put in items, never more than mostItems.
	size_t PanelPaint_Plan(const ui::PanelLayout &layout, const PanelTexts &texts, PaintLetterWidth widthOf, int32_t lineHeight,
		PaintText *items, size_t mostItems);
}
