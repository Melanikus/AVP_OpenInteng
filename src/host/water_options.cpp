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
	int32_t const kPickAnswer = 10;    // the window's "Pick texture..." (inteng's answers are 1 to 3: dialog_box.h)
	int32_t const kApplyAnswer = 11;   // its "Apply", and Return's (added 2026-12-04 for the AvP port): written, and the window closes; a refusal keeps it open, saying why in it
	int32_t const kDefaultsAnswer = 12; // its "Defaults" (added 2026-12-04 for the AvP port): the defaults typed into the boxes, nothing written; the window opens again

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

	// THE SELECTED WATER SURFACE'S FOUR (AVPXWATR version 2, avpx_water.h; added 2026-12-04 for the AvP port): each box's name, its words, its unit, the bounds a
	// number is taken within (AvPx's own: it holds any other number within them when it reads the level), and stock water's own number, which the record keeps
	// as 0. The boxes show the numbers IN USE, stock's for a 0 (asked for on 2026-12-04: "set the defaults", never 0 or blank), each box's range beside it
	int32_t const kStockPercent = 100;   // ripple spread, ripple fade, swell speed: a 0 in the record is stock water's own pace, 100 percent

	struct FourBox
	{
		char const *name;
		char const *words;
		char const *unit;
		int32_t least, most, stock;
	};

	FourBox const kFour[4] =
	{
		{ "the quad size", "Quad size (mm)", " mm", host::kWaterLeastQuad, host::kWaterMostQuad, host::kWaterStockQuad },
		{ "the ripple spread", "Ripple spread (%)", "%", host::kWaterLeastPercent, host::kWaterMostPercent, kStockPercent },
		{ "the ripple fade", "Ripple fade (%)", "%", host::kWaterLeastPercent, host::kWaterMostPercent, kStockPercent },
		{ "the swell speed", "Swell speed (%)", "%", host::kWaterLeastPercent, host::kWaterMostPercent, kStockPercent },
	};

	// A box's range, as the window shows it beside the box: "100 to 1000, default 500" (the default is stock water's own number: asked 2026-12-04, "I don't see the
	// defaults", the window's words say "default")
	std::string RangeWords(FourBox const &box)
	{
		return std::to_string((long long)box.least) + " to " + std::to_string((long long)box.most) + ", default " + std::to_string((long long)box.stock);
	}

	// The number in use for one the record holds: stock's for its 0, else its own (one past the bounds too: AvPx holds that within them, and its log says so)
	int32_t InUse(int32_t held, FourBox const &box)
	{
		return held == 0 ? box.stock : held;
	}

	// The number the record keeps for one in use: 0 for stock's (all four 0 is version 1 again, byte for byte the record an AvPx from before version 2 draws)
	int32_t Kept(int32_t value, FourBox const &box)
	{
		return value == box.stock ? 0 : value;
	}

	// A box's number: the surface's own while the box still shows it as it opened (kept as it is, even one past the bounds, which AvPx holds), else a whole
	// number from least to most (0 is taken as stock's too), spaces around it allowed. False for anything else: the box is refused in words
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

	// WHAT AvPx DRAWS for the selected surface now (water_gizmo.h WaterGizmo_CurrentDrawn), in words: for the status line (one line), or for the window (its two
	// lines: its squares and tiles, then its waves and rings). False when AvPx doesn't draw it
	bool DrawnWords(std::string *status, std::string *first, std::string *second)
	{
		int32_t square = 0, tilesX = 0, tilesZ = 0, swell = 0, spread = 0, fade = 0, across = 0, along = 0;

		if (!WaterGizmo_CurrentDrawn(&square, &tilesX, &tilesZ, &swell, &spread, &fade))
		{
			*status = "AvPx doesn't draw it (its log says why: no module under it, or a picture the level hasn't got)";
			*first = "AvPx doesn't draw it: its log says why (no module under it, or a picture the level hasn't got)";
			second->clear();
			return false;
		}

		std::string const squares = "squares of " + std::to_string((long long)square) + " mm";
		std::string const tiles = std::to_string((long long)tilesX) + " x " + std::to_string((long long)tilesZ) + " tiles";
		std::string const pace = "its waves at " + std::to_string((long long)swell) + "%, its rings spreading at " + std::to_string((long long)spread) + "% and fading at " +
			std::to_string((long long)fade) + "%";

		*status = "AvPx draws it at " + squares + ", " + tiles + "; " + pace;
		*first = "AvPx draws it at " + squares + ": " + tiles;

		if (WaterGizmo_CurrentGridLines(&across, &along))
		{
			*first += ", the grid " + std::to_string((long long)across) + " x " + std::to_string((long long)along) + " lines";   // as drawn while the window is open
		}

		*second = pace;
		return true;
	}
}

// The window; typed: the four boxes as typed, when it opens again after Pick texture... or a refusal (nullptr: the surface's own); told: why it opened again,
// one line in the window under what AvPx draws (a refusal: nothing changed, a number past its bounds, or the write itself; "" for none)
static void OpenWindow(std::vector<std::string> const *typed, std::string const &told);

void WaterOptions_Open()
{
	OpenWindow(nullptr, std::string());
}

static void OpenWindow(std::vector<std::string> const *typed, std::string const &told)
{
	std::string const water = WaterGizmo_CurrentWords();
	std::string const fall = WaterfallGizmo_CurrentWords();
	std::string const selected = !water.empty() ? water : fall;   // never both: making one current forgets the other (water_gizmo.h)

	// the selected water surface's four, as the level holds them (a waterfall has none: its boxes are off), shown as the numbers in use
	std::vector<int32_t> own(4, 0);
	bool const haveFour = WaterGizmo_CurrentFour(own.data());
	std::vector<std::string> shownText(4);

	for (size_t k = 0; k < 4; k++)
	{
		shownText[k] = haveFour ? std::to_string((long long)InUse(own[k], kFour[k])) : std::string();
	}

	std::string drawnStatus, drawnFirst, drawnSecond;

	if (haveFour)
	{
		DrawnWords(&drawnStatus, &drawnFirst, &drawnSecond);
	}

	host::DialogWidget about, pick, shown, shownLabel, fourLabel, defaults, drawn1, drawn2, toldLabel, hint, apply, cancel;
	host::DialogFormSpec spec;

	about.type = host::DialogWidgetType::Label;
	about.text = selected.empty() ? "No water surface or waterfall is selected: click one in the view first" : "Selected: " + selected;
	about.box = { 12, 12, 576, 18 };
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
	fourLabel.text = haveFour ? "The selected surface's own, in use now (its grid is drawn while this is open):" :
		"A water surface's own (select one to set them):";
	fourLabel.box = { 12, 104, 576, 18 };
	// DEFAULTS, beside the first box: the defaults typed into the four boxes (each range says its own), for Apply to write or Cancel to leave (asked 2026-12-04:
	// "I don't see the defaults")
	defaults.type = host::DialogWidgetType::Button;
	defaults.text = "Defaults";
	defaults.answer = kDefaultsAnswer;
	defaults.box = { 496, 128, 92, 22 };
	defaults.enabled = haveFour;
	// what AvPx draws for it now, two lines under the boxes (empty for a waterfall, or nothing, selected)
	drawn1.type = host::DialogWidgetType::Label;
	drawn1.text = drawnFirst;
	drawn1.box = { 12, 232, 576, 18 };
	drawn2.type = host::DialogWidgetType::Label;
	drawn2.text = drawnSecond;
	drawn2.box = { 12, 252, 576, 18 };
	// why the window opened again (a refusal), under them: the window stays open and says it, not the status line alone (asked 2026-12-04: a second Apply that
	// wrote nothing, its refusal said only on the status line, was taken for Apply not working)
	toldLabel.type = host::DialogWidgetType::Label;
	toldLabel.text = told;
	toldLabel.box = { 12, 276, 576, 18 };
	// Apply writes and closes; Cancel closes, writing nothing typed (asked 2026-12-04: "Apply water mode should apply and close"; Close, which wrote too, is gone)
	hint.type = host::DialogWidgetType::Label;
	hint.text = "Enter: Apply. Esc: Cancel, nothing written.";
	hint.box = { 12, 310, 340, 18 };
	apply.type = host::DialogWidgetType::Button;
	apply.text = "Apply";
	apply.answer = kApplyAnswer;
	apply.box = { 380, 306, 100, 22 };
	apply.enabled = haveFour;
	cancel.type = host::DialogWidgetType::Button;
	cancel.text = "Cancel";
	cancel.answer = host::kDialogEscape;
	cancel.box = { 488, 306, 100, 22 };
	spec.title = "Water Options (AvPx)";
	spec.width = 600;
	spec.height = 340;
	spec.returnAnswer = haveFour ? kApplyAnswer : host::kDialogOk;   // Return is Apply while there are boxes to apply, else Ok: the window closes, as Cancel
	spec.widgets = { about, pick, shown, shownLabel, fourLabel, defaults };

	// the four boxes, a row each: its words, the box, its range (off with no water surface selected)
	for (size_t k = 0; k < 4; k++)
	{
		host::DialogWidget label, box, range;
		int32_t const y = 128 + 24 * (int32_t)k;

		label.type = host::DialogWidgetType::Label;
		label.text = kFour[k].words;
		label.box = { 28, y, 150, 18 };
		label.enabled = haveFour;
		box.type = host::DialogWidgetType::Edit;
		box.text = typed && typed->size() == 4 ? (*typed)[k] : shownText[k];
		box.most = 11;   // the longest whole number a record can hold, -2147483648, shown whole
		box.box = { 186, y, 70, 18 };
		box.enabled = haveFour;
		// a click in the box, or Tab to it, takes its number whole: what is typed then replaces it (asked 2026-12-04: "you can click in the value boxes you
		// have to use tab which sucks"; 250 typed after a click in a box showing 100 made 100250, which Apply refuses)
		box.takeWhole = true;
		range.type = host::DialogWidgetType::Label;
		range.text = RangeWords(kFour[k]);
		range.box = { 266, y, 220, 18 };
		range.enabled = haveFour;
		spec.widgets.push_back(label);
		spec.widgets.push_back(box);
		spec.widgets.push_back(range);
	}

	spec.widgets.push_back(drawn1);
	spec.widgets.push_back(drawn2);
	spec.widgets.push_back(toldLabel);
	spec.widgets.push_back(hint);
	spec.widgets.push_back(apply);
	spec.widgets.push_back(cancel);

	// a tick or an untick takes effect at once, so the water is seen to go and come back with the window still open
	spec.onCheck = [](std::vector<host::DialogWidget> &widgets, size_t box)
	{
		if (box < widgets.size() && widgets[box].type == host::DialogWidgetType::Check && widgets[box].checked != host::WaterLook_Shown())
		{
			host::WaterLook_SetShown(widgets[box].checked);
			Say(ShownWords(widgets[box].checked));
		}
	};

	WaterGizmo_ShowGrid(haveFour);   // the selected surface's grid over its water while the window is open (water_gizmo.h)

	host::Dialogs_Form(spec, [haveFour, own, shownText](int32_t answer, std::vector<host::DialogWidget> const &widgets)
	{
		WaterGizmo_ShowGrid(false);   // the window has closed; it is on again if the window opens again below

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
				OpenWindow(&typedNow, std::string());
			};

			if (!WaterGizmo_PickPicture(again) && !WaterfallGizmo_PickPicture(again))
			{
				Say("Water Options (AvPx): no water surface or waterfall is selected: click one in the view, then Water Options (AvPx) again");
			}

			return;
		}

		// DEFAULTS: the window again with the defaults typed in, and saying so; nothing is written until Apply
		if (answer == kDefaultsAnswer && haveFour)
		{
			std::vector<std::string> typedDefaults(4);

			for (size_t k = 0; k < 4; k++)
			{
				typedDefaults[k] = std::to_string((long long)kFour[k].stock);
			}

			OpenWindow(&typedDefaults, "Defaults typed in: Apply writes them, Cancel leaves the numbers in use");
			return;
		}

		// APPLY (its button, or Return) writes and closes the window; a refusal opens it again as typed, saying why in it. Cancel, Esc, or no water surface selected
		// (Return is Ok then) write nothing of the four (the show tick has taken effect already)
		if (answer != kApplyAnswer || !haveFour || typedNow.size() != 4)
		{
			return;
		}

		int32_t four[4] = { 0, 0, 0, 0 };

		for (size_t k = 0; k < 4; k++)
		{
			if (!ReadBox(typedNow[k], shownText[k], own[k], kFour[k], &four[k]))
			{
				std::string const why = std::string(kFour[k].name) + " is " + std::to_string((long long)kFour[k].least) + " to " + std::to_string((long long)kFour[k].most) +
					kFour[k].unit + ", default " + std::to_string((long long)kFour[k].stock);

				Say("Water Options (AvPx): not changed: " + why);
				OpenWindow(&typedNow, "Not changed: " + why);   // the window again, as typed
				return;
			}
		}

		// written only when a number IN USE changed (stock's typed for a 0 is no change); stock's is kept as 0, so all four at stock's is version 1 again
		bool changed = false;

		for (size_t k = 0; k < 4; k++)
		{
			changed = changed || InUse(four[k], kFour[k]) != InUse(own[k], kFour[k]);
			four[k] = Kept(four[k], kFour[k]);
		}

		std::string const name = WaterGizmo_CurrentName();
		std::string status, first, second;

		if (!changed)
		{
			DrawnWords(&status, &first, &second);
			Say(name + ": nothing to apply: " + status);
			OpenWindow(&typedNow, "Nothing to apply: these are the numbers in use");
			return;
		}

		// WaterGizmo_SetFour writes it (one step of Ctrl+Z), or says why not on the status line: the window again as typed, with those words
		if (!WaterGizmo_SetFour(four))
		{
			char const *const said = statusWords;

			OpenWindow(&typedNow, "Not written: " + std::string(said ? said : "the level wasn't changed"));
			return;
		}

		host::WaterLook_FollowNow();   // AvPx reads the level's water again now, so the words say what it draws
		DrawnWords(&status, &first, &second);
		Say(name + " applied (Ctrl+Z takes it back): " + status);   // and the window stays closed
	});
}
