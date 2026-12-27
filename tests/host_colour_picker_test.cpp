// host_colour_picker_test: the editor's own colour picker (openinteng/modes/shared/colour_picker.*). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// The picker is a form of the dialog toolkit. This test gives it a toolkit of its own (Dialogs_Form and Dialogs_Message below keep the form and the answer's function), so the test
// presses the picker's buttons and types into its boxes by calling that function, as the toolkit does when a person presses or types: Ok with good numbers gives them back, Ok with a bad
// box says so and opens the window again with what was typed (Tao 3: nothing but 0 to 255 gets out), a named colour opens the window again with its numbers, Cancel and Escape give nothing.

#include <stdio.h>

#include <functional>
#include <string>
#include <vector>

#include "colour_picker.h"
#include "dialogs.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checksFailed += good ? 0 : 1;
}

// The toolkit's stand-in: the form last opened and what answers for it, the last message and what follows it
static host::DialogFormSpec openForm;
static std::function<void(int32_t, std::vector<host::DialogWidget> const &)> formAnswers;
static int formsOpened = 0;
static std::string lastMessage;
static std::function<void()> messageThen;
static int messagesShown = 0;

// (each stand-in gives a window's number, as the openers do: never 0, which means refused, dialogs.h)
static uint32_t standInWindows = 0;

namespace host
{
	uint32_t Dialogs_Form(DialogFormSpec const &spec, std::function<void(int32_t, std::vector<DialogWidget> const &)> const &then)
	{
		openForm = spec;
		formAnswers = then;
		formsOpened++;
		return ++standInWindows;
	}

	uint32_t Dialogs_Message(std::string const &text, std::function<void()> const &then)
	{
		lastMessage = text;
		messageThen = then;
		messagesShown++;
		return ++standInWindows;
	}
}

// The form's parts as the toolkit hands them back when a button is pressed: the boxes hold what was typed
static std::vector<host::DialogWidget> Typed(std::string const &red, std::string const &green, std::string const &blue)
{
	std::vector<host::DialogWidget> parts = openForm.widgets;

	parts[host::ColourPicker_EditPart(0)].text = red;
	parts[host::ColourPicker_EditPart(1)].text = green;
	parts[host::ColourPicker_EditPart(2)].text = blue;
	return parts;
}

static std::string BoxText(int32_t which)
{
	return openForm.widgets[host::ColourPicker_EditPart(which)].text;
}

struct Result
{
	int calls = 0;
	bool picked = false;
	int32_t red = -1, green = -1, blue = -1;
};

static std::function<void(bool, int32_t, int32_t, int32_t)> Into(Result *result)
{
	return [result](bool picked, int32_t red, int32_t green, int32_t blue)
	{
		result->calls++;
		result->picked = picked;
		result->red = red;
		result->green = green;
		result->blue = blue;
	};
}

int main()
{
	setvbuf(stdout, NULL, _IONBF, 0);

	int32_t r = -1, g = -1, b = -1;

	// the three boxes' words
	printf("colour_picker: the numbers\n");
	Check(host::ColourPicker_Numbers("255", "0", "128", &r, &g, &b) && r == 255 && g == 0 && b == 128, "255 0 128 are taken");
	Check(host::ColourPicker_Numbers(" 7 ", "007", "10", &r, &g, &b) && r == 7 && g == 7 && b == 10, "spaces around a number and leading zeros are taken");
	r = g = b = -5;
	Check(!host::ColourPicker_Numbers("256", "0", "0", &r, &g, &b) && r == -5 && g == -5 && b == -5, "256 is refused, and the numbers given are left as they were");
	Check(!host::ColourPicker_Numbers("-1", "0", "0", &r, &g, &b), "a minus sign is refused");
	Check(!host::ColourPicker_Numbers("1.5", "0", "0", &r, &g, &b), "a decimal point is refused");
	Check(!host::ColourPicker_Numbers("0x10", "0", "0", &r, &g, &b), "hex is refused");
	Check(!host::ColourPicker_Numbers("", "0", "0", &r, &g, &b), "an empty box is refused");
	Check(!host::ColourPicker_Numbers("0", "1 2", "0", &r, &g, &b), "two numbers in one box are refused");
	Check(!host::ColourPicker_Numbers("0", "0", "1000", &r, &g, &b), "four digits are refused");
	Check(!host::ColourPicker_Numbers("+5", "0", "0", &r, &g, &b), "a plus sign is refused");

	// the named colours
	printf("colour_picker: the named colours\n");
	Check(host::kColourPickerPaletteCount == 16, "there are sixteen named colours");
	Check(host::ColourPicker_PaletteName(host::kColourPickerPaletteCount) == nullptr, "a number past the last has no name");
	Check(!host::ColourPicker_PaletteColour(host::kColourPickerPaletteCount, &r, &g, &b), "and no colour");

	bool allGood = true, allDifferent = true;

	for (size_t i = 0; i < host::kColourPickerPaletteCount; i++)
	{
		int32_t x = -1, y = -1, z = -1;

		allGood = allGood && host::ColourPicker_PaletteName(i) && host::ColourPicker_PaletteName(i)[0] && host::ColourPicker_PaletteColour(i, &x, &y, &z) && x >= 0 && x <= 255 && y >= 0 && y <= 255 && z >= 0 && z <= 255;

		for (size_t j = 0; j < i; j++)
		{
			int32_t x2 = -1, y2 = -1, z2 = -1;

			host::ColourPicker_PaletteColour(j, &x2, &y2, &z2);
			allDifferent = allDifferent && !(x == x2 && y == y2 && z == z2);
		}
	}

	Check(allGood, "each has a name and numbers from 0 to 255");
	Check(allDifferent, "no two are the same colour");
	Check(host::ColourPicker_PaletteColour(3, &r, &g, &b) && std::string(host::ColourPicker_PaletteName(3)) == "Red" && r == 255 && g == 0 && b == 0, "the fourth is Red, 255 0 0");

	// the form as it opens
	printf("colour_picker: the form\n");
	host::DialogFormSpec const spec = host::ColourPicker_Form("the selected light", "12", "34", "56");
	size_t buttons = 0, okButtons = 0, cancelButtons = 0;

	for (host::DialogWidget const &w : spec.widgets)
	{
		if (w.type == host::DialogWidgetType::Button)
		{
			buttons++;
			okButtons += w.answer == host::kDialogOk ? 1 : 0;
			cancelButtons += w.answer == host::kDialogEscape ? 1 : 0;
		}
	}

	Check(spec.title == "Pick a colour", "the window's title");
	Check(spec.widgets[host::ColourPicker_EditPart(0)].type == host::DialogWidgetType::Edit && spec.widgets[host::ColourPicker_EditPart(0)].text == "12" &&
		spec.widgets[host::ColourPicker_EditPart(1)].text == "34" && spec.widgets[host::ColourPicker_EditPart(2)].text == "56", "the three boxes hold the words given, red, green, blue");
	Check(spec.widgets[host::ColourPicker_EditPart(0)].most == 3 && spec.widgets[host::ColourPicker_EditPart(1)].most == 3 && spec.widgets[host::ColourPicker_EditPart(2)].most == 3, "a box takes three letters at most");
	Check(buttons == host::kColourPickerPaletteCount + 2 && okButtons == 1 && cancelButtons == 1, "a button for each named colour, an Ok and a Cancel");
	Check(spec.widgets[0].text.find("the selected light") != std::string::npos, "the first line says what the colour is for");

	bool saysTheColour = false;

	for (host::DialogWidget const &w : spec.widgets)
	{
		saysTheColour = saysTheColour || w.text == "The colour: red 12, green 34, blue 56 (0C2238)";
	}

	Check(saysTheColour, "a line says the colour the boxes hold, in words and hex");

	host::DialogFormSpec const bad = host::ColourPicker_Form("x", "abc", "0", "0");
	bool askingForNumbers = false;

	for (host::DialogWidget const &w : bad.widgets)
	{
		askingForNumbers = askingForNumbers || w.text == "Type three numbers from 0 to 255";
	}

	Check(askingForNumbers, "a box that is not a number: the line asks for three numbers");

	// Ok with good numbers
	printf("colour_picker: the window at work\n");
	Result result;

	formsOpened = 0;
	host::ColourPicker_Open("a light", 10, 20, 30, Into(&result));
	Check(formsOpened == 1 && BoxText(0) == "10" && BoxText(1) == "20" && BoxText(2) == "30", "Open shows the window with the colour given");
	formAnswers(host::kDialogOk, Typed("255", "0", "128"));
	Check(result.calls == 1 && result.picked && result.red == 255 && result.green == 0 && result.blue == 128, "Ok with 255 0 128 gives back 255 0 128, once");

	// Cancel and Escape
	result = Result();
	host::ColourPicker_Open("a light", 1, 2, 3, Into(&result));
	formAnswers(host::kDialogOk + 1000, Typed("9", "9", "9"));
	Check(result.calls == 1 && !result.picked, "an answer that is not Ok or a named colour gives nothing back");
	result = Result();
	host::ColourPicker_Open("a light", 1, 2, 3, Into(&result));
	formAnswers(host::kDialogEscape, Typed("9", "9", "9"));
	Check(result.calls == 1 && !result.picked, "Escape gives nothing back");

	// a named colour opens the window again with its numbers; nothing is given back until Ok
	result = Result();
	host::ColourPicker_Open("a light", 1, 2, 3, Into(&result));
	formsOpened = 0;
	host::ColourPicker_PaletteColour(8, &r, &g, &b);
	formAnswers(host::kColourPickerPaletteAnswer + 8, Typed("1", "2", "3"));
	Check(formsOpened == 1 && result.calls == 0 && BoxText(0) == std::to_string((long long)r) && BoxText(1) == std::to_string((long long)g) && BoxText(2) == std::to_string((long long)b),
		std::string("a named colour (") + host::ColourPicker_PaletteName(8) + ") opens the window again with its numbers and gives nothing back yet");
	formAnswers(host::kDialogOk, Typed(BoxText(0), BoxText(1), BoxText(2)));
	Check(result.calls == 1 && result.picked && result.red == r && result.green == g && result.blue == b, "and Ok then gives that colour");

	// a bad box: a message, then the window again with what was typed; nothing given back
	result = Result();
	host::ColourPicker_Open("a light", 1, 2, 3, Into(&result));
	messagesShown = 0;
	formsOpened = 0;
	formAnswers(host::kDialogOk, Typed("300", "7", "x"));
	Check(messagesShown == 1 && result.calls == 0 && formsOpened == 0 && lastMessage.find("0 to 255") != std::string::npos, "Ok with a bad box says what is wanted and gives nothing back");
	messageThen();
	Check(formsOpened == 1 && BoxText(0) == "300" && BoxText(1) == "7" && BoxText(2) == "x" && result.calls == 0, "the message's Ok opens the window again with what was typed");
	formAnswers(host::kDialogOk, Typed("255", "255", "255"));
	Check(result.calls == 1 && result.picked && result.red == 255 && result.green == 255 && result.blue == 255, "and corrected, Ok gives the colour");

	// the colour given to Open is held to 0 to 255 (Tao 3: a number from outside the picker)
	result = Result();
	host::ColourPicker_Open("a light", -5, 999, 40, Into(&result));
	Check(BoxText(0) == "0" && BoxText(1) == "255" && BoxText(2) == "40", "a colour given outside 0 to 255 is held to it when the window opens");

	// a form that comes back without its parts gives nothing back
	result = Result();
	host::ColourPicker_Open("a light", 1, 2, 3, Into(&result));
	formAnswers(host::kDialogOk, std::vector<host::DialogWidget>());
	Check(result.calls == 1 && !result.picked, "an answer with no parts gives nothing back");

	printf("%s\n", checksFailed ? "SOME CHECKS FAILED" : "All checks passed");
	return checksFailed ? 1 : 0;
}
