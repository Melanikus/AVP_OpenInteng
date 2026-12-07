// The test of Object Placement's Exit and Save on the HUD models: every placed object with no strategy is given its simple object in ONE rebuild of the level
// (simple_object_edit.h SimpleObject_SaveAll, object_edit.h AssignStrategyMany), and the level's bytes are the same as when each object is saved one at a time.
// Written 2026-12-06 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. The save gave each object with no strategy its own AssignStrategy, and each one writes out the whole level and reads it back with the game's loader. An
// Exit from Object Placement on the HUD model hnpcmarine.rif (257 placed objects, none with a strategy) froze the editor for 42 s: 257 rebuilds, 25 s of them in the save.
// Every HUD model with placed objects has them without a strategy (18 of the 23); the game's levels have none (their placed objects all have one).
//
// WHAT IT CHECKS.
//  1. Each model: the save makes the level again once when any object needs a new simple object, plus once for each placed light the Type puts in or takes out (as
//     before), never once per object. RED (the code before the fix): as many times as there are such objects, so this fails on every model with two or more.
//  2. The models with up to 100 such objects: the bytes after the save are the same as after the save of one object at a time (the public SimpleObject_Read and
//     SimpleObject_Write, which still make each object's strategy on its own), and the same number of objects is saved.
//  3. Two objects of one name (a copy of one model object's chunk put at the end; the stock hnpc_civvie.rif has two such pairs): the first is given its simple object
//     once, the bytes are again the same as one at a time, and the counts are those of the model without the copy, one more saved. Then two objects of that model
//     given a legacy simple object (53) first, which the save replaces: still one rebuild, and the same bytes as one at a time.
//  4. AssignStrategyMany itself, on the level given first (Genshd1): objects with a strategy of their own (replaced), modules with and without one, given the simple
//     object in one image, against AssignStrategy one at a time: the same bytes. Its refusals change nothing: an empty list, an all-0 ID, an ID no object has (also
//     at the end of a good list), an object neither placed nor a module (in a player's model), and a second ID of an object already in the list is skipped.
//
// USE: host_placement_exit_test.exe <Genshd1> <the HUD models ...>. With no arguments it says so and passes. The files are only read; nothing is written.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <array>
#include <set>
#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "object_edit.h"
#include "simple_object_edit.h"
#include "strategy_lookup.h"

static int checksFailed = 0;
static int checks = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

typedef std::array<uint8_t, 8> Id;

static uint32_t Read32(std::vector<unsigned char> const &bytes, size_t at)
{
	uint32_t value = 0;

	if (at + 4 <= bytes.size())
	{
		memcpy(&value, bytes.data() + at, 4);
	}

	return value;
}

static int32_t Read32(std::vector<char> const &bytes, size_t at)
{
	int32_t value = 0;

	if (at + 4 <= bytes.size())
	{
		memcpy(&value, bytes.data() + at, 4);
	}

	return value;
}

static std::string BaseName(char const *path)
{
	std::string const p(path);
	size_t const cut = p.find_last_of("\\/");

	return cut == std::string::npos ? p : p.substr(cut + 1);
}

static Object_Chunk *WithId(OpenLevelFile &f, Id const &id)
{
	List<Object_Chunk *> objects;

	f.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		if (each() && memcmp(&each()->object_data.ID, id.data(), 8) == 0)
		{
			return each();
		}
	}

	return nullptr;
}

// The placed objects' IDs in the level's order, as the save lists them: header flag 0x400 in the store's bytes
static std::vector<Id> PlacedIds(OpenLevelFile &f)
{
	std::vector<Id> ids;
	List<Object_Chunk *> objects;

	f.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		std::vector<unsigned char> head;

		if (each() && each()->get_header() && f.PayloadOf(each()->get_header(), &head) && (Read32(head, 0) & 0x400) != 0)
		{
			Id id;

			memcpy(id.data(), &each()->object_data.ID, 8);
			ids.push_back(id);
		}
	}

	return ids;
}

// The kind of the object's first strategy, 0 for none
static int32_t KindOf(OpenLevelFile &f, Id const &id, bool *has)
{
	host::ObjectStrategy strategy;

	*has = host::FindObjectStrategy(f.Level(), id.data(), &strategy) == host::StrategyFound::Found;

	if (!*has)
	{
		return 0;
	}

	std::vector<unsigned char> bytes;

	if (!f.PayloadOf(strategy.chunk, &bytes))
	{
		bytes.assign(strategy.payload.begin(), strategy.payload.end());
	}

	return (int32_t)Read32(bytes, 8);
}

// What the save will meet, counted from outside the code under test: the objects (each ID once) the save gives a new simple object (no strategy, a legacy 53, the
// other game's 2000-2002: simple_object_edit.h), and the placed lights the Type puts in or takes out (Type 16 and no PLOBJLIT, or a PLOBJLIT and another Type)
static void Expect(OpenLevelFile &f, size_t *newStrategies, size_t *lightChanges)
{
	std::set<Id> seen;

	*newStrategies = 0;
	*lightChanges = 0;

	for (Id const &id : PlacedIds(f))
	{
		host::SimpleObjectDraft draft;

		if (host::SimpleObject_Read(&f, f.Level(), id.data(), &draft) != host::SimpleObjectResult::Done)
		{
			continue;
		}

		bool has = false;
		int32_t const kind = KindOf(f, id, &has);

		if (seen.insert(id).second && (!has || kind == 53 || kind == 2000 || kind == 2001 || kind == 2002))
		{
			(*newStrategies)++;
		}

		Object_Chunk *const object = WithId(f, id);
		bool const hasLight = object && object->lookup_single_child("PLOBJLIT") != nullptr;

		*lightChanges += (draft.type == 16) != hasLight ? 1 : 0;
	}
}

// The save of one object at a time: each placed object read and written alone, through the public calls, which make its strategy on its own (the save as it was)
static bool SaveOneAtATime(OpenLevelFile &f, size_t *saved)
{
	*saved = 0;

	for (Id const &id : PlacedIds(f))
	{
		host::SimpleObjectDraft draft;

		if (host::SimpleObject_Read(&f, f.Level(), id.data(), &draft) != host::SimpleObjectResult::Done)
		{
			continue;
		}

		// the header's own game-mode and difficulty bits for an object with no strategy, as the save keeps them (simple_object_edit.h, NAMED)
		if (draft.strategyKind == 0)
		{
			Object_Chunk *const object = WithId(f, id);
			std::vector<unsigned char> head;
			uint32_t const own = object && object->get_header() && f.PayloadOf(object->get_header(), &head) ? Read32(head, 0) : 0;
			uint32_t const kept = 0x800 | 0x1000 | 0x2000 | 0x100000 | 0x200000 | 0x400000;

			draft.flags = (draft.flags & ~kept) | (own & kept);
		}

		if (host::SimpleObject_Write(&f, f.Level(), id.data(), draft) != host::SimpleObjectResult::Done)
		{
			return false;
		}

		(*saved)++;
	}

	return true;
}

static bool SameBytes(OpenLevelFile &a, OpenLevelFile &b)
{
	std::vector<char> one, two;

	return a.BuildLevel(one) && b.BuildLevel(two) && one == two;
}

// The level's bytes with a copy of the first object that has this name put at the end (two objects of one name, so of one ID), and the file's size made again
static bool WithCopyOf(OpenLevelFile &f, char const *name, std::vector<char> *image)
{
	if (!f.BuildLevel(*image) || image->size() < 12)
	{
		return false;
	}

	for (size_t at = 12; at + 12 <= image->size(); )
	{
		int32_t const size = Read32(*image, at + 8);

		if (size < 12 || (size_t)size > image->size() - at)
		{
			return false;
		}

		if (memcmp(image->data() + at, "RBOBJECT", 8) == 0)
		{
			for (size_t child = at + 12; child + 12 <= at + (size_t)size; )
			{
				int32_t const childSize = Read32(*image, child + 8);

				if (childSize < 12 || (size_t)childSize > at + (size_t)size - child)
				{
					return false;
				}

				if (memcmp(image->data() + child, "OBJHEAD1", 8) == 0 && (size_t)childSize > 12 + 60 && strncmp(image->data() + child + 12 + 60, name, (size_t)childSize - 72) == 0)
				{
					std::vector<char> const copy(image->begin() + (std::ptrdiff_t)at, image->begin() + (std::ptrdiff_t)(at + (size_t)size));
					int32_t total = 0;

					image->insert(image->end(), copy.begin(), copy.end());
					total = (int32_t)image->size();
					memcpy(image->data() + 8, &total, 4);
					return true;
				}

				child += (size_t)childSize;
			}
		}

		at += (size_t)size;
	}

	return false;
}

// 3b. Objects whose strategy the save REPLACES with a new simple object (no stock file has one): two placed objects with no strategy given a legacy simple object
// (kind 53, which the game's loader reads as its kind and two numbers, strategy_chunk.cpp AvpStrat). The save gives them their new simple object in the same one
// rebuild, with the bytes of the save of one object at a time.
static void TestReplaced(char const *path, std::string const &name)
{
	OpenLevelFile m, n;

	if (m.Open(path) != LevelOpenResult::Opened || !m.Level() || n.Open(path) != LevelOpenResult::Opened || !n.Level())
	{
		Check(false, name + ": the model opens for the legacy objects");
		return;
	}

	int32_t const legacy[5] = { 0, 0, 53, 0, 0 };   // the AVPSTRAT's payload: two numbers, then the strategy: its kind and two numbers
	size_t given = 0;

	for (Id const &id : PlacedIds(m))
	{
		bool has = false;

		KindOf(m, id, &has);

		if (!has && given < 2)
		{
			if (host::SetStrategyBytes(&m, id.data(), (uint8_t const *)legacy, sizeof(legacy)) != host::ObjectEditResult::Done ||
				host::SetStrategyBytes(&n, id.data(), (uint8_t const *)legacy, sizeof(legacy)) != host::ObjectEditResult::Done)
			{
				Check(false, name + ": an object is given a legacy simple object (53)");
				return;
			}

			given++;
		}
	}

	size_t newStrategies = 0, lightChanges = 0;

	Expect(m, &newStrategies, &lightChanges);

	unsigned const before = m.Generation();
	size_t saved = 0, changed = 0;
	bool const done = host::SimpleObject_SaveAll(&m, &saved, &changed) == host::SimpleObjectResult::Done;
	unsigned const steps = m.Generation() - before;
	size_t loopSaved = 0;
	bool const loopDone = SaveOneAtATime(n, &loopSaved);
	bool legacyLeft = false;

	for (Id const &id : PlacedIds(m))
	{
		bool has = false;

		legacyLeft = legacyLeft || KindOf(m, id, &has) == 53;
	}

	printf("%s with two legacy simple objects: saved %u, changed %u, %u rebuilds\n", name.c_str(), (unsigned)saved, (unsigned)changed, steps);
	Check(given == 2 && done && steps == (newStrategies > 0 ? 1 : 0) + lightChanges, name + " with two legacy simple objects (53): made again once (" + std::to_string(steps) + ")");
	Check(loopDone && SameBytes(m, n) && loopSaved == saved && !legacyLeft, name + " with two legacy simple objects: replaced, with the same bytes as one object at a time");
}

static bool notPlacedTested = false;

// 1 and 2: one model
static void TestModel(char const *path, bool *usedForCopy)
{
	std::string const name = BaseName(path);
	OpenLevelFile f;

	if (f.Open(path) != LevelOpenResult::Opened || !f.Level())
	{
		Check(false, name + ": the model opens");
		return;
	}

	size_t newStrategies = 0, lightChanges = 0;

	Expect(f, &newStrategies, &lightChanges);

	unsigned const before = f.Generation();
	size_t saved = 0, changed = 0;
	bool const done = host::SimpleObject_SaveAll(&f, &saved, &changed) == host::SimpleObjectResult::Done;
	unsigned const steps = f.Generation() - before;
	size_t const expected = (newStrategies > 0 ? 1 : 0) + lightChanges;

	printf("%s: %u placed, %u given a new simple object, %u light changes: saved %u, changed %u, %u rebuilds\n", name.c_str(), (unsigned)PlacedIds(f).size(), (unsigned)newStrategies,
		(unsigned)lightChanges, (unsigned)saved, (unsigned)changed, steps);
	Check(done, name + ": the save is done");
	Check(steps == expected, name + ": the level is made again " + std::to_string(expected) + " time(s), not once per object (" + std::to_string(steps) + ")");

	if (newStrategies > 0)
	{
		// every object now has a simple object (62)
		bool all = true;

		for (Id const &id : PlacedIds(f))
		{
			bool has = false;
			int32_t const kind = KindOf(f, id, &has);

			all = all && has && kind != 53 && kind != 2000 && kind != 2001 && kind != 2002;
		}

		Check(all, name + ": every placed object has its simple object after the save");
	}

	// a model with no placed object (a player's model): an object of it that is neither placed nor a module is refused by the list as AssignStrategy refuses it, and nothing changes
	if (PlacedIds(f).empty() && !notPlacedTested)
	{
		List<Object_Chunk *> all;

		f.Level()->list_objects(&all);

		for (LIF<Object_Chunk *> each(&all); !each.done(); each.next())
		{
			if (each() && !each()->lookup_single_child("MODULEDT"))
			{
				Id id;
				std::vector<char> was, now;
				unsigned const kept = f.Generation();

				memcpy(id.data(), &each()->object_data.ID, 8);
				f.BuildLevel(was);

				bool const many = host::AssignStrategyMany(&f, std::vector<Id>(1, id), 62, nullptr) == host::ObjectEditResult::NotPlaced;
				bool const alone = host::AssignStrategy(&f, id.data(), 62) == host::ObjectEditResult::NotPlaced;

				Check(many && alone && f.Generation() == kept && f.BuildLevel(now) && now == was, name + ": an object neither placed nor a module is refused (NotPlaced), as AssignStrategy refuses it, and nothing changes");
				notPlacedTested = true;
				break;
			}
		}
	}

	if (newStrategies == 0 || newStrategies > 100)
	{
		return;
	}

	// 2. the same bytes as one object at a time
	OpenLevelFile g;

	if (g.Open(path) != LevelOpenResult::Opened || !g.Level())
	{
		Check(false, name + ": the model opens a second time");
		return;
	}

	size_t loopSaved = 0;
	bool const loopDone = SaveOneAtATime(g, &loopSaved);

	Check(loopDone && SameBytes(f, g) && loopSaved == saved, name + ": the bytes are the same as the save of one object at a time, " + std::to_string(loopSaved) + " saved both ways");

	if (*usedForCopy || newStrategies < 2)
	{
		return;
	}

	*usedForCopy = true;

	// 3. two objects of one name: the first placed object with no strategy, copied to the end
	OpenLevelFile h;
	Id first = {};
	bool found = false;

	if (h.Open(path) != LevelOpenResult::Opened || !h.Level())
	{
		Check(false, name + ": the model opens a third time");
		return;
	}

	for (Id const &id : PlacedIds(h))
	{
		bool has = false;

		KindOf(h, id, &has);

		if (!has)
		{
			first = id;
			found = true;
			break;
		}
	}

	Object_Chunk *const object = found ? WithId(h, first) : nullptr;
	std::string const objectName = object && object->object_data.o_name ? object->object_data.o_name : "";
	std::vector<char> image;

	if (objectName.empty() || !WithCopyOf(h, objectName.c_str(), &image) || h.ReplaceLevel(image) != LevelOpenResult::Opened)
	{
		Check(false, name + ": a copy of " + objectName + " with the same name is made (" + std::to_string(image.size()) + " bytes)");
		return;
	}

	OpenLevelFile k;

	if (k.Open(path) != LevelOpenResult::Opened || k.ReplaceLevel(image) != LevelOpenResult::Opened)
	{
		Check(false, name + ": the copy with two objects named " + objectName + " is read twice");
		return;
	}

	size_t twinStrategies = 0, twinLights = 0;

	Expect(h, &twinStrategies, &twinLights);
	Check(PlacedIds(h).size() == PlacedIds(f).size() + 1 && twinStrategies == newStrategies, name + ": two objects named " + objectName + ", one more placed, the same objects to give a strategy");

	unsigned const twinBefore = h.Generation();
	size_t twinSaved = 0, twinChanged = 0;
	bool const twinDone = host::SimpleObject_SaveAll(&h, &twinSaved, &twinChanged) == host::SimpleObjectResult::Done;
	unsigned const twinSteps = h.Generation() - twinBefore;
	size_t twinLoopSaved = 0;
	bool const twinLoopDone = SaveOneAtATime(k, &twinLoopSaved);

	printf("%s with two objects named %s: saved %u, changed %u, %u rebuilds\n", name.c_str(), objectName.c_str(), (unsigned)twinSaved, (unsigned)twinChanged, twinSteps);
	Check(twinDone && twinSteps == 1 + twinLights, name + " with two objects of one name: made again once (" + std::to_string(twinSteps) + ")");
	Check(twinSaved == saved + 1 && twinChanged == changed, name + " with two objects of one name: one more saved, the same number changed (" + std::to_string(twinSaved) + ", " +
		std::to_string(twinChanged) + ")");
	Check(twinLoopDone && SameBytes(h, k) && twinLoopSaved == twinSaved, name + " with two objects of one name: the same bytes as one object at a time");

	TestReplaced(path, name);
}

// 4. AssignStrategyMany on a level
static void TestAssignMany(char const *path)
{
	printf("%s\n", path);

	OpenLevelFile f;

	if (f.Open(path) != LevelOpenResult::Opened || !f.Level())
	{
		Check(false, std::string("the level opens: ") + path);
		return;
	}

	// placed objects with a strategy of a kind other than the simple object, and modules with and without one
	std::vector<Id> picked;
	size_t placedOthers = 0, modulesWith = 0, modulesWithout = 0;
	List<Object_Chunk *> objects;

	f.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		Object_Chunk *const object = each();

		if (!object || !object->get_header())
		{
			continue;
		}

		Id id;
		bool has = false;

		memcpy(id.data(), &object->object_data.ID, 8);

		int32_t const kind = KindOf(f, id, &has);
		bool const placed = (object->get_header()->flags & 0x400) != 0;
		bool const module = object->lookup_single_child("MODULEDT") != nullptr;

		if (placed && has && kind != 62 && placedOthers < 4)
		{
			placedOthers++;
			picked.push_back(id);
		}
		else if (module && has && modulesWith < 2)
		{
			modulesWith++;
			picked.push_back(id);
		}
		else if (module && !has && modulesWithout < 2)
		{
			modulesWithout++;
			picked.push_back(id);
		}
	}

	Check(placedOthers == 4 && modulesWith == 2 && modulesWithout == 2, "the level has placed objects with other strategies, and modules with and without one (" + std::to_string(placedOthers) + ", " +
		std::to_string(modulesWith) + ", " + std::to_string(modulesWithout) + ")");

	// a second ID of the first object, at the end: skipped
	picked.push_back(picked.front());

	OpenLevelFile g;

	if (g.Open(path) != LevelOpenResult::Opened || !g.Level())
	{
		Check(false, "the level opens a second time");
		return;
	}

	unsigned const before = f.Generation();
	std::vector<bool> assigned;

	Check(host::AssignStrategyMany(&f, picked, 62, &assigned) == host::ObjectEditResult::Done && f.Generation() - before == 1, "AssignStrategyMany gives " +
		std::to_string(picked.size() - 1) + " objects the simple object in one rebuild");
	Check(assigned.size() == picked.size() && !assigned.back() && std::count(assigned.begin(), assigned.end(), true) == (std::ptrdiff_t)(picked.size() - 1),
		"each object once: the second ID of the first object is skipped");

	bool alone = true;

	for (size_t i = 0; i + 1 < picked.size(); i++)
	{
		alone = alone && host::AssignStrategy(&g, picked[i].data(), 62) == host::ObjectEditResult::Done;
	}

	Check(alone && SameBytes(f, g), "the same bytes as AssignStrategy one object at a time");

	// the refusals change nothing
	std::vector<char> was;

	f.BuildLevel(was);

	unsigned const kept = f.Generation();
	Id const zero = {};
	Id nobody = {};

	memset(nobody.data(), 0x5a, 8);

	std::vector<Id> endsBadly(picked.begin(), picked.begin() + 2);

	endsBadly.push_back(nobody);

	Check(host::AssignStrategyMany(&f, std::vector<Id>(), 62, &assigned) == host::ObjectEditResult::Done && assigned.empty(), "an empty list: done, nothing to do");
	Check(host::AssignStrategyMany(&f, std::vector<Id>(1, zero), 62, &assigned) == host::ObjectEditResult::NoName, "an all-0 ID: refused");
	Check(host::AssignStrategyMany(&f, std::vector<Id>(1, nobody), 62, &assigned) == host::ObjectEditResult::NoSuchObject, "an ID no object has: refused");
	Check(host::AssignStrategyMany(&f, endsBadly, 62, &assigned) == host::ObjectEditResult::NoSuchObject && assigned.size() == 3 && !assigned[0] && !assigned[1],
		"a good list ending in an ID no object has: the whole list refused");
	Check(host::AssignStrategyMany(nullptr, picked, 62, nullptr) == host::ObjectEditResult::NothingOpen, "no level: refused");

	std::vector<char> now;

	Check(f.Generation() == kept && f.BuildLevel(now) && now == was, "the refusals changed nothing");
}

int main(int argc, char **argv)
{
	if (argc < 3)
	{
		printf("host_placement_exit_test: no files given (<Genshd1> <the HUD models ...>), nothing to test: passed\n");
		return 0;
	}

	TestAssignMany(argv[1]);

	bool usedForCopy = false;

	for (int a = 2; a < argc; a++)
	{
		TestModel(argv[a], &usedForCopy);
	}

	Check(usedForCopy, "a model was given two objects of one name");
	Check(notPlacedTested, "an object neither placed nor a module was offered");

	printf("%d checks, %d failed\n", checks, checksFailed);

	if (checksFailed)
	{
		printf("FAILED host_placement_exit_test\n");
		return 1;
	}

	printf("passed host_placement_exit_test\n");
	return 0;
}
