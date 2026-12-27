// See weather_screen.h. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE LEVEL'S WEATHER FORM: the Weather screen's Weather > The level's weather... The parts, their reading and the write are avpx_weather.h's own (WeatherForm_Add, _Show, _Picked, _Read, and
// Weather_Write on OK); nothing of the AVPXWTHR record is typed a second time here. The form is a Dialogs_Form, so it waits its turn behind any other window.

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "avpx_weather.h"
#include "dialog_box.h"
#include "dialogs.h"
#include "editor_shared.h"
#include "level_file.h"
#include "level_objects.h"
#include "weather_screen.h"

namespace
{
	char const *const kTitle = "The level's weather (AvPx)";

	// the form's first row, from the window's top, and the heading above it
	int32_t const kHeadTop = 32;
	int32_t const kRowsTop = kHeadTop + 28;

	std::string words;   // the status line's text, kept here (statusWords points into it)

	void Say(std::string const &text)
	{
		words = text;
		statusWords = words.c_str();
	}

	// What the form holds between its showings: the level's weather as read when it first opened (what "changed" is measured against), and the choices now, to show them again after a refusal
	struct WeatherForm
	{
		host::WeatherRead weather;
		WeatherSettings::Settings now = {};
		size_t first = 0;   // the weather's parts (avpx_weather.h), after the heading
	};

	void Show(WeatherForm const &form);

	// The rows as the picks now say (the crystals row shows only for snow). A part is given in the window, but the toolkit moves it onto the screen as the window opens (dialog_box.cpp Placed), so
	// the heading, which is the first part, tells how far the window moved
	void ShowRows(std::vector<host::DialogWidget> &parts, size_t first)
	{
		if (parts.empty())
		{
			return;
		}

		host::WeatherForm_Show(parts, first, true, parts[0].box.y - kHeadTop + kRowsTop);
	}

	void Left(WeatherForm form, int32_t answer, std::vector<host::DialogWidget> const &widgets)
	{
		if (answer != host::kDialogOk)
		{
			return;
		}

		// the choices kept, so a refusal shows the window again as left (a box that can't be read shows its last good value), then read; one that can't be read is said, and the window shown again
		WeatherSettings::Settings wanted = form.weather.settings;
		std::string wrong;

		form.now = host::WeatherForm_Picked(widgets, form.first, form.now);

		if (!host::WeatherForm_Read(widgets, form.first, form.weather.settings, &wanted, &wrong))
		{
			Say(std::string(kTitle) + ": " + wrong);
			DialogMessage(wrong, [form]() { Show(form); });
			return;
		}

		if (host::Weather_Same(wanted, form.weather.settings))
		{
			Say(std::string(kTitle) + ": nothing changed, so nothing was written");
			return;
		}

		std::string why;
		host::WeatherResult const result = host::Weather_Write(LevelObjects_OpenForEdit(), wanted, &why);

		if (result != host::WeatherResult::Done)
		{
			std::string const refusal = std::string(kTitle) + ": the weather: " + host::WeatherWords(result) + (why.empty() ? std::string() : " (" + why + ")");

			Say(refusal);
			DialogMessage(refusal);
			return;
		}

		LoadTheObjectListAgain();   // the level was swapped in whole: every Chunk * held before is gone
		Say(std::string(kTitle) + ": the weather written: " + (wanted.kind == WeatherSettings::kRain ? "rain" : wanted.kind == WeatherSettings::kSnow ? "snow" : "none"));
	}

	void Show(WeatherForm const &form)
	{
		host::DialogFormSpec spec;
		WeatherForm shown = form;
		int32_t right = 0;

		spec.title = kTitle;
		spec.width = 600;

		host::DialogWidget head;

		head.type = host::DialogWidgetType::Label;
		head.text = "What the level says about its weather: on every module of the level.";
		head.box = { 12, kHeadTop, FormWordsWidth(head.text) + 8, 18 };
		spec.widgets.push_back(head);

		shown.first = host::WeatherForm_Add(&spec.widgets, form.now, 12, [](std::string const &text) { return FormWordsWidth(text); }, &right);
		spec.width = right + 12 > spec.width ? right + 12 : spec.width;
		spec.width = head.box.x + head.box.width + 12 > spec.width ? head.box.x + head.box.width + 12 : spec.width;

		int32_t const foot = host::WeatherForm_Foot(kRowsTop);
		size_t const first = shown.first;

		ShowRows(spec.widgets, first);

		// a pick changed shows the rows that apply to it
		spec.onChange = [first](std::vector<host::DialogWidget> &parts, size_t) { ShowRows(parts, first); };

		host::DialogWidget ok, cancel;

		ok.type = host::DialogWidgetType::Button;
		ok.text = "OK";
		ok.answer = host::kDialogOk;
		ok.box = { spec.width / 2 - 110, foot + 8, 100, 22 };
		cancel.type = host::DialogWidgetType::Button;
		cancel.text = "Cancel";
		cancel.answer = host::kDialogEscape;
		cancel.box = { spec.width / 2 + 10, foot + 8, 100, 22 };
		spec.widgets.push_back(ok);
		spec.widgets.push_back(cancel);
		spec.height = foot + 70;

		host::Dialogs_Form(spec, [shown](int32_t answer, std::vector<host::DialogWidget> const &widgets) { Left(shown, answer, widgets); });
	}
}

void host::WeatherScreen_OpenForm()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		Say(std::string(kTitle) + ": no level is held to work on");
		return;
	}

	WeatherForm form;
	host::WeatherResult const read = host::Weather_Read(open, &form.weather);

	// the window only when the editor may change the level's weather (avpx_weather.h says why it may not)
	if (read != host::WeatherResult::Done || form.weather.refusedWhole)
	{
		std::string const refusal = std::string(kTitle) + ": this level's own weather can't be changed here: " +
		                            (read != host::WeatherResult::Done ? host::WeatherWords(read) : "it holds a weather record this Open Inteng can't read");

		Say(refusal);
		DialogMessage(refusal);
		return;
	}

	form.now = form.weather.settings;

	if (form.weather.fellBack > 0)
	{
		Say(std::string(kTitle) + ": the level's weather record had " + std::to_string(form.weather.fellBack) + " choice(s) the game takes as their default (the first: " + form.weather.firstBad + ")");
	}

	Show(form);
}
