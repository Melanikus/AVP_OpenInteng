// dialog_box.h: inteng's MESSAGE, CONFIRM and TEXT dialogs (the small windows its screens put up with FUN_0057c800): what each shows, where its parts are, and what each way of leaving it answers. Written 2026-11-16 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT inteng DOES (read 2026-11-16 in dump-all-1/2/4.txt and listing-all-1b/2/4.txt; the list dialog, FUN_00475bf0, is list_picker.h):
// - FUN_0057c800 is the run of every such window (modal): it puts the window in the MIDDLE of the screen, ((screen width - window width) / 2, (screen height - window height) / 2) at 0x57c80e-0x57c82d (the "(10, 10)" the callers show is
//   not an argument: the function takes none; a list dialog as wide as the screen only looks to be at 10), then loops on the mouse and the keys until the window has an answer, and gives it back. A left press goes to the control under it
//   (control method +8 finds it, +0xc presses it, the window's method +4 turns the control's number into the answer); the Return key gives the window's default answer (its short at +0x1e); the Escape key (DAT_00d87a45, 0x57cc91-0x57cca4)
//   gives 1. FUN_0057d2b0 closes the window after.
// - MESSAGE (FUN_00474030(text), table 0x5ad5c8): a 400 x 200 window with the text at (0x12, 0x12), 0x172 wide and 100 high, one button "Ok" at (200, 0x96), 0x32 x 0x10. The button answers 3 (method 0x474150: control 1 -> 3), Return 3, Escape 1.
// - CONFIRM (FUN_00474a40(text), table 0x5ad608): the same window with two buttons, "Yes" at (100, 0x96) and "No" at (200, 0x96), both 0x32 x 0x10. Yes answers 3, No answers 2 (method 0x474b90: control 1 -> 3, control 2 -> 2), Return 3, Escape 1.
// - TEXT (FUN_00474350(text, label 1, text 1, label 2, text 2, label 3, text 3), table 0x5ad5e8): a 400 x 0xfa window with the text at (0x12, 0x12), 0x172 wide and 0x50 high; up to three edit fields, 0x96 x 0x12, at (0x1e, 100), (0x1e, 0x7c) and
//   (0x1e, 0x94) each with its label to the right at x = 0xbe (a field has a label only when one is given; a field is there only when its label is given), the first field in focus; buttons "Ok" at (100, 0xbe) and "Cancel" at (200, 0xbe),
//   0x32 x 0x10. Ok answers 3 (method 0x4747a0: control 8 -> 3), Cancel 1 (control 9), Return 3, Escape 1. The answer is read from the fields after.
// - FORM (the toolkit every other dialog is built from, 0x57xxxx): FUN_0057d170(width, height, ...) the window, FUN_0057e2f0(title) its title, FUN_0057d400(x, y, w, h, text) a label, FUN_0057de30(x, y, w, h) an edit box of up to 10 letters (FUN_0057d8e0 with 10;
//   the list dialog's text field is FUN_0057d8e0 with 100), FUN_0057d670(x, y, state) a check box (the radio groups of the Light properties dialog are check boxes that the dialog's own event method keeps exclusive), FUN_0057d830(x, y, w, h, text) a button.
//   All places are from the window's top left. Return answers 3, Escape 1, a button its own answer. Track Properties (FUN_004f4090) and Light properties (FUN_004b0470) are forms.
// NAMED: the colours, the font, the size of a check box (DAT_00915210 is set at run time and not read: 12 here) and the focus keys (Tab, the Up and Down keys) are ours.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

namespace host
{
	struct DialogRect
	{
		int32_t x = 0, y = 0, width = 0, height = 0;   // in the screen's pixels
	};

	enum class DialogKind
	{
		Message,
		Confirm,
		Text,
		Form,
	};

	// The toolkit's parts of a form
	enum class DialogWidgetType
	{
		Label,
		Edit,
		Check,
		Button,
		Combo,   // a drop-down list (a combo box of the DLL's dialogs): the box shows the picked item's words; a press opens the list under it, a press on a row picks it
		Group,   // a group box of the DLL's dialogs (BS_GROUPBOX): a 1-pixel frame with its words over its top edge; it takes no press (11-16, "Generator Settings")
		Picture, // a picture (added 2026-12-18 for the AvP port: the Fast Files window's two pictures): a framed box showing the game's texture "picture"; it takes no press and no focus
		Tab,     // a tab's head, a box with its words (added 2026-12-06 for the AvP port: the pages of Environment Settings). checked: its page is the one shown. A press
		         // picks it among the tabs of its group, as a check box of a radio group is picked, and the window's onCheck shows its page; the window stays open
	};

	struct DialogWidget
	{
		DialogWidgetType type = DialogWidgetType::Label;
		DialogRect box;                 // from the window's top left when given, in the screen's pixels once the form is open
		std::string text;               // a label's or button's words, an edit's contents
		int32_t picture = -1;           // a picture: the game's texture number shown in the box (-1: none; the box then shows its words, the why)
		bool checked = false;           // a check box
		int32_t group = -1;             // check boxes with the same group of 0 or more are exclusive (a radio group, kept by the dialog's own method in inteng)
		int32_t answer = 0;             // a button: what leaving by it answers
		size_t most = 10;               // an edit: the most letters (FUN_0057de30 gives 10)
		std::vector<std::string> items; // a combo: the rows, in the order given (the DLL's combo boxes are not sorted)
		int32_t selected = -1;          // a combo: the row picked (-1 none, the box then shows no words)
		bool listOpen = false;          // a combo: its list is open under it
		int32_t listRows = 0;           // a combo: the most rows its open list shows; a longer list scrolls (DialogBox_ComboListRows, from the dialog resource's height). 0: every row
		int32_t listFit = 0;            // a combo: the rows that fit between its box's foot and the screen's foot, set as the form opens; its list never shows more (0: not limited)
		size_t listTop = 0;             // a combo whose list scrolls: the first row in view
		int32_t listLit = -1;           // a combo whose list is open: the row the keys are on, the one Return picks (the picked row as the list opens)
		bool editable = false;          // a combo whose box takes letters (MFC's CBS_DROPDOWN, e.g. edobtype's Sound Edit wav name): a press on its arrow (the right 16 pixels) opens the
		                                // list, a press elsewhere puts the letters there; typing makes no row picked (selected -1) (11-16)
		bool visible = true;            // a part that is not visible is not drawn, not pressed and not given to the harness
		bool enabled = true;            // a part that is off (a greyed MFC control, EnableWindow FALSE) is drawn darker and a press on it does nothing
		bool wholePaths = false;        // a label whose full paths are shown WHOLE, not cut to their last part as every other dialog's words are: only the
		                                // first-start form's words set it (the owner, 2026-11-23: "Full paths here", whole paths on that screen only)
		bool takeWhole = false;         // an edit whose words the focus TAKES WHOLE as it comes to it (the form opening on it, a press on it, Tab): drawn lit, the
		                                // first letter typed replaces them and Backspace empties it, as a Windows box selects its words on Tab. Water Options'
		                                // number boxes set it (added 2026-12-04 for the AvP port: a number typed after a click went on after the one there, 100250)
	};

	struct DialogFormSpec
	{
		std::string title;
		int32_t width = 400;
		int32_t height = 200;
		std::vector<DialogWidget> widgets;

		// The answer the Return key gives: 3, Ok (kDialogOk, below), as every window has it, or one of its buttons' own (Water Options' Apply, which keeps the window
		// open: on 2026-12-04 numbers were typed and Enter pressed, to see them). Added 2026-12-04 for the AvP port
		int32_t returnAnswer = 3;

		// Called after a combo's pick CHANGED, with the form's parts and the number of the combo (as the DLL's CBN_SELCHANGE handlers do): the parts may be changed in place (items, visibility, texts)
		std::function<void(std::vector<DialogWidget> &, size_t)> onChange;

		// Called after a check box was ticked or unticked, with the form's parts and the box's number: the parts may be changed in place (inteng's windows tick one box from another's, as the
		// placed hierarchy's Edit sequence window FUN_004ec6e0 ticks Initial sequence when Playing at start is ticked). Added 2026-11-16.
		std::function<void(std::vector<DialogWidget> &, size_t)> onCheck;

		// Called after a letter typed or a Backspace CHANGED a box's words, with the form's parts and the box's number: what the box holds may be half a number
		// still, so the hook takes only what is whole. The parts may be changed in place; the hook must not open or close a window itself. Added 2026-12-30 for
		// the AvP port: a planet's ring follows its numbers on the sky as they are typed (Sky Map)
		std::function<void(std::vector<DialogWidget> &, size_t)> onEdit;

		// Called when a press lands on a part that is OFF (enabled false: a button, a box, a tick box or a drop-down list; not a label), with the form's parts
		// and the part's number, so the window can say why it is off (Water Options says it on the status line). Nothing else happens: the window stays open,
		// and the hook must not open or close a window itself. Added 2026-12-04 for the AvP port: an off button looked the same as an on one and did nothing
		// when pressed, and was taken for a broken one
		std::function<void(std::vector<DialogWidget> &, size_t)> onOffPress;

		// THE VIEW STAYS LIVE while the window is open (Water Options; added 2026-12-04 for the AvP port, asked so the water can be dipped and dragged while its
		// numbers are watched): a press OUTSIDE the window is not the window's, and the editor gives it to the view (editor_main.cpp says what the view still
		// does then). Every key stays the window's
		bool viewStaysLive = false;
	};

	// A COMBO'S OPEN LIST THAT SCROLLS (2026-11-21, the owner's "We can't scroll down to see message 1001..."). The DLL dialogs' combos are Windows' own drop-down lists. One
	// shows as many whole rows as fit the height its dialog resource gives it (the box and the list under it together); a longer list scrolls, with a scroll bar on its right, the mouse
	// wheel and the keys. The rows that fit, worked out as Windows does for an 8-point MS Sans Serif dialog: a row is the font's 13 pixels, the closed box 21 (13 x 13 / 8, as Wine's
	// combo.c CBGetTextAreaHeight writes Windows' rule down), and the list has a pixel of frame above and below: (the height x 13 / 8 - 21 - 2) / 13 rows, at least 1.
	// NAMED: worked out from Windows' rules, not measured on inteng's screen. Edit object properties' type list (74 dialog units) shows 7 rows, its other three lists (81) 8, and Sound
	// Edit's wav names (121) 13. Our rows stay as tall as the box, as they were drawn before.
	int32_t DialogBox_ComboListRows(int32_t resourceHeight);

	int32_t const kDialogScrollBarWidth = 16;   // the list's scroll bar: as wide as the box's arrow (dialogs.cpp)
	int32_t const kDialogWheelRows = 3;         // rows a notch of the mouse wheel scrolls (Windows' "lines to scroll", as it comes)
	int32_t const kDialogWheelNotch = 120;      // a notch, as kMsgWheel counts it (WHEEL_DELTA)

	// The keys an open list takes (the dialogs read them as Windows' virtual keys: dialogs.cpp)
	enum class DialogListKey
	{
		Up,
		Down,
		PageUp,
		PageDown,
		Home,
		End,
	};

	// A scrolling list's scroll bar, in the screen's pixels: its column, the arrows at its two ends, and the thumb between them (where the rows in view lie in the whole list).
	// Every box is 0 wide when the list doesn't scroll.
	struct DialogScrollBar
	{
		DialogRect column, up, down, thumb;
	};

	// What a way of leaving answers (inteng's numbers)
	int32_t const kDialogEscape = 1;   // Escape, or Cancel
	int32_t const kDialogNo = 2;
	int32_t const kDialogOk = 3;       // Ok, Yes, Return

	struct DialogButton
	{
		std::string label;
		DialogRect box;
		int32_t answer = 0;
	};

	struct DialogField
	{
		std::string label;       // to the right of the edit; empty: no label
		std::string text;        // what the edit holds
		DialogRect edit;
		DialogRect labelBox;
	};

	class InDialog
	{
	public:
		// The text, the screen's place and size (the window goes in its middle), the width of a text (the editor's own letters). Text takes up to three fields (labels and first contents).
		// lineHeight (message and question): the height of a line as the dialogs draw it (15, kPanelPassLineHeight, when inteng's font isn't loaded). WORDS LONGER THAN THE AREA
		// (2026-12-21, OURS: inteng's box is 400 x 200 whatever its words): the area grows to hold every line, the buttons and the window's foot move down as much, the window
		// stays in the middle of the screen; words that fit keep inteng's box exactly. Never past the screen: the lines that don't fit are left out, the last line shown
		// says the rest is in the log, and WordsCut() is true (the caller writes the whole words there)
		void OpenMessage(std::string const &text, DialogRect screen, std::function<int32_t(std::string const &)> const &textWidth, int32_t lineHeight = 15);
		// noWords: the second button's words, inteng's "No", or "Cancel" where a question is asked that way (it answers the same: kDialogNo)
		void OpenConfirm(std::string const &text, DialogRect screen, std::function<int32_t(std::string const &)> const &textWidth, std::string const &noWords = "No",
			int32_t lineHeight = 15);
		void OpenText(std::string const &text, std::vector<DialogField> const &fields, DialogRect screen, std::function<int32_t(std::string const &)> const &textWidth);
		void OpenForm(DialogFormSpec const &spec, DialogRect screen, std::function<int32_t(std::string const &)> const &textWidth);
		void Close();
		bool IsOpen() const { return open; }

		DialogKind Kind() const { return kind; }
		DialogRect Window() const { return window; }
		DialogRect TextArea() const { return textArea; }
		std::vector<std::string> const &Lines() const { return lines; }   // the text, broken to fit the text area
		bool WordsCut() const { return wordsCut; }                        // a message or question whose words the screen couldn't hold: lines were left out (OpenMessage)
		std::string const &Text() const { return text; }
		std::vector<DialogButton> const &Buttons() const { return buttons; }
		std::vector<DialogField> const &Fields() const { return fields; }
		std::vector<DialogWidget> const &Widgets() const { return widgets; }   // a form's parts, in the screen's pixels

		// A form's LABEL given other words while the form is open (a clock that keeps time in its window: sky_clock_window.h); nothing else of a part changes
		bool SetLabelText(size_t index, std::string const &words)
		{
			if (index >= widgets.size() || widgets[index].type != DialogWidgetType::Label)
			{
				return false;
			}

			widgets[index].text = words;
			return true;
		}
		std::string const &Title() const { return title; }
		size_t Focus() const { return focus; }
		bool FocusWhole() const { return focusWhole; }   // the form's edit in focus has its words taken whole (DialogWidget::takeWhole), none typed since
		bool ViewLive() const { return open && kind == DialogKind::Form && viewLive; }   // an open form whose view stays live (DialogFormSpec::viewStaysLive)

		// A press at (x, y): true when it ended the dialog, with the answer in *answer. A press on a field only gives it the focus.
		bool Press(int32_t x, int32_t y, int32_t *answer);

		// Return and Escape: always end the dialog (Return with 3, Escape with 1)
		int32_t Return() { return kDialogOk; }
		int32_t EscapeKey() { return kDialogEscape; }

		// Letters for the field in focus, Backspace, and the focus moved to the next field (a form's edit that takes its words whole: the first letter replaces
		// them, Backspace empties it; DialogWidget::takeWhole)
		void Type(char letter);
		void Backspace();
		void NextField();

		// A combo's open list (the list that scrolls, above). Each gives true when an open list took it:
		// - Wheel: the mouse wheel (delta as kMsgWheel gives it: 120 a notch, more than 0 toward the list's top), 3 rows a notch; the list stays open and nothing is picked;
		// - ListKey: Up and Down a row, Page Up and Page Down the rows in view less one, Home and End the first and the last row (as Windows' list boxes move; Wine's listbox.c
		//   writes the same rules down), the list scrolled so that row is in view;
		// - ListReturn: picks the row the keys are on, as a press on it does, and closes the list (the dialog stays open);
		// - ListEscape: closes the list only, nothing picked.
		bool ListOpen() const;
		bool Wheel(int32_t delta);
		bool ListKey(DialogListKey key);
		bool ListReturn();
		bool ListEscape();

		// The box of a combo's list row (screen pixels), for the painting and the harness: 0 wide when the row is scrolled out of view (not drawn, not pressed). The rows end where the
		// scroll bar begins.
		static DialogRect ComboRow(DialogWidget const &combo, size_t row);
		static size_t ComboRowsShown(DialogWidget const &combo);   // every row, or listRows when there are more, and never more than listFit (the screen's foot)
		static bool ComboScrolls(DialogWidget const &combo);
		static DialogScrollBar ComboScrollBar(DialogWidget const &combo);

	private:
		DialogWidget *OpenList(size_t *index);   // the form's combo whose list is open, or null
		void PickRow(size_t index, size_t row);  // as a press on that row: picked, the words in the box, the change hook when it changed

		int32_t wheelLeft = 0;   // the part of the wheel's turn that hasn't scrolled a row yet (a touchpad turns it a little at a time)
		void Layout(DialogRect screen, int32_t width, int32_t height, std::function<int32_t(std::string const &)> const &textWidth);
		int32_t GrowToItsLines(DialogRect screen, int32_t lineHeight);   // a message's or question's area grown to its lines (OpenMessage): the pixels it grew by

		bool open = false;
		bool wordsCut = false;
		DialogKind kind = DialogKind::Message;
		std::string text;
		std::vector<std::string> lines;
		DialogRect window, textArea;
		std::vector<DialogButton> buttons;
		std::vector<DialogField> fields;
		std::vector<DialogWidget> widgets;
		std::string title;
		std::function<void(std::vector<DialogWidget> &, size_t)> changeHook;
		std::function<void(std::vector<DialogWidget> &, size_t)> checkHook;
		std::function<void(std::vector<DialogWidget> &, size_t)> editHook;       // DialogFormSpec::onEdit
		std::function<void(std::vector<DialogWidget> &, size_t)> offPressHook;   // DialogFormSpec::onOffPress
		bool viewLive = false;                                                  // DialogFormSpec::viewStaysLive
		size_t focus = 0;   // a text dialog's field, or a form's widget (an edit)
		bool focusWhole = false;   // the form's edit in focus has its words taken whole: set as the focus comes to an edit that takes them (takeWhole), cleared by a letter
		                           // or a Backspace
		void Edited();                // the form's box in focus has other words now: the edit hook told
		void FocusOn(size_t index);   // a form's focus to that part, its words taken whole when it is an edit that takes them
	};

	// A PART OF THE OPEN WINDOW FOUND BY ITS WORDS (added 2026-12-20 for -keys' press:, tick:, untick: and field:, key_script.h): a script names what it
	// clicks, so a window that moves or grows doesn't send the click elsewhere, and a reader of the script knows what was clicked.
	//   Button: a button or a tab's head, by its words (a message's, a question's and a text window's buttons too);
	//   Check:  a tick box, by its own words, or else by the label BESIDE it (a form draws a box alone and its words as a label to its right);
	//   Field:  a box that takes letters (an edit, or the letters part of a drop-down list that takes them), by the label on its ROW (a text window's
	//           field by its own label).
	// The words are matched in any case, the & mark taken out and the spaces run together: a part whose words are exactly these wins; when none is, the
	// one part whose words START with them, up to the end of a word. A part not shown is never found.
	enum class DialogPartKind
	{
		Button,
		Check,
		Field,
	};

	struct DialogFoundPart
	{
		DialogRect box;        // the part's box, in the screen's pixels (as a press takes them)
		std::string words;     // its words as shown (a tick box's or a field's: its label's)
		bool checked = false;  // a tick box: ticked
		bool enabled = true;   // off parts are found too: a click on one does what a real one does (the window may say why it is off)
	};

	// The part of that kind in the open window with those words (already in lower case, as -keys keeps them). False, with *why saying which parts of that
	// kind the window has, when no window is open, none has the words, or two have them equally
	bool DialogBox_FindPart(InDialog const &box, DialogPartKind kind, std::string const &words, DialogFoundPart *found, std::string *why);
}
