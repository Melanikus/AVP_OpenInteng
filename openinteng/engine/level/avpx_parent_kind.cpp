// avpx_parent_kind.cpp: SET PARENT (AvPx), THE RULE ON WHAT FOLLOWS (avpx_parent_kind.h says what and why). Written 2026-12-17 for AVP_OpenInteng, moved out of
// avpx_parents.cpp so that a unit test can hold it (the rest of that file needs an open level). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code".
#include "avpx_parent_kind.h"

namespace host
{
	namespace
	{
		// the strategy kinds the rule names (strategy_fields.cpp StrategyKinds)
		int32_t const kKindBinSwitch = 52, kKindOldSimple = 53, kKindLinkSwitch = 61, kKindSimple = 62, kKindMultiSwitch = 66, kKindTrack = 72, kKindTrackDestruct = 80;

		// The kinds that never follow a track object (asked for on 2026-12-17: doors, lifts, platform lifts, modules, consoles, teleports and generators; the port
		// adds, and it was confirmed: fans, hierarchies, enemies and autoguns, trigger volumes, messages, the Area switch and a switch with no track of its own;
		// a switch that moves on its own track follows), by the strategy kind's number (strategy_fields.cpp StrategyKinds), with what each is called in the words
		struct NeverKind
		{
			int32_t kind;
			char const *what;
		};

		NeverKind const kNeverKinds[] = {
			{ 50, "a door" }, { 51, "a lift" }, { 54, "a platform lift" }, { 57, "an airlock" }, { 59, "a switch door" },
			{ 60, "a lift" }, { 63, "a console" }, { 67, "a teleport" }, { 68, "an area switch" }, { 69, "an enemy" },
			{ 70, "a mission objective" }, { 71, "a mission hint" }, { 73, "a message" }, { 75, "a fan" }, { 76, "a hierarchy" }, { 77, "a volume" },
			{ 78, "a self destruct" }, { 79, "a generator" },
		};

		// a simple object's Types (simple_object_edit.cpp typeChoices)
		int32_t const kTypeStatic = 0, kTypeFurniture = 1, kTypeVideoScreen = 9, kTypePlacedLight = 0x10;

		// The pick-ups: what the game makes an inanimate object a player picks up (weapon, ammo, medikit, armour, key, IR goggles, data tape, motion tracker
		// upgrade, pheromone pod, predator field charge)
		bool IsAPickUp(int32_t type)
		{
			return (type >= 2 && type <= 6) || type == 8 || (type >= 10 && type <= 12) || type == 15;
		}
	}

	ParentChildKind Parents_ChildKindOf(ParentChildFacts const &facts, std::string *words)
	{
		if (!facts.placed || facts.module)
		{
			*words = "a module can't take a parent (only a placed object can)";
			return ParentChildKind::Never;
		}

		for (NeverKind const &never : kNeverKinds)
		{
			if (facts.strategyKind == never.kind)
			{
				*words = std::string(never.what) + " never follows a track object (doors, lifts, platform lifts, modules, consoles, teleports, generators, fans, hierarchies, "
					"enemies, autoguns, volumes, messages and the area switch don't)";
				return ParentChildKind::Never;
			}
		}

		// A TRACK OBJECT follows and keeps moving along its own track (the game: avpx_parent_track.h), one that carries riders too (it carries what stands on
		// it, wherever its parent takes it)
		if (facts.strategyKind == kKindTrack || facts.strategyKind == kKindTrackDestruct)
		{
			*words = "a track object (it keeps moving along its own track)";
			return ParentChildKind::Follows;
		}

		// A SWITCH that moves on its own track follows the same way (asked for on 2026-12-17: "Moving switch, own track"), and stays usable while carried; one
		// with no track of its own, a flat switch that only flips its picture, never does
		if (facts.strategyKind == kKindBinSwitch || facts.strategyKind == kKindLinkSwitch || facts.strategyKind == kKindMultiSwitch)
		{
			if (facts.hasTrack)
			{
				*words = "a switch that moves on its own track (it keeps moving along it)";
				return ParentChildKind::Follows;
			}

			*words = "a switch with no track of its own never follows a track object: only a switch that moves along its own track does";
			return ParentChildKind::Never;
		}

		if (facts.placedLight || facts.simpleType == kTypePlacedLight)
		{
			*words = "a placed light";
			return ParentChildKind::Follows;
		}

		if (facts.simpleType == kTypeVideoScreen)
		{
			*words = "a video screen";
			return ParentChildKind::Follows;
		}

		if (IsAPickUp(facts.simpleType))
		{
			*words = "a pick-up";
			return ParentChildKind::Follows;
		}

		if (facts.simpleType == kTypeStatic || facts.simpleType == kTypeFurniture)
		{
			*words = "a prop";
			return ParentChildKind::Follows;
		}

		// any other placed object (the game makes each of them an inanimate object), and a placed object with no strategy (a prop, add_default_object)
		if (facts.strategyKind == kKindSimple || facts.strategyKind == kKindOldSimple || facts.strategyKind == -1)
		{
			*words = "a placed object";
			return ParentChildKind::Follows;
		}

		*words = "this kind of object never follows a track object (video screens, pick-ups, props, placed lights, placed sounds and track objects and switches that move on their own track do)";
		return ParentChildKind::Never;
	}
}
