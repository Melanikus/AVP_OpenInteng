// avpx_only_notice.cpp: THE AVPX-ONLY NOTICE (#161; avpx_only_notice.h says what and why). Written 2026-12-09 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
#include "avpx_only_notice.h"

#include <string>

#include "avpx_rain.h"         // the rain items' commands, kRainAddCommand to kRainWindEveryRoomCommand
#include "dialogs.h"           // Dialogs_Form
#include "nobody_watching.h"   // NobodyWatching: a run with -picture
#include "sky_map_screen.h"    // kSkyMapSunCommand: Sky > Sun, air and day (AvPx)...

namespace host
{
	namespace
	{
		// THE WORDS ASKED FOR ON 2026-12-09, exactly, nothing added: one row for each tool, in AvpxOnlyTool's order
		AvpxOnlyWords const kWords[(int)AvpxOnlyTool::Count] =
		{
			{ "AvPx only: Sky Map", { "In Steam's AvP a player sees the plain sky: one colour, with or without stars.",
			                          "Stock sky: Strategy Data > Level > AvP Environment Settings..." } },
			{ "AvPx only: Rain", { "In Steam's AvP a player sees no rain in these rooms.", "Steam's AvP has no rain setting." } },
			{ "AvPx only: Water Surface", { "In Steam's AvP a player sees no water here.", "Steam's AvP has no water setting." } },
			{ "AvPx only: Waterfall", { "In Steam's AvP a player sees no waterfall here.", "Steam's AvP has no waterfall setting." } },
			{ "AvPx only: Carries riders", { "In Steam's AvP the track object moves but carries no one.", "" } },
			{ "AvPx only: Set Parent", { "In Steam's AvP the track object moves without the objects set on it.", "" } },
			// the Weather screen's row is not among the words asked for on 2026-12-09: it is the Waterfall's words with the subject changed (2026-12-27)
			{ "AvPx only: Weather", { "In Steam's AvP a player sees no weather or water flow here.", "Steam's AvP has no weather or water setting." } },
		};

		bool shown[(int)AvpxOnlyTool::Count] = {};   // in this run: false until the tool's notice has been shown
		bool showWithNobodyWatching = false;         // -avpxnotices

		// The window's size and its parts' places, in its own pixels: wide enough for the longest line at the editor's text width
		int32_t const kWidth = 640, kLineX = 0x14, kLineWidth = 600, kLineHeight = 0x12, kFirstLineY = 0x16, kLineStep = 0x18;
	}

	AvpxOnlyWords const &AvpxOnlyNotice_Words(AvpxOnlyTool tool)
	{
		int const at = (int)tool;

		return kWords[(at >= 0 && at < (int)AvpxOnlyTool::Count) ? at : 0];
	}

	AvpxOnlyTool AvpxOnlyNotice_ToolOf(IntengWork work, int32_t command)
	{
		if (work == IntengWork::SkyMapEnter || work == IntengWork::SkyClock || (work == IntengWork::SkyMap && command == kSkyMapSunCommand))
		{
			return AvpxOnlyTool::SkyMap;
		}

		// the rain's five items, on Strategy Data's Module flags (Sky Map's own Rain menu was taken out 2026-12-12: sky_map_screen.h)
		if (work == IntengWork::Strategy && command >= kRainAddCommand && command <= kRainWindEveryRoomCommand)
		{
			return AvpxOnlyTool::Rain;
		}

		if (work == IntengWork::WaterSurface || work == IntengWork::WaterOptions)
		{
			return AvpxOnlyTool::WaterSurface;
		}

		if (work == IntengWork::Waterfall)
		{
			return AvpxOnlyTool::Waterfall;
		}

		if (work == IntengWork::WeatherEnter)
		{
			return AvpxOnlyTool::Weather;
		}

		return AvpxOnlyTool::Count;
	}

	bool AvpxOnlyNotice_Due(AvpxOnlyTool tool)
	{
		int const at = (int)tool;

		return at >= 0 && at < (int)AvpxOnlyTool::Count && !shown[at] && (!NobodyWatching() || showWithNobodyWatching);
	}

	void AvpxOnlyNotice_Then(AvpxOnlyTool tool, std::function<void()> const &then)
	{
		if (!AvpxOnlyNotice_Due(tool))
		{
			if (then)
			{
				then();
			}

			return;
		}

		shown[(int)tool] = true;

		AvpxOnlyWords const &words = AvpxOnlyNotice_Words(tool);
		DialogFormSpec spec;
		int32_t y = kFirstLineY;

		spec.title = words.title;
		spec.width = kWidth;

		for (char const *line : words.lines)
		{
			if (!line || !*line)
			{
				continue;
			}

			DialogWidget label;

			label.type = DialogWidgetType::Label;
			label.box = { kLineX, y, kLineWidth, kLineHeight };
			label.text = line;
			spec.widgets.push_back(label);
			y += kLineStep;
		}

		DialogWidget ok;

		ok.type = DialogWidgetType::Button;
		ok.box = { (kWidth - 0x32) / 2, y + 6, 0x32, 0x10 };
		ok.text = "Ok";
		ok.answer = kDialogOk;
		spec.widgets.push_back(ok);
		spec.height = y + 6 + 0x3c;

		// Ok or Escape alike: the notice was read or put away, and the tool goes on
		Dialogs_Form(spec, [then](int32_t, std::vector<DialogWidget> const &)
		{
			if (then)
			{
				then();
			}
		});
	}

	void AvpxOnlyNotice_ShowWithNobodyWatching()
	{
		showWithNobodyWatching = true;
	}
}
