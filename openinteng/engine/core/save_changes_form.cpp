// save_changes_form.cpp: see save_changes_form.h. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.

#include "save_changes_form.h"

#include "all_stock_maps_ui.h"   // AllStockMaps_Wrapped: the dialogs' own word wrap, the one All stock maps' "Save your level first?" uses

namespace
{
	int32_t const kGap = 12;   // between the words and the buttons

	size_t LinesIn(std::string const &text)
	{
		size_t lines = 1;

		for (char c : text)
		{
			lines += (c == '\n') ? 1 : 0;
		}

		return lines;
	}
}

std::string host::SaveChanges_Words(SaveChangesWhen when)
{
	if (when == SaveChangesWhen::LeavingSkyMap)
	{
		return "Save changes?\n\n"
			"The level has changes not saved. Yes saves them now. No leaves Sky Map without saving: the changes stay in the editor, and closing "
			"it asks again. Cancel stays in Sky Map.";
	}

	return "Save changes?\n\n"
		"The level has changes not saved. Yes saves them, then closes. No closes without saving: its changes are lost. Cancel keeps the editor "
		"open.";
}

std::string host::SaveChanges_HeldWords(std::string const &notWritten)
{
	return std::string(kSaveChangesTitle) + "\n\n" + notWritten;
}

std::string host::SaveChanges_HeldAnswers()
{
	// a thing that cannot be written (a row that only tells) is in the list too: "what can be written" is said so that Yes promises nothing more
	return "\nYes writes what can be written, saves the level, then closes. No closes without writing or saving: all of it is lost. Cancel keeps the editor open.";
}

host::DialogFormSpec host::SaveChanges_FormOf(std::string const &text, std::function<int32_t(unsigned char)> const &widthOf, int32_t fontHeight)
{
	// inteng's Yes / No box (dialog_box.cpp OpenConfirm, FUN_00474a40): 400 x 200, the words at 0x12, 0x12 in 0x172 across, buttons 0x32 x 0x10
	// at 0x96 down; with a Cancel a third, the three sit 75, 175 and 275 across, centred (as All stock maps' question). Longer words make the box taller
	// (the buttons go under them), never narrower
	int32_t const lineHeight = fontHeight > 0 ? fontHeight : 15;
	DialogFormSpec spec;

	spec.title = kSaveChangesTitle;
	spec.width = 400;

	DialogWidget words;
	std::string const wrapped = AllStockMaps_Wrapped(text, widthOf, 0x172 - 1);   // drawn from the box's x + 1
	int32_t const wordsHeight = (int32_t)LinesIn(wrapped) * lineHeight;

	words.type = DialogWidgetType::Label;
	words.text = wrapped;
	words.box = { 0x12, 0x12, 0x172, wordsHeight };
	spec.widgets.push_back(words);

	int32_t const under = 0x12 + wordsHeight + kGap;
	int32_t const buttonsAt = under > 0x96 ? under : 0x96;

	struct Press
	{
		char const *text;
		int32_t x;
		int32_t answer;
	};

	for (Press const &press : { Press{ "Yes", 75, kDialogOk }, Press{ "No", 175, kDialogNo }, Press{ "Cancel", 275, kDialogEscape } })
	{
		DialogWidget button;

		button.type = DialogWidgetType::Button;
		button.text = press.text;
		button.answer = press.answer;
		button.box = { press.x, buttonsAt, 0x32, 0x10 };
		spec.widgets.push_back(button);
	}

	spec.height = buttonsAt + 0x32 > 200 ? buttonsAt + 0x32 : 200;
	return spec;
}
