// strategy_tab_screen.cpp: THE TAB BETWEEN OBJECT PLACEMENT AND STRATEGY DATA, the editor's side: what is current on Object Placement read with the ID Strategy Data knows
// it by and made current again, the Tab's entry (EnterStrategyFromPlacement), its way back (LeaveStrategyForPlacement, LeaveTheModeOrGoBack), what a screen change and a level's
// close let go of (StrategyTab_ScreenChanges, PlacementGravityAndTab_LevelGoes), and the state line's word for what is current (CurrentThingWords). Which object goes across is the rule of strategy_tab.h, with no level in it; this file reads the level for it. Written 2026-12-28 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <string.h>

#include <string>
#include <vector>

#include "editor_shared.h"   // what the editor's own files share (the names this file uses of editor_main.cpp, and the ones it makes for it)
#include "strategy_tab.h"    // the hand-over's rule
#include "level_file.h"        // OpenLevelFile, LevelIdentity: the open level, and which level it is
#include "level_objects.h"     // LevelObjects_OpenForEdit, LevelObjects_Level: the level the screens edit
#include "object_key.h"      // ObjectKey_FindOrFirst, ObjectKey_IsAModule: whether an ID names a placed object
#include "strategy_lookup.h"   // host::ListGenerators, host::GeneratorRef: a generator's ID, the game's own
#include "special_mode.h"      // host::SpecialMode: Object Placement's special objects, and which one is current
#include "avpx_riders.h"       // host::RideObject_Of: a placed object's name, for the state line

// ---- THE TAB BETWEEN OBJECT PLACEMENT AND STRATEGY DATA (strategy_tab.h says the rule; the entry is EnterStrategyFromPlacement, by Object Placement's keys)

static host::StrategyTab strategyTab;       // the Tab's hand-over (strategy_tab.h): what was current on Object Placement, kept from the entry to the way back
static bool strategyTabCrossing = false;   // true while the Tab's entry or its way back changes the screen: OnScreenChanged keeps Gravity across it

// Object Placement's own special objects and placed hierarchies, each with the ID Strategy Data knows it by, in the order its Find lists them (the special objects in the file's order,
// then the hierarchies). A generator's or a bad guy's ID is the game's own (AVP_Generator_Chunk::CalculateID through host::ListGenerators: the first AVPGENER of its name, as
// BadGuyLiveBegin takes it); a sound's and a particle generator's are the ones SpecialObjects_Read gives. A player start has none (all 0): strategy_tab.h finds it only as the very
// object that was handed over
static std::vector<host::PlacementCurrent> PlacementSpecialsWithIds(OpenLevelFile *open)
{
	std::vector<host::PlacementCurrent> out;
	std::vector<host::SpecialObject> specials;
	std::vector<host::GeneratorRef> generators;
	std::vector<host::PlacedHierarchyInfo> hierarchies;

	if (!open || !open->Level())
	{
		return out;
	}

	if (host::SpecialObjects_Read(open, &specials) != host::SpecialResult::Done)
	{
		specials.clear();
	}

	host::ListGenerators(open->Level(), &generators);

	for (host::SpecialObject const &one : specials)
	{
		host::PlacementCurrent thing;

		thing.kind = host::PlacementCurrentKind::Special;
		thing.special = one.kind;
		thing.number = one.number;

		if (one.kind == host::SpecialKind::Generator || one.kind == host::SpecialKind::BadGuy)
		{
			for (host::GeneratorRef const &generator : generators)
			{
				if (generator.name == one.name)
				{
					memcpy(thing.id, generator.id, sizeof(thing.id));
					break;
				}
			}
		}
		else if (one.kind == host::SpecialKind::Sound || one.kind == host::SpecialKind::ParticleGenerator)
		{
			memcpy(thing.id, one.id, sizeof(thing.id));
		}

		out.push_back(thing);
	}

	if (host::PlacedHierarchies_Read(open, &hierarchies) != host::SpecialResult::Done)
	{
		hierarchies.clear();
	}

	for (host::PlacedHierarchyInfo const &one : hierarchies)
	{
		host::PlacementCurrent thing;

		thing.kind = host::PlacementCurrentKind::PlacedHierarchy;
		thing.number = one.number;
		memcpy(thing.id, one.id, sizeof(thing.id));
		out.push_back(thing);
	}

	return out;
}

// What is current on Object Placement, with its ID (strategy_tab.h): the selected placed object first, as F takes it (LinkedObjectWorldInFile), else the current special object, else the
// current placed hierarchy. A selected module is none of the placement list's (inteng's list holds no module), so it is nothing; so is a special object the level no longer lists
static host::PlacementCurrent PlacementCurrentNow()
{
	host::PlacementCurrent current;
	host::Selected const selected = host::Selection_Get();

	if (selected.kind == host::SelectedKind::Object)
	{
		current.kind = host::PlacementCurrentKind::PlacedObject;
		memcpy(current.id, selected.objectId, sizeof(current.id));
		return current;
	}

	if (!specialMode.haveCurrent && placedHierarchyCurrent < 0)
	{
		return current;
	}

	for (host::PlacementCurrent const &one : PlacementSpecialsWithIds(LevelObjects_OpenForEdit()))
	{
		bool const isIt = specialMode.haveCurrent ? one.kind == host::PlacementCurrentKind::Special && one.special == specialMode.kind && one.number == specialMode.number
			: one.kind == host::PlacementCurrentKind::PlacedHierarchy && one.number == (size_t)placedHierarchyCurrent;

		if (isIt)
		{
			return one;
		}
	}

	return current;
}

// Object Placement's own objects as the level holds them now, for the way back (strategy_tab.h): a placed object for each of the two IDs that names one (an object with the placed
// flag: ObjectKey_IsAModule is the level's one test, so a module is none, and a virtual object has no object chunk at all), then the special objects and the placed hierarchies
static std::vector<host::PlacementCurrent> PlacementOwnFor(uint8_t const *strategyId, uint8_t const *handedId)
{
	std::vector<host::PlacementCurrent> own;
	File_Chunk *const level = LevelObjects_Level();
	uint8_t const *const ids[2] = { strategyId, handedId };

	for (uint8_t const *id : ids)
	{
		Object_Chunk *const object = level && id ? host::ObjectKey_FindOrFirst(level, id) : nullptr;

		if (object && !host::ObjectKey_IsAModule(object))
		{
			host::PlacementCurrent placed;

			placed.kind = host::PlacementCurrentKind::PlacedObject;
			memcpy(placed.id, id, sizeof(placed.id));
			own.push_back(placed);
		}
	}

	std::vector<host::PlacementCurrent> const specials = PlacementSpecialsWithIds(LevelObjects_OpenForEdit());

	own.insert(own.end(), specials.begin(), specials.end());
	return own;
}

// Makes it current on Object Placement as a click does (PlacementClickUse): one kind at a time, the others let go of
static void PlacementMakeCurrent(host::PlacementCurrent const &thing)
{
	host::Selection_Clear();
	specialMode.haveCurrent = false;
	placedHierarchyCurrent = -1;

	if (thing.kind == host::PlacementCurrentKind::PlacedObject)
	{
		host::Selected picked = {};

		picked.kind = host::SelectedKind::Object;
		memcpy(picked.objectId, thing.id, host::kSelectionIdBytes);
		host::Selection_Set(picked);
	}
	else if (thing.kind == host::PlacementCurrentKind::Special)
	{
		specialMode.haveCurrent = true;
		specialMode.kind = thing.special;
		specialMode.number = thing.number;
	}
	else if (thing.kind == host::PlacementCurrentKind::PlacedHierarchy)
	{
		placedHierarchyCurrent = (int)thing.number;
	}
}

// STRATEGY DATA LEFT BY ITS TAB, ITS EXIT OR THE SAVE QUESTION'S ANSWER, WHEN THE TAB ENTERED IT (strategyFromPlacement): back to Object Placement with no camera slot (FUN_00524e90
// 0x524eca), Gravity as it was (OnScreenChanged), and the object current here made current there (strategy_tab.h; inteng hands its ID back, 0x524d88-0x524d9e, and Object Placement's
// frame makes it current, 0x4d9b6a-0x4d9c88)
static void LeaveStrategyForPlacement(char const *words)
{
	host::Selected const strategyNow = host::Selection_Get();   // read first: the leave lets the selection go (ExitCleanup)
	bool const nowAny = strategyNow.kind == host::SelectedKind::Object;

	strategyTabCrossing = true;
	LeaveTheMode(words, false, ScreenOfTable("0x5e51b8"));
	strategyTabCrossing = false;

	std::vector<host::PlacementCurrent> const own = PlacementOwnFor(nowAny ? strategyNow.objectId : nullptr, strategyTab.handed.id);

	PlacementMakeCurrent(host::StrategyTab_WayBack(strategyTab, nowAny, strategyNow.objectId, own));
}

// A mode's Exit, or the save question's answer, after its save or not: back to Object Placement when the Tab entered Strategy Data and Strategy Data is the mode left (back), else
// to the hub with the camera position said to be saved (LeaveTheMode)
void LeaveTheModeOrGoBack(bool back, char const *words)
{
	if (back)
	{
		LeaveStrategyForPlacement(words);
		return;
	}

	LeaveTheMode(words, true, host::kIntengHub);
}

// The harness's "currentthing" (the state line): what is current, by its kind and name, on Object Placement (a placed object, a special object, a placed hierarchy) and on Strategy Data (the
// object selected there): "placed <name>", "generator <name>", "badguy <name>", "playerstart <number>", "sound <name>", "particle <name>", "hierarchy <name>", "object <name>"; "" for
// none, and on every other screen. Worked out again only when the screen, what is current or the level changes (the state line asks every frame)
std::string CurrentThingWords()
{
	static std::string held;
	static std::string heldFor;
	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	bool const onStrategy = OnStrategyScreen();

	if (!open || !open->Level() || !(OnAPlacementScreen() || onStrategy))
	{
		return std::string();
	}

	host::Selected const selected = host::Selection_Get();
	LevelIdentity const identity = open->Identity();
	std::string key = std::to_string(barScreen) + " " + std::to_string((int)selected.kind) + " " + std::to_string(specialMode.haveCurrent ? 1 : 0) + " " +
		std::to_string((int)specialMode.kind) + " " + std::to_string(specialMode.number) + " " + std::to_string(placedHierarchyCurrent) + " " + std::to_string(identity.open) + " " +
		std::to_string(identity.swap) + " " + std::to_string(open->Changes());

	for (uint8_t b : selected.objectId)
	{
		key += " " + std::to_string(b);
	}

	if (key == heldFor)
	{
		return held;
	}

	heldFor = key;
	held.clear();

	std::string name;

	if (onStrategy)
	{
		if (selected.kind == host::SelectedKind::Object)
		{
			held = StrategyViewNameOf(selected.objectId, &name) ? "object " + name : "object ?";
		}

		return held;
	}

	if (selected.kind == host::SelectedKind::Object)
	{
		host::RideObject named;

		held = "placed " + (host::RideObject_Of(open, selected.objectId, &named) ? named.name : std::string("?"));
	}
	else if (specialMode.haveCurrent)
	{
		std::vector<host::SpecialObject> specials;
		char const *const kinds[] = { "generator", "badguy", "playerstart", "sound", "particle" };
		size_t const kind = (size_t)specialMode.kind;

		held = std::string(kind < sizeof(kinds) / sizeof(kinds[0]) ? kinds[kind] : "special") + " ";

		if (specialMode.kind == host::SpecialKind::PlayerStart)
		{
			held += std::to_string(specialMode.number);
		}
		else if (host::SpecialObjects_Read(open, &specials) == host::SpecialResult::Done)
		{
			for (host::SpecialObject const &one : specials)
			{
				if (one.kind == specialMode.kind && one.number == specialMode.number)
				{
					held += one.name;
					break;
				}
			}
		}
	}
	else if (placedHierarchyCurrent >= 0)
	{
		std::vector<host::PlacedHierarchyInfo> hierarchies;

		held = "hierarchy ";

		if (host::PlacedHierarchies_Read(open, &hierarchies) == host::SpecialResult::Done && (size_t)placedHierarchyCurrent < hierarchies.size())
		{
			held += hierarchies[(size_t)placedHierarchyCurrent].name;
		}
	}

	return held;
}

// THE TAB ON OBJECT PLACEMENT, "Enter Strategy Mode" (inteng's help). inteng's frame (FUN_004d9af0 0x4da711-0x4da835) saves every object of its list (each one's +0xc: FUN_004e1f90 for a
// placed shape) and starts Strategy Data with the current object's ID (FUN_00524ce0 -> FUN_00522ab0(0, id, 1)): straight across, the hub never shown, so none of the hub's leave runs (no
// file written, no camera slot, the selection not let go of). Ours does the same: the flight let go where it flew and Gravity's places written first, as the Exit does (Gravity itself
// stays on: OnScreenChanged), every placed shape saved, then Strategy Data on its page 0 with the view on the working bytes, and the object current here made current there by its ID
// (strategy_tab.h). Strategy Data's Tab and Exit bring it back (LeaveStrategyForPlacement). Both of Object Placement's Tabs come here: PlacementKey's, and the one Ctrl held lets through
// to the window's key chain.
void EnterStrategyFromPlacement()
{
	size_t const strategyScreen = ScreenOfName("Strategy Data");

	if (strategyScreen >= host::kIntengScreenCount)
	{
		Answer("Strategy mode: the screen is not in the editor's table");
		return;
	}

	host::PlacementCurrent const current = PlacementCurrentNow();   // before anything below can change what is current
	std::string const flightRefused = PlacementFlyStop();
	PlacementGravityFlush();
	std::string const placedRefused = AfterThePlacedSave(flightRefused, SaveEveryPlacedShape());
	uint8_t shownId[host::kStrategyTabIdBytes];
	bool const shows = host::StrategyTab_Enter(strategyTab, current, shownId);

	strategyFromPlacement = true;
	EditorBar_SetPage(0);   // the screen's page 0 (FUN_00522ab0(0, ...)); ShowTheScreen sets a first page only when it is not 0
	strategyTabCrossing = true;
	ShowTheScreen(strategyScreen);
	strategyTabCrossing = false;
	ShowTheWorkingBytes();   // the view loads what Object Placement changed, as a mode's Exit does (LeaveTheMode)
	host::Selection_Clear();

	if (shows)
	{
		host::Selected picked = {};

		picked.kind = host::SelectedKind::Object;
		memcpy(picked.objectId, shownId, host::kSelectionIdBytes);
		host::Selection_Set(picked);
	}

	static std::string words;   // the status line keeps a pointer to its words

	words = (placedRefused.empty() ? std::string() : placedRefused + "; ") + "Strategy Data: Tab or Exit goes back to Object Placement";
	statusWords = words.c_str();
}

// GRAVITY ACROSS THE TAB (strategy_tab.h): the Tab between Object Placement and Strategy Data keeps it on, both ways. Chosen 2026-12-26, a change from inteng on purpose: inteng's way
// back runs Object Placement's entry FUN_004d68e0, which turns it off (DAT_008f4f50 = 0 at 0x4d83fe). Its places were written at the Tab (EnterStrategyFromPlacement), and no Gravity
// step runs while Strategy Data shows (PlacementFrame). Strategy Data left by any other way lets the hand-over go, and Gravity with it, as any leave of Object Placement does.
// OnScreenChanged asks this first, with the screen it left, and keeps Gravity while it says the Tab is changing the screen
bool StrategyTab_ScreenChanges(size_t was)
{
	if (IsTheStrategyDataScreen(was) && !strategyTabCrossing && strategyTab.active)
	{
		host::StrategyTab_Forget(strategyTab);
		PlacementGravityLeave();
	}

	return strategyTabCrossing;
}

// OBJECT PLACEMENT'S GRAVITY AND THE TAB'S HAND-OVER go with their level too. A reopen stays on the screen shown (LevelReopen_Open), so no screen change lets them go
// (OnScreenChanged): with Gravity on and nothing left to write (PlacementGravityHolds), a reopen went through and the next level came up with the switch still on and its
// blocks given to no engine, and a hand-over naming the old level's object. Gravity's blocks are given back to the view before it goes and the switch is off, with every block
// colliding again, as a new start of Object Placement has it; its places are not written into the level that goes (nothing saves that level after this). CloseTheLevel calls it
void PlacementGravityAndTab_LevelGoes()
{
	if (placementGravity)
	{
		LevelView_SetGravity(false);
		placementGravity = false;
	}

	placementNoCollide.clear();
	host::StrategyTab_Forget(strategyTab);
}
