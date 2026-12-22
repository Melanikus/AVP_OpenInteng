// See sky_map_screen.h. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The sky window's code is the Environment window's sun tabs as they were in strategy_screen.cpp (added there 2026-12-06 for the AvP port), moved
// here with the sun's pages alone: the window's own first tab and its boxes stayed in Strategy Data.

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "avpx_sun.h"
#include "avpx_weather.h"
#include "dialog_box.h"
#include "dialogs.h"
#include "editor_shared.h"
#include "level_file.h"
#include "level_objects.h"
#include "sky_map_screen.h"

namespace
{
	char const *const kSkyTitle = "Sun, air, day and weather (AvPx)";

	// The weather's tab comes after the sun's three pages
	int32_t const kWeatherPage = host::kSunPages;
	int32_t const kTabCount = host::kSunPages + 1;

	// THE TABS: one for each of the game's pages of the level's own sun. A part is given in the window, but the toolkit moves it onto the screen as the
	// window opens (dialog_box.cpp Placed), so a page shown later is put where the first tab's head now is, plus the page's own distance from it
	struct SkyTabs
	{
		size_t first = 0;      // the first tab's head (the STAR page's)
		size_t sunFirst = 0;   // the sun's parts (avpx_sun.h)
		size_t weatherFirst = 0;   // the weather's parts (avpx_weather.h)
		int32_t headTop = 0;   // where the heads were given, in the window
		int32_t pageTop = 0;   // where a page's first row was given, in the window
	};

	// What the window was opened with, kept for its OK and for showing it again after a refusal
	struct SkyForm
	{
		host::SunRead sun;                  // the level's sun as read when the window first opened: what "changed" is measured against
		SunSettings::Settings sunNow = {};  // the choices now, to show them again after a refusal
		host::WeatherRead weather;                       // the level's weather, the same way
		WeatherSettings::Settings weatherNow = {};       // the weather's choices now
		int32_t page = 0;                   // the tab shown: the game's pages, kSunStarPage first
		SkyTabs tabs;                       // where the window's parts are, as SkyShow made them
	};

	void Say(std::string const &words)
	{
		statusWords = words.c_str();
	}

	// The tab picked now
	int32_t TabPicked(std::vector<host::DialogWidget> const &parts, SkyTabs const &tabs)
	{
		for (int32_t page = 0; page < kTabCount && tabs.first + (size_t)page < parts.size(); page++)
		{
			if (parts[tabs.first + (size_t)page].checked)
			{
				return page;
			}
		}

		return 0;
	}

	// Shows the page of the tab picked now (each shown row that applies to the picks now, avpx_sun.h)
	void ShowTab(std::vector<host::DialogWidget> &parts, SkyTabs const &tabs)
	{
		if (tabs.first + (size_t)kTabCount > parts.size())
		{
			return;
		}

		int32_t const shift = parts[tabs.first].box.y - tabs.headTop;   // 0 before the window opens; the window's top on the screen after

		int32_t const page = TabPicked(parts, tabs);

		host::SunForm_Show(parts, tabs.sunFirst, page, shift + tabs.pageTop);   // the weather's page is none of the sun's: every sun part is hidden
		host::WeatherForm_Show(parts, tabs.weatherFirst, page == kWeatherPage, shift + tabs.pageTop);
	}

	void SkyShow(SkyForm const &form);

	void SkyLeft(SkyForm form, int32_t answer, std::vector<host::DialogWidget> const &widgets)
	{
		if (answer != host::kDialogOk)
		{
			return;
		}

		// the choices and the tab shown kept, so a refusal shows the window again as left (a box that can't be read shows its last good value), then
		// read; one that can't be read is said, and the window shown again
		SunSettings::Settings wanted = form.sun.settings;
		WeatherSettings::Settings weatherWanted = form.weather.settings;
		std::string wrong;

		form.sunNow = host::SunForm_Picked(widgets, form.tabs.sunFirst, form.sunNow);
		form.weatherNow = host::WeatherForm_Picked(widgets, form.tabs.weatherFirst, form.weatherNow);
		form.page = TabPicked(widgets, form.tabs);

		if (!host::SunForm_Read(widgets, form.tabs.sunFirst, form.sun.settings, &wanted, &wrong))
		{
			Say(std::string(kSkyTitle) + ": " + wrong);
			DialogMessage(wrong, [form]() { SkyShow(form); });
			return;
		}

		if (!host::WeatherForm_Read(widgets, form.tabs.weatherFirst, form.weather.settings, &weatherWanted, &wrong))
		{
			Say(std::string(kSkyTitle) + ": " + wrong);
			DialogMessage(wrong, [form]() { SkyShow(form); });
			return;
		}

		bool const sunChanged = !host::Sun_Same(wanted, form.sun.settings);
		bool const weatherChanged = !host::Weather_Same(weatherWanted, form.weather.settings);

		if (!sunChanged && !weatherChanged)
		{
			Say(std::string(kSkyTitle) + ": nothing changed, so nothing was written");
			return;
		}

		std::string said;
		std::string why;

		// each write swaps the level in whole, so the list of its objects is loaded again after each
		if (sunChanged)
		{
			host::SunResult const result = host::Sun_Write(LevelObjects_OpenForEdit(), wanted, &why);

			if (result != host::SunResult::Done)
			{
				std::string const words = std::string(kSkyTitle) + ": the sun: " + host::SunWords(result) + (why.empty() ? std::string() : " (" + why + ")");

				Say(words);
				DialogMessage(words);
				return;
			}

			SunSettings::Row const &star = SunSettings::RowOf(0);   // the table's first row is the star (sun_settings.h)

			LoadTheObjectListAgain();   // the level was swapped in whole: every Chunk * held before is gone
			said = std::string("the sun written: ") + (star.pickWords ? star.pickWords(wanted.star) : "");
		}

		if (weatherChanged)
		{
			host::WeatherResult const result = host::Weather_Write(LevelObjects_OpenForEdit(), weatherWanted, &why);

			if (result != host::WeatherResult::Done)
			{
				std::string const words = std::string(kSkyTitle) + ": " + (said.empty() ? "" : said + "; ") + "the weather: " + host::WeatherWords(result) +
				                          (why.empty() ? std::string() : " (" + why + ")");

				Say(words);
				DialogMessage(words);
				return;
			}

			LoadTheObjectListAgain();
			said += std::string(said.empty() ? "" : "; ") + "the weather written: " + (weatherWanted.kind == WeatherSettings::kRain ? "rain" : weatherWanted.kind == WeatherSettings::kSnow ? "snow" : "none");
		}

		Say(std::string(kSkyTitle) + ": " + said);
	}

	// The window: the tabs' heads, then the sun's pages, the window as wide as their rows and as tall as the tallest page, the page left shown
	void SkyShow(SkyForm const &form)
	{
		host::DialogFormSpec spec;
		SkyForm shown = form;
		int32_t y = 32;   // under the title bar, where Strategy's forms start their first row
		int32_t x = 12;
		int32_t right = 0;

		spec.title = kSkyTitle;
		spec.width = 600;
		shown.tabs = SkyTabs();
		shown.tabs.first = spec.widgets.size();
		shown.tabs.headTop = y;

		for (int32_t page = 0; page < kTabCount; page++)
		{
			host::DialogWidget head;

			head.type = host::DialogWidgetType::Tab;
			head.text = page == kWeatherPage ? host::WeatherForm_PageWords() : host::SunForm_PageWords(page);
			head.group = 1;
			head.checked = page == form.page;
			head.box = { x, y, FormWordsWidth(head.text) + 16, 20 };
			x += head.box.width + 4;
			spec.widgets.push_back(head);
		}

		y += 30;
		shown.tabs.pageTop = y;
		shown.tabs.sunFirst = host::SunForm_Add(&spec.widgets, form.sunNow, 12, [](std::string const &words) { return FormWordsWidth(words); }, &right);
		spec.width = right + 12 > spec.width ? right + 12 : spec.width;
		shown.tabs.weatherFirst = host::WeatherForm_Add(&spec.widgets, form.weatherNow, 12, [](std::string const &words) { return FormWordsWidth(words); }, &right);
		spec.width = right + 12 > spec.width ? right + 12 : spec.width;

		for (int32_t page = 0; page < host::kSunPages; page++)
		{
			int32_t const foot = host::SunForm_Foot(page, shown.tabs.pageTop);

			y = foot > y ? foot : y;
		}

		y = host::WeatherForm_Foot(shown.tabs.pageTop) > y ? host::WeatherForm_Foot(shown.tabs.pageTop) : y;

		SkyTabs const tabs = shown.tabs;

		ShowTab(spec.widgets, tabs);

		// a tab pressed (or a tick box: no page changes) shows its page; a pick changed shows the rows that apply to it, and a preset fills every choice
		spec.onCheck = [tabs](std::vector<host::DialogWidget> &parts, size_t) { ShowTab(parts, tabs); };
		spec.onChange = [tabs](std::vector<host::DialogWidget> &parts, size_t index)
		{
			std::string why;

			if (index == tabs.sunFirst + 1)
			{
				host::SunForm_UsePreset(parts, tabs.sunFirst);
			}

			if (host::SunForm_HoldToDrawn(parts, tabs.sunFirst, &why))
			{
				Say(std::string(kSkyTitle) + ": " + why);
			}

			ShowTab(parts, tabs);
		};

		host::DialogWidget ok, cancel;

		ok.type = host::DialogWidgetType::Button;
		ok.text = "OK";
		ok.answer = host::kDialogOk;
		ok.box = { spec.width / 2 - 110, y + 8, 100, 22 };
		cancel.type = host::DialogWidgetType::Button;
		cancel.text = "Cancel";
		cancel.answer = host::kDialogEscape;
		cancel.box = { spec.width / 2 + 10, y + 8, 100, 22 };
		spec.widgets.push_back(ok);
		spec.widgets.push_back(cancel);
		spec.height = y + 70;

		host::Dialogs_Form(spec, [shown](int32_t answer, std::vector<host::DialogWidget> const &widgets) { SkyLeft(shown, answer, widgets); });
	}
}

void host::SkyMapSky_Open()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		Say(std::string(kSkyTitle) + ": no level is held to work on");
		return;
	}

	SkyForm form;
	host::SunResult const read = host::Sun_Read(open, &form.sun);
	host::WeatherResult const weatherRead = host::Weather_Read(open, &form.weather);

	// the window only when the editor may change the level's sun and its weather (avpx_sun.h and avpx_weather.h say why it may not)
	if (weatherRead != host::WeatherResult::Done || form.weather.refusedWhole)
	{
		std::string const words = std::string(kSkyTitle) + ": this level's own weather can't be changed here: " +
		                          (weatherRead != host::WeatherResult::Done ? host::WeatherWords(weatherRead) : "it holds a weather record this Open Inteng can't read");

		Say(words);
		DialogMessage(words);
		return;
	}

	if (read != host::SunResult::Done || form.sun.refusedWhole)
	{
		std::string why;

		if (read == host::SunResult::CantRead)
		{
			why = "its AvPx data can't be read" + (form.sun.damage.empty() ? std::string() : " (" + form.sun.damage + ")");
		}
		else if (read == host::SunResult::TwoContainers)
		{
			why = "it holds two AVPXDATA blocks (avpx_data.h)";
		}
		else
		{
			why = read != host::SunResult::Done ? host::SunWords(read) : "it holds a sun record this Open Inteng can't read";
		}

		std::string const words = std::string(kSkyTitle) + ": this level's own sun can't be changed here: " + why;

		Say(words);
		DialogMessage(words);
		return;
	}

	form.sunNow = form.sun.settings;
	form.weatherNow = form.weather.settings;

	if (form.sun.fellBack > 0)
	{
		Say(std::string(kSkyTitle) + ": the level's sun record had " + std::to_string(form.sun.fellBack) + " choice(s) the game takes as their default (the first: " +
		    form.sun.firstBad + "); they are shown so");
	}

	SkyShow(form);
}
