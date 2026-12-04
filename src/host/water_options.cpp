// water_options.cpp: see water_options.h. Written 2026-12-01 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include <windows.h>

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "avpx_water.h"        // the bounds of AVPXWATR version 2's four
#include "editor_shared.h"     // statusWords: the status line
#include "dialogs.h"           // Dialogs_Form: the window
#include "water_gizmo.h"       // the selected water surface, and its picture's grid
#include "waterfall_gizmo.h"   // the selected waterfall, and its picture's grid
#include "water_look.h"        // Vasquez's: every pool and waterfall shown or hidden
#include "water_options.h"

namespace
{
	int32_t const kPickAnswer = 10;   // the window's "Pick texture..." (inteng's answers are 1 to 3: dialog_box.h)

	std::string said;

	void Say(std::string const &text)
	{
		said = text;
		statusWords = said.c_str();
	}

	// The status line's words for the show switch
	std::string ShownWords(bool shown)
	{
		return shown ? "Water Options (AvPx): every water surface and waterfall is shown" :
			"Water Options (AvPx): every water surface and waterfall is hidden on Object Placement and Strategy Data (the modes that draw it), until it is ticked again here or "
			"the editor is opened again";
	}

	// THE SELECTED WATER SURFACE'S FOUR (AVPXWATR version 2, avpx_water.h; added 2026-12-04 for the AvP port): each box's name, its words, and the bounds a
	// number other than 0 is taken within (AvPx's own: it holds any other number within them when it reads the level)
	struct FourBox
	{
		char const *name;
		char const *words;
		int32_t least, most;
	};

	FourBox const kFour[4] =
	{
		{ "the quad size", "Quad size (units; 0: stock's 500, or 100 to 1000)", host::kWaterLeastQuad, host::kWaterMostQuad },
		{ "the ripple spread", "Ripple spread (%; 0: stock's, or 25 to 400)", host::kWaterLeastPercent, host::kWaterMostPercent },
		{ "the ripple fade", "Ripple fade (%; 0: stock's, or 25 to 400)", host::kWaterLeastPercent, host::kWaterMostPercent },
		{ "the swell speed", "Swell speed (%; 0: stock's, or 25 to 400)", host::kWaterLeastPercent, host::kWaterMostPercent },
	};

	// A box's number: the surface's own while the box still shows it as it opened (kept as it is, even one past the bounds, which AvPx holds), else 0 or a
	// whole number from least to most, spaces around it allowed. False for anything else: the box is refused in words
	bool ReadBox(std::string const &typed, std::string const &shown, int32_t own, FourBox const &box, int32_t *value)
	{
		if (typed == shown)
		{
			*value = own;
			return true;
		}

		size_t a = 0, b = typed.size();

		while (a < b && typed[a] == ' ')
		{
			a++;
		}

		while (b > a && typed[b - 1] == ' ')
		{
			b--;
		}

		if (b == a || b - a > 4)   // at most 4 digits: 1000 is the largest any box takes, so nothing below can overflow
		{
			return false;
		}

		int32_t n = 0;

		for (size_t i = a; i < b; i++)
		{
			if (typed[i] < '0' || typed[i] > '9')
			{
				return false;
			}

			n = n * 10 + (typed[i] - '0');
		}

		if (n != 0 && (n < box.least || n > box.most))
		{
			return false;
		}

		*value = n;
		return true;
	}
}

// The window; typed: the four boxes as typed, when it opens again after Pick texture... or a box it refused (nullptr: the surface's own)
static void OpenWindow(std::vector<std::string> const *typed);

void WaterOptions_Open()
{
	OpenWindow(nullptr);
}

static void OpenWindow(std::vector<std::string> const *typed)
{
	std::string const water = WaterGizmo_CurrentWords();
	std::string const fall = WaterfallGizmo_CurrentWords();
	std::string const selected = !water.empty() ? water : fall;   // never both: making one current forgets the other (water_gizmo.h)

	// the selected water surface's four, as the level holds them (a waterfall has none: its boxes are off)
	std::vector<int32_t> own(4, 0);
	bool const haveFour = WaterGizmo_CurrentFour(own.data());
	std::vector<std::string> shownText(4);

	for (size_t k = 0; k < 4; k++)
	{
		shownText[k] = haveFour ? std::to_string((long long)own[k]) : std::string();
	}

	host::DialogWidget about, pick, shown, shownLabel, fourLabel, close;
	host::DialogFormSpec spec;

	about.type = host::DialogWidgetType::Label;
	about.text = selected.empty() ? "No water surface or waterfall is selected: click one in the view first" : "Selected: " + selected;
	about.box = { 12, 12, 520, 18 };
	pick.type = host::DialogWidgetType::Button;
	pick.text = "Pick texture...";
	pick.answer = kPickAnswer;
	pick.box = { 12, 40, 140, 22 };
	// a tick box draws only its box and its X (dialogs.cpp): its words are a label beside it, as inteng's windows have them (the box was given the words, never drawn,
	// and drawn as a long empty frame: Bishop's order, 2026-12-01)
	shown.type = host::DialogWidgetType::Check;
	shown.checked = host::WaterLook_Shown();
	shown.box = { 12, 76, 12, 12 };
	shownLabel.type = host::DialogWidgetType::Label;
	shownLabel.text = "Show every water surface and waterfall";
	shownLabel.box = { 28, 76, 360, 18 };
	fourLabel.type = host::DialogWidgetType::Label;
	fourLabel.text = haveFour ? "The selected water surface's own (Close writes them; Esc doesn't):" : "A water surface's own (select one to set them):";
	fourLabel.box = { 12, 104, 520, 18 };
	close.type = host::DialogWidgetType::Button;
	close.text = "Close";
	close.answer = host::kDialogOk;
	close.box = { 432, 232, 100, 22 };
	spec.title = "Water Options (AvPx)";
	spec.width = 548;
	spec.height = 270;
	spec.widgets = { about, pick, shown, shownLabel, fourLabel };

	// the four boxes, a row each: its words, then the box (off with no water surface selected)
	for (size_t k = 0; k < 4; k++)
	{
		host::DialogWidget label, box;
		int32_t const y = 128 + 24 * (int32_t)k;

		label.type = host::DialogWidgetType::Label;
		label.text = kFour[k].words;
		label.box = { 28, y, 330, 18 };
		label.enabled = haveFour;
		box.type = host::DialogWidgetType::Edit;
		box.text = typed && typed->size() == 4 ? (*typed)[k] : shownText[k];
		box.most = 11;   // the longest whole number a record can hold, -2147483648, shown whole
		box.box = { 366, y, 90, 18 };
		box.enabled = haveFour;
		spec.widgets.push_back(label);
		spec.widgets.push_back(box);
	}

	spec.widgets.push_back(close);

	// a tick or an untick takes effect at once, so the water is seen to go and come back with the window still open
	spec.onCheck = [](std::vector<host::DialogWidget> &widgets, size_t box)
	{
		if (box < widgets.size() && widgets[box].type == host::DialogWidgetType::Check && widgets[box].checked != host::WaterLook_Shown())
		{
			host::WaterLook_SetShown(widgets[box].checked);
			Say(ShownWords(widgets[box].checked));
		}
	};

	host::Dialogs_Form(spec, [haveFour, own, shownText](int32_t answer, std::vector<host::DialogWidget> const &widgets)
	{
		std::vector<std::string> typedNow;

		for (host::DialogWidget const &w : widgets)
		{
			if (w.type == host::DialogWidgetType::Edit)
			{
				typedNow.push_back(w.text);
			}
		}

		if (answer == kPickAnswer)
		{
			// the selected one's picture, by the pictures themselves; this window comes back once the grid is done, the four as typed
			const std::function<void()> again = [typedNow]()
			{
				OpenWindow(&typedNow);
			};

			if (!WaterGizmo_PickPicture(again) && !WaterfallGizmo_PickPicture(again))
			{
				Say("Water Options (AvPx): no water surface or waterfall is selected: click one in the view, then Water Options (AvPx) again");
			}

			return;
		}

		// Esc, or no water surface selected: nothing of the four is written (the show tick has taken effect already)
		if (answer != host::kDialogOk || !haveFour || typedNow.size() != 4)
		{
			return;
		}

		int32_t four[4] = { 0, 0, 0, 0 };

		for (size_t k = 0; k < 4; k++)
		{
			if (!ReadBox(typedNow[k], shownText[k], own[k], kFour[k], &four[k]))
			{
				Say("Water Options (AvPx): not changed: " + std::string(kFour[k].name) + " is 0 (stock's) or " + std::to_string((long long)kFour[k].least) + " to " +
					std::to_string((long long)kFour[k].most));
				OpenWindow(&typedNow);   // the window again, as typed
				return;
			}
		}

		// written only when one changed (Close alone only closes); WaterGizmo_SetFour says what it did on the status line
		if (four[0] != own[0] || four[1] != own[1] || four[2] != own[2] || four[3] != own[3])
		{
			WaterGizmo_SetFour(four);
		}
	});
}
