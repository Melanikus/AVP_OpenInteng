// shapes_start_screen.h: SHAPES PART 3 in the editor: the FOUND form at the start, the player's maps searched one a frame, the list written, the level
// opened again. Written 2026-11-23 by Melanikus (Frost) for AVP_OpenInteng, on Bishop 2's order (alpha.6), to Drake's spec
// (AvP-docs/director/plan-first-launch-shapes.md, and his answers of 11-23). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// AT THE START, once the level is open (editor_main.cpp): the list of maps already searched is read from AVP_OpenInteng.ini (shapes_scanned.h), and the maps
// found (shapes_start.h ShapesStart_MapsFound).
//   - NO LIST YET (the player never said Yes): when there is something to search (shapes_start.h ShapesStart_ShouldAsk), the FOUND form opens over the level
//     at the first frame it can (Drake's Dialogs_Form, first_launch_ui.h: where Open Inteng is, where it belongs, what it found, "Make them now?"). Yes searches
//     every map; Not now searches nothing and the form asks again at the next start (the owner: "Ask again next start").
//     (Only while the Construction hub is the screen and quiet: see THE QUESTIONS ARE THE HUB'S below.)
//   - A LIST (Yes was said once): every map not on it is searched, without asking (the owner: "whenever any new map not in its ini is found it'll scan it too").
// EACH FRAME, ONE MAP (Drake's trigger, shapes_trigger.h), so the editor keeps drawing: read once and hashed, those very bytes searched (shapes_start.h), new
// shapes written CREATE_NEW into <game>\shape_rifs. A level the editor opens later joins the search. AT THE END the list is written into the ini (every other
// byte kept, first_launch_screen.h FirstLaunch_WriteIni), the status line says it ("Shapes: 2 new maps scanned, 5 new shapes in shape_rifs"), and after the
// first search that wrote any shape the open level is opened again, so its new shapes are drawn (Drake's condition; the editor's reopen checks that nothing
// runs on it and nothing is unsaved). AT THE CLOSE a list that changed since is written too, so an editor closed mid-search keeps what it searched.
// A MAP NOT BY REBELLION, opened, with shapes shape_rifs lacks, asks first (the disclaimer: Continue, or Don't load this map's shapes). THE QUESTIONS ARE THE HUB'S: the FOUND form and
// the disclaimer open only while the Construction hub is the screen and quiet (the setting's hubIsQuiet); on any other screen they wait, the search stopped behind the disclaimer, and
// open at the first frame the hub is up. The state line says the wait.
// ONE ANSWER HOLDS FOR THE FILE: Don't load is kept by the map's SHA-256 and carries over to the file the editor itself saves from it (the SHA-256 of the bytes written to the
// file, a package when the file was packed, replaces the old line); Escape holds for the sitting only (nothing kept in the ini, so the next start asks again), and the editor's save of that map is known for the sitting too.
// NAMED GAP: a hierarchy model saved from Hierarchy mode is named by its relative path (avp_huds\<name>.rif), which the trigger never read, so that save carries nothing over: a model
// that was declined asks again after the save. (The trigger's unit holds that a save of a path it never read changes no list.)
// A HIDDEN TEST RUN does none of this unless its ini says ShapesInTests=1 under [Editor] (read only in a hidden run: a player's ini can't switch it).
#pragma once

#include <functional>
#include <string>

namespace host
{
	struct ShapesStartSetting
	{
		std::string programFolder;   // the editor's own folder
		std::string dataFolder;      // the checked data folder (the one holding avp_rifs)
		std::string settingsFile;    // AVP_OpenInteng.ini beside the program
		bool fromIni = false;        // the data folder is the one DataFolder= names (said so on the form)
		bool on = true;              // false: nothing at all (a hidden run without ShapesInTests=1, or a start with no level)
		std::function<void(std::string const &)> say;   // the status line
		// the open level opened again (the editor's: it checks nothing runs, nothing is unsaved and no window waits). It gives back "" when the level was opened again,
		// else the words of why not and how to see the shapes: those are said WITH the search's end words, which are said after it and would put them out of sight
		std::function<std::string()> reopen;
		// whether the Construction hub is the screen and quiet now (the editor's: no menu loop, no key held, nothing running on the level): the two forms open only then
		// and wait on any other screen. None given: always yes (a host with no screens)
		std::function<bool()> hubIsQuiet;
		// THE REOPEN WAITS, THEN RUNS BY ITSELF (the reopen-waits design, D2). Whether something holds the level now (the editor's table of holders, level_holders.h, and what runs on it), with its
		// plain words; and whether a key or a mouse button is held or a menu is open. The first search's reopen, refused by a holder, does not give up: it waits, the status line says on what, and
		// at the first frame nothing holds and no key or button is held it runs and says so. None given: nothing holds and no input is held (a host with no screens)
		std::function<bool(std::string *what)> reopenHeld;
		std::function<bool()> inputBusy;
	};

	// At the start, once its level is open
	void ShapesStartScreen_Begin(ShapesStartSetting const &setting);

	// Every frame (editor_panels.cpp): the form opened once, then one map searched; at the end, the list written and said
	void ShapesStartScreen_Frame();

	// A level the editor opened (its file as the game read it, level_view.h LevelView_FilePath): searched too, once a list is kept or Yes said
	void ShapesStartScreen_LevelOpened(std::string const &path);

	// The editor saved the level it opened as path (the file as the game read it): the SHA-256 (64 hex letters) of the bytes the save wrote to savedPath carries the map's answer
	// over: a map declined keeps its decline, an Escaped one stays known for the sitting (shapes_trigger.h Saved)
	void ShapesStartScreen_LevelSaved(std::string const &path, std::string const &savedSha256, std::string const &savedPath, bool overTheOpenedFile);

	// Whether a save of this path has an answer to carry over (it was read by the search): the editor works the saved file's SHA-256 out only then
	bool ShapesStartScreen_WantsSavedSum(std::string const &path);

	// At the editor's close: the list written when it changed since it was last written
	void ShapesStartScreen_AtClose();

	// The state line's "shapes" field: "off", "nothing to search", "asking", "asking (waits for the Construction hub)", "asking (the form is open)", "not now",
	// "searching <taken> of <found>", "disclaimer waits for the Construction hub: <file>, <n> new shapes", "disclaimer open: <file>, <n> new shapes",
	// "done; <n> new maps scanned, <m> new shapes in shape_rifs" (this run's counts)
	std::string ShapesStartScreen_StateWords();
}
