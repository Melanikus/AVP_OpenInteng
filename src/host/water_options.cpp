// water_options.cpp: see water_options.h. Written 2026-12-01 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include <windows.h>

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "avpx_water.h"        // the bounds of AVPXWATR's numbers: version 2's four, version 3's height
#include "avpx_data_rules.h"   // the game's own floor depth: its default and bounds, one place for both programs (AvPxRules::kWaterFloorDepth; added 2026-12-05)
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

	// THE SELECTED WATER SURFACE'S NUMBERS (AVPXWATR version 2's four and version 3's height, avpx_water.h; added 2026-12-04 for the AvP port): each box's
	// name, its words, its unit, the bounds a
	// number is taken within (AvPx's own: it holds any other number within them when it reads the level), and stock water's own number, which the record keeps
	// as 0. The boxes show the numbers IN USE, stock's for a 0 (asked for on 2026-12-04: "set the defaults", never 0 or blank), each box's range beside it
	int32_t const kStockPercent = 100;   // ripple spread, ripple fade, swell speed, height: a 0 in the record is stock water's own pace, 100 percent

	struct NumberBox
	{
		char const *name;
		char const *words;
		char const *unit;
		int32_t least, most, stock;
	};

	NumberBox const kBoxes[kWaterNumbers] =
	{
		{ "the quad size", "Quad size (mm)", " mm", host::kWaterLeastQuad, host::kWaterMostQuad, host::kWaterStockQuad },
		{ "the ripple spread", "Ripple spread (%)", "%", host::kWaterLeastPercent, host::kWaterMostPercent, kStockPercent },
		{ "the ripple fade", "Ripple fade (%)", "%", host::kWaterLeastPercent, host::kWaterMostPercent, kStockPercent },
		{ "the swell speed", "Swell speed (%)", "%", host::kWaterLeastPercent, host::kWaterMostPercent, kStockPercent },
		// version 3's (added 2026-12-04 for the AvP port): how high its waves and rings stand, from shallow to huge, 100 as stock's
		{ "the height", "Height (%)", "%", host::kWaterLeastPercent, host::kWaterMostPercent, kStockPercent },
		// layout 4's (added 2026-12-05 for the AvP port): how far below the surface a trough may go, the game's own default and bounds
		{ "the floor", "Floor depth (mm)", " mm", AvPxRules::kWaterLeastFloor, AvPxRules::kWaterMostFloor, AvPxRules::kWaterFloorDepth },
		// layout 5's (added 2026-12-05 for the AvP port): its waves' and rings' shape, the game's own bounds. Sharpness: their sine to this power, in percent
		// (100 the sine itself, below rounder, above sharper); ring edge: how much each ring eases to nothing at its rim (0 none, 100 fully)
		{ "the sharpness", "Sharpness (%)", "%", host::kWaterLeastPercent, host::kWaterMostPercent, kStockPercent },
		{ "the ring edge", "Ring edge (%)", "%", 0, AvPxRules::kWaterMostRingEdge, 0 },
	};

	char const kTitle[] = "Water Options (AvPx)";   // the window's title, by which WaterOptions_TypedFloor knows it is the one open (added 2026-12-05)
	size_t const kFloorBox = 5;                      // the Floor box's place among the boxes (added 2026-12-05 for the AvP port)

	// A box's range, as the window shows it beside the box: "100 to 1000, default 500" (the default is stock water's own number: asked 2026-12-04, "I don't see the
	// defaults", the window's words say "default")
	std::string RangeWords(NumberBox const &box)
	{
		return std::to_string((long long)box.least) + " to " + std::to_string((long long)box.most) + ", default " + std::to_string((long long)box.stock);
	}

	// The number in use for one the record holds: stock's for its 0, else its own (one past the bounds too: AvPx holds that within them, and its log says so)
	int32_t InUse(int32_t held, NumberBox const &box)
	{
		return held == 0 ? box.stock : held;
	}

	// The number the record keeps for one in use: 0 for stock's (all of them 0 is version 1 again, byte for byte the record an AvPx from before version 2 draws)
	int32_t Kept(int32_t value, NumberBox const &box)
	{
		return value == box.stock ? 0 : value;
	}

	// A box's words as a whole number from the box's least to its most, or 0 (stock's), spaces around it allowed; false for anything else. Apart from ReadBox
	// (2026-12-05 for the AvP port) so that the floor plane reads the Floor box as typed the same way Apply does (WaterOptions_TypedFloor)
	bool WholeNumber(std::string const &typed, NumberBox const &box, int32_t *value)
	{
		size_t a = 0, b = typed.size();

		while (a < b && typed[a] == ' ')
		{
			a++;
		}

		while (b > a && typed[b - 1] == ' ')
		{
			b--;
		}

		if (b == a || b - a > 8)   // at most 8 digits: the floor's 16777216 is the largest any box takes, so nothing below can overflow 32 bits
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

	// A box's number: the surface's own while the box still shows it as it opened (kept as it is, even one past the bounds, which AvPx holds), else a whole
	// number from least to most (0 is taken as stock's too), spaces around it allowed (WholeNumber). False for anything else: the box is refused in words
	bool ReadBox(std::string const &typed, std::string const &shown, int32_t own, NumberBox const &box, int32_t *value)
	{
		if (typed == shown)
		{
			*value = own;
			return true;
		}

		return WholeNumber(typed, box, value);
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

// The window; typed: the boxes as typed, when it opens again after Pick texture..., Defaults, Apply or a refusal (nullptr: the numbers in use); told:
// why it opened again, one line in the window under what AvPx draws (applied, a refusal, the defaults typed in; "" for none)
static void OpenWindow(std::vector<std::string> const *typed, std::string const &told);

// THE FLOOR AS TYPED (water_options.h; added 2026-12-05 for the AvP port): the open window's Floor box, from what the dialogs say of the open form (its
// boxes' words, "|" between, in their order). The words are what was typed, so they are read as hostile input: a window that isn't this one, any number of
// boxes but this window's, or anything in the Floor box but a whole number Apply would take (WholeNumber: "mixed", a letter, a "|" typed, too many digits),
// and it is false: the plane then stays at the floor the level holds
bool WaterOptions_TypedFloor(int32_t *floor)
{
	host::DialogsState const open = host::Dialogs_State();

	if (open.title != kTitle)
	{
		return false;
	}

	std::vector<std::string> words(1);

	for (char const c : open.text)
	{
		if (c == '|')
		{
			if (words.size() > (size_t)kWaterNumbers)
			{
				return false;   // more boxes than this window has: not read further
			}

			words.push_back(std::string());
		}
		else
		{
			words.back() += c;
		}
	}

	return words.size() == (size_t)kWaterNumbers && WholeNumber(words[kFloorBox], kBoxes[kFloorBox], floor);
}

void WaterOptions_Open()
{
	OpenWindow(nullptr, std::string());
}

namespace
{
	// WHAT THE WINDOW SETS (added 2026-12-04 for the AvP port)
	enum class Sets
	{
		One,     // the selected water surface's numbers
		Every,   // NO water surface selected, and the level has some: every surface's numbers at once, asked first (asked: "if none is selected we mean all")
		None,    // a waterfall selected (it has none of these), or no water surface in the level: the boxes, Defaults and Apply off, the window saying why
	};

	// A box of the window for every surface whose surfaces differ: shown so, and not written while it still says so
	char const *const kMixed = "mixed";

	// Why the boxes, Defaults and Apply are off (Sets::None), for the status line when one is pressed
	std::string OffWhy(bool waterfall)
	{
		return waterfall ? "a waterfall has none of these: they are a water surface's own" : "this level has no water surface: Create > Water Surface (AvPx) makes one";
	}

	// Every surface, in words: "All 2 water surfaces", or "The one water surface"
	std::string EveryWords(size_t count)
	{
		return count == 1 ? std::string("The one water surface") : "All " + std::to_string((long long)count) + " water surfaces";
	}

	// The boxes written to every surface, in words for the status line: "the quad size 300 mm, the ripple fade 50%"
	std::string WrittenWords(std::vector<int32_t> const &numbers, std::vector<int32_t> const &write)
	{
		std::string words;

		for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
		{
			if (write[k])
			{
				words += (words.empty() ? "" : ", ") + std::string(kBoxes[k].name) + " " + std::to_string((long long)InUse(numbers[k], kBoxes[k])) + kBoxes[k].unit;
			}
		}

		return words;
	}

	// APPLY TO EVERY SURFACE, once the level maker has said Yes: the boxes asked for (write[k]) written to every surface, one step of Ctrl+Z; the window again,
	// open, showing the numbers in use. A refusal opens it as typed, saying why
	void ApplyToEvery(std::vector<int32_t> const &numbers, std::vector<int32_t> const &write, std::vector<std::string> const &typedNow, size_t count)
	{
		int32_t asked[kWaterNumbers];
		bool which[kWaterNumbers];

		for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
		{
			asked[k] = numbers[k];
			which[k] = write[k] != 0;
		}

		std::string const all = EveryWords(count);

		if (!WaterGizmo_SetEveryNumbers(asked, which))
		{
			char const *const why = statusWords;

			OpenWindow(&typedNow, "Not written: " + std::string(why ? why : "the level wasn't changed"));
			return;
		}

		host::WaterLook_FollowNow();   // AvPx reads the level's water again now
		Say(all + " applied (Ctrl+Z takes it back): " + WrittenWords(numbers, write));
		OpenWindow(nullptr, std::string(count == 1 ? "Applied to it" : "Applied to all " + std::to_string((long long)count)) + ": Close keeps it; Ctrl+Z, once it is closed, takes it back");
	}
}

static void OpenWindow(std::vector<std::string> const *typed, std::string const &told)
{
	std::string const water = WaterGizmo_CurrentWords();
	std::string const fall = WaterfallGizmo_CurrentWords();
	std::string const selected = !water.empty() ? water : fall;   // never both: making one current forgets the other (water_gizmo.h)

	// what it sets: the selected surface's numbers; with none selected (and no waterfall), every surface's; else nothing (the parts off, saying why)
	std::vector<int32_t> own(kWaterNumbers, 0);
	std::vector<int32_t> every;
	bool const haveOne = WaterGizmo_CurrentNumbers(own.data());
	bool const haveEvery = !haveOne && fall.empty() && WaterGizmo_EveryNumbers(&every) && every.size() >= (size_t)kWaterNumbers;
	Sets const sets = haveOne ? Sets::One : haveEvery ? Sets::Every : Sets::None;
	bool const haveBoxes = sets != Sets::None;
	bool const waterfall = !fall.empty();
	size_t const count = every.size() / kWaterNumbers;
	std::string const countWords = std::to_string((long long)count);

	// the boxes as they open: the numbers in use (stock's for a 0); for every surface, the number they all use, or "mixed" where they differ
	std::vector<std::string> shownText(kWaterNumbers);

	for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
	{
		if (sets == Sets::One)
		{
			shownText[k] = std::to_string((long long)InUse(own[k], kBoxes[k]));
		}
		else if (sets == Sets::Every)
		{
			int32_t const first = InUse(every[k], kBoxes[k]);
			bool same = true;

			for (size_t i = 1; i < count; i++)
			{
				same = same && InUse(every[kWaterNumbers * i + k], kBoxes[k]) == first;
			}

			shownText[k] = same ? std::to_string((long long)first) : std::string(kMixed);
		}
	}

	std::string drawnStatus, drawnFirst, drawnSecond;

	if (sets == Sets::One)
	{
		DrawnWords(&drawnStatus, &drawnFirst, &drawnSecond);
	}
	else if (sets == Sets::Every)
	{
		drawnFirst = "Waterfalls have none of these: they are left as they are";
	}

	host::DialogWidget about, pick, pictureLabel, shown, shownLabel, boxesLabel, defaults, drawn1, drawn2, toldLabel, hint, apply, close;
	host::DialogFormSpec spec;

	about.type = host::DialogWidgetType::Label;
	about.text = sets == Sets::Every ? EveryWords(count) + " (none selected)" :
		!selected.empty() ? "Selected: " + selected : std::string("This level has no water surface: Create > Water Surface (AvPx) makes one");
	about.box = { 12, 12, 576, 18 };
	// Pick texture... is a selected one's (a water surface's or a waterfall's); with none selected, every water surface's (asked first; added 2026-12-05 for
	// the AvP port, asked for as "we want to be able to pick the texture (and apply to all water volumes on map)"). Off with no water surface, saying why
	// when pressed
	pick.type = host::DialogWidgetType::Button;
	pick.text = "Pick texture...";
	pick.answer = kPickAnswer;
	pick.box = { 12, 40, 140, 22 };
	pick.enabled = !selected.empty() || sets == Sets::Every;
	// beside it, for every surface: the picture they all have, or mixed (a selected one's is in the words above)
	pictureLabel.type = host::DialogWidgetType::Label;
	pictureLabel.text = sets == Sets::Every ? "Picture: " + WaterGizmo_EveryLook() : std::string();
	pictureLabel.box = { 160, 42, 428, 18 };
	// a tick box draws only its box and its X (dialogs.cpp): its words are a label beside it, as inteng's windows have them (the box was given the words, never drawn,
	// and drawn as a long empty frame: Bishop's order, 2026-12-01)
	shown.type = host::DialogWidgetType::Check;
	shown.checked = host::WaterLook_Shown();
	shown.box = { 12, 76, 12, 12 };
	shownLabel.type = host::DialogWidgetType::Label;
	shownLabel.text = "Show every water surface and waterfall";
	shownLabel.box = { 28, 76, 360, 18 };
	// what the boxes set, above them; for nothing, why (asked 2026-12-04: off buttons drawn as on ones, which said nothing when pressed, were taken for broken ones)
	boxesLabel.type = host::DialogWidgetType::Label;
	boxesLabel.text = sets == Sets::One ? "The selected surface's own, in use now (its grid is drawn while this is open):" :
		sets == Sets::Every ? "Every surface's, in use now; mixed where they differ (left mixed: not written):" :
		waterfall ? "A waterfall has none of these: they are a water surface's own" : "A water surface's own: there is none here to set";
	boxesLabel.box = { 12, 104, 576, 18 };
	// DEFAULTS, beside the first box: the defaults typed into the boxes (each range says its own), for Apply to write or Close to leave (asked 2026-12-04:
	// "I don't see the defaults")
	defaults.type = host::DialogWidgetType::Button;
	defaults.text = "Defaults";
	defaults.answer = kDefaultsAnswer;
	defaults.box = { 496, 128, 92, 22 };
	defaults.enabled = haveBoxes;
	// what AvPx draws for the selected surface now, two lines under the boxes; for every surface, that waterfalls are left as they are; else empty
	drawn1.type = host::DialogWidgetType::Label;
	drawn1.text = drawnFirst;
	drawn1.box = { 12, 292, 576, 18 };   // 20 lower for each box since the sixth (the floor, then the sharpness and the ring edge, 2026-12-05), as everything under it
	drawn2.type = host::DialogWidgetType::Label;
	drawn2.text = drawnSecond;
	drawn2.box = { 12, 312, 576, 18 };
	// why the window opened again (applied, a refusal, the defaults typed in), under them: the window says it, not the status line alone (asked 2026-12-04: a
	// second Apply that wrote nothing, its refusal said only on the status line, was taken for Apply not working)
	toldLabel.type = host::DialogWidgetType::Label;
	toldLabel.text = told;
	toldLabel.box = { 12, 336, 576, 18 };
	// APPLY writes, and the window stays open; CLOSE only closes it: what was applied stays applied, a number typed and not applied is dropped (asked 2026-12-04:
	// "apply updates but doesn't close the window ... the other button is "close" not cancel, if applied it's applied"). Beside them, the keys, or why Apply is off
	hint.type = host::DialogWidgetType::Label;
	hint.text = sets == Sets::One ? "Enter: Apply (the window stays open). Esc: Close." :
		sets == Sets::Every ? (count == 1 ? std::string("Enter: Apply to it (asked first). Esc: Close.") : "Enter: Apply to all " + countWords + " (asked first). Esc: Close.") :
		waterfall ? "Off for a waterfall. Esc: Close." : "Off: no water surface here. Esc: Close.";
	hint.box = { 12, 370, 360, 18 };
	apply.type = host::DialogWidgetType::Button;
	apply.text = "Apply";
	apply.answer = kApplyAnswer;
	apply.box = { 380, 366, 100, 22 };
	apply.enabled = haveBoxes;
	close.type = host::DialogWidgetType::Button;
	close.text = "Close";
	close.answer = host::kDialogEscape;
	close.box = { 488, 366, 100, 22 };
	spec.title = kTitle;
	spec.width = 600;
	spec.height = 400;
	spec.returnAnswer = haveBoxes ? kApplyAnswer : host::kDialogOk;   // Return is Apply while there are boxes to apply, else Ok: the window closes, as Close
	// THE VIEW STAYS LIVE under it (asked 2026-12-04: "allow mouse to still deform water if window is up (it's small we can see real time effect on the sides)"):
	// a press in the view outside the window dips the water, and drags the selected surface's handles; nothing else there is pressed (editor_main.cpp
	// PressForTheLiveView says why)
	spec.viewStaysLive = true;
	spec.widgets = { about, pick, pictureLabel, shown, shownLabel, boxesLabel, defaults };

	// the eight boxes, a row each: its words, the box, its range (off when there is nothing to set). 20 apart: the fifth is the height (added 2026-12-04
	// for the AvP port), the sixth the floor, the seventh and eighth the sharpness and the ring edge (added 2026-12-05), which ends above what AvPx draws (292)
	for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
	{
		host::DialogWidget label, box, range;
		int32_t const y = 128 + 20 * (int32_t)k;

		label.type = host::DialogWidgetType::Label;
		label.text = kBoxes[k].words;
		label.box = { 28, y, 150, 18 };
		label.enabled = haveBoxes;
		box.type = host::DialogWidgetType::Edit;
		box.text = typed && typed->size() == (size_t)kWaterNumbers ? (*typed)[k] : shownText[k];
		box.most = 11;   // the longest whole number a record can hold, -2147483648, shown whole
		box.box = { 186, y, 70, 18 };
		box.enabled = haveBoxes;
		// a click in the box, or Tab to it, takes its number whole: what is typed then replaces it (asked 2026-12-04: "you can click in the value boxes you
		// have to use tab which sucks"; 250 typed after a click in a box showing 100 made 100250, which Apply refuses)
		box.takeWhole = true;
		range.type = host::DialogWidgetType::Label;
		range.text = RangeWords(kBoxes[k]);
		range.box = { 266, y, 220, 18 };
		range.enabled = haveBoxes;
		spec.widgets.push_back(label);
		spec.widgets.push_back(box);
		spec.widgets.push_back(range);
	}

	spec.widgets.push_back(drawn1);
	spec.widgets.push_back(drawn2);
	spec.widgets.push_back(toldLabel);
	spec.widgets.push_back(hint);
	spec.widgets.push_back(apply);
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

	// a press on an off part says why, and the window stays open
	spec.onOffPress = [waterfall](std::vector<host::DialogWidget> &widgets, size_t part)
	{
		if (part < widgets.size() && widgets[part].type == host::DialogWidgetType::Button && widgets[part].answer == kPickAnswer)
		{
			Say("Water Options (AvPx): Pick texture... is a selected water surface's or waterfall's, or every water surface's with none selected: this level has no water surface");
			return;
		}

		Say("Water Options (AvPx): " + OffWhy(waterfall));
	};

	WaterGizmo_ShowGrid(haveBoxes);   // the grid over the selected surface's water, or every surface's, while the window is open (water_gizmo.h)

	host::Dialogs_Form(spec, [sets, own, shownText, every, count](int32_t answer, std::vector<host::DialogWidget> const &widgets)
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

		if (answer == kPickAnswer && sets == Sets::Every)
		{
			// EVERY SURFACE'S PICTURE, asked first as Apply to all is (a pool is often set apart on purpose); the window comes back once the pictures are
			// done, the boxes as typed, saying whether it was written (added 2026-12-05 for the AvP port)
			host::Dialogs_Confirm("No specific water module is selected. Pick a texture for all water modules?", [typedNow, count](bool yes)
			{
				if (!yes)
				{
					Say("Water Options (AvPx): no texture picked for all: nothing written");
					OpenWindow(&typedNow, "Not picked: nothing written");
					return;
				}

				const std::function<void(bool)> again = [typedNow, count](bool written)
				{
					OpenWindow(&typedNow, !written ? std::string() :
						std::string(count == 1 ? "Applied to it" : "Applied to all " + std::to_string((long long)count)) + ": Close keeps it; Ctrl+Z, once it is closed, takes it back");
				};

				if (!WaterGizmo_PickEveryPicture(again))
				{
					Say("Water Options (AvPx): the pictures can't be shown now: nothing written");
					OpenWindow(&typedNow, "Not picked: nothing written");
				}
			});
			return;
		}

		if (answer == kPickAnswer)
		{
			// the selected one's picture, by the pictures themselves; this window comes back once the grid is done, the boxes as typed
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
		if (answer == kDefaultsAnswer && sets != Sets::None)
		{
			std::vector<std::string> typedDefaults(kWaterNumbers);

			for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
			{
				typedDefaults[k] = std::to_string((long long)kBoxes[k].stock);
			}

			OpenWindow(&typedDefaults, "Defaults typed in: Apply writes them, Close leaves the numbers in use");
			return;
		}

		// APPLY (its button, or Return) writes, and the window opens again at once, showing the numbers in use; a refusal opens it as typed, saying why in it.
		// CLOSE, Esc, or nothing to set (Return is Ok then) write nothing more: what was applied stays applied (the show tick has taken effect already)
		if (answer != kApplyAnswer || sets == Sets::None || typedNow.size() != (size_t)kWaterNumbers)
		{
			return;
		}

		std::vector<int32_t> numbers(kWaterNumbers, 0), write(kWaterNumbers, 1);

		for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
		{
			// for every surface, a box still as it opened (a number they all use, or "mixed") is not written: each keeps its own
			if (sets == Sets::Every && typedNow[k] == shownText[k])
			{
				write[k] = 0;
				continue;
			}

			if (!ReadBox(typedNow[k], shownText[k], own[k], kBoxes[k], &numbers[k]))
			{
				std::string const why = std::string(kBoxes[k].name) + " is " + std::to_string((long long)kBoxes[k].least) + " to " + std::to_string((long long)kBoxes[k].most) +
					kBoxes[k].unit + ", default " + std::to_string((long long)kBoxes[k].stock);

				Say("Water Options (AvPx): not changed: " + why);
				OpenWindow(&typedNow, "Not changed: " + why);   // the window again, as typed
				return;
			}
		}

		// written only when a number IN USE changed (stock's typed for a 0 is no change); stock's is kept as 0, so all of them at stock's is version 1 again
		bool changed = false;

		for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
		{
			if (!write[k])
			{
				continue;
			}

			if (sets == Sets::One)
			{
				changed = changed || InUse(numbers[k], kBoxes[k]) != InUse(own[k], kBoxes[k]);
			}

			for (size_t i = 0; sets == Sets::Every && i < count; i++)
			{
				changed = changed || InUse(numbers[k], kBoxes[k]) != InUse(every[kWaterNumbers * i + k], kBoxes[k]);
			}

			numbers[k] = Kept(numbers[k], kBoxes[k]);
		}

		if (sets == Sets::Every)
		{
			std::string const all = EveryWords(count);

			if (!changed)
			{
				Say(all + ": nothing to apply: each has those numbers already");
				OpenWindow(&typedNow, "Nothing to apply: these are the numbers in use");
				return;
			}

			// ASKED FIRST, never a silent write to every pool (asked 2026-12-04: "If no water module is selected then dialog 'no specific module is selected, apply to
			// all water modules?' I can see people making green water with death volumes": one pool is often set apart on purpose). No writes nothing, and the window
			// comes back as typed
			host::Dialogs_Confirm("No specific water module is selected. Apply to all water modules?", [numbers, write, typedNow, count](bool yes)
			{
				if (!yes)
				{
					Say("Water Options (AvPx): not applied to all: nothing written");
					OpenWindow(&typedNow, "Not applied: nothing written");
					return;
				}

				ApplyToEvery(numbers, write, typedNow, count);
			});
			return;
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

		// WaterGizmo_SetNumbers writes it (one step of Ctrl+Z), or says why not on the status line: the window again as typed, with those words
		if (!WaterGizmo_SetNumbers(numbers.data()))
		{
			char const *const why = statusWords;

			OpenWindow(&typedNow, "Not written: " + std::string(why ? why : "the level wasn't changed"));
			return;
		}

		host::WaterLook_FollowNow();   // AvPx reads the level's water again now, so the words say what it draws
		DrawnWords(&status, &first, &second);
		Say(name + " applied (Ctrl+Z takes it back): " + status);
		OpenWindow(nullptr, "Applied: Close keeps it; Ctrl+Z, once it is closed, takes it back");   // the window stays open, showing the numbers in use
	});
}
