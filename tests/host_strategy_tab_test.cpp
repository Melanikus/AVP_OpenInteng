// host_strategy_tab_test: the Tab between Object Placement and Strategy Data hands the current object over, both ways (strategy_tab.h). Written 2026-12-28 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Each row plays one trip, in the editor's order: what is current on Object Placement at the Tab (StrategyTab_Enter), what is current on Strategy Data as it is left, and what
// Object Placement then makes current (StrategyTab_WayBack, given Object Placement's own objects with their IDs).

#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "strategy_tab.h"

using namespace host;

static int checks = 0;
static int failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

// An ID whose first byte is n (and the last 0, as the editor's own IDs end)
static void IdOf(uint8_t n, uint8_t id[kStrategyTabIdBytes])
{
	memset(id, 0, kStrategyTabIdBytes);
	id[0] = n;
	id[1] = 0x5a;
}

static PlacementCurrent Placed(uint8_t n)
{
	PlacementCurrent one;

	one.kind = PlacementCurrentKind::PlacedObject;
	IdOf(n, one.id);
	return one;
}

static PlacementCurrent Special(SpecialKind kind, size_t number, uint8_t n)
{
	PlacementCurrent one;

	one.kind = PlacementCurrentKind::Special;
	one.special = kind;
	one.number = number;

	if (n != 0)
	{
		IdOf(n, one.id);
	}

	return one;
}

static PlacementCurrent Hierarchy(size_t number, uint8_t n)
{
	PlacementCurrent one;

	one.kind = PlacementCurrentKind::PlacedHierarchy;
	one.number = number;
	IdOf(n, one.id);
	return one;
}

static bool Same(PlacementCurrent const &a, PlacementCurrent const &b)
{
	if (a.kind != b.kind)
	{
		return false;
	}

	switch (a.kind)
	{
	case PlacementCurrentKind::Nothing:
		return true;
	case PlacementCurrentKind::PlacedObject:
		return memcmp(a.id, b.id, kStrategyTabIdBytes) == 0;
	case PlacementCurrentKind::Special:
		return a.special == b.special && a.number == b.number;
	case PlacementCurrentKind::PlacedHierarchy:
		return a.number == b.number;
	}

	return false;
}

// Object Placement's own objects in the order the editor lists them: three placed objects (ids 1, 2, 3), a generator (ids 10), a second generator of the same name (the same id 10:
// a generator's ID is made from its name), a sound (11), a particle generator (12), a placed hierarchy (13), and two player starts, which have no ID (all 0).
static std::vector<PlacementCurrent> Own()
{
	return {
		Placed(1),
		Placed(2),
		Placed(3),
		Special(SpecialKind::Generator, 0, 10),
		Special(SpecialKind::Generator, 1, 10),
		Special(SpecialKind::Sound, 0, 11),
		Special(SpecialKind::ParticleGenerator, 0, 12),
		Hierarchy(0, 13),
		Special(SpecialKind::PlayerStart, 0, 0),
		Special(SpecialKind::PlayerStart, 1, 0),
	};
}

// One trip: current at the Tab, then the object made current on Strategy Data before leaving (0: the entry's own, left as it was; 255: nothing current; else that id), then the way back
struct Trip
{
	bool entryShows = false;
	uint8_t entryId[kStrategyTabIdBytes] = { 0 };
	PlacementCurrent back;
	bool overAfter = false;
};

static Trip Run(PlacementCurrent const &handed, int strategyNow, std::vector<PlacementCurrent> const &own = Own())
{
	StrategyTab tab;
	Trip trip;

	trip.entryShows = StrategyTab_Enter(tab, handed, trip.entryId);

	bool nowAny = trip.entryShows;
	uint8_t nowId[kStrategyTabIdBytes];

	memcpy(nowId, trip.entryId, sizeof(nowId));

	if (strategyNow == 255)
	{
		nowAny = false;
		memset(nowId, 0, sizeof(nowId));
	}
	else if (strategyNow != 0)
	{
		nowAny = true;
		IdOf((uint8_t)strategyNow, nowId);
	}

	trip.back = StrategyTab_WayBack(tab, nowAny, nowId, own);
	trip.overAfter = !tab.active;
	return trip;
}

static bool EntryShowsId(Trip const &trip, uint8_t n)
{
	uint8_t id[kStrategyTabIdBytes];

	IdOf(n, id);
	return trip.entryShows && memcmp(trip.entryId, id, kStrategyTabIdBytes) == 0;
}

int main()
{
	printf("host_strategy_tab_test\n");

	// THE ENTRY: what Strategy Data makes current
	{
		Trip const placed = Run(Placed(2), 0);
		Check(EntryShowsId(placed, 2), "a placed object current at the Tab: Strategy Data makes it current, by its ID");

		Trip const generator = Run(Special(SpecialKind::Generator, 1, 10), 0);
		Check(EntryShowsId(generator, 10), "a generator current at the Tab: Strategy Data makes it current, by its ID");

		Trip const hierarchy = Run(Hierarchy(0, 13), 0);
		Check(EntryShowsId(hierarchy, 13), "a placed hierarchy current at the Tab: Strategy Data makes it current, by its ID");

		Trip const start = Run(Special(SpecialKind::PlayerStart, 1, 0), 0);
		Check(!start.entryShows, "a player start (no ID) current at the Tab: Strategy Data makes nothing current");

		Trip const nothing = Run(PlacementCurrent(), 0);
		Check(!nothing.entryShows, "nothing current at the Tab: Strategy Data makes nothing current");
	}

	// THE WAY BACK, NOTHING CHANGED ON STRATEGY DATA: Object Placement gets back exactly what it had
	{
		Check(Same(Run(Placed(2), 0).back, Placed(2)), "a placed object, nothing changed there: it is current again on Object Placement");
		Check(Same(Run(Special(SpecialKind::Generator, 1, 10), 0).back, Special(SpecialKind::Generator, 1, 10)),
			"the SECOND generator of a shared name, nothing changed there: that one comes back, not the first with its ID");
		Check(Same(Run(Special(SpecialKind::Sound, 0, 11), 0).back, Special(SpecialKind::Sound, 0, 11)), "a sound, nothing changed there: it is current again");
		Check(Same(Run(Hierarchy(0, 13), 0).back, Hierarchy(0, 13)), "a placed hierarchy, nothing changed there: it is current again");
		Check(Same(Run(Special(SpecialKind::PlayerStart, 1, 0), 0).back, Special(SpecialKind::PlayerStart, 1, 0)),
			"a player start, nothing made current there: the player start is current again");
		Check(Same(Run(PlacementCurrent(), 0).back, PlacementCurrent()), "nothing current, nothing made current there: nothing comes back");
	}

	// THE WAY BACK, ANOTHER OBJECT MADE CURRENT ON STRATEGY DATA: that one, when it is Object Placement's own
	{
		Check(Same(Run(Placed(2), 3).back, Placed(3)), "a placed object, another placed object made current there: the other one comes back current");
		Check(Same(Run(Placed(2), 12).back, Special(SpecialKind::ParticleGenerator, 0, 12)), "a placed object, a particle generator made current there: the particle generator");
		Check(Same(Run(Special(SpecialKind::PlayerStart, 1, 0), 1).back, Placed(1)), "a player start, a placed object made current there: the placed object");
		Check(Same(Run(PlacementCurrent(), 11).back, Special(SpecialKind::Sound, 0, 11)), "nothing current, a sound made current there: the sound");
		Check(Same(Run(Placed(1), 10).back, Special(SpecialKind::Generator, 0, 10)), "a generator's shared ID made current there: the first generator with it");
		Check(Same(Run(Placed(2), 13).back, Hierarchy(0, 13)), "a placed hierarchy made current there: the hierarchy");
	}

	// THE WAY BACK, WHAT IS NOT OBJECT PLACEMENT'S OWN, OR NOTHING
	{
		Check(Same(Run(Placed(2), 77).back, PlacementCurrent()), "a module (an ID Object Placement does not list) made current there: nothing is current");
		Check(Same(Run(Placed(2), 255).back, PlacementCurrent()), "a placed object, then nothing current there (a click on empty space): nothing is current");
		Check(Same(Run(Special(SpecialKind::Generator, 1, 10), 255).back, PlacementCurrent()), "a generator, then nothing current there: nothing is current");
	}

	// THE WAY BACK, NOTHING CHANGED THERE, BUT THE LEVEL CHANGED UNDER IT (Strategy Data can change the level: a special object is known by its place among its kind)
	{
		std::vector<PlacementCurrent> const oneGenerator = { Placed(1), Special(SpecialKind::Generator, 0, 10), Special(SpecialKind::PlayerStart, 0, 0) };
		std::vector<PlacementCurrent> const noPlaced2 = { Placed(1), Placed(3) };

		Check(Same(Run(Special(SpecialKind::Generator, 1, 10), 0, oneGenerator).back, Special(SpecialKind::Generator, 0, 10)),
			"the second generator of a name, gone while Strategy Data showed: the first still there with its ID");
		Check(Same(Run(Placed(2), 0, noPlaced2).back, PlacementCurrent()), "a placed object gone while Strategy Data showed: nothing is current");
		Check(Same(Run(Special(SpecialKind::PlayerStart, 1, 0), 0, oneGenerator).back, PlacementCurrent()),
			"the second player start, gone while Strategy Data showed (only one is left): nothing is current, never the other one");
		Check(Same(Run(Hierarchy(0, 13), 0, noPlaced2).back, PlacementCurrent()), "a placed hierarchy gone: nothing is current");
	}

	// THE HAND-OVER'S LIFE
	{
		Check(Run(Placed(2), 0).overAfter, "the way back ends the hand-over");

		StrategyTab tab;
		uint8_t id[kStrategyTabIdBytes];
		uint8_t two[kStrategyTabIdBytes];

		StrategyTab_Enter(tab, Placed(2), id);
		Check(tab.active, "the entry starts the hand-over");
		StrategyTab_Forget(tab);
		Check(!tab.active, "another way out lets it go");
		IdOf(2, two);
		Check(Same(StrategyTab_WayBack(tab, true, two, Own()), PlacementCurrent()), "a way back with no hand-over makes nothing current");

		StrategyTab_Enter(tab, Placed(2), id);
		uint8_t const zeros[kStrategyTabIdBytes] = { 0 };
		Check(Same(StrategyTab_WayBack(tab, true, zeros, Own()), PlacementCurrent()), "an all-0 ID current there counts as none: a placed object handed, nothing comes back");
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
