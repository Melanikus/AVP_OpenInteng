// See sky_clock_window.h. Written 2026-12-14 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <functional>
#include <string>
#include <vector>

#include "dialog_box.h"
#include "dialogs.h"
#include "editor_shared.h"   // statusWords: the status line
#include "sky_clock_window.h"
#include "star_proof_view.h"

namespace
{
	int32_t const kPlayAnswer = 10;    // the Play / Stop button, and Return's
	int32_t const kResetAnswer = 11;   // Reset

	std::string said;
	uint32_t clockWindow = 0;    // the window's number while it is asked for and not answered (dialogs.h; 0: none): its top line is kept while it is the one up
	std::string lineShown;       // the words that line has now

	void Say(std::string const &text)
	{
		said = text;
		statusWords = said.c_str();
	}

	// THE SPEED TYPED (HOSTILE INPUT, Tao 3): whole digits only, one to nine of them, nothing else (no sign, no point, no letter, no space), then the clock's own
	// range check (StarProof_ClockPlayAt). False, with the words, when it is not such a number
	bool SpeedOf(std::string const &text, double *seconds, std::string *why)
	{
		if (text.empty() || text.size() > 9)
		{
			*why = "the speed is a whole number of sim seconds a real second, 1 to 360000000";
			return false;
		}

		for (char const c : text)
		{
			if (c < '0' || c > '9')
			{
				*why = "the speed is a whole number of sim seconds a real second, 1 to 360000000 (digits only)";
				return false;
			}
		}

		*seconds = (double)atoll(text.c_str());
		return true;
	}

	std::string ClockWords()
	{
		int64_t hundredths = 0;
		char words[160];

		if (!host::StarProof_ClockHundredths(&hundredths))
		{
			return "The level's clock can't be read.";
		}

		_snprintf_s(words, sizeof(words), _TRUNCATE, "System hour %.2f, %s", (double)hundredths / 100.0,
			host::StarProof_ClockPlaying() ? ("playing at " + host::StarProof_ClockSpeed()).c_str() : "stopped.");
		return words;
	}

	void OpenWindow(std::string const &speedText, std::string const &told)
	{
		host::DialogFormSpec spec;
		host::DialogWidget clock, speedLabel, speed, playButton, resetButton, closeButton, hint, toldLabel;
		bool const playing = host::StarProof_ClockPlaying();

		clock.type = host::DialogWidgetType::Label;
		clock.text = ClockWords();
		lineShown = clock.text;
		clock.box = { 12, 20, 456, 18 };
		speedLabel.type = host::DialogWidgetType::Label;
		speedLabel.text = "Speed, sim seconds a real second (1 to 360000000):";
		speedLabel.box = { 12, 54, 350, 18 };
		speed.type = host::DialogWidgetType::Edit;
		speed.text = speedText;
		speed.most = 9;
		speed.takeWhole = true;
		speed.box = { 372, 52, 96, 20 };
		playButton.type = host::DialogWidgetType::Button;
		playButton.text = playing ? "Stop" : "Play";
		playButton.answer = kPlayAnswer;
		playButton.box = { 12, 92, 90, 22 };
		resetButton.type = host::DialogWidgetType::Button;
		resetButton.text = "Reset";
		resetButton.answer = kResetAnswer;
		resetButton.box = { 112, 92, 90, 22 };
		closeButton.type = host::DialogWidgetType::Button;
		closeButton.text = "Close";
		closeButton.answer = host::kDialogEscape;
		closeButton.box = { 378, 92, 90, 22 };
		hint.type = host::DialogWidgetType::Label;
		hint.text = "Reset: the level's saved start, held. Enter: Play or Stop. Esc: Close.";
		hint.box = { 12, 126, 456, 18 };
		toldLabel.type = host::DialogWidgetType::Label;
		toldLabel.text = told;
		toldLabel.box = { 12, 150, 456, 18 };

		spec.title = "AvPx Sky Map: the sky's clock";
		spec.width = 480;
		spec.height = 184;
		spec.returnAnswer = kPlayAnswer;
		spec.viewStaysLive = true;   // the view and the clock go on behind it
		spec.widgets = { clock, speedLabel, speed, playButton, resetButton, closeButton, hint, toldLabel };

		clockWindow = host::Dialogs_Form(spec, [](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			std::string const typed = (widgets.size() > 2) ? widgets[2].text : std::string();

			clockWindow = 0;   // it closed, or opens again below

			if (answer == kPlayAnswer)
			{
				if (host::StarProof_ClockPlaying())
				{
					host::StarProof_ClockStop();
					Say("AvPx Sky Map: stopped (Play plays it on)");
				}
				else
				{
					double seconds = 0.0;
					std::string why;

					if (!SpeedOf(typed, &seconds, &why))
					{
						Say("AvPx Sky Map: nothing changed: " + why);
						OpenWindow(typed, "Nothing changed: " + why);
						return;
					}

					Say(host::StarProof_ClockPlayAt(seconds));
				}

				OpenWindow(typed, said);
			}
			else if (answer == kResetAnswer)
			{
				// Reset in the window's own words (StarProof_ClockToStart's are Sky Map's, with its key): the level's saved start, held
				bool const reset = std::string(host::StarProof_ClockToStart()).find("back at the system's start") != std::string::npos;

				Say(reset ? "AvPx Sky Map: reset: the clock is at the level's saved start, held (Play plays it on)" :
					"AvPx Sky Map: nothing reset: the game has no star system on its sky here");
				OpenWindow(typed, said);
			}
			else
			{
				Say("AvPx Sky Map: closed; the clock " + std::string(host::StarProof_ClockPlaying() ? "goes on" : "is held") + " (reloading the level returns it to its start)");
			}
		});
	}
}

void host::SkyClockWindow_Frame()
{
	if (clockWindow == 0)
	{
		return;
	}

	std::string const now = ClockWords();

	// (only while the clock's own window is the one up: one that waits its turn, or another asker's form, is not written on)
	if (now != lineShown && host::Dialogs_SetFormLabel(clockWindow, 0, now))
	{
		lineShown = now;
	}
}

void host::SkyClockWindow_Open()
{
	if (!host::StarProof_ClockKnown())
	{
		Say("AvPx Sky Map: this level has no star system the game reads, so there is no sky to play");
		return;
	}

	char speed[24];

	_snprintf_s(speed, sizeof(speed), _TRUNCATE, "%.0f", host::StarProof_ClockSecondsASecond());
	OpenWindow(speed, std::string());
}
