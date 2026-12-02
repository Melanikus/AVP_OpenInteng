// water_options.cpp: see water_options.h. Written 2026-12-01 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include <windows.h>

#include <stdint.h>

#include <string>
#include <vector>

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
}

void WaterOptions_Open()
{
	std::string const water = WaterGizmo_CurrentWords();
	std::string const fall = WaterfallGizmo_CurrentWords();
	std::string const selected = !water.empty() ? water : fall;   // never both: making one current forgets the other (water_gizmo.h)

	host::DialogWidget about, pick, shown, shownLabel, close;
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
	close.type = host::DialogWidgetType::Button;
	close.text = "Close";
	close.answer = host::kDialogOk;
	close.box = { 432, 108, 100, 22 };
	spec.title = "Water Options (AvPx)";
	spec.width = 548;
	spec.height = 146;
	spec.widgets = { about, pick, shown, shownLabel, close };

	// a tick or an untick takes effect at once, so the water is seen to go and come back with the window still open
	spec.onCheck = [](std::vector<host::DialogWidget> &widgets, size_t box)
	{
		if (box < widgets.size() && widgets[box].type == host::DialogWidgetType::Check && widgets[box].checked != host::WaterLook_Shown())
		{
			host::WaterLook_SetShown(widgets[box].checked);
			Say(ShownWords(widgets[box].checked));
		}
	};

	host::Dialogs_Form(spec, [](int32_t answer, std::vector<host::DialogWidget> const &)
	{
		if (answer != kPickAnswer)
		{
			return;
		}

		// the selected one's picture, by the pictures themselves; this window comes back once the grid is done
		if (!WaterGizmo_PickPicture(WaterOptions_Open) && !WaterfallGizmo_PickPicture(WaterOptions_Open))
		{
			Say("Water Options (AvPx): no water surface or waterfall is selected: click one in the view, then Water Options (AvPx) again");
		}
	});
}
