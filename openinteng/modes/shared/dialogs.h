// dialogs.h: THE ONE PLACE inteng's dialogs are made from: the message box, the Yes / No confirm, the text dialog, the list dialog and the form toolkit (dialog_box.h, list_picker.h hold the traced layouts; this holds the open dialog, its answer, its drawing and
// its state line). Written 2026-11-16 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// USE (any mode):
//   host::Dialogs_Message("All modules have adjacent modules");                                       // FUN_00474030: the words and Ok
//   host::Dialogs_Confirm("Delete it?", [](bool yes) { ... });                                         // FUN_00474a40: Yes (Return) / No (Escape too, as 1 is not Yes)
//   host::Dialogs_Text("Visible distance in metres :", { field }, [](int answer, std::vector<std::string> const &texts) { ... });   // FUN_00474350: up to three edits with labels, Ok / Cancel; answer is kDialogOk or kDialogEscape
//   host::Dialogs_List("Select Sequence", rows, [](int place) { ... });                               // FUN_00475bf0: the rows shown sorted; place is the row's place in the rows given, -1 for Escape
//   host::Dialogs_Form(spec, [](int answer, std::vector<host::DialogWidget> const &widgets) { ... }); // the toolkit: window, title, labels, edits (10 letters), check boxes (radio by group), buttons; answer 3 = Ok / Return, 1 = Escape, a button's own answer
// While one is open nothing else takes a press or a key (it is modal, FUN_0057c800; but for a form whose view stays live, Dialogs_ViewLive below), and the editor's prompt stays 0. The editor calls Dialogs_SetScreen each frame, Dialogs_Press / Dialogs_Key for the window's messages, Dialogs_Draw for the panel pass and
// Dialogs_State for the state line (Bishop's harness contract: dialog, dialogkind, dialogrows, dialogrow1, dialogbuttons, dialogtext, and for forms dialogchecks and dialogfields).
#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "dialog_box.h"
#include "list_picker.h"
#include "panel_paint.h"

namespace host
{
	// EVERY WINDOW'S ANSWER IS GIVEN EXACTLY ONCE, BY THE PERSON (dialog_turns.h; 2026-12-26). A window asked for while one of its kind is open WAITS and is put up
	// when the open one has been answered: nothing is put up over an open window, no answer is dropped and none is made up. So after an opener returns, its
	// window is up OR waiting: each opener gives the window's number (never 0 for a window taken; 0: refused, sixteen wait already). Whoever keeps a mark
	// that says "my question is up" sets it only for a number that is not 0. And "the open window" may be ANOTHER asker's: code that reaches into its own window
	// after asking for it (a label kept in time, a part's box, a list let go) says which by that number, and reaches nothing when its window is not the one up.
	uint32_t Dialogs_Message(std::string const &text, std::function<void()> const &then = nullptr);
	uint32_t Dialogs_Confirm(std::string const &text, std::function<void(bool)> const &then, std::string const &noWords = "No");   // noWords: the second button's (InDialog::OpenConfirm)
	uint32_t Dialogs_Text(std::string const &text, std::vector<DialogField> const &fields, std::function<void(int32_t, std::vector<std::string> const &)> const &then);
	// onRight (none by default): a RIGHT press on a row calls it with the row's place in the rows given, and the list stays open (inteng's list +0x6c, set by FUN_00476f70: the sound chooser's
	// "Right click to listen to sound")
	uint32_t Dialogs_List(std::string const &title, std::vector<std::string> const &rows, std::function<void(int32_t)> const &then, std::function<void(int32_t)> const &onRight = nullptr);
	uint32_t Dialogs_Form(DialogFormSpec const &spec, std::function<void(int32_t, std::vector<DialogWidget> const &)> const &then);

	// Whether any window is open or waits (a level must not go then: a waiting window was asked for on the level open at the time); how many wait; and the
	// words of a window refused since this was last asked, once
	bool Dialogs_Busy();
	size_t Dialogs_Waiting();   // how many windows wait their turn
	bool Dialogs_TakeRefused(std::string *words, size_t *howMany = nullptr);   // the first refused one's words, and how many were refused

	bool Dialogs_IsOpen();

	// AN OPEN FORM WHOSE VIEW STAYS LIVE (dialog_box.h DialogFormSpec::viewStaysLive; added 2026-12-04 for the AvP port): Dialogs_ViewLive is true while one is
	// open, and Dialogs_InWindow says whether a point of the screen's pixels (as Dialogs_Press takes them) is inside its window. A press outside it is the
	// view's (editor_main.cpp); every key is still the window's
	bool Dialogs_ViewLive();
	bool Dialogs_InWindow(int32_t x, int32_t y);

	// A LIST LET GO BY ITS OWN ASKER, by the number its opener gave (for code that answers what the list asks in its own way: the Hierarchy hand-off of a picked
	// object, the file picker when its frames end). Open, it is taken away WITHOUT its answer and the next waiting list goes up; waiting, it never comes up. False,
	// and nothing changes, for 0 and for any number that is not a list of that asker's still open or waiting
	bool Dialogs_LetGoList(uint32_t number);

	// THE LEVEL GOES (LevelReopen_Open only): the open list, whoever asked for it, is taken away without its answer, since what it lists is the level that goes
	void Dialogs_DismissList();

	// The number of the open box (a message, a question, a text window or a form); 0: none. For the harness, which presses the open form's parts as a person would
	uint32_t Dialogs_OpenBox();

	// The box the dialogs are centred in (the view), each frame
	void Dialogs_SetScreen(int32_t x, int32_t y, int32_t width, int32_t height);

	// That box's width, for a form sized to the screen before it opens (all_stock_maps_ui.h's disclaimer)
	int32_t Dialogs_ScreenWidth();

	// Its height, for a form that takes the room the screen has (the slicer window's result words), and the width of a text in the dialogs' own font, for words cut to a window's width
	int32_t Dialogs_ScreenHeight();
	int32_t Dialogs_TextWidth(std::string const &text);

	// A left press at (x, y) of the screen's pixels, and a key: isChar for kMsgChar (key is the letter), else a virtual key. Both return true when a dialog took it.
	bool Dialogs_Press(int32_t x, int32_t y);
	bool Dialogs_RightPress(int32_t x, int32_t y);   // a RIGHT press: a list's onRight on the row under it; true when a dialog is open (it takes the press)
	bool Dialogs_Key(bool isChar, uint32_t key);

	// The mouse wheel (delta as kMsgWheel gives it, 120 a notch): an open combo list scrolls by it (dialog_box.h). True when a dialog is open (it takes the wheel). Added 2026-11-21
	// by Melanikus (Vasquez).
	bool Dialogs_Wheel(int32_t delta);

	// What to paint: gray behind the window, then boxes and lines (the editor's panel pass takes both lists)
	void Dialogs_Draw(std::vector<PaintBox> *boxes, std::vector<PaintText> *lines, uint32_t grayColour, uint32_t litColour);

	// The state line's dialog fields; all empty when none is open
	struct DialogsState
	{
		std::string title, rows, row1, kind, buttons, text, checks, fields;
		std::string pictures;   // a form's pictures: "picture <x> <y> <width> <height>", or "none:_<why> <x> <y> <width> <height>" when there is none to show, separated by | (added 2026-12-18 for the AvP port: the Fast Files window)
		std::string combos;     // a form's combo boxes: "<picked words>_<x> <y> <width> <height>" ... separated by |, the words with spaces as _ (the harness's click-combo presses one)
		std::string comborows;  // the rows of the combo whose list is open: "<words>_<x> <y> <width> <height>" separated by | (the harness's click-combo-row presses one)
		std::string cells;   // a list's rows on the PAGE SHOWN: "<row words>@x,y,width,height|..." (the harness's click-choice clicks one by its words)
		std::string overlist;   // the window's words the panel pass paints OVER its open drop-down list, separated by | ("" none: the list covers them, as it must)
		// a FORM's parts that reach past its window (Drake 11-22; the owner: "Menus are drawing on top of each other"): "<part>: right <pixels> ..." separated by |,
		// each part measured on what is drawn (a label's words as wide as the font draws them), or "none" when every part is inside; "" for no form
		std::string past;
		// a FORM's labels' words as drawn, in its order, separated by | (Dietrich 11-27: a form's words can be read by a scenario, the generator form's hive warning first), "" for none
		std::string labels;
		std::string window;   // the open form's own window box, "<x> <y> <width> <height>" in the screen's pixels; "" for none
		// the open form's box in focus (added 2026-12-04 for the AvP port): its number among dialogfields (from 1, as form-field and click-field count them), and
		// " whole" while its words are taken whole (dialog_box.h DialogWidget::takeWhole: the first letter typed replaces them); "" for none
		std::string focus;
		// the open form's buttons that are OFF (drawn grey, a press says why: dialog_box.h onOffPress), their names as in buttons, separated by |; "" for none
		// (added 2026-12-04 for the AvP port)
		std::string buttonsOff;
	};

	DialogsState Dialogs_State();

	// The part number `index` (in its spec's order) of the FORM with this number, while it is the one up: its box in the screen's pixels; false when that form is not
	// the open window (it waits, it was answered, another is up) or has no such part (the FMV preview plays in one)
	bool Dialogs_FormWidgetBox(uint32_t number, size_t index, DialogRect *out);

	// A label (the part's place in the form's widgets) of the FORM with this number given other words, while it is the one up: false when that form is not the open
	// window, or that part is not a label. For a window that keeps time (sky_clock_window.h), once a frame
	bool Dialogs_SetFormLabel(uint32_t number, size_t index, std::string const &words);

	// -keys' press:, tick:, untick: and field: (key_script.h): the open window's part of that kind with those words (dialog_box.h DialogBox_FindPart), its box
	// in the screen's pixels as Dialogs_Press takes them. False with *why when no window of ours is open, when a LIST window is (its rows are picked by their
	// words in other ways, not as parts), or when the words name no part or two. Added 2026-12-20 for the AvP port
	bool Dialogs_FindPart(DialogPartKind kind, std::string const &words, DialogFoundPart *found, std::string *why);

	// The open window's name for the log (a -keys shot names the window it shows): a form's or a list's title, a message's or a question's words, on one line
	// and cut to 120 letters; "" when no window of ours is open. Added 2026-12-20 for the AvP port
	std::string Dialogs_OpenName();
}
