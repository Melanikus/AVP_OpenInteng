// See weather_screen.h. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE LEVEL'S WEATHER FORM: the Weather screen's Weather > The level's weather... The parts, their reading and the write are avpx_weather.h's own (WeatherForm_Add, _Show, _Picked, _Read, and
// Weather_Write on OK); nothing of the AVPXWTHR record is typed a second time here. The form is a Dialogs_Form, so it waits its turn behind any other window.
//
// THE LEVEL'S LOOK AND PLAY FORM: Weather > The level's look and play..., on the same pattern: the parts, their reading and the write are avpx_flood.h's own (FloodForm_Add, _Show, _Picked,
// _Read, and Flood_Write on OK), every row made from the game's own table (flood_settings.h). This file adds the window round them, and one note: water chosen on a level whose own weather
// is not rain is said under the rows, as the game's rule (the game keeps the build-up as snow, and its log says why).

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

#include "avpx_flood.h"
#include "avpx_rain.h"      // kRainViewCommand: Rain rooms... shows the rain's own view of the Module flags page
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

	void Say(std::string const &text)
	{
		statusWords = text.c_str();   // the status line copies the words (status_words.h)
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

	char const *const kFloodTitle = "The level's look and play (AvPx)";

	// What the look and play form holds between its showings, as the weather's: the level's record as read when it first opened, the choices now, and whether the level's own weather is rain
	struct FloodForm
	{
		host::FloodRead flood;
		FloodSettings::Settings now;
		bool rains = false;   // the level's own weather (AVPXWTHR) is rain: without it the game keeps the build-up as snow
		size_t first = 0;     // the form's parts (avpx_flood.h), after the heading
		size_t note = 0;      // the note under the rows that says so
	};

	void ShowFlood(FloodForm const &form);

	// The rows as the picks now say (a number's box shows only with "this level's"), and the note under them when water is picked on a level whose weather is not rain. The heading, the first
	// part, tells how far the window moved as it opened (ShowRows above)
	void ShowFloodRows(std::vector<host::DialogWidget> &parts, size_t first, size_t note, bool rains)
	{
		if (parts.size() <= note)
		{
			return;
		}

		int32_t const moved = parts[0].box.y - kHeadTop;

		host::FloodForm_Show(parts, first, true, moved + kRowsTop);
		parts[note].visible = !rains && host::FloodForm_Picked(parts, first, FloodSettings::Settings()).material == kAvPxCardMaterialWater;
		parts[note].box.y = moved + host::FloodForm_Foot(kRowsTop) + 4;
	}

	// how many fields of the table are the level's own, not the game's
	int LevelsOwn(FloodSettings::Settings const &settings)
	{
		int own = 0;

		for (int i = 0; i < FloodSettings::kFieldCount; i++)
		{
			own += settings.field[i] != FloodSettings::kGameOwn ? 1 : 0;
		}

		return own;
	}

	void LeftFlood(FloodForm form, int32_t answer, std::vector<host::DialogWidget> const &widgets)
	{
		if (answer != host::kDialogOk)
		{
			return;
		}

		// the choices kept, so a refusal shows the window again as left, then read; one that can't be read is said, and the window shown again (Left above)
		FloodSettings::Settings wanted = form.flood.settings;
		std::string wrong;

		form.now = host::FloodForm_Picked(widgets, form.first, form.now);

		if (!host::FloodForm_Read(widgets, form.first, form.flood.settings, &wanted, &wrong))
		{
			Say(std::string(kFloodTitle) + ": " + wrong);
			DialogMessage(wrong, [form]() { ShowFlood(form); });
			return;
		}

		if (host::Flood_Same(wanted, form.flood.settings))
		{
			Say(std::string(kFloodTitle) + ": nothing changed, so nothing was written");
			return;
		}

		std::string why;
		host::FloodResult const result = host::Flood_Write(LevelObjects_OpenForEdit(), wanted, &why);

		if (result != host::FloodResult::Done)
		{
			std::string const refusal = std::string(kFloodTitle) + ": " + host::FloodWords(result) + (why.empty() ? std::string() : " (" + why + ")");

			Say(refusal);
			DialogMessage(refusal);
			return;
		}

		LoadTheObjectListAgain();   // the level was swapped in whole: every Chunk * held before is gone
		Say(std::string(kFloodTitle) + ": written: " + (wanted.material == kAvPxCardMaterialWater ? "water" : "snow") + " builds up, " + std::to_string(LevelsOwn(wanted)) + " of " +
		    std::to_string(FloodSettings::kFieldCount) + " settings the level's own");
	}

	void ShowFlood(FloodForm const &form)
	{
		host::DialogFormSpec spec;
		FloodForm shown = form;
		int32_t right = 0;

		spec.title = kFloodTitle;
		spec.width = 600;

		host::DialogWidget head;

		head.type = host::DialogWidgetType::Label;
		head.text = "What builds up on the ground, and how it looks and plays: a setting left as the game's own follows the game.";
		head.box = { 12, kHeadTop, FormWordsWidth(head.text) + 8, 18 };
		spec.widgets.push_back(head);

		shown.first = host::FloodForm_Add(&spec.widgets, form.now, 12, [](std::string const &text) { return FormWordsWidth(text); }, &right);
		spec.width = right + 12 > spec.width ? right + 12 : spec.width;
		spec.width = head.box.x + head.box.width + 12 > spec.width ? head.box.x + head.box.width + 12 : spec.width;

		host::DialogWidget note;

		note.type = host::DialogWidgetType::Label;
		note.text = "The level's own weather is not rain: the game keeps the build-up as snow (Weather > The level's weather...).";
		note.box = { 12, 0, FormWordsWidth(note.text) + 8, 18 };
		note.visible = false;
		shown.note = spec.widgets.size();
		spec.widgets.push_back(note);
		spec.width = note.box.x + note.box.width + 12 > spec.width ? note.box.x + note.box.width + 12 : spec.width;

		int32_t const foot = host::FloodForm_Foot(kRowsTop) + 26;   // the note's row under the rows
		size_t const first = shown.first;
		size_t const noteAt = shown.note;
		bool const rains = shown.rains;

		ShowFloodRows(spec.widgets, first, noteAt, rains);

		// a pick changed shows the box of a number made the level's own, and the note when water is picked
		spec.onChange = [first, noteAt, rains](std::vector<host::DialogWidget> &parts, size_t) { ShowFloodRows(parts, first, noteAt, rains); };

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

		host::Dialogs_Form(spec, [shown](int32_t answer, std::vector<host::DialogWidget> const &widgets) { LeftFlood(shown, answer, widgets); });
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

void host::WeatherScreen_OpenFloodForm()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || !open->Level())
	{
		Say(std::string(kFloodTitle) + ": no level is held to work on");
		return;
	}

	FloodForm form;
	host::FloodResult const read = host::Flood_Read(open, &form.flood);

	// the window only when the editor may change the level's look and play (avpx_flood.h says why it may not)
	if (read != host::FloodResult::Done || form.flood.refusedWhole || form.flood.newerLayout)
	{
		host::FloodResult const why = read != host::FloodResult::Done ? read : form.flood.refusedWhole ? host::FloodResult::RefusedWhole : host::FloodResult::NewerLayout;
		std::string const refusal = std::string(kFloodTitle) + ": this level's own look and play can't be changed here: " + host::FloodWords(why);

		Say(refusal);
		DialogMessage(refusal);
		return;
	}

	// the level's own weather, for the note under the rows: rain only when the level says rain (a weather the editor can't read says no rain)
	host::WeatherRead weather;

	form.rains = host::Weather_Read(open, &weather) == host::WeatherResult::Done && weather.has && weather.settings.kind == WeatherSettings::kRain;
	form.now = form.flood.settings;

	if (form.flood.fellBack > 0)
	{
		Say(std::string(kFloodTitle) + ": the level's record had " + std::to_string(form.flood.fellBack) + " setting(s) the game takes as its own (the first: " + form.flood.firstBad + ")");
	}

	ShowFlood(form);
}

// RAIN ROOMS (weather_screen.h): the way back is kept here, read by the Module flags page's Exit (editor_main.cpp ExitTheMode) and forgotten when Strategy Data is left any
// other way (editor_main.cpp OnScreenChanged)
namespace
{
	bool rainRoomsFromHere = false;
}

void host::WeatherScreen_RainRooms()
{
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	size_t strategy = kIntengScreenCount;

	for (size_t s = 0; s < kIntengScreenCount; s++)
	{
		strategy = strcmp(kIntengScreens[s].name, "Strategy Data") == 0 ? s : strategy;
	}

	if (!open || !open->Level() || strategy >= kIntengScreenCount)
	{
		Say("Rain rooms (AvPx): open a level first");
		return;
	}

	// Strategy Data shown, its Module flags page (command 0x2, the flag page with nothing picked) and the rain's view on it (View Flag > Rain (AvPx) as it always was),
	// the way back marked only once both are in place
	ShowTheScreen(strategy);
	StrategyModeCommand(0x2);
	StrategyModeCommand(kRainViewCommand);
	rainRoomsFromHere = true;
	Say("Rain rooms (AvPx): the rooms that rain are drawn orange; pick rooms, then F ticks their rain and Shift+F takes it off; Exit goes back to Weather and Water");
}

bool host::WeatherScreen_RainRoomsOpen()
{
	return rainRoomsFromHere;
}

void host::WeatherScreen_RainRoomsForget()
{
	rainRoomsFromHere = false;
}
