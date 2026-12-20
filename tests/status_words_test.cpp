// status_words_test.cpp: the status line's words are a copy the status line owns (openinteng/engine/core/status_words.h). Twice the status line read freed memory because it held a pointer
// into another string's buffer; these checks set it from strings that are then given new words, moved, cleared and freed, and read it back. Written 2026-11-18 by Melanikus
// (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>
#include <string.h>

#include <memory>
#include <string>
#include <type_traits>
#include <utility>

#include "status_words.h"

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

// NO ADDRESS KEPT (2026-12-14): From takes a tag, never a pointer, so no caller can make it compare an address a freed string left behind. This stops the build if
// From(char const *) ever comes back
template <typename T, typename = void> struct AsksByAddress : std::false_type {};
template <typename T> struct AsksByAddress<T, std::void_t<decltype(std::declval<T const &>().From(std::declval<char const *>()))>> : std::true_type {};
struct KeptAnAddress   // the old shape: the check must see it
{
	bool From(char const *) const;
};

static_assert(AsksByAddress<KeptAnAddress>::value, "the check sees a From that takes a pointer");
static_assert(!AsksByAddress<StatusWords>::value, "StatusWords::From must not take a pointer (status_words.h, NO ADDRESS KEPT)");

static bool Says(StatusWords const &status, char const *words)
{
	char const *const now = status;

	return now != nullptr && strcmp(now, words) == 0;
}

int main()
{
	printf("THE STATUS LINE'S WORDS\n");

	StatusWords status;

	Check((char const *)status == nullptr, "at the start nothing is said (null)");

	// the case that bit (RelightTheView): the status set from a string, the string then given longer words (a new buffer, the old one freed)
	std::string lightWords = "Picked: light 123, its marker under the pointer";

	status = lightWords.c_str();
	lightWords = "view re-lit: 12 modules, and enough more words that the string needs a buffer of its own";
	Check(Says(status, "Picked: light 123, its marker under the pointer"), "set from a string that then gets new, longer words: the status keeps its own words");
	Check((char const *)status != lightWords.c_str(), "and they are not the string's buffer");

	// a string moved away, cleared, and one that is freed
	std::string moved = "Light 123 copied (V pastes it at the camera)";

	status = moved.c_str();

	std::string const taken = std::move(moved);

	moved.clear();
	Check(Says(status, "Light 123 copied (V pastes it at the camera)"), "set from a string that is then moved away and cleared: the status keeps its own words");

	{
		std::unique_ptr<std::string> gone(new std::string("Doors closed: the doors are drawn shut and Save Intensities lights them so"));

		status = gone->c_str();
	}

	Check(Says(status, "Doors closed: the doors are drawn shut and Save Intensities lights them so"), "set from a string that is then freed: the status keeps its own words");

	// set from its own words (light_screen.cpp's keep, "statusWords = statusWords")
	status = (char const *)status;
	Check(Says(status, "Doors closed: the doors are drawn shut and Save Intensities lights them so"), "set from its own words: the same words");

	// a buffer written in place after it was set: the status keeps the words it was given
	char buffer[64] = "Camera speed: 6";

	status = buffer;
	strcpy_s(buffer, sizeof(buffer), "Camera speed: 9");
	Check(Says(status, "Camera speed: 6"), "a buffer written in place later: the status keeps the words it was given until it is set again");

	// From: whether the words standing are the ones a place that asks set with its own tag (the bar's cut-off titles, a save's first words, Merge's save words)
	char cutOff[16] = "Mode, Options";

	status.Tag(cutOff, StatusTag::CutOffTitles);
	Check(status.From(StatusTag::CutOffTitles) && Says(status, "Mode, Options"), "set with a tag: From says they are its words, and the words are as given");
	Check(!status.From(StatusTag::MergeSave) && !status.From(StatusTag::SaveNotFinished) && !status.From(StatusTag::None), "and no other tag's, nor None's");
	cutOff[0] = '\0';
	Check(status.From(StatusTag::CutOffTitles) && Says(status, "Mode, Options"), "the buffer emptied later: still the tag's, and the words as they were set");
	status = "Mode, Options";
	Check(!status.From(StatusTag::CutOffTitles), "the same words set plainly: no longer the tag's");
	status.Tag("Mode, Options", StatusTag::CutOffTitles);
	status.Say("Waypoint 3 made on the floor", StatusSayer::WaypointMouse);
	Check(!status.From(StatusTag::CutOffTitles) && status.Sayer() == StatusSayer::WaypointMouse, "nor after a Say");

	// THE FREED ADDRESS (2026-12-14): words set from a string that is then freed, and its buffer later given to the words of one of the places that ask From (a heap
	// hands a freed block out again). A move hands a long string's buffer over, so here the asker's string surely owns the buffer the words were set from
	{
		StatusWords line;
		std::string someone = "Not exported: sound\\ambient\\drip.wav: the file can't be read, it is not a WAV file";

		line = someone.c_str();

		std::string asker = std::move(someone);   // the asker's string now owns that buffer

		asker = "Texture Map: Merge: the changes were not saved";   // shorter: the same buffer
		Check(!line.From(StatusTag::MergeSave), "words set from a buffer that later holds an asker's own words: From is false, the asker never set them");
		line.Tag(asker.c_str(), StatusTag::MergeSave);
		Check(line.From(StatusTag::MergeSave) && Says(line, "Texture Map: Merge: the changes were not saved"), "set by the asker with its tag: From is true");
	}

	// nothing said again
	status = nullptr;
	Check((char const *)status == nullptr && !status.From(StatusTag::None), "set to null: nothing is said, and From is false");
	status.Tag(nullptr, StatusTag::MergeSave);
	Check((char const *)status == nullptr && !status.From(StatusTag::MergeSave), "a tag on no words: nothing is said, and From is false");
	status = "";
	Check(Says(status, ""), "set to empty words: an empty line, not null");

	// WHO SAID THEM (Vasquez 11-19, the owner's status line call): Say keeps the sayer, any plain setting is Other's, and the screens inteng draws no status line on draw it only
	// while the words are their own mouse tool's
	Check(status.Sayer() == StatusSayer::Other, "a plain setting is Other's");
	status.Say("No waypoint under the pointer: none is current now", StatusSayer::WaypointMouse);
	Check(Says(status, "No waypoint under the pointer: none is current now") && status.Sayer() == StatusSayer::WaypointMouse, "Say sets the words (copied, as a plain setting) and the sayer");
	status = "Base is waypoint 0";
	Check(status.Sayer() == StatusSayer::Other, "the next plain setting (a menu item's words) is Other's again");
	status.Say("FMVs\\message47.smk: SMK2 128 x 96", StatusSayer::StrategyView);
	Check(status.Sayer() == StatusSayer::StrategyView, "the edit view's words are the StrategyView's");
	status.Say(nullptr, StatusSayer::StrategyView);
	Check((char const *)status == nullptr && status.Sayer() == StatusSayer::Other, "Say with nothing to say: nothing said, and no sayer");
	status.Say("C:\\Users\\someone\\Documents\\Genshd1.RIF opened", StatusSayer::WaypointMouse);
	Check(Says(status, "Genshd1.RIF opened"), "Say cuts a full path to its name too (the privacy rule)");

	Check(StatusWords_ShownWhereIntengHidesIt(StatusSayer::WaypointMouse, true, false), "the Waypoint screen draws its mouse tool's words");
	Check(!StatusWords_ShownWhereIntengHidesIt(StatusSayer::Other, true, false) && !StatusWords_ShownWhereIntengHidesIt(StatusSayer::StrategyView, true, false),
		"and no other words (inteng's: none)");
	Check(StatusWords_ShownWhereIntengHidesIt(StatusSayer::StrategyView, false, true), "Strategy's edit view draws its own words");
	Check(!StatusWords_ShownWhereIntengHidesIt(StatusSayer::Other, false, true) && !StatusWords_ShownWhereIntengHidesIt(StatusSayer::WaypointMouse, false, true),
		"and no other words (the view's own hint is not drawn)");
	Check(!StatusWords_ShownWhereIntengHidesIt(StatusSayer::WaypointMouse, false, false) && !StatusWords_ShownWhereIntengHidesIt(StatusSayer::StrategyView, false, false),
		"elsewhere it has no say");
	// THE AUTO-PLOT'S WORDS (the owner 11-21: "When I try to run alien auto link I don't see anything", "It takes forever?"): its progress and end line were plain settings,
	// so the Waypoint screen hid them all through a 112 s whole-level plot
	Check(StatusWords_ShownWhereIntengHidesIt(StatusSayer::WaypointPlot, true, false), "the Waypoint screen draws the auto-plot's progress and end line");
	Check(!StatusWords_ShownWhereIntengHidesIt(StatusSayer::WaypointPlot, false, true) && !StatusWords_ShownWhereIntengHidesIt(StatusSayer::WaypointPlot, false, false),
		"and only there");

	// WHICH SCREENS DRAW IT (StatusWords_Drawn): inteng's own screens without a status line draw none, whoever said the words; the Waypoint screen and Strategy's edit
	// view draw their own tools' words only; every other screen draws it
	{
		StatusSayer const everySayer[] = { StatusSayer::Other, StatusSayer::WaypointMouse, StatusSayer::StrategyView, StatusSayer::WaypointPlot };
		bool hubHides = true;
		bool otherDraws = true;

		for (StatusSayer const sayer : everySayer)
		{
			hubHides = hubHides && !StatusWords_Drawn(StatusScreen::Hierarchy, sayer) && !StatusWords_Drawn(StatusScreen::TrackEditing, sayer) &&
				!StatusWords_Drawn(StatusScreen::Hub, sayer);
			otherDraws = otherDraws && StatusWords_Drawn(StatusScreen::Other, sayer);
			Check(StatusWords_Drawn(StatusScreen::Waypoint, sayer) == StatusWords_ShownWhereIntengHidesIt(sayer, true, false) &&
				StatusWords_Drawn(StatusScreen::StrategyEditView, sayer) == StatusWords_ShownWhereIntengHidesIt(sayer, false, true),
				"the Waypoint screen and Strategy's edit view draw what StatusWords_ShownWhereIntengHidesIt says, sayer " + std::to_string((int)sayer));
		}

		Check(hubHides, "the Hierarchy screen, the track being edited and the hub draw no status line, whoever said the words");
		Check(otherDraws, "every other screen draws it, whoever said the words");

		// MODULE LINKING DRAWS IT (a named difference from inteng, the choice of 2026-12-20: "Bring the status line back"): its picks, links and AutoLink runs say
		// what they did at the foot of the view ("Current module: SHED06 (0 links)", "Close Branch done", "AutoLink: running")
		bool linkingDraws = true;

		for (StatusSayer const sayer : everySayer)
		{
			linkingDraws = linkingDraws && StatusWords_Drawn(StatusScreen::ModuleLinking, sayer);
		}

		Check(linkingDraws, "Module Linking draws the status line, whoever said the words");
	}

	// A LEAD FOR ONE SAYER (Dietrich 2026-11-23, the alpha.6 cut: All stock maps' level in front of the plot's own progress, which it says later in the frame)
	{
		StatusWords led;
		char const *const plot = "Auto-plot: module 69 of 120 (CAVERNH-02), way 860 of 1418: searching";

		led.SetLead(StatusSayer::WaypointPlot, "All stock maps: level 17 of 22, battle.RIF: ");
		led.Say(plot, StatusSayer::WaypointPlot);
		Check(std::string(led) == std::string("All stock maps: level 17 of 22, battle.RIF: ") + plot && led.Sayer() == StatusSayer::WaypointPlot,
			"with a lead, the lead sayer's words are held with the lead in front: " + std::string(led));
		Check(led.LedWords() == plot, "and its own words, without the lead, are kept for the run's line: " + led.LedWords());

		led.Say("All stock maps: level 17 of 22, battle.RIF: plotting", StatusSayer::WaypointPlot);
		Check(std::string(led) == "All stock maps: level 17 of 22, battle.RIF: plotting" && led.LedWords() == plot,
			"words that start with the lead already (the run's own line) are held as they are, and leave the led words alone: " + std::string(led));

		led.Say("Waypoint 3 made on the floor", StatusSayer::WaypointMouse);
		Check(std::string(led) == "Waypoint 3 made on the floor", "another sayer's words get no lead: " + std::string(led));
		led = "Saved a copy";
		Check(std::string(led) == "Saved a copy" && led.Sayer() == StatusSayer::Other, "nor a plain setting's");

		led.SetLead(StatusSayer::WaypointPlot, "All stock maps: level 18 of 22, invasion_p.RIF: ");
		Check(led.LedWords().empty(), "a new lead forgets the led words of the one before (the next level's line never shows the last level's plot)");

		led.ClearLead();
		led.Say(plot, StatusSayer::WaypointPlot);
		Check(std::string(led) == plot && led.LedWords().empty(), "with the lead cleared, the plot's words are its own again: " + std::string(led));
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
