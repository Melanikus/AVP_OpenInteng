// host_entry_answers_test.cpp: one window for a whole entry-point pass (openinteng/modes/adjacent-modules/entry_answers.h; issue #199). Written 2026-12-21 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//   (1) when the one window comes first: from two entries on; one entry keeps inteng's own window; none puts up nothing;
//   (2) the rows' words, for each reason and for both;
//   (3) the window for Genshd1's Exit + New Adjacencies (22 entries: 4 failed, 17 don't touch, 1 failed, in that order): its words with the counts, 22 rows in the
//       pass's order, three buttons side by side under the last row and inside the window, Take out all on, and Return answering Ask one by one;
//   (4) a long pass: 24 rows and one row with how many more, the window growing to hold them;
//   (5) only failed entries: Take out all is off and the words say why;
//   (6) the answers read as choices: Ask one by one, Keep all, Take out all; Escape and anything else is Keep all (nothing taken out);
//   (7) HOSTILE: a crafted level's names make a row far wider than the screen: the window is held to the screen's width, every line fits it ("..." where cut), and
//       the three buttons stay inside;
//   (8) a screen too short for the rows: fewer are listed, the last says how many more, and the window fits the screen's height;
//   (9) HOSTILE: a crafted level's 300,000 entries: the log gets the count, 2,000 rows and one line for the rest, not a line each.
// The program gives back a non-zero result if any check failed.
#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "entry_answers.h"

static int checks = 0;
static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static host::EntryAsk Ask(char const *from, char const *to, bool notTouching, bool failedToPlace)
{
	host::EntryAsk ask;

	ask.mainName = from;
	ask.adjacentName = to;
	ask.notTouching = notTouching;
	ask.failedToPlace = failedToPlace;
	return ask;
}

static std::vector<host::DialogWidget> PartsOf(host::DialogFormSpec const &spec, host::DialogWidgetType type)
{
	std::vector<host::DialogWidget> parts;

	for (host::DialogWidget const &w : spec.widgets)
	{
		if (w.type == type)
		{
			parts.push_back(w);
		}
	}

	return parts;
}

static int32_t EightWide(unsigned char)
{
	return 8;
}

int main()
{
	// ---- (1) WHEN THE ONE WINDOW COMES FIRST
	Check(!host::EntryAnswers_OneWindow(0), "(1) no entry: no window");
	Check(!host::EntryAnswers_OneWindow(1), "(1) one entry: inteng's own window, as before");
	Check(host::EntryAnswers_OneWindow(2) && host::EntryAnswers_OneWindow(22) && host::EntryAnswers_OneWindow(900), "(1) two entries and more: the one window");

	// ---- (2) THE ROWS
	Check(host::EntryAnswers_Row(Ask("apcend", "proplant", true, false)) == "From apcend To proplant: the modules don't touch", "(2) don't touch");
	Check(host::EntryAnswers_Row(Ask("space07", "MOD-03", false, true)) == "From space07 To MOD-03: failed to place", "(2) failed to place");
	Check(host::EntryAnswers_Row(Ask("a", "b", true, true)) == "From a To b: the modules don't touch, and it failed to place", "(2) both reasons");

	// ---- (3) GENSHD1'S EXIT + NEW ADJACENCIES: 22 entries
	{
		std::vector<host::EntryAsk> asks;

		for (int i = 0; i < 4; i++)
		{
			asks.push_back(Ask("failedA", "x", false, true));
		}

		for (int i = 0; i < 17; i++)
		{
			asks.push_back(Ask("strwll01", "opsstr01", true, false));
		}

		asks.push_back(Ask("failedB", "y", false, true));

		host::DialogFormSpec const spec = host::EntryAnswers_Form(asks, EightWide, 15, 0, 0);
		std::vector<host::DialogWidget> const labels = PartsOf(spec, host::DialogWidgetType::Label);
		std::vector<host::DialogWidget> const buttons = PartsOf(spec, host::DialogWidgetType::Button);
		std::vector<std::string> const lines = host::EntryAnswers_Lines(asks);

		Check(spec.title == "Entry points", "(3) the window's title");
		Check(lines.size() == 5 && lines[0] == "22 entries need an answer: 17 between modules that don't touch, 5 failed to place in the adjacent module.", "(3) the first line counts them: " + (lines.empty() ? std::string() : lines[0]));
		Check(lines.size() == 5 && lines[3] == "Take out all: the 17 entries between modules that don't touch are taken out.", "(3) Take out all says how many");
		Check(labels.size() == lines.size() + 22, "(3) the words and 22 rows: " + std::to_string((unsigned long long)labels.size()) + " labels");
		Check(labels.size() == lines.size() + 22 && labels[lines.size()].text == "From failedA To x: failed to place" && labels[lines.size() + 4].text == "From strwll01 To opsstr01: the modules don't touch" &&
			labels.back().text == "From failedB To y: failed to place", "(3) the rows in the pass's order");

		bool rowsGoDown = true;

		for (size_t i = 1; i < labels.size(); i++)
		{
			rowsGoDown = rowsGoDown && labels[i].box.y > labels[i - 1].box.y && labels[i].box.x + labels[i].box.width <= spec.width;
		}

		Check(rowsGoDown, "(3) each line under the one before, inside the window");
		Check(buttons.size() == 3 && buttons[0].text == "Ask one by one" && buttons[1].text == "Keep all" && buttons[2].text == "Take out all", "(3) three buttons, in this order");
		Check(buttons.size() == 3 && buttons[0].answer == host::kDialogOk && buttons[1].answer == host::kEntryAnswersKeepAll && buttons[2].answer == host::kEntryAnswersTakeOutAll,
			"(3) each button's answer");
		Check(buttons.size() == 3 && buttons[0].enabled && buttons[1].enabled && buttons[2].enabled, "(3) all three on");
		Check(buttons.size() == 3 && buttons[0].box.y == buttons[1].box.y && buttons[1].box.y == buttons[2].box.y && buttons[0].box.y > labels.back().box.y + labels.back().box.height - 1,
			"(3) the buttons side by side, under the last row");
		Check(buttons.size() == 3 && buttons[0].box.x >= 0 && buttons[0].box.x + buttons[0].box.width < buttons[1].box.x && buttons[1].box.x + buttons[1].box.width < buttons[2].box.x &&
			buttons[2].box.x + buttons[2].box.width <= spec.width && buttons[2].box.y + buttons[2].box.height <= spec.height, "(3) the buttons apart from each other and inside the window");
		Check(buttons.size() == 3 && buttons[0].box.width >= 14 * 8 && buttons[0].box.width >= 0x32, "(3) a button holds its words (Ask one by one: 14 letters)");
		Check(spec.width >= 400 && spec.height >= 200, "(3) at least inteng's 400 x 200: " + std::to_string((long long)spec.width) + " x " + std::to_string((long long)spec.height));
		Check(spec.returnAnswer == host::kDialogOk, "(3) Return answers Ask one by one (inteng's way)");
	}

	// ---- (4) A LONG PASS: 300 entries
	{
		std::vector<host::EntryAsk> asks(300, Ask("a-module-with-a-long-name", "another-module-with-a-long-name", true, false));
		host::DialogFormSpec const spec = host::EntryAnswers_Form(asks, EightWide, 15, 0, 0);
		std::vector<host::DialogWidget> const labels = PartsOf(spec, host::DialogWidgetType::Label);
		size_t const lines = host::EntryAnswers_Lines(asks).size();

		Check(labels.size() == lines + host::kEntryAnswersMostRows + 1, "(4) 24 rows and one more line: " + std::to_string((unsigned long long)labels.size()) + " labels");
		Check(!labels.empty() && labels.back().text == "... and 276 more: every entry is in the editor's log", "(4) the last row says how many more: " + (labels.empty() ? std::string() : labels.back().text));

		int32_t const longest = (int32_t)host::EntryAnswers_Row(asks[0]).size() * 8;

		Check(spec.width >= longest + 2 * 0x12, "(4) the window grows to hold the longest row: " + std::to_string((long long)spec.width));
	}

	// ---- (5) ONLY FAILED ENTRIES: nothing to take out
	{
		std::vector<host::EntryAsk> const asks = { Ask("a", "b", false, true), Ask("c", "d", false, true) };
		host::DialogFormSpec const spec = host::EntryAnswers_Form(asks, EightWide, 15, 0, 0);
		std::vector<host::DialogWidget> const buttons = PartsOf(spec, host::DialogWidgetType::Button);
		std::vector<std::string> const lines = host::EntryAnswers_Lines(asks);

		Check(buttons.size() == 3 && buttons[0].enabled && buttons[1].enabled && !buttons[2].enabled, "(5) Take out all is off, the other two on");
		Check(lines.size() == 5 && lines[3] == "Take out all: off, no entry is between modules that don't touch.", "(5) the words say why it is off");
	}

	// ---- (6) THE ANSWERS
	Check(host::EntryAnswers_ChoiceOf(host::kDialogOk) == host::EntryAnswersChoice::AskOneByOne, "(6) Ask one by one (and Return)");
	Check(host::EntryAnswers_ChoiceOf(host::kEntryAnswersKeepAll) == host::EntryAnswersChoice::KeepAll, "(6) Keep all");
	Check(host::EntryAnswers_ChoiceOf(host::kEntryAnswersTakeOutAll) == host::EntryAnswersChoice::TakeOutAll, "(6) Take out all");
	Check(host::EntryAnswers_ChoiceOf(host::kDialogEscape) == host::EntryAnswersChoice::KeepAll, "(6) Escape is Keep all: nothing taken out");
	Check(host::EntryAnswers_ChoiceOf(host::kDialogNo) == host::EntryAnswersChoice::KeepAll && host::EntryAnswers_ChoiceOf(-7) == host::EntryAnswersChoice::KeepAll &&
		host::EntryAnswers_ChoiceOf(0) == host::EntryAnswersChoice::KeepAll, "(6) any other answer is Keep all");

	// ---- (7) HOSTILE: TWO 63-LETTER NAMES AND BOTH REASONS, ON A 1280 x 720 SCREEN (a row of about 185 letters, about 1,480 pixels)
	{
		std::string const longName(63, 'n');
		std::vector<host::EntryAsk> const asks = { Ask(longName.c_str(), longName.c_str(), true, true), Ask("a", "b", true, false) };
		host::DialogFormSpec const spec = host::EntryAnswers_Form(asks, EightWide, 15, 1280, 720);
		std::vector<host::DialogWidget> const labels = PartsOf(spec, host::DialogWidgetType::Label);
		std::vector<host::DialogWidget> const buttons = PartsOf(spec, host::DialogWidgetType::Button);
		bool allFit = true;

		for (host::DialogWidget const &label : labels)
		{
			allFit = allFit && (int32_t)label.text.size() * 8 <= spec.width - 2 * 0x12;
		}

		Check(host::EntryAnswers_Row(asks[0]).size() * 8 > 1280, "(7) the whole row is wider than the screen: " + std::to_string((unsigned long long)host::EntryAnswers_Row(asks[0]).size() * 8) + " pixels");
		Check(spec.width <= 1280 && (1280 - spec.width) / 2 >= 0, "(7) the window is no wider than the screen, so it is put on it: " + std::to_string((long long)spec.width));
		Check(allFit, "(7) every line fits the window");
		Check(labels.size() == 5 + 2 && labels[5].text.size() > 3 && labels[5].text.compare(labels[5].text.size() - 3, 3, "...") == 0 &&
			labels[5].text.compare(0, 8, "From nnn") == 0, "(7) the long row is cut with \"...\": " + (labels.size() > 5 ? labels[5].text.substr(0, 40) : std::string()));
		Check(labels.size() == 7 && labels[6].text == "From a To b: the modules don't touch", "(7) a short row is whole");
		Check(buttons.size() == 3 && buttons[0].box.x >= 0 && buttons[2].box.x + buttons[2].box.width <= spec.width, "(7) the three buttons are inside the window, Take out all too");
	}

	// ---- (8) A SCREEN 300 HIGH: Genshd1's 22 entries do not all fit
	{
		std::vector<host::EntryAsk> const asks(22, Ask("strwll01", "opsstr01", true, false));
		host::DialogFormSpec const spec = host::EntryAnswers_Form(asks, EightWide, 15, 1280, 300);
		std::vector<host::DialogWidget> const labels = PartsOf(spec, host::DialogWidgetType::Label);
		std::vector<host::DialogWidget> const buttons = PartsOf(spec, host::DialogWidgetType::Button);

		Check(spec.height <= 300, "(8) the window fits the screen's height: " + std::to_string((long long)spec.height));
		Check(labels.size() > 6 && labels.size() < 5 + 22 && labels.back().text == "... and " + std::to_string((unsigned long long)(22 - (labels.size() - 6))) + " more: every entry is in the editor's log",
			"(8) fewer rows, and the last says how many more: " + (labels.empty() ? std::string() : labels.back().text));
		Check(buttons.size() == 3 && buttons[0].box.y + buttons[0].box.height <= spec.height, "(8) the buttons are inside the window");
	}

	// ---- (9) HOSTILE: 300,000 ENTRIES IN THE LOG
	{
		std::vector<host::EntryAsk> const many(300000, Ask("a", "b", true, false));
		std::vector<std::string> const log = host::EntryAnswers_LogLines("Exit + New Adjacencies", many);

		Check(log.size() == 1 + host::kEntryAnswersMostLogged + 1, "(9) the count, 2,000 rows and one line for the rest: " + std::to_string((unsigned long long)log.size()) + " lines");
		Check(!log.empty() && log.back() == "Exit + New Adjacencies: ... 298000 more not logged", "(9) the last line says how many were not logged: " + (log.empty() ? std::string() : log.back()));
		Check(log.size() > 1 && log[1] == "Exit + New Adjacencies: From a To b: the modules don't touch", "(9) each row as the window shows it, with the command first");

		std::vector<std::string> const few = host::EntryAnswers_LogLines("Exit + New Adjacencies", std::vector<host::EntryAsk>(22, Ask("a", "b", true, false)));
		Check(few.size() == 23 && few[0] == "Exit + New Adjacencies: 22 entries need an answer: 22 between modules that don't touch, 0 failed to place in the adjacent module.",
			"(9) 22 entries: the count and 22 rows, nothing left out");

		std::vector<host::DialogWidget> const labels = PartsOf(host::EntryAnswers_Form(many, EightWide, 15, 0, 0), host::DialogWidgetType::Label);
		Check(!labels.empty() && labels.back().text == "... and 299976 more: the first 2000 entries are in the editor's log", "(9) and the window does not say every entry is in the log: " +
			(labels.empty() ? std::string() : labels.back().text));
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
