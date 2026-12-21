// status_words.h: the status line's words, OWNED by the status line. Setting them copies the text, so the status line never points at a string that is changed, moved or freed
// later. Written 2026-11-18 by Melanikus (Dietrich) for AVP_OpenInteng, after twice the status line read freed memory: it held a pointer into another string's buffer
// (lightWords, given new words by RelightTheView). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
//   statusWords = text;        copies text (a null pointer: nothing is said); text may be the status line's own words
//   (char const *)statusWords  the words, or null; they stay as they are until the next setting
//   statusWords.Tag(text, t)   as statusWords = text, and the words are marked as t's (StatusTag below)
//   statusWords.From(t)        true when the last setting was Tag(..., t): the words still standing are t's
// NO ADDRESS KEPT (2026-12-14): From once compared the pointer the words were last set from. A string freed after setting them (a temporary, a function's own)
// could leave that address behind, the heap could hand the same block to an asker's own string, and From then said yes to words the asker never gave. Now the three
// places that ask mark their own settings with a tag, and the status line keeps no address at all.
// NO FULL PATH (2026-11-18, Drake, Bishop's privacy item for alpha.1): the status line is on the screen, and so in screenshots: the copy has every full path in the words cut to
// its file's or folder's name (screen_names.h), "Saved a copy: C:\Users\<name>\...\Invasion.RIF" says "Saved a copy: Invasion.RIF". The log keeps its own full words.
// WHO SAID THEM (2026-11-19, Vasquez, THE OWNER'S CALL through Bishop, alpha.3 "Status line call"): inteng draws no status line on the Waypoint screen or in Strategy's edit view;
// ours draws one there WHILE the mouse tools have something to say (a named difference). The mouse tools set their words with Say(text, sayer); any plain setting is Other's, so
// the next menu item, key or screen's words hide the line again, as inteng's.
//   statusWords.Say(text, s)   as statusWords = text, said by s
//   statusWords.Sayer()        who set the words last (Other when nothing is said)
// A LEAD FOR ONE SAYER (2026-11-23, Dietrich, Bishop 2's order for the alpha.6 cut; the owner records All stock maps' run): while a run of many levels plots each
// one, the plot says its own progress every frame of its search, AFTER the run's line was drawn, so the held words were the plot's alone (no level) and the
// screen said "plotting" (all_stock_maps_ui.h). With a lead set for a sayer, every Say by it that doesn't start with the lead is held as lead + its words, and
// those words, without the lead, are kept for the run to show in its own line:
//   statusWords.SetLead(s, lead)   from now on s's words are led by lead (a new lead forgets the led words of the one before)
//   statusWords.ClearLead()        no lead, and no led words
//   statusWords.LedWords()         the last words s said under the lead, without it ("" none since the lead was set)

#pragma once

#include <string>

#include "screen_names.h"

enum class StatusSayer
{
	Other,           // any plain setting (statusWords = text)
	WaypointMouse,   // Waypoint mode by mouse: a pick, a link, a refusal with its reason (waypoint_mouse.cpp)
	StrategyView,    // Strategy's edit view: a Message's FMV, an edit refused with its reason (strategy_screen.cpp)
	WaypointPlot,    // Waypoint mode's auto-plot: its progress while it plots and its end line (autoplot_command.cpp; the owner 11-21, "When I try to run alien auto link I
	                 // don't see anything")
};

// Whose words these are, for the three places that ask whether the words still standing are their own (From). Any setting without a tag is None's
enum class StatusTag
{
	None,              // any setting but Tag(): statusWords = text, Say
	SaveNotFinished,   // a save's first words, "Not saved: the save did not finish": still standing, nothing the save called has said why it stopped (editor_main.cpp)
	CutOffTitles,      // the titles past the toolbar's edge (editor_panels.cpp)
	MergeSave,         // Texture Map Merge's save words (texture_submodes.cpp)
};

class StatusWords
{
public:
	StatusWords() = default;
	StatusWords(StatusWords const &) = delete;
	StatusWords &operator=(StatusWords const &) = delete;

	StatusWords &operator=(char const *text)
	{
		Set(text);
		sayer = StatusSayer::Other;
		tag = StatusTag::None;
		return *this;
	}

	void Tag(char const *text, StatusTag t)
	{
		*this = text;
		tag = text ? t : StatusTag::None;
	}

	void Say(char const *text, StatusSayer who)
	{
		if (text && !leadWords.empty() && who == leadSayer && std::string(text).compare(0, leadWords.size(), leadWords) != 0)
		{
			led = text;
			std::string const both = leadWords + text;

			Set(both.c_str());
		}
		else
		{
			Set(text);
		}

		sayer = text ? who : StatusSayer::Other;
		tag = StatusTag::None;
	}

	void SetLead(StatusSayer who, std::string const &lead)
	{
		if (who != leadSayer || lead != leadWords)
		{
			led.clear();
		}

		leadSayer = who;
		leadWords = lead;
	}

	void ClearLead()
	{
		leadWords.clear();
		led.clear();
	}

	std::string const &LedWords() const
	{
		return led;
	}

	operator char const *() const
	{
		return held ? words.c_str() : nullptr;
	}

	bool From(StatusTag t) const
	{
		return held && t != StatusTag::None && t == tag;
	}

	StatusSayer Sayer() const
	{
		return held ? sayer : StatusSayer::Other;
	}

private:
	void Set(char const *text)
	{
		if (!text)
		{
			held = false;
			words.clear();
			return;
		}

		std::string copy(host::ScreenNames_Cut(text));   // copied first (text may point into words itself), every full path cut to its name

		words.swap(copy);
		held = true;
	}

	std::string words;
	StatusTag tag = StatusTag::None;
	bool held = false;
	StatusSayer sayer = StatusSayer::Other;
	StatusSayer leadSayer = StatusSayer::Other;
	std::string leadWords;   // "": no lead
	std::string led;         // the lead sayer's last words under the lead, without it
};

// The status line on a screen where inteng draws none: drawn there only while its words are that screen's own tools' (the Waypoint screen: Waypoint by mouse, and its auto-plot's
// progress and end line, the owner 11-21; Strategy's edit view: the view's FMV and refusal words). Elsewhere this has no say (false)
inline bool StatusWords_ShownWhereIntengHidesIt(StatusSayer sayer, bool onWaypointScreen, bool inStrategyEditView)
{
	return (onWaypointScreen && (sayer == StatusSayer::WaypointMouse || sayer == StatusSayer::WaypointPlot)) || (inStrategyEditView && sayer == StatusSayer::StrategyView);
}

// The words the status line says now with one more clause after them: "now; clause", or the clause alone when the line says nothing (null or empty); with no clause (null or empty),
// the words as they are. For words said BESIDE the line's own, never in their place: "no sound device: the editor runs without sound" is said when a screen first opens sound, which is
// the frame after the screen said its own name, and a person with no sound device must still read which screen this is (2026-12-21: on Linux with no sound device, Mode > Object
// Placement left only the sound words on the status line). The clause is the newest, so a line too long for its buffer keeps it, and the first (panel_paint.h, PanelPaint_AnswerText).
inline std::string StatusWords_WithClause(char const *now, char const *clause)
{
	std::string const words = now ? now : "";

	if (!clause || !clause[0])
	{
		return words;
	}

	return words.empty() ? std::string(clause) : words + "; " + clause;
}

// The screen the status line is on, for StatusWords_Drawn. The screens inteng draws no status line on are each named; every other screen is Other. When two fit at
// once (the Hierarchy screen opened over another), the caller gives the first of them in this list
enum class StatusScreen
{
	Hierarchy,          // the Hierarchy screen: inteng draws only its own text (HierarchyTextLines) and the dialogs
	TrackEditing,       // the track screen while a track is being edited
	Hub,                // the hub: FUN_004452b0 draws only the view, the bar and its dialogs (its strings are all prompts)
	Waypoint,           // the Waypoint screen
	ModuleLinking,      // Module Linking: FUN_004c1a90 draws only its own rows (the legend, the picks, the counts, the view distance, the follow), and ours draws
	                    // the status line too (a named difference, StatusWords_Drawn)
	StrategyEditView,   // Strategy's edit view: FUN_005356b0 draws its own four lines
	Other,              // any other screen: inteng draws the status line there
};

// Whether the status line draws its words this frame on that screen, said by that sayer. The words are kept either way (the harness's state line keeps every word,
// drawn or not). A text panel, a polygon screen or the chooser open over the view hides the line on every screen; the caller asks that itself
inline bool StatusWords_Drawn(StatusScreen screen, StatusSayer sayer)
{
	switch (screen)
	{
	case StatusScreen::Waypoint:
		return StatusWords_ShownWhereIntengHidesIt(sayer, true, false);
	case StatusScreen::StrategyEditView:
		return StatusWords_ShownWhereIntengHidesIt(sayer, false, true);
	case StatusScreen::Other:
		return true;
	case StatusScreen::ModuleLinking:
		// A NAMED DIFFERENCE FROM INTENG (the choice of 2026-12-20: "Bring the status line back"): inteng draws no status line here and its link commands say
		// nothing (module-linking-closeout ML-T2, ML-M-27). Ours draws every word said here, so a pick, a link and an AutoLink run each say at the foot of the
		// view what they did: "Current module: SHED06 (0 links)", "Close Branch done", "AutoLink: running"
		return true;
	case StatusScreen::Hierarchy:
	case StatusScreen::TrackEditing:
	case StatusScreen::Hub:
		return false;
	}

	return false;
}
