// host_dialog_box_test: inteng's text boxes' sizes and places (dialog_box.h InDialog::OpenText). Written 2026-11-17 for AVP_OpenInteng (the Strategy box batch,
// Q9c: number boxes 400 x 200 as inteng's). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// ONE field with no label is inteng's FUN_00474170 / FUN_004747f0 / FUN_00474bc0: 400 x 200, the field at 0x1e, 100, 300 x 0x12, Ok at 100, 0x96 and Cancel at 200, 0x96 (0x32 x 0x10).
// Fields with labels are FUN_00474350's: 400 x 250, each field 0x96 wide at 0x1e with its label at 0xbe, the rows 100, 0x7c, 0x94, Ok and Cancel at 0xbe. Both in the middle of the screen.

#include <stdio.h>

#include <string>
#include <vector>

#include "dialog_box.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksFailed += good ? 0 : 1;
}

static bool Is(host::DialogRect const &r, int32_t x, int32_t y, int32_t w, int32_t h)
{
	return r.x == x && r.y == y && r.width == w && r.height == h;
}

static std::string Words(host::DialogRect const &r)
{
	return std::to_string(r.x) + " " + std::to_string(r.y) + " " + std::to_string(r.width) + " " + std::to_string(r.height);
}

int main()
{
	host::DialogRect const screen = { 0, 0, 1008, 729 };
	auto const width = [](std::string const &text) { return (int32_t)text.size() * 8; };

	// one field, no label: inteng's number box
	{
		host::InDialog box;
		host::DialogField field;

		field.text = "0";
		box.OpenText("Select alternate location group number\n(0 means no group)", { field }, screen, width);

		host::DialogRect const w = box.Window();

		Check(w.width == 400 && w.height == 200, "one field with no label: the window is 400 x 200 (0x47419c), it is " + Words(w));
		Check(w.x == (1008 - 400) / 2 && w.y == (729 - 200) / 2, "and in the middle of the screen (FUN_0057c800 0x57c80e), at " + Words(w));
		Check(box.Fields().size() == 1 && Is(box.Fields()[0].edit, w.x + 0x1e, w.y + 100, 300, 0x12), "its field at 0x1e, 100, 300 x 0x12 (0x47420c)" +
			(box.Fields().empty() ? std::string() : ", it is " + Words(box.Fields()[0].edit)));
		Check(box.Buttons().size() == 2 && Is(box.Buttons()[0].box, w.x + 100, w.y + 0x96, 0x32, 0x10) && Is(box.Buttons()[1].box, w.x + 200, w.y + 0x96, 0x32, 0x10),
			"Ok at 100, 0x96 and Cancel at 200, 0x96, 0x32 x 0x10 (0x474248 / 0x474287)" + (box.Buttons().size() < 2 ? std::string() : ", they are " + Words(box.Buttons()[0].box) + " and " + Words(box.Buttons()[1].box)));
		Check(box.TextArea().height == 0x28, "its text area 0x28 high (0x4741d6), it is " + std::to_string(box.TextArea().height));
	}

	// fields with labels: FUN_00474350's box
	{
		host::InDialog box;
		host::DialogField a, b;

		a.label = "x";
		b.label = "y";
		box.OpenText("Two numbers", { a, b }, screen, width);

		host::DialogRect const w = box.Window();

		Check(w.width == 400 && w.height == 0xfa, "fields with labels: the window is 400 x 250 (0x47437c), it is " + Words(w));
		Check(box.Fields().size() == 2 && Is(box.Fields()[0].edit, w.x + 0x1e, w.y + 100, 0x96, 0x12) && Is(box.Fields()[0].labelBox, w.x + 0xbe, w.y + 100, 0x96, 0x12) &&
			Is(box.Fields()[1].edit, w.x + 0x1e, w.y + 0x7c, 0x96, 0x12), "each field 0x96 wide at 0x1e, its label at 0xbe, the rows 100 and 0x7c (0x4743fd / 0x474438 / 0x4744eb)");
		Check(box.Buttons().size() == 2 && box.Buttons()[0].box.y == w.y + 0xbe, "Ok at 0xbe");
	}

	// A LONG COMBO LIST (the owner 11-21: "We can't scroll down to see message 1001..."): the Message window's number list holds the 53 stock messages and the 1001. Opened,
	// every row it draws must lie on the screen, or a person can never press the rows past the screen's foot. The window is the Message window's (strategy_screen.cpp MissionTextWindow:
	// 500 x 400, the number box at 0x1e, 0x24, 300 x 0x12) on a hidden run's 1008 x 729 screen.
	{
		host::InDialog box;
		host::DialogFormSpec spec;
		host::DialogWidget combo;

		spec.width = 500;
		spec.height = 400;
		combo.type = host::DialogWidgetType::Combo;
		combo.box = { 0x1e, 0x24, 300, 0x12 };

		for (int n = 1; n <= 53; n++)
		{
			combo.items.push_back(std::to_string(n));
		}

		combo.items.push_back("1001");
		combo.selected = 12;
		combo.text = "13";
		spec.widgets = { combo };
		box.OpenForm(spec, screen, width);

		host::DialogRect const closed = box.Widgets()[0].box;
		int32_t answer = 0;

		box.Press(closed.x + closed.width - 8, closed.y + closed.height / 2, &answer);   // on its arrow, as a person opens it

		host::DialogWidget const &open = box.Widgets()[0];
		size_t drawn = 0, offScreen = 0;
		std::string firstOff;

		for (size_t row = 0; row < open.items.size(); row++)
		{
			host::DialogRect const r = host::InDialog::ComboRow(open, row);

			if (r.width <= 0 || r.height <= 0)
			{
				continue;   // a row scrolled out of view is not drawn
			}

			drawn++;

			if (r.x < screen.x || r.y < screen.y || r.x + r.width > screen.x + screen.width || r.y + r.height > screen.y + screen.height)
			{
				offScreen++;
				firstOff = firstOff.empty() ? open.items[row] + " at " + Words(r) : firstOff;
			}
		}

		Check(open.listOpen, "a press on the Message number box's arrow opens its list of 54 rows");
		Check(drawn > 0 && offScreen == 0, "every row the open list draws lies on the 1008 x 729 screen, so a person can press it: " + std::to_string(drawn) + " drawn, " +
			std::to_string(offScreen) + " past the screen" + (firstOff.empty() ? std::string() : " (the first: row " + firstOff + ")"));
	}

	// THE LIST THAT SCROLLS (dialog_box.h): the rows a DLL combo's dropped height gives, worked out as Windows does for an 8-point MS Sans Serif dialog
	Check(host::DialogBox_ComboListRows(74) == 7 && host::DialogBox_ComboListRows(81) == 8 && host::DialogBox_ComboListRows(121) == 13,
		"a DLL combo's list shows the rows its resource drops it to: Edit object properties' type list (74 dialog units) 7, its other lists (81) 8, Sound Edit's wav names (121) 13 (they are " +
		std::to_string(host::DialogBox_ComboListRows(74)) + ", " + std::to_string(host::DialogBox_ComboListRows(81)) + ", " + std::to_string(host::DialogBox_ComboListRows(121)) + ")");
	Check(host::DialogBox_ComboListRows(0) == 1 && host::DialogBox_ComboListRows(-5) == 1, "a resource too short for a row still shows one");

	// the Message window's list as strategy_screen.cpp makes it: 54 numbers, 13 rows in view
	{
		host::InDialog box;
		host::DialogFormSpec spec;
		host::DialogWidget combo;
		std::vector<std::string> changes;

		spec.width = 500;
		spec.height = 400;
		combo.type = host::DialogWidgetType::Combo;
		combo.box = { 0x1e, 0x24, 300, 0x12 };
		combo.editable = true;
		combo.listRows = host::DialogBox_ComboListRows(121);

		for (int n = 1; n <= 53; n++)
		{
			combo.items.push_back(std::to_string(n));
		}

		combo.items.push_back("1001");
		combo.selected = 46;   // "47", the number message13 holds
		combo.text = "47";
		spec.widgets = { combo };
		spec.onChange = [&changes](std::vector<host::DialogWidget> &widgets, size_t changed) { changes.push_back(widgets[changed].text); };
		box.OpenForm(spec, screen, width);

		host::DialogRect const closed = box.Widgets()[0].box;
		int32_t answer = 0;
		auto const openIt = [&]() { box.Press(closed.x + closed.width - 8, closed.y + closed.height / 2, &answer); };
		auto const shownRows = [&]()
		{
			std::string words;

			for (size_t row = 0; row < box.Widgets()[0].items.size(); row++)
			{
				if (host::InDialog::ComboRow(box.Widgets()[0], row).width > 0)
				{
					words += (words.empty() ? "" : " ") + box.Widgets()[0].items[row];
				}
			}

			return words;
		};
		auto const rowAt = [&](size_t row) { return host::InDialog::ComboRow(box.Widgets()[0], row); };

		openIt();
		Check(box.ListOpen() && host::InDialog::ComboRowsShown(box.Widgets()[0]) == 13 && host::InDialog::ComboScrolls(box.Widgets()[0]),
			"opened, 13 of the 54 rows are in view, and the list scrolls");
		Check(shownRows() == "42 43 44 45 46 47 48 49 50 51 52 53 1001", "it opens scrolled so the picked row (47) shows, as near the top as the list's end lets it: " + shownRows());
		Check(Is(rowAt(41), closed.x, closed.y + closed.height, 300 - 16, 0x12), "the first row in view sits right under the box, 284 wide: the scroll bar takes the right 16 pixels (it is " +
			Words(rowAt(41)) + ")");

		host::DialogScrollBar const bar = host::InDialog::ComboScrollBar(box.Widgets()[0]);

		Check(Is(bar.column, closed.x + 300 - 16, closed.y + closed.height, 16, 13 * 0x12) && Is(bar.up, bar.column.x, bar.column.y, 16, 0x12) &&
			Is(bar.down, bar.column.x, bar.column.y + 12 * 0x12, 16, 0x12) && bar.thumb.height >= 8 && bar.thumb.y + bar.thumb.height == bar.down.y,
			"the scroll bar: a column beside the 13 rows, an arrow a row high at each end, the thumb at the track's foot (the list is at its end) (column " + Words(bar.column) +
			", thumb " + Words(bar.thumb) + ")");

		// the wheel: 3 rows a notch, toward the top for a delta over 0; it stops at the ends; nothing is picked
		box.Wheel(120);
		Check(rowAt(38).width > 0 && rowAt(51).width == 0 && rowAt(37).width == 0, "a notch of the wheel up scrolls 3 rows: 39 to 51 in view (" + shownRows() + ")");
		box.Wheel(120 * 40);
		Check(rowAt(0).y == closed.y + closed.height && rowAt(13).width == 0, "turned far up, it stops at the first row (" + shownRows() + ")");
		box.Wheel(-60);
		Check(rowAt(0).width == 0 && rowAt(1).width > 0, "half a notch scrolls the one whole row it makes, and keeps the rest (Windows' rule, as Wine's listbox.c writes it) (" + shownRows() + ")");
		box.Wheel(-60);
		Check(rowAt(2).width == 0 && rowAt(3).width > 0, "the other half makes the notch's 3 rows in all (" + shownRows() + ")");
		box.Wheel(-120 * 40);
		Check(rowAt(53).width > 0 && rowAt(53).y + rowAt(53).height <= screen.y + screen.height && box.ListOpen() && box.Widgets()[0].selected == 46,
			"turned far down, it stops with 1001 the last row in view, on the screen; the list stays open and the pick is still 47 (" + shownRows() + ")");

		// a press on a row that was scrolled into view picks THAT row
		host::DialogRect const last = rowAt(53);

		box.Press(last.x + last.width / 2, last.y + last.height / 2, &answer);
		Check(!box.ListOpen() && box.Widgets()[0].selected == 53 && box.Widgets()[0].text == "1001" && changes.size() == 1 && changes[0] == "1001",
			"a press on 1001, scrolled into view, picks it: the box says 1001 and the change hook ran once (it says \"" + box.Widgets()[0].text + "\")");

		// the scroll bar's parts: an arrow a row, the track a page, the list stays open; a press on the thumb does nothing
		openIt();
		Check(rowAt(41).width > 0 && rowAt(53).width > 0, "opened again on 1001: the last 13 rows in view (" + shownRows() + ")");
		host::DialogScrollBar const end = host::InDialog::ComboScrollBar(box.Widgets()[0]);
		box.Press(end.up.x + 8, end.up.y + 8, &answer);
		Check(box.ListOpen() && rowAt(40).width > 0 && rowAt(53).width == 0, "a press on the up arrow scrolls a row, and the list stays open (" + shownRows() + ")");
		host::DialogScrollBar const mid = host::InDialog::ComboScrollBar(box.Widgets()[0]);
		box.Press(mid.column.x + 8, mid.up.y + mid.up.height + 1, &answer);
		Check(box.ListOpen() && rowAt(27).width > 0 && rowAt(26).width == 0, "a press on the track above the thumb scrolls a page, 13 rows (" + shownRows() + ")");
		host::DialogScrollBar const page = host::InDialog::ComboScrollBar(box.Widgets()[0]);
		box.Press(page.thumb.x + 8, page.thumb.y + page.thumb.height / 2, &answer);
		Check(box.ListOpen() && rowAt(27).width > 0 && rowAt(26).width == 0, "a press on the thumb does nothing (it isn't dragged)");
		box.Press(page.down.x + 8, page.down.y + 8, &answer);
		Check(box.ListOpen() && rowAt(28).width > 0 && rowAt(27).width == 0, "a press on the down arrow scrolls a row (" + shownRows() + ")");

		// the keys: Home and End, the arrows, Page Up and Down move the row the keys are on and bring it into view; Return picks it and closes the list only; Escape closes it only
		box.ListKey(host::DialogListKey::Home);
		Check(box.Widgets()[0].listLit == 0 && rowAt(0).y == closed.y + closed.height, "Home: the first row, at the top");
		box.ListKey(host::DialogListKey::PageDown);
		Check(box.Widgets()[0].listLit == 12 && rowAt(0).width > 0, "Page Down: the rows in view less one on (row 12), still in view (" + shownRows() + ")");
		box.ListKey(host::DialogListKey::Down);
		Check(box.Widgets()[0].listLit == 13 && rowAt(13).width > 0 && rowAt(0).width == 0, "Down past the last row in view scrolls a row (" + shownRows() + ")");
		box.ListKey(host::DialogListKey::End);
		Check(box.Widgets()[0].listLit == 53 && rowAt(53).width > 0, "End: 1001, in view");
		box.ListKey(host::DialogListKey::Up);
		box.ListKey(host::DialogListKey::PageUp);
		Check(box.Widgets()[0].listLit == 40 && rowAt(40).width > 0, "Up, then Page Up: row 40, in view (" + shownRows() + ")");
		Check(box.ListReturn() && !box.ListOpen() && box.IsOpen() && box.Widgets()[0].text == "41" && changes.size() == 2,
			"Return picks the row the keys are on (41) and closes the list; the dialog stays open");
		openIt();
		box.ListKey(host::DialogListKey::Home);
		Check(box.ListEscape() && !box.ListOpen() && box.IsOpen() && box.Widgets()[0].text == "41" && changes.size() == 2, "Escape closes the list only: nothing picked, the dialog open");
		Check(!box.ListReturn() && !box.ListEscape() && !box.Wheel(120) && !box.ListKey(host::DialogListKey::Down), "with no list open, none of them takes anything");
	}

	// a short list is as it was: every row, as wide as the box, no scroll bar
	{
		host::InDialog box;
		host::DialogFormSpec spec;
		host::DialogWidget combo;

		combo.type = host::DialogWidgetType::Combo;
		combo.box = { 0x1e, 0x24, 200, 0x12 };
		combo.items = { "Random", "Original", "Marine" };
		combo.listRows = host::DialogBox_ComboListRows(81);
		spec.widgets = { combo };
		box.OpenForm(spec, screen, width);

		int32_t answer = 0;
		host::DialogRect const closed = box.Widgets()[0].box;

		box.Press(closed.x + 4, closed.y + 4, &answer);
		Check(box.ListOpen() && !host::InDialog::ComboScrolls(box.Widgets()[0]) && host::InDialog::ComboScrollBar(box.Widgets()[0]).column.width == 0 &&
			Is(host::InDialog::ComboRow(box.Widgets()[0], 2), closed.x, closed.y + 3 * 0x12, 200, 0x12), "a list of 3 under its 8 rows: all 3 in view, as wide as the box, no scroll bar");
		Check(box.ListOpen() && box.Widgets()[0].listLit == -1, "nothing picked yet: no row lit as it opens");
		box.ListKey(host::DialogListKey::Down);
		Check(box.Widgets()[0].listLit == 0, "Down lights the first row");
	}

	// A BOX NOT SHOWN TAKES NO LETTERS (added 2026-12-06 for the AvP port, from a review of the Environment Settings window's tabs): a window may open on a page whose
	// boxes come after hidden ones (refused once, the window opens again on the sun's STAR tab, the boxes of its own tab hidden before them), and a hook may hide the box
	// in focus (a pick on the STAR tab hides the rows that no longer apply). A letter or a Backspace there would change a number no one can see, and OK would write it
	{
		host::InDialog box;
		host::DialogFormSpec spec;
		host::DialogWidget hidden, shown, tick;

		spec.width = 500;
		spec.height = 400;
		hidden.type = host::DialogWidgetType::Edit;
		hidden.box = { 0x1e, 0x24, 100, 0x12 };
		hidden.text = "50";
		hidden.visible = false;
		shown = hidden;
		shown.box.y = 0x50;
		shown.text = "120";
		shown.visible = true;
		tick.type = host::DialogWidgetType::Check;
		tick.box = { 0x1e, 0x80, 100, 0x12 };
		spec.widgets = { hidden, shown, tick };
		spec.onCheck = [](std::vector<host::DialogWidget> &widgets, size_t) { widgets[1].visible = false; };   // the tick hides the box shown
		box.OpenForm(spec, screen, width);

		Check(box.Focus() == 1, "the window opens with the focus on the first box shown, not on a hidden one before it (the focus is on part " + std::to_string(box.Focus()) + ")");
		box.Backspace();
		box.Type('9');
		Check(box.Widgets()[0].text == "50" && box.Widgets()[1].text == "129", "Backspace and a letter change the box shown, 120 to 129, and not the hidden one (they read \"" +
			box.Widgets()[0].text + "\" and \"" + box.Widgets()[1].text + "\")");

		int32_t answer = 0;
		host::DialogRect const at = box.Widgets()[2].box;

		box.Press(at.x + 4, at.y + 4, &answer);
		Check(!box.Widgets()[1].visible && box.Widgets()[2].checked, "a press on the tick runs its hook, which hides the box in focus");
		box.Backspace();
		box.Type('7');
		Check(box.Widgets()[1].text == "129" && box.Widgets()[0].text == "50", "then Backspace and a letter change nothing: the box in focus isn't shown (they read \"" +
			box.Widgets()[0].text + "\" and \"" + box.Widgets()[1].text + "\")");
	}

	// THE EDIT HOOK (added 2026-12-30 for the AvP port, a planet's ring following its numbers as they are typed): told once for each letter and each Backspace that
	// changed a box, with the box's number and its new words in place; not for one that changed nothing (a full box, an empty one); gone when the window closes
	{
		host::InDialog box;
		host::DialogFormSpec spec;
		host::DialogWidget label, whole, plain;
		std::vector<std::string> told;

		spec.width = 500;
		spec.height = 400;
		label.type = host::DialogWidgetType::Label;
		label.box = { 0x1e, 0x10, 100, 0x12 };
		whole.type = plain.type = host::DialogWidgetType::Edit;
		whole.box = { 0x1e, 0x24, 100, 0x12 };
		whole.text = "100";
		whole.takeWhole = true;
		plain.box = { 0x1e, 0x50, 100, 0x12 };
		plain.text = "7";
		plain.most = 2;
		spec.widgets = { label, whole, plain };
		spec.onEdit = [&told](std::vector<host::DialogWidget> &widgets, size_t index)
		{
			told.push_back(std::to_string(index) + "=" + widgets[index].text);
			widgets[0].text = "seen " + widgets[index].text;   // a hook may change another part in place
			widgets[index == 1 ? 2 : 1].text = index == 1 ? "7" : "100";   // and another box: words the program puts in call no hook, so it can't go round and round
		};
		box.OpenForm(spec, screen, width);

		box.Type('2');         // the words taken whole: replaced
		box.Type('5');
		box.NextField();
		box.Type('8');
		box.Type('9');         // the box is full: nothing changes
		box.Backspace();
		box.Backspace();
		box.Backspace();       // empty already
		box.NextField();
		box.Backspace();       // taken whole again: emptied

		std::vector<std::string> const want = { "1=2", "1=25", "2=78", "2=7", "2=", "1=" };
		std::string all;

		for (std::string const &one : told)
		{
			all += one + " ";
		}

		Check(told == want, "the edit hook is told of each change of a box and of nothing else (it was told " + all + ")");
		Check(box.Widgets()[0].text == "seen ", "and a part it changed is changed");
		box.Close();
		spec.onEdit = nullptr;
		box.OpenForm(spec, screen, width);
		box.Type('4');
		Check(told.size() == want.size(), "a window closed keeps no hook for the next one");
		Check(box.Widgets()[1].text == "4" && box.Widgets()[2].text == "7", "and a window with no hook takes its letters as before");
		box.Backspace();
		Check(box.Widgets()[1].text.empty(), "and its Backspace");
	}

	// a list with no resource of its own never runs past the screen's foot: inteng's own 640 x 480, the box near the foot
	{
		host::InDialog box;
		host::DialogFormSpec spec;
		host::DialogWidget combo;
		host::DialogRect const small = { 0, 0, 640, 480 };

		spec.width = 500;
		spec.height = 400;
		combo.type = host::DialogWidgetType::Combo;
		combo.box = { 0x1e, 300, 200, 0x12 };

		for (int n = 0; n < 40; n++)
		{
			combo.items.push_back("row " + std::to_string(n));
		}

		spec.widgets = { combo };
		box.OpenForm(spec, small, width);

		int32_t answer = 0;
		host::DialogRect const closed = box.Widgets()[0].box;
		size_t const fit = (size_t)((480 - (closed.y + closed.height)) / 0x12);

		box.Press(closed.x + 4, closed.y + 4, &answer);
		Check(host::InDialog::ComboRowsShown(box.Widgets()[0]) == fit && host::InDialog::ComboRow(box.Widgets()[0], fit - 1).y + 0x12 <= 480,
			"with no rows of its own, the list shows the " + std::to_string(fit) + " rows between its box and the screen's foot, and scrolls (it shows " +
			std::to_string(host::InDialog::ComboRowsShown(box.Widgets()[0])) + ")");
	}

	// A PICTURE (the Fast Files window's two pictures, 2026-12-18): a framed box that is shown, never pressed. A press on it answers nothing and changes nothing; a press on the
	// button beside it answers its number. Its box is put from the window's top left, as every part's is
	{
		host::InDialog box;
		host::DialogFormSpec spec;
		host::DialogWidget picture, button;

		spec.width = 300;
		spec.height = 200;
		picture.type = host::DialogWidgetType::Picture;
		picture.box = { 10, 10, 100, 100 };
		picture.picture = 7;
		button.type = host::DialogWidgetType::Button;
		button.text = "Use left";
		button.answer = 11;
		button.box = { 10, 120, 100, 22 };
		spec.widgets = { picture, button };
		box.OpenForm(spec, screen, width);

		host::DialogRect const p = box.Widgets()[0].box;
		host::DialogRect const q = box.Widgets()[1].box;
		host::DialogRect const w = box.Window();
		int32_t answer = 0;

		Check(p.x == w.x + 10 && p.y == w.y + 10 && p.width == 100 && p.height == 100, "a picture's box is put from the window's top left, as every part's is");
		Check(!box.Press(p.x + 50, p.y + 50, &answer) && answer == 0 && box.IsOpen() && box.Widgets()[0].picture == 7, "a press on a picture answers nothing and leaves it as it was");
		Check(box.Press(q.x + 5, q.y + 5, &answer) && answer == 11, "a press on the button beside it answers the button's number");
	}

	// A PART OF THE OPEN WINDOW BY ITS WORDS (DialogBox_FindPart, for -keys' press:, tick:, untick: and field:): a form laid out as Shape Mode's slicer is,
	// labels from the window's edge to the field, tick boxes drawn alone with their words as a label beside them
	{
		host::InDialog box;
		host::DialogFormSpec spec;
		auto label = [](std::string const &text, int32_t x, int32_t y, int32_t w) { host::DialogWidget l; l.type = host::DialogWidgetType::Label; l.text = text; l.box = { x, y, w, 18 }; return l; };
		auto edit = [](std::string const &text, int32_t y) { host::DialogWidget e; e.type = host::DialogWidgetType::Edit; e.text = text; e.box = { 372, y - 2, 96, 20 }; return e; };
		auto tick = [](bool on, int32_t x, int32_t y) { host::DialogWidget c; c.type = host::DialogWidgetType::Check; c.checked = on; c.box = { x, y, 12, 12 }; return c; };
		auto button = [](std::string const &text, int32_t x) { host::DialogWidget b; b.type = host::DialogWidgetType::Button; b.text = text; b.answer = 10; b.box = { x, 392, 90, 22 }; return b; };

		spec.title = "Shape Mode: slice the shape";
		spec.width = 480;
		spec.height = 432;
		spec.widgets = { label("Pieces (2 to 100):", 12, 62, 456), edit("16", 62), label("Seed, chooses the planes (0 to 4294967295):", 12, 92, 456), edit("1", 92),
			tick(false, 12, 186), label("Close each cut with caps", 30, 183, 438), tick(true, 30, 206), label("Close an open shape's cuts too (fill each cut's outline)", 48, 203, 420),
			button("Slice", 12), button("Another seed", 112), button("&Close", 378), tick(false, 12, 236), label("The solid is the hull (for rocks)", 30, 233, 438) };
		spec.widgets[10].answer = 1;
		box.OpenForm(spec, screen, width);

		host::DialogFoundPart part;
		std::string why;
		std::vector<host::DialogWidget> const &w = box.Widgets();

		// (each call made before its Check, so the words a check prints are the call's own: a function's arguments are worked out in no set order)
		bool found = host::DialogBox_FindPart(box, host::DialogPartKind::Field, "pieces", &part, &why);

		Check(found && Is(part.box, w[1].box.x, w[1].box.y, 96, 20) && part.words == "Pieces (2 to 100):", "field: \"pieces\" is the box on the row whose label starts with Pieces");
		Check(host::DialogBox_FindPart(box, host::DialogPartKind::Field, "seed", &part, &why) && Is(part.box, w[3].box.x, w[3].box.y, 96, 20), "field: \"seed\" is the second box");
		Check(host::DialogBox_FindPart(box, host::DialogPartKind::Check, "close an open shape's cuts too", &part, &why) && Is(part.box, w[6].box.x, w[6].box.y, 12, 12) && part.checked,
			"tick: finds the box by the label beside it, and says it is ticked");
		Check(host::DialogBox_FindPart(box, host::DialogPartKind::Check, "close each cut with caps", &part, &why) && Is(part.box, w[4].box.x, w[4].box.y, 12, 12) && !part.checked,
			"the other box by its own label, not ticked");
		found = host::DialogBox_FindPart(box, host::DialogPartKind::Check, "close", &part, &why);
		Check(!found && why.find("2 tick boxes have the words \"close\"") != std::string::npos && why.find("\"close each cut with caps\"") != std::string::npos &&
			why.find("\"close an open shape's cuts too") != std::string::npos && why.find("hull") == std::string::npos,
			"two boxes whose words start with \"close\": refused, the two named and not the third box (" + why + ")");
		found = host::DialogBox_FindPart(box, host::DialogPartKind::Check, "open", &part, &why);
		Check(!found && why.find("none of the window's tick boxes") != std::string::npos && why.find("hull") != std::string::npos,
			"no box has the words: every box of the window named (" + why + ")");
		Check(host::DialogBox_FindPart(box, host::DialogPartKind::Button, "close", &part, &why) && Is(part.box, w[10].box.x, w[10].box.y, 90, 22),
			"press: \"close\" is the Close button (its & mark taken out), not a box whose label starts with Close");
		Check(host::DialogBox_FindPart(box, host::DialogPartKind::Button, "slice", &part, &why) && Is(part.box, w[8].box.x, w[8].box.y, 90, 22), "press: \"slice\" is Slice, not Another seed");
		found = host::DialogBox_FindPart(box, host::DialogPartKind::Button, "sli", &part, &why);
		Check(!found && why.find("none of the window's buttons") != std::string::npos && why.find("\"another seed\"") != std::string::npos,
			"a word's start that stops inside a word finds nothing, and the window's buttons are named (" + why + ")");
		Check(!host::DialogBox_FindPart(box, host::DialogPartKind::Button, "pieces", &part, &why), "press: never takes a label");
		Check(host::DialogBox_FindPart(box, host::DialogPartKind::Button, "another", &part, &why) && Is(part.box, w[9].box.x, w[9].box.y, 90, 22), "a button by its first word");
		box.Close();
		Check(!host::DialogBox_FindPart(box, host::DialogPartKind::Button, "close", &part, &why) && why == "no window of ours is open", "no window open: refused, said");
	}

	// a question's buttons and a text window's fields (labels to their right, as inteng's text window puts them)
	{
		host::InDialog box;
		host::DialogFoundPart part;
		std::string why;

		box.OpenConfirm("Delete it?", screen, width);
		Check(host::DialogBox_FindPart(box, host::DialogPartKind::Button, "yes", &part, &why) && Is(part.box, box.Buttons()[0].box.x, box.Buttons()[0].box.y, box.Buttons()[0].box.width,
			box.Buttons()[0].box.height), "press: \"yes\" is a question's Yes");
		Check(!host::DialogBox_FindPart(box, host::DialogPartKind::Check, "yes", &part, &why) && why == "the window has no tick boxes", "a question has no tick boxes: said");

		host::DialogField a, b;

		a.label = "Width";
		b.label = "Height";
		box.OpenText("Size", { a, b }, screen, width);
		Check(host::DialogBox_FindPart(box, host::DialogPartKind::Field, "height", &part, &why) && Is(part.box, box.Fields()[1].edit.x, box.Fields()[1].edit.y, box.Fields()[1].edit.width,
			box.Fields()[1].edit.height), "field: \"height\" is the text window's second field");
	}

	// WORDS LONGER THAN THE WORDS AREA (2026-12-21: Quit's "the level was not saved" box, whose reason holds a file's name): every line drawn, one line height apart from
	// the area's top, ends above the buttons and inside the window, and no line is wider than the area. The line is 15 pixels (kPanelPassLineHeight, the dialogs' line
	// when inteng's font isn't loaded), the letters 8 wide (this test's width)
	{
		int32_t const lineHeight = 15;
		std::string const name(120, 'n');   // a long file name: one word, wider than the whole area
		std::string const reason = "the level file was changed on disk by another program since it was opened, so it is not written over: " + name + ".rif (the file is as it was)";
		std::string const quitWords = "The editor stays open because the level was not saved: " + reason + ". To leave without saving: close the window, then No";

		// every line's foot against the buttons' top and the window's foot, and every line's width against the area's
		auto const fits = [&](host::InDialog const &box, std::string *how)
		{
			int64_t const foot = (int64_t)box.TextArea().y + (int64_t)box.Lines().size() * lineHeight;
			int64_t buttonsTop = (int64_t)box.Window().y + box.Window().height;
			int32_t widest = 0;

			for (host::DialogButton const &b : box.Buttons())
			{
				buttonsTop = b.box.y < buttonsTop ? b.box.y : buttonsTop;
			}

			for (std::string const &line : box.Lines())
			{
				widest = width(line) > widest ? width(line) : widest;
			}

			*how = std::to_string(box.Lines().size()) + " lines, their foot at " + std::to_string(foot) + ", the buttons' top at " + std::to_string(buttonsTop) + ", the window " +
				Words(box.Window()) + ", the widest line " + std::to_string(widest) + " of " + std::to_string(box.TextArea().width);
			return foot <= buttonsTop && widest <= box.TextArea().width && box.Window().y >= screen.y && (int64_t)box.Window().y + box.Window().height <= (int64_t)screen.y + screen.height;
		};
		std::string how;

		host::InDialog message;
		message.OpenMessage(quitWords, screen, width);
		bool const messageFits = fits(message, &how);
		Check(messageFits, "a message longer than its area: every line above Ok and inside the window, none wider than the area (" + how + ")");

		host::InDialog question;
		question.OpenConfirm(quitWords + " " + quitWords, screen, width);
		bool const questionFits = fits(question, &how);
		Check(questionFits, "a question twice as long: every line above Yes and No and inside the window (" + how + ")");

		// the words inteng's own boxes hold keep inteng's box: 400 x 200, the area 100 high, Ok at 200, 0x96
		host::InDialog shortOne;
		shortOne.OpenMessage("Please select an object first", screen, width);
		Check(shortOne.Window().width == 400 && shortOne.Window().height == 200 && shortOne.TextArea().height == 100 && shortOne.Buttons().size() == 1 &&
			Is(shortOne.Buttons()[0].box, shortOne.Window().x + 200, shortOne.Window().y + 0x96, 0x32, 0x10) && !shortOne.WordsCut(),
			"words that fit keep inteng's box (400 x 200, the area 100 high, Ok at 200, 0x96), it is " + Words(shortOne.Window()));

		// words no screen can hold (HOSTILE: a name from a level's path can be of any length): the box stops at the screen, the lines that don't fit are left out, the last
		// line shown says so, and WordsCut() tells the caller to write the whole words in the log
		host::InDialog huge;
		huge.OpenMessage("Not saved: " + std::string(100000, 'r') + " and more words after it", screen, width);
		bool const hugeFits = fits(huge, &how);
		Check(hugeFits && huge.WordsCut() && !huge.Lines().empty() && huge.Lines().back() == "(the rest of the words is in the editor's log)",
			"words longer than the screen holds: the box stops at the screen, the last line says the rest is in the log (" + how + ")");

		// THE LONGEST WORDS A REAL SAVE GIVES QUIT: a replace that failed partway names four files (level_save.cpp, AfterAFailedReplace), and the box cuts each path to its
		// name. A level file's path is at most 243 letters (the save refuses a longer one), so in a folder like "C:\a\" its name is up to 238 letters with ".rif"
		std::string const most = std::string(234, 'n') + ".rif";
		std::string const replaceWords = "The editor stays open because the level was not saved: NOTHING was deleted (Windows error 1177): the level file is not there: " + most +
			"; this save is in " + most + ".saving; the level as it was before this save is in " + most + ".bak.saving; keep the one you want as " + most +
			" (the level file could not be replaced, and nothing was deleted). To leave without saving: close the window, then No";
		host::InDialog longest;
		longest.OpenMessage(replaceWords, screen, width);
		bool const longestFits = fits(longest, &how);
		Check(longestFits && !longest.WordsCut(), "the longest words a real save gives, on a 1008 x 729 screen: every word shown, above Ok, inside the screen (" + how + ")");

		// the same words on a 640 x 480 screen: the box stops at the screen and says the rest is in the log
		host::DialogRect const small = {0, 0, 640, 480};
		longest.OpenMessage(replaceWords, small, width);
		bool const smallFits = fits(longest, &how) && (int64_t)longest.Window().y + longest.Window().height <= small.height;
		Check(smallFits && longest.WordsCut() && longest.Lines().back() == "(the rest of the words is in the editor's log)",
			"the same words on a 640 x 480 screen: the box stops at the screen, the last line says the rest is in the log (" + how + ")");

		// a message that grew, then a short one in the same box: inteng's box again, nothing cut
		huge.OpenMessage("Done", screen, width);
		Check(huge.Window().height == 200 && huge.Buttons().size() == 1 && huge.Buttons()[0].box.y == huge.Window().y + 0x96 && !huge.WordsCut(),
			"the same box opened again with short words is inteng's 400 x 200 again, nothing cut, it is " + Words(huge.Window()));
	}

	printf("%s\n", checksFailed ? "SOME CHECKS FAILED" : "ALL CHECKS PASSED");
	return checksFailed ? 1 : 0;
}
