// The test for the disclaimer before a map's shapes are copied, its form (openinteng/engine/files/shapes_disclaimer_ui.h; the owner, 2026-11-28, director/
// spec-shapes-disclaimer.md): the title, the map's name and the owner's sentence whole, the two buttons and what they answer, every part inside the window, its
// width held between 400 and 760, and a hostile name kept to the safe text rule. Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's
// own code: see License.txt, "AVP_OpenInteng's own code".
//
// Pure: every letter 8 pixels wide, a line 16 high. The program gives back a non-zero result if any check failed.

#include <stdint.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "dialog_box.h"
#include "shapes_disclaimer_ui.h"

using namespace host;

static int checksFailed = 0;
static int checksRun = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static int32_t Eight(unsigned char)
{
	return 8;
}

// the label's words with its wrapping taken out (a wrap is a new line where a space was)
static std::string Unwrapped(std::string text)
{
	for (char &letter : text)
	{
		letter = letter == '\n' ? ' ' : letter;
	}

	return text;
}

static std::vector<DialogWidget> OfType(DialogFormSpec const &spec, DialogWidgetType type)
{
	std::vector<DialogWidget> found;

	for (DialogWidget const &widget : spec.widgets)
	{
		if (widget.type == type)
		{
			found.push_back(widget);
		}
	}

	return found;
}

int main()
{
	puts("The form:");
	DialogFormSpec const spec = ShapesDisclaimer_Form("base(night).rif", Eight, 16, 1024);
	std::vector<DialogWidget> const labels = OfType(spec, DialogWidgetType::Label);
	std::vector<DialogWidget> const buttons = OfType(spec, DialogWidgetType::Button);

	Check(spec.title == "Open Inteng", "its title: \"Open Inteng\", as the FOUND form's (\"" + spec.title + "\")");
	Check(labels.size() == 1 && labels[0].text.compare(0, 17, "base(night).rif\n\n") == 0, "the map's file name first, on its own line");
	Check(labels.size() == 1 && Unwrapped(labels[0].text).find("Open Inteng will index this map's shapes and copy them to your local cache of shapes. Make sure the map's "
		"author allows their use before you place them in your own maps.") != std::string::npos, "then the owner's sentence, whole once its wrapping is taken out");
	Check(buttons.size() == 2 && buttons[0].text == "Continue" && buttons[0].answer == kShapesDisclaimerContinue && buttons[1].text == "Don't load this map's shapes" &&
		buttons[1].answer == kShapesDisclaimerDontLoad, "two buttons: Continue, then Don't load this map's shapes");
	Check(kShapesDisclaimerContinue == kDialogOk && kShapesDisclaimerDontLoad == kDialogNo && kShapesDisclaimerContinue != kDialogEscape &&
		kShapesDisclaimerDontLoad != kDialogEscape, "their answers are inteng's Ok and No, neither of them Escape (which decides nothing)");

	bool inside = true;

	for (DialogWidget const &widget : spec.widgets)
	{
		inside = inside && widget.box.x >= 0 && widget.box.y >= 0 && widget.box.x + widget.box.width <= spec.width && widget.box.y + widget.box.height <= spec.height;
	}

	Check(inside, "every part inside the window (" + std::to_string(spec.width) + " x " + std::to_string(spec.height) + ")");
	Check(buttons.size() == 2 && buttons[0].box.x + buttons[0].box.width < buttons[1].box.x && buttons[1].box.width >= (int32_t)(28 * 8),
		"the buttons side by side, each as wide as its words");

	bool lines = true;

	for (size_t start = 0; labels.size() == 1 && start <= labels[0].text.size();)
	{
		size_t const end = labels[0].text.find('\n', start);
		size_t const length = (end == std::string::npos ? labels[0].text.size() : end) - start;

		lines = lines && (int32_t)(length * 8) <= labels[0].box.width;
		start = end == std::string::npos ? labels[0].text.size() + 1 : end + 1;
	}

	Check(lines, "every line of the words within the label's width");

	puts("Its width:");
	Check(ShapesDisclaimer_Form("a.rif", Eight, 16, 300).width == 400 && ShapesDisclaimer_Form("a.rif", Eight, 16, 4000).width == 760 &&
		ShapesDisclaimer_Form("a.rif", Eight, 16, 700).width == 636, "the screen less 64, held between 400 and 760 (300 -> 400, 4000 -> 760, 700 -> 636)");

	puts("A hostile name (Tao 3: the name is the only thing from outside the editor shown):");
	DialogFormSpec const hostile = ShapesDisclaimer_Form(std::string("evil\x01\x1b[31m") + std::string(200, 'x') + ".rif", Eight, 16, 1024);
	std::vector<DialogWidget> const hostileLabels = OfType(hostile, DialogWidgetType::Label);
	std::string const shown = hostileLabels.empty() ? std::string() : hostileLabels[0].text.substr(0, hostileLabels[0].text.find("\n\n"));
	bool plain = !shown.empty();

	for (char const letter : shown)
	{
		plain = plain && (unsigned char)letter >= 0x20 && (unsigned char)letter < 0x7f;
	}

	Check(plain && Unwrapped(shown).size() <= 64 + 8, "control letters made safe, the name cut to the lists' 64 bytes (\"" + shown.substr(0, 40) + "...\")");
	Check(ShapesDisclaimer_Form("", Eight, 16, 1024).widgets.size() == 3, "no name: the sentence and the two buttons alone");

	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed ? 1 : 0;
}
