// entry_answers.cpp: one window for a whole entry-point pass (entry_answers.h says what and why). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
#include "entry_answers.h"

namespace host
{
	namespace
	{
		int32_t const kMargin = 0x12;        // inteng's words start 0x12 in from the window's left and top (dialog_box.h, MESSAGE)
		int32_t const kButtonHeight = 0x10;  // inteng's buttons are 0x10 high
		int32_t const kButtonPadding = 16;   // a button is its words' width and 8 pixels each side, at least inteng's 0x32
		int32_t const kButtonGap = 20;       // between two buttons
		int32_t const kGap = 10;             // between the words, the rows and the buttons

		std::string Count(size_t n)
		{
			return std::to_string((unsigned long long)n);
		}

		int32_t WidthOf(std::string const &words, std::function<int32_t(unsigned char)> const &widthOf)
		{
			int32_t width = 0;

			for (char letter : words)
			{
				width += widthOf ? widthOf((unsigned char)letter) : 8;
			}

			return width;
		}

		DialogWidget Label(std::string const &words, int32_t y, int32_t width, int32_t height)
		{
			DialogWidget label;

			label.type = DialogWidgetType::Label;
			label.text = words;
			label.box = DialogRect{ kMargin, y, width, height };
			return label;
		}
	}

	bool EntryAnswers_OneWindow(size_t asks)
	{
		return asks >= 2;
	}

	std::string EntryAnswers_Row(EntryAsk const &ask)
	{
		std::string const why = ask.notTouching && ask.failedToPlace ? "the modules don't touch, and it failed to place"
			: ask.notTouching ? "the modules don't touch"
			: "failed to place";

		return "From " + ask.mainName + " To " + ask.adjacentName + ": " + why;
	}

	std::vector<std::string> EntryAnswers_Lines(std::vector<EntryAsk> const &asks)
	{
		size_t notTouching = 0;
		size_t failed = 0;

		for (EntryAsk const &ask : asks)
		{
			notTouching += ask.notTouching ? 1 : 0;
			failed += ask.failedToPlace ? 1 : 0;
		}

		std::vector<std::string> lines;

		lines.push_back(Count(asks.size()) + " entries need an answer: " + Count(notTouching) + " between modules that don't touch, " + Count(failed) +
			" failed to place in the adjacent module.");
		lines.push_back("Ask one by one: a window for each entry, as inteng asks.");
		lines.push_back("Keep all: nothing is taken out.");
		lines.push_back(notTouching > 0 ? "Take out all: the " + Count(notTouching) + " entries between modules that don't touch are taken out."
			: "Take out all: off, no entry is between modules that don't touch.");
		lines.push_back("A failed entry's point is written all the same, as inteng writes it.");
		return lines;
	}

	DialogFormSpec EntryAnswers_Form(std::vector<EntryAsk> const &asks, std::function<int32_t(unsigned char)> const &widthOf, int32_t fontHeight)
	{
		int32_t const lineHeight = fontHeight > 0 ? fontHeight : 15;
		std::vector<std::string> const lines = EntryAnswers_Lines(asks);
		std::vector<std::string> rows;
		bool anyToTakeOut = false;

		for (size_t i = 0; i < asks.size(); i++)
		{
			anyToTakeOut = anyToTakeOut || asks[i].notTouching;

			if (i < kEntryAnswersMostRows)
			{
				rows.push_back(EntryAnswers_Row(asks[i]));
			}
		}

		if (asks.size() > kEntryAnswersMostRows)
		{
			rows.push_back("... and " + Count(asks.size() - kEntryAnswersMostRows) + " more: every entry is in the editor's log");
		}

		struct Press
		{
			char const *text;
			int32_t answer;
		};

		Press const presses[3] = { { "Ask one by one", kDialogOk }, { "Keep all", kEntryAnswersKeepAll }, { "Take out all", kEntryAnswersTakeOutAll } };
		int32_t buttonWidths[3];
		int32_t buttonsWidth = 0;

		for (int b = 0; b < 3; b++)
		{
			int32_t const width = WidthOf(presses[b].text, widthOf) + kButtonPadding;

			buttonWidths[b] = width > 0x32 ? width : 0x32;
			buttonsWidth += buttonWidths[b] + (b > 0 ? kButtonGap : 0);
		}

		// the window as wide as its longest line, the buttons' row included, and never narrower than inteng's 400
		int32_t widest = buttonsWidth;

		for (std::string const &line : lines)
		{
			int32_t const width = WidthOf(line, widthOf);
			widest = width > widest ? width : widest;
		}

		for (std::string const &row : rows)
		{
			int32_t const width = WidthOf(row, widthOf);
			widest = width > widest ? width : widest;
		}

		DialogFormSpec spec;

		spec.title = "Entry points";
		spec.width = widest + 2 * kMargin > 400 ? widest + 2 * kMargin : 400;
		spec.returnAnswer = kDialogOk;   // Return: Ask one by one, inteng's way

		int32_t const textWidth = spec.width - 2 * kMargin;
		int32_t y = kMargin;

		for (std::string const &line : lines)
		{
			spec.widgets.push_back(Label(line, y, textWidth, lineHeight));
			y += lineHeight;
		}

		y += kGap;

		for (std::string const &row : rows)
		{
			spec.widgets.push_back(Label(row, y, textWidth, lineHeight));
			y += lineHeight;
		}

		y += kGap;

		int32_t x = (spec.width - buttonsWidth) / 2;

		for (int b = 0; b < 3; b++)
		{
			DialogWidget button;

			button.type = DialogWidgetType::Button;
			button.text = presses[b].text;
			button.answer = presses[b].answer;
			button.box = DialogRect{ x, y, buttonWidths[b], kButtonHeight };
			button.enabled = presses[b].answer != kEntryAnswersTakeOutAll || anyToTakeOut;
			spec.widgets.push_back(button);
			x += buttonWidths[b] + kButtonGap;
		}

		int32_t const height = y + kButtonHeight + kMargin + kGap;

		spec.height = height > 200 ? height : 200;
		return spec;
	}

	EntryAnswersChoice EntryAnswers_ChoiceOf(int32_t answer)
	{
		if (answer == kDialogOk)
		{
			return EntryAnswersChoice::AskOneByOne;
		}

		if (answer == kEntryAnswersTakeOutAll)
		{
			return EntryAnswersChoice::TakeOutAll;
		}

		return EntryAnswersChoice::KeepAll;
	}
}
