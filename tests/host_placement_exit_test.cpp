// The test of Object Placement's Exit and Save on the HUD models: every placed object with no strategy is given its simple object in ONE rebuild of the level
// (simple_object_edit.h SimpleObject_SaveAll, object_edit.h AssignStrategyMany), and the level's bytes are the same as when each object is saved one at a time.
// Written 2026-12-06 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. The save gave each object with no strategy its own AssignStrategy, and each one writes out the whole level and reads it back with the game's loader. An
// Exit from Object Placement on the HUD model hnpcmarine.rif (257 placed objects, none with a strategy) froze the editor for 42 s: 257 rebuilds, 25 s of them in the save.
// Every HUD model with placed objects has them without a strategy (18 of the 23); the game's levels have none (their placed objects all have one).
//
// WHAT IT CHECKS.
//  1. Each model: the save makes the level again once when any object needs a new simple object, plus once when any placed light is put in or taken out by the
//     Type, never once per object. RED (the code before the fix): as many times as there are such objects, so this fails on every model with two or more.
//  2. The models with up to 100 such objects: the bytes after the save are the same as after the save of one object at a time (the public SimpleObject_Read and
//     SimpleObject_Write, which still make each object's strategy on its own), and the same number of objects is saved.
//  3. Two objects of one name (a copy of one model object's chunk put at the end; the stock hnpc_civvie.rif has two such pairs): the first is given its simple object
//     once, the bytes are again the same as one at a time, and the counts are those of the model without the copy, one more saved. Then two objects of that model
//     given a legacy simple object (53) first, which the save replaces: still one rebuild, and the same bytes as one at a time.
//  4. AssignStrategyMany itself, on the level given first (Genshd1): objects with a strategy of their own (replaced), modules with and without one, given the simple
//     object in one image, against AssignStrategy one at a time: the same bytes. Its refusals change nothing: an empty list, an all-0 ID, an ID no object has (also
//     at the end of a good list), an object neither placed nor a module (in a player's model), and a second ID of an object already in the list is skipped.
//  5. MANY OBJECTS, on the model hnpcmarine.rif (added 2026-12-06, a review of the fix above: the save still found each object by a walk of the whole level, several
//     times for each, and gave each light its own rebuild). Measured on the code before: a made level of 20,000 copies of one placed object took 208 s to save (40,000:
//     1,118 s), and 1,257 objects whose Type put a light in took 138 s, one rebuild each.
//     a. A made level with 20,000 copies of the model's first placed object with no strategy (each renamed in place, so of an ID of its own): the save is done,
//        saves every placed object, makes the level again once, and takes at most 60 s. RED: 208 s.
//     b. Every placed object with no strategy given its simple object first, then 20 of them made Type 16 ("Placed light") with no light: the save puts every light in
//        with ONE rebuild, with the bytes of the save of one object at a time. RED: one rebuild each. With a twin of a lamp (two objects of one name): one more saved,
//        the same number changed (the light goes into the first of the two once), the bytes of one object at a time.
//     c. 10 of them then given another Type: the save takes their lights out with ONE rebuild, again with the bytes of one object at a time. RED: one rebuild each.
//     d. PutPlacedLightMany itself: its refusals (an all-0 ID, an ID no object has, a put with no light or a light too short, no level) and a change with nothing to do
//        change nothing; a list that names one object twice (two puts, or a take and then a put) is refused and changes nothing; one put's one rebuild gives the
//        bytes of PutPlacedLight alone. Also in 1: a light for an object neither placed nor a module is refused as PutPlacedLight refuses it.
//     e. A level with no name (no RIFFNAME, or no REBENVDT), where every object would have the all-0 ID: the game's loader refuses it today; if it takes one, the
//        save must refuse (CantBuild), as before, and change nothing.
//     f. The lights' step refused (added 2026-12-07): one lamp of b also made a module (an empty MODULEDT), which only PutPlacedLightMany refuses. The save stops
//        after every write, puts no light in, doesn't make the level again, and doesn't count as saved the objects listed for a light; its words give the light's own
//        reason (the object is also a module), as the write of that lamp alone does. RED (the count before the fix of 2026-12-07): every object written counted as
//        saved. RED (the words before the Light answers): the strategy's reason, "a module has no simple object data".
//     g. The game's loader refuses the lights' rebuild (added 2026-12-07), the refusal a real level meets past about 42,900 objects: b's level with as many copies
//        of a placed object that asks for no light as the loader takes (2^18 chunks), so only the lights pass the limit. The save stops after every write and
//        counts as in f; its words say no light was changed. RED (the words before): "nothing was changed", which the writes that stayed make untrue. Its save is
//        timed: the largest level the loader takes, every object written.
//     h. The game's loader refuses the new strategies partway (added 2026-12-07): the model with 9/10 of the most copies of a's object the loader takes, so the
//        level opens but not all its new strategies fit. The save keeps the objects before the first one refused, in the level's order, and stops where the save of
//        one object at a time stops (that object's strategy alone is refused). RED (the code before): every object left unsaved, and "nothing was changed".
//     i. The lights of the objects saved before that stop (added 2026-12-07, a review of h): h's level with an object before every copy that has a light its Type 1
//        takes out. The save stops where h's does, counts it as saved, and takes its light out, as its own write does. RED (the code before): the stop skipped the
//        lights. And with a lamp there instead (Type 16, no light): the strategies before the stop leave no room for its light, so the save says the lights were
//        refused and puts none in (the save of one object at a time lit it first and stopped one object sooner).
//  6. The type guess from the shape's file name, on the level given second (Area52): the bytes of the save of one object at a time, and some Type guessed. And with
//     two shapes of one number (the number is read from the file, so a made one can repeat it): the name of the first of them in the level's list, as before.
//  7. TWO NAMES OF ONE ID, on the model hnpcmarine.rif (added 2026-12-07). An object's ID is the first 7 bytes of md5(the level's RIFFNAME + the object's
//     name) (avpx chunk_object.cpp, Object_Chunk::CalculateID), so two different names can share one. The calls that edit many objects find each object's name
//     by its ID in one map, made once (object_edit.cpp NamesById); the calls for one object take the FIRST object of the level with that ID (NameOfObject). The
//     map must keep the first too. Two objects of one NAME can't tell the first from the last (both give the same name); two names of one ID can. kTwinNames is
//     such a pair for this model's RIFFNAME, "hnpcmarine", found once by an offline search: a birthday search over the 56 bits, about 2^28 md5s, done as a
//     parallel collision search (van Oorschot and Wiener, 1999), which keeps almost nothing in memory. Any md5 shows it: md5("hnpcmarine" + each name) starts
//     7c bc 5e 95 b0 3a 25 both times, and 7a checks it with the game's own loader. Both are 10 letters, as long as the name of the model's first placed object
//     with no strategy, so a copy of that object takes either name in place.
//     a. A copy of that object named kTwinNames[0], then one named kTwinNames[1], put at the end: the loader gives the two one ID, [0] first in the level's list,
//        and neither has a strategy or a light yet.
//     b. AssignStrategyMany of that ID: the simple object goes to [0], not to [1], with the bytes of AssignStrategy alone.
//     c. PutPlacedLightMany of that ID: the light goes to [0], not to [1], with the bytes of PutPlacedLight alone.
//     RED (the map keeping the LAST object of an ID): [1] is given both, and the bytes differ from the calls for one object.
//  8. A refused save of the placed objects is said on the screen (added 2026-12-07; editor_main.cpp said it only in the editor's log), read from the code: both calls
//     of SaveEveryPlacedShape keep the refusal's words, and Object Placement's Exit and the one save a copy (SaveACopy: File > Save a copy, the bar's Save and the test
//     harness's save, kHarnessSave) put them on the status line, before the save's own words; SaveACopy runs every placed shape's save before its copy. RED: the code
//     before, whose calls dropped them, and a harness's save with no placed save.
//  9. "Save changes?" answered No goes with its level (added 2026-12-11 for the AvP port, the release's review), read from the code: the count of changes
//     the No was said for (declinedChanges) is let go when a level is opened and at each save, as the saved count (copySavedChanges) is taken then.
//     A level's count of changes starts again at each open, so a No said for one level matched another's count, and the hub's leave skipped that
//     level's save. RED: the code before, which let it go nowhere.
//
// USE: host_placement_exit_test.exe <Genshd1> <Area52> <the HUD models ...>. With fewer it says so and passes. The files are only read; nothing is written.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <array>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "chunk_shape.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "object_edit.h"
#include "shape_chooser.h"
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

// The first RBOBJECT among the level's top chunks whose OBJHEAD1 holds this name: where that object's chunk starts, its size, and where its name starts. False
// when there is none, or when a chunk's size doesn't fit before it is found. The whole name must fit inside the OBJHEAD1 (a level's chunk can be shorter than
// the name), so a caller that writes a name of that length over it stays inside the object's bytes
static bool FindObjectNamed(std::vector<char> const &image, char const *name, size_t *at, size_t *size, size_t *nameAt)
{
	for (size_t top = 12; top + 12 <= image.size(); )
	{
		int32_t const topSize = Read32(image, top + 8);

		if (topSize < 12 || (size_t)topSize > image.size() - top)
		{
			return false;
		}

		if (memcmp(image.data() + top, "RBOBJECT", 8) == 0)
		{
			for (size_t child = top + 12; child + 12 <= top + (size_t)topSize; )
			{
				int32_t const childSize = Read32(image, child + 8);

				if (childSize < 12 || (size_t)childSize > top + (size_t)topSize - child)
				{
					return false;
				}

				if (memcmp(image.data() + child, "OBJHEAD1", 8) == 0 && (size_t)childSize > 12 + 60 && strlen(name) <= (size_t)childSize - 72 &&
					strncmp(image.data() + child + 12 + 60, name, (size_t)childSize - 72) == 0)
				{
					*at = top;
					*size = (size_t)topSize;
					*nameAt = child + 72;
					return true;
				}

				child += (size_t)childSize;
			}
		}

		top += (size_t)topSize;
	}

	return false;
}

// The level's bytes with `copies` copies of the first object that has this name put at the end, and the file's size made again. Not renamed: each copy has the object's
// name (two objects of one name, so of one ID). Renamed: the last 6 letters of each copy's name are made its number in base 36 (000000, 000001, ...), the same length,
// so each copy has a name and an ID of its own (false for a name shorter than 7 letters).
static bool WithCopiesOf(OpenLevelFile &f, char const *name, size_t copies, bool renamed, std::vector<char> *image)
{
	size_t const length = strlen(name);
	size_t at = 0, size = 0, nameAt = 0;

	if (renamed && length < 7)
	{
		return false;
	}

	if (!f.BuildLevel(*image) || image->size() < 12 || !FindObjectNamed(*image, name, &at, &size, &nameAt))
	{
		return false;
	}

	std::vector<char> copy(image->begin() + (std::ptrdiff_t)at, image->begin() + (std::ptrdiff_t)(at + size));
	size_t const nameEnd = nameAt - at + length;   // in the copy, just past the name's last letter
	int32_t total = 0;

	image->reserve(image->size() + copy.size() * copies);

	for (size_t c = 0; c < copies; c++)
	{
		static char const digits[] = "0123456789abcdefghijklmnopqrstuvwxyz";
		size_t count = c;

		for (size_t d = 1; renamed && d <= 6; d++)
		{
			copy[nameEnd - d] = digits[count % 36];
			count /= 36;
		}

		image->insert(image->end(), copy.begin(), copy.end());
	}

	total = (int32_t)image->size();
	memcpy(image->data() + 8, &total, 4);
	return true;
}

static bool WithCopyOf(OpenLevelFile &f, char const *name, std::vector<char> *image)
{
	return WithCopiesOf(f, name, 1, false, image);
}

// The level's bytes with one copy of the first object that has this name put at the end for each of `names`, each copy given that name in place of the object's
// own, and the file's size made again. Each name must be exactly as long as the object's (it is written over it, so no size changes): false otherwise
static bool WithCopiesNamed(OpenLevelFile &f, char const *name, std::vector<std::string> const &names, std::vector<char> *image)
{
	size_t const length = strlen(name);
	size_t at = 0, size = 0, nameAt = 0;

	for (std::string const &each : names)
	{
		if (each.size() != length || each.find('\0') != std::string::npos)
		{
			return false;
		}
	}

	if (!f.BuildLevel(*image) || image->size() < 12 || !FindObjectNamed(*image, name, &at, &size, &nameAt))
	{
		return false;
	}

	std::vector<char> copy(image->begin() + (std::ptrdiff_t)at, image->begin() + (std::ptrdiff_t)(at + size));

	for (std::string const &each : names)
	{
		memcpy(copy.data() + (nameAt - at), each.data(), length);
		image->insert(image->end(), copy.begin(), copy.end());
	}

	int32_t const total = (int32_t)image->size();

	memcpy(image->data() + 8, &total, 4);
	return true;
}

// Whether the first object of the level's bytes with this name has a chunk with this tag among its own (PLOBJLIT, a placed light) or among its OBJPRJDT's
// (AVPSTRAT, a strategy). False when no object has the name
static bool ObjectHolds(OpenLevelFile &f, char const *name, char const *tag)
{
	std::vector<char> image;
	size_t at = 0, size = 0, nameAt = 0;

	if (!f.BuildLevel(image) || !FindObjectNamed(image, name, &at, &size, &nameAt))
	{
		return false;
	}

	// the object's own chunks, then those of its OBJPRJDT, each walked by its size
	std::vector<std::pair<size_t, size_t>> spans(1, std::make_pair(at + 12, at + size));

	for (size_t s = 0; s < spans.size(); s++)
	{
		size_t const end = spans[s].second;

		for (size_t child = spans[s].first; child + 12 <= end; )
		{
			int32_t const childSize = Read32(image, child + 8);

			if (childSize < 12 || (size_t)childSize > end - child)
			{
				return false;
			}

			if (memcmp(image.data() + child, tag, 8) == 0)
			{
				return true;
			}

			if (s == 0 && memcmp(image.data() + child, "OBJPRJDT", 8) == 0)
			{
				spans.push_back(std::make_pair(child + 12, child + (size_t)childSize));
			}

			child += (size_t)childSize;
		}
	}

	return false;
}

// An object's name as the editor reads it (object_edit.cpp NameOfObject): up to its first 0, and never past the end of its field
static std::string NameOf(Object_Chunk const *object)
{
	size_t length = 0;

	while (length < sizeof(object->object_data.o_name) && object->object_data.o_name[length] != 0)
	{
		length++;
	}

	return std::string(object->object_data.o_name, length);
}

// The ID the loader gave the first object of the level with this name, and its place in the level's list; false when no object has the name
static bool IdOfName(OpenLevelFile &f, std::string const &name, Id *id, size_t *place)
{
	List<Object_Chunk *> objects;
	size_t n = 0;

	f.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next(), n++)
	{
		if (each() && NameOf(each()) == name)
		{
			memcpy(id->data(), &each()->object_data.ID, 8);
			*place = n;
			return true;
		}
	}

	return false;
}

// The level's bytes with an empty MODULEDT (the chunk that makes an object a module) put at the end of the first object that has this name (FindObjectNamed), and the
// sizes around it made again: a placed object that is also a module, which no stock level has. False when no object has the name.
static bool WithModuleDataIn(OpenLevelFile &f, char const *name, std::vector<char> *image)
{
	size_t at = 0, size = 0, nameAt = 0;

	if (!f.BuildLevel(*image) || image->size() < 12 || !FindObjectNamed(*image, name, &at, &size, &nameAt))
	{
		return false;
	}

	char const empty[12] = { 'M', 'O', 'D', 'U', 'L', 'E', 'D', 'T', 12, 0, 0, 0 };   // its name and its size (12: the heading alone, no chunk inside)
	int32_t const objectSize = (int32_t)size + 12;
	int32_t const total = (int32_t)image->size() + 12;

	image->insert(image->begin() + (std::ptrdiff_t)(at + size), empty, empty + 12);
	memcpy(image->data() + at + 8, &objectSize, 4);
	memcpy(image->data() + 8, &total, 4);
	return true;
}

// A placed light as the save makes one (simple_object_edit.cpp DefaultPlacedLight, at the scale 1): the 15 numbers and no extra words
static std::vector<unsigned char> DefaultLight()
{
	int32_t const words[16] = { 0x10000, 0, 10000, 0xffffff, 0, 4, 0x50, 0, 0, 0, 0, 0, 0, 0, 1, 0 };
	std::vector<unsigned char> bytes(sizeof(words));

	memcpy(bytes.data(), words, sizeof(words));
	return bytes;
}

// Sets the Type word of the object's simple object (its AVPSTRAT payload +20), in place, as the Edit window's OK would before a save; false when it has none
static bool SetType(OpenLevelFile &f, Id const &id, int32_t type)
{
	host::ObjectStrategy strategy;
	std::vector<unsigned char> bytes;

	if (host::FindObjectStrategy(f.Level(), id.data(), &strategy) != host::StrategyFound::Found || !f.PayloadOf(strategy.chunk, &bytes) || bytes.size() < 40)
	{
		return false;
	}

	memcpy(bytes.data() + 20, &type, 4);
	return f.SetPayload(strategy.chunk, bytes);
}

// The SHPHEAD1 chunks of the level's shapes whose number (the header's +20) is this one
static std::vector<Chunk *> ShapeHeadersNumbered(OpenLevelFile &f, int32_t number)
{
	std::vector<Chunk *> found;
	List<Shape_Chunk *> shapes;

	f.Level()->list_shapes(&shapes);

	for (LIF<Shape_Chunk *> each(&shapes); !each.done(); each.next())
	{
		Chunk *const header = each() ? each()->lookup_single_child("SHPHEAD1") : nullptr;
		std::vector<unsigned char> bytes;

		if (header && f.PayloadOf(header, &bytes) && bytes.size() >= 68 && (int32_t)Read32(bytes, 20) == number)
		{
			found.push_back(header);
		}
	}

	return found;
}

// Gives the one shape of the level with the number `from` the number `to`, in place, as a made file could have it; false unless exactly one shape has `from`
static bool RenumberShape(OpenLevelFile &f, int32_t from, int32_t to)
{
	std::vector<Chunk *> const headers = ShapeHeadersNumbered(f, from);
	std::vector<unsigned char> bytes;

	if (headers.size() != 1 || !f.PayloadOf(headers[0], &bytes))
	{
		return false;
	}

	memcpy(bytes.data() + 20, &to, 4);
	return f.SetPayload(headers[0], bytes);
}

// The Type and Extra the save would guess from a shape's file name, or (-1, -1) for none
static std::pair<int32_t, int32_t> GuessOfName(std::string name)
{
	int32_t type = 0, extra = 0;

	std::transform(name.begin(), name.end(), name.begin(), [](char c) { return (char)tolower((unsigned char)c); });
	return host::SimpleShapeGuess(name, &type, &extra) ? std::make_pair(type, extra) : std::make_pair(-1, -1);
}

// The level's bytes with its RIFFNAME (the level's name, inside the first REBENVDT) taken out, or with that whole REBENVDT taken out (whole), and the sizes around it made
// again; false when it has none
static bool WithoutLevelName(std::vector<char> *image, bool whole)
{
	for (size_t at = 12; at + 12 <= image->size(); )
	{
		int32_t const size = Read32(*image, at + 8);

		if (size < 12 || (size_t)size > image->size() - at)
		{
			return false;
		}

		if (memcmp(image->data() + at, "REBENVDT", 8) == 0 && whole)
		{
			int32_t total = 0;

			image->erase(image->begin() + (std::ptrdiff_t)at, image->begin() + (std::ptrdiff_t)(at + (size_t)size));
			total = (int32_t)image->size();
			memcpy(image->data() + 8, &total, 4);
			return true;
		}

		if (memcmp(image->data() + at, "REBENVDT", 8) == 0)
		{
			for (size_t child = at + 12; child + 12 <= at + (size_t)size; )
			{
				int32_t const childSize = Read32(*image, child + 8);

				if (childSize < 12 || (size_t)childSize > at + (size_t)size - child)
				{
					return false;
				}

				if (memcmp(image->data() + child, "RIFFNAME", 8) == 0)
				{
					int32_t const parentSize = size - childSize;
					int32_t total = 0;

					image->erase(image->begin() + (std::ptrdiff_t)child, image->begin() + (std::ptrdiff_t)(child + (size_t)childSize));
					memcpy(image->data() + at + 8, &parentSize, 4);
					total = (int32_t)image->size();
					memcpy(image->data() + 8, &total, 4);
					return true;
				}

				child += (size_t)childSize;
			}

			return false;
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

	unsigned const before = (unsigned)m.Identity().swap;
	size_t saved = 0, changed = 0;
	bool const done = host::SimpleObject_SaveAll(&m, &saved, &changed) == host::SimpleObjectResult::Done;
	unsigned const steps = (unsigned)m.Identity().swap - before;
	size_t loopSaved = 0;
	bool const loopDone = SaveOneAtATime(n, &loopSaved);
	bool legacyLeft = false;

	for (Id const &id : PlacedIds(m))
	{
		bool has = false;

		legacyLeft = legacyLeft || KindOf(m, id, &has) == 53;
	}

	printf("%s with two legacy simple objects: saved %u, changed %u, %u rebuilds\n", name.c_str(), (unsigned)saved, (unsigned)changed, steps);
	Check(given == 2 && done && steps == (newStrategies > 0 ? 1 : 0) + (lightChanges > 0 ? 1 : 0), name + " with two legacy simple objects (53): made again once (" + std::to_string(steps) + ")");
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

	unsigned const before = (unsigned)f.Identity().swap;
	size_t saved = 0, changed = 0;
	bool const done = host::SimpleObject_SaveAll(&f, &saved, &changed) == host::SimpleObjectResult::Done;
	unsigned const steps = (unsigned)f.Identity().swap - before;
	size_t const expected = (newStrategies > 0 ? 1 : 0) + (lightChanges > 0 ? 1 : 0);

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
				unsigned const kept = (unsigned)f.Identity().swap;

				memcpy(id.data(), &each()->object_data.ID, 8);
				f.BuildLevel(was);

				bool const many = host::AssignStrategyMany(&f, std::vector<Id>(1, id), 62, nullptr) == host::ObjectEditResult::NotPlaced;
				bool const alone = host::AssignStrategy(&f, id.data(), 62) == host::ObjectEditResult::NotPlaced;

				Check(many && alone && (unsigned)f.Identity().swap == kept && f.BuildLevel(now) && now == was, name + ": an object neither placed nor a module is refused (NotPlaced), as AssignStrategy refuses it, and nothing changes");

				std::vector<unsigned char> const light = DefaultLight();
				std::vector<host::PlacedLightChange> const change(1, host::PlacedLightChange{ id, true });
				bool const lightMany = host::PutPlacedLightMany(&f, change, light.data(), light.size()) == host::ObjectEditResult::NotPlaced;
				bool const lightAlone = host::PutPlacedLight(&f, id.data(), light.data(), light.size()) == host::ObjectEditResult::NotPlaced;

				Check(lightMany && lightAlone && (unsigned)f.Identity().swap == kept && f.BuildLevel(now) && now == was, name + ": the same object's light is refused (NotPlaced) by PutPlacedLightMany, as PutPlacedLight refuses it, and nothing changes");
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

	unsigned const twinBefore = (unsigned)h.Identity().swap;
	size_t twinSaved = 0, twinChanged = 0;
	bool const twinDone = host::SimpleObject_SaveAll(&h, &twinSaved, &twinChanged) == host::SimpleObjectResult::Done;
	unsigned const twinSteps = (unsigned)h.Identity().swap - twinBefore;
	size_t twinLoopSaved = 0;
	bool const twinLoopDone = SaveOneAtATime(k, &twinLoopSaved);

	printf("%s with two objects named %s: saved %u, changed %u, %u rebuilds\n", name.c_str(), objectName.c_str(), (unsigned)twinSaved, (unsigned)twinChanged, twinSteps);
	Check(twinDone && twinSteps == 1 + (twinLights > 0 ? 1 : 0), name + " with two objects of one name: made again once (" + std::to_string(twinSteps) + ")");
	Check(twinSaved == saved + 1 && twinChanged == changed, name + " with two objects of one name: one more saved, the same number changed (" + std::to_string(twinSaved) + ", " +
		std::to_string(twinChanged) + ")");
	Check(twinLoopDone && SameBytes(h, k) && twinLoopSaved == twinSaved, name + " with two objects of one name: the same bytes as one object at a time");

	TestReplaced(path, name);
}

// 5. MANY OBJECTS (the model kManyModel; see the top of this file)
static char const *const kManyModel = "hnpcmarine.rif";
static size_t const kManyCopies = 20000;
static double const kManyMostSeconds = 60.0;
static size_t const kLamps = 20;
static size_t const kLampsOut = 10;

// The save on f: its result, the rebuilds it made, how many it saved and changed, and its seconds
static bool SaveTimed(OpenLevelFile &f, unsigned *steps, size_t *saved, size_t *changed, double *seconds)
{
	unsigned const before = (unsigned)f.Identity().swap;
	LARGE_INTEGER frequency, t0, t1;

	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&t0);

	bool const done = host::SimpleObject_SaveAll(&f, saved, changed) == host::SimpleObjectResult::Done;

	QueryPerformanceCounter(&t1);
	*steps = (unsigned)f.Identity().swap - before;
	*seconds = (double)(t1.QuadPart - t0.QuadPart) / (double)frequency.QuadPart;
	return done;
}

// Whether a refused light's words give the light's own reason: they name the light, say why (`why`), and say no light was changed; never the strategy's words, and never
// that nothing was changed (in the save the writes before the lights' step stay)
static bool LightsOwnWords(host::SimpleObjectResult result, char const *why)
{
	std::string const words = host::SimpleObjectWords(result);

	return words.find(why) != std::string::npos && words.find("no light was changed") != std::string::npos && words.find("simple object") == std::string::npos &&
		words.find("strategy") == std::string::npos && words.find("nothing was changed") == std::string::npos;
}

// The time now, in seconds from some fixed moment (only differences mean anything)
static double Now()
{
	LARGE_INTEGER frequency, now;

	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&now);
	return (double)now.QuadPart / (double)frequency.QuadPart;
}

// The most renamed copies of the first object of f's level with this name (WithCopiesOf) the game's loader still takes, found by halving, with `into` left holding
// that level; 0 when it can't be told (no such object, or even the largest try was taken). The largest try: 31 MiB of level (the loader reads up to 32) or 65,536
// copies. With the copies made here that passes the editor's 2^18 (level_file.cpp MostChunks) and stays under the game's library's own 524,288 (chunk.hpp
// MostChunksInALevel), which refuses for another reason (LoaderRefused). Measured 2026-12-07 on hnpcmarine.rif: a copy of an object with no strategy, about 4.1
// chunks (64,241 copies taken); with its simple object, about 6.1. A copy of 8 chunks or more would reach the 524,288 first: *onlyChunks then says so (false when
// the loader refused a try for anything but the editor's 2^18), and the tests that use it check it.
static size_t MostCopiesTaken(OpenLevelFile &f, std::string const &name, OpenLevelFile &into, bool *onlyChunks)
{
	std::vector<char> one, image;

	*onlyChunks = true;

	auto const opens = [&](size_t copies)
	{
		LevelOpenResult const read = WithCopiesOf(f, name.c_str(), copies, true, &image) ? into.ReplaceLevel(image) : LevelOpenResult::CantRead;

		*onlyChunks = *onlyChunks && (read == LevelOpenResult::Opened || read == LevelOpenResult::TooManyChunks);
		return read == LevelOpenResult::Opened;
	};

	if (name.empty() || !WithCopiesOf(f, name.c_str(), 1, true, &one) || !f.BuildLevel(image) || one.size() <= image.size())
	{
		return 0;
	}

	size_t const each = one.size() - image.size();
	size_t takes = 0;
	size_t refuses = std::min<size_t>(65536, ((size_t)31 << 20) > image.size() ? (((size_t)31 << 20) - image.size()) / each : 0);

	if (refuses < 2 || opens(refuses))
	{
		return 0;
	}

	while (refuses - takes > 1)
	{
		size_t const middle = takes + (refuses - takes) / 2;

		if (opens(middle))
		{
			takes = middle;
		}
		else
		{
			refuses = middle;
		}
	}

	return takes > 0 && opens(takes) ? takes : 0;
}

// For each placed object of the level (header flag 0x400), in the file's order: whether it has a strategy, an AVPSTRAT among its own chunks or its OBJPRJDT's. One
// walk of the bytes, so it costs no more on a level of many thousand objects; empty when a chunk's size doesn't fit.
static std::vector<bool> StrategiesOfPlaced(OpenLevelFile &f)
{
	std::vector<char> image;
	std::vector<bool> out;

	if (!f.BuildLevel(image))
	{
		return out;
	}

	for (size_t top = 12; top + 12 <= image.size(); )
	{
		int32_t const topSize = Read32(image, top + 8);

		if (topSize < 12 || (size_t)topSize > image.size() - top)
		{
			return std::vector<bool>();
		}

		if (memcmp(image.data() + top, "RBOBJECT", 8) == 0)
		{
			bool placed = false, has = false;
			std::vector<std::pair<size_t, size_t>> spans(1, std::make_pair(top + 12, top + (size_t)topSize));

			for (size_t s = 0; s < spans.size(); s++)
			{
				size_t const end = spans[s].second;

				for (size_t child = spans[s].first; child + 12 <= end; )
				{
					int32_t const childSize = Read32(image, child + 8);

					if (childSize < 12 || (size_t)childSize > end - child)
					{
						return std::vector<bool>();
					}

					if (s == 0 && memcmp(image.data() + child, "OBJHEAD1", 8) == 0 && childSize >= 16)
					{
						placed = (Read32(image, child + 12) & 0x400) != 0;
					}

					has = has || memcmp(image.data() + child, "AVPSTRAT", 8) == 0;

					if (s == 0 && memcmp(image.data() + child, "OBJPRJDT", 8) == 0)
					{
						spans.push_back(std::make_pair(child + 12, child + (size_t)childSize));
					}

					child += (size_t)childSize;
				}
			}

			if (placed)
			{
				out.push_back(has);
			}
		}

		top += (size_t)topSize;
	}

	return out;
}

static void TestMany(char const *path)
{
	std::string const name = BaseName(path);
	OpenLevelFile f;

	if (f.Open(path) != LevelOpenResult::Opened || !f.Level())
	{
		Check(false, name + ": the model opens for the many-objects test");
		return;
	}

	// 5a. its first placed object with no strategy and a name of 7 letters or more, copied kManyCopies times
	std::vector<Id> noStrategy;
	std::string copied;

	for (Id const &id : PlacedIds(f))
	{
		bool has = false;

		KindOf(f, id, &has);

		if (!has)
		{
			Object_Chunk *const object = WithId(f, id);

			noStrategy.push_back(id);

			if (copied.empty() && object && object->object_data.o_name && strlen(object->object_data.o_name) >= 7)
			{
				copied = object->object_data.o_name;
			}
		}
	}

	std::vector<char> image;

	if (copied.empty() || !WithCopiesOf(f, copied.c_str(), kManyCopies, true, &image) || f.ReplaceLevel(image) != LevelOpenResult::Opened)
	{
		Check(false, name + ": a level of " + std::to_string(kManyCopies) + " copies of " + copied + " is made and read (" + std::to_string(image.size()) + " bytes)");
		return;
	}

	size_t const placed = PlacedIds(f).size();
	unsigned steps = 0;
	size_t saved = 0, changed = 0;
	double seconds = 0.0;
	bool const done = SaveTimed(f, &steps, &saved, &changed, &seconds);

	printf("%s with %u copies of %s: %u bytes, %u placed: saved %u, %u rebuilds, %.2f s\n", name.c_str(), (unsigned)kManyCopies, copied.c_str(), (unsigned)image.size(),
		(unsigned)placed, (unsigned)saved, steps, seconds);
	Check(placed >= kManyCopies && done && saved == placed && steps == 1, name + " with " + std::to_string(kManyCopies) + " copies: every placed object saved, the level made again once (" +
		std::to_string(steps) + ")");
	Check(seconds <= kManyMostSeconds, name + " with " + std::to_string(kManyCopies) + " copies: the save takes at most " + std::to_string((int)kManyMostSeconds) + " s (" +
		std::to_string(seconds) + " s)");

	// 5b. every placed object with no strategy given its simple object first, then kLamps of them made Type 16 ("Placed light") with no light
	OpenLevelFile m, n;

	if (m.Open(path) != LevelOpenResult::Opened || n.Open(path) != LevelOpenResult::Opened || noStrategy.size() < kLamps ||
		host::AssignStrategyMany(&m, noStrategy, 62, nullptr) != host::ObjectEditResult::Done)
	{
		Check(false, name + ": every placed object with no strategy is given a simple object (" + std::to_string(noStrategy.size()) + ")");
		return;
	}

	bool typed = true;

	for (size_t i = 0; i < kLamps; i++)
	{
		typed = SetType(m, noStrategy[i], 16) && typed;
	}

	std::vector<char> lamps;

	if (!typed || !m.BuildLevel(lamps) || m.ReplaceLevel(lamps) != LevelOpenResult::Opened || n.ReplaceLevel(lamps) != LevelOpenResult::Opened)
	{
		Check(false, name + ": " + std::to_string(kLamps) + " objects are made Type 16 with no light");
		return;
	}

	size_t newStrategies = 0, lightChanges = 0;

	Expect(m, &newStrategies, &lightChanges);

	bool const lampsDone = SaveTimed(m, &steps, &saved, &changed, &seconds);
	size_t loopSaved = 0;
	bool const loopDone = SaveOneAtATime(n, &loopSaved);

	printf("%s with %u lamps to light: %u light changes, saved %u, changed %u, %u rebuilds, %.2f s\n", name.c_str(), (unsigned)kLamps, (unsigned)lightChanges, (unsigned)saved,
		(unsigned)changed, steps, seconds);
	Check(lampsDone && newStrategies == 0 && lightChanges >= kLamps && steps == 1, name + ": the save puts " + std::to_string(lightChanges) + " lights in with ONE rebuild, not one each (" +
		std::to_string(steps) + ")");
	Check(loopDone && SameBytes(m, n) && loopSaved == saved, name + ": the lights put in: the same bytes as the save of one object at a time");

	size_t const lampsSaved = saved;   // every object written (5f)

	// a lamp's twin (a copy of its chunk with its name, so of its ID): the light goes into the first of the two once and is counted once, with the bytes of one object at a time
	OpenLevelFile p, q;
	Object_Chunk *const lamp = p.Open(path) == LevelOpenResult::Opened && p.ReplaceLevel(lamps) == LevelOpenResult::Opened ? WithId(p, noStrategy[0]) : nullptr;
	std::string const lampName = lamp && lamp->object_data.o_name ? lamp->object_data.o_name : "";
	std::vector<char> twin;

	if (lampName.empty() || !WithCopyOf(p, lampName.c_str(), &twin) || p.ReplaceLevel(twin) != LevelOpenResult::Opened || q.Open(path) != LevelOpenResult::Opened ||
		q.ReplaceLevel(twin) != LevelOpenResult::Opened)
	{
		Check(false, name + ": a twin of the lamp " + lampName + " is made");
		return;
	}

	unsigned twinSteps = 0;
	size_t twinSaved = 0, twinChanged = 0, twinLoopSaved = 0;
	bool const twinDone = SaveTimed(p, &twinSteps, &twinSaved, &twinChanged, &seconds);
	bool const twinLoopDone = SaveOneAtATime(q, &twinLoopSaved);

	printf("%s with a twin of the lamp %s: saved %u, changed %u, %u rebuilds\n", name.c_str(), lampName.c_str(), (unsigned)twinSaved, (unsigned)twinChanged, twinSteps);
	Check(twinDone && twinSteps == 1 && twinSaved == saved + 1 && twinChanged == changed, name + " with a twin of a lamp: one more saved, the same number changed, one rebuild (" +
		std::to_string(twinSaved) + ", " + std::to_string(twinChanged) + ", " + std::to_string(twinSteps) + ")");
	Check(twinLoopDone && SameBytes(p, q) && twinLoopSaved == twinSaved, name + " with a twin of a lamp: the same bytes as one object at a time");

	// 5c. kLampsOut of them given another Type (3, Ammo): the save takes their lights out, in one rebuild, with the bytes of one object at a time
	bool retyped = true;

	for (size_t i = 0; i < kLampsOut; i++)
	{
		retyped = SetType(m, noStrategy[i], 3) && SetType(n, noStrategy[i], 3) && retyped;
	}

	Expect(m, &newStrategies, &lightChanges);

	bool const outDone = SaveTimed(m, &steps, &saved, &changed, &seconds);
	size_t outLoopSaved = 0;
	bool const outLoopDone = SaveOneAtATime(n, &outLoopSaved);

	printf("%s with %u lights to take out: %u light changes, saved %u, %u rebuilds\n", name.c_str(), (unsigned)kLampsOut, (unsigned)lightChanges, (unsigned)saved, steps);
	Check(retyped && outDone && lightChanges == kLampsOut && steps == 1, name + ": the save takes " + std::to_string(kLampsOut) + " lights out with ONE rebuild (" + std::to_string(steps) + ")");
	Check(outLoopDone && SameBytes(m, n) && outLoopSaved == saved, name + ": the lights taken out: the same bytes as the save of one object at a time");

	// 5d. PutPlacedLightMany itself: its refusals change nothing; a change with nothing to do is Done with no rebuild; a list that names one object twice is refused
	std::vector<unsigned char> const light = DefaultLight();
	Id const zero = {};
	Id const nobody = { 0xde, 0xad, 0xbe, 0xef, 1, 2, 3, 0 };
	Id const lit = noStrategy[kLampsOut];   // a lamp of 5b still lit
	Id const unlit = noStrategy[0];         // a lamp whose light 5c took out
	typedef std::vector<host::PlacedLightChange> Changes;
	std::vector<char> was, now;
	unsigned const kept = (unsigned)m.Identity().swap;

	m.BuildLevel(was);
	Check(host::PutPlacedLightMany(&m, Changes(), light.data(), light.size()) == host::ObjectEditResult::Done, "PutPlacedLightMany: an empty list: done, nothing to do");
	Check(host::PutPlacedLightMany(&m, Changes(1, host::PlacedLightChange{ zero, true }), light.data(), light.size()) == host::ObjectEditResult::NoName, "PutPlacedLightMany: an all-0 ID: refused");
	Check(host::PutPlacedLightMany(&m, Changes(1, host::PlacedLightChange{ nobody, true }), light.data(), light.size()) == host::ObjectEditResult::NoSuchObject,
		"PutPlacedLightMany: an ID no object has: refused");
	Check(host::PutPlacedLightMany(&m, Changes(1, host::PlacedLightChange{ unlit, true }), nullptr, 0) == host::ObjectEditResult::BadLight, "PutPlacedLightMany: a put with no light: refused");
	Check(host::PutPlacedLightMany(&m, Changes(1, host::PlacedLightChange{ unlit, true }), light.data(), 60) == host::ObjectEditResult::BadLight, "PutPlacedLightMany: a light too short: refused");
	Check(host::PutPlacedLightMany(nullptr, Changes(1, host::PlacedLightChange{ unlit, true }), light.data(), light.size()) == host::ObjectEditResult::NothingOpen,
		"PutPlacedLightMany: no level: refused");
	Check(host::PutPlacedLightMany(&m, Changes(1, host::PlacedLightChange{ lit, true }), light.data(), light.size()) == host::ObjectEditResult::Done,
		"PutPlacedLightMany: a light put into an object that has one: done, nothing to do");
	Check((unsigned)m.Identity().swap == kept && m.BuildLevel(now) && now == was, "PutPlacedLightMany: the refusals, and the change with nothing to do, changed nothing");

	// One object named twice: each change is judged against the level as it was, so a second one can't be judged as one at a time would. A take and then a put on a lit
	// object leaves the default light one at a time, and would leave none here: refused, nothing changed.
	Changes twice, takeThenPut;

	twice.push_back(host::PlacedLightChange{ unlit, true });
	twice.push_back(host::PlacedLightChange{ unlit, true });
	takeThenPut.push_back(host::PlacedLightChange{ lit, false });
	takeThenPut.push_back(host::PlacedLightChange{ lit, true });

	bool const twiceRefused = host::PutPlacedLightMany(&m, twice, light.data(), light.size()) == host::ObjectEditResult::ObjectNamedTwice;
	bool const takePutRefused = host::PutPlacedLightMany(&m, takeThenPut, light.data(), light.size()) == host::ObjectEditResult::ObjectNamedTwice;

	Check(twiceRefused && takePutRefused && (unsigned)m.Identity().swap == kept && m.BuildLevel(now) && now == was,
		"PutPlacedLightMany: a list that names one object twice (two puts; a take, then a put) is refused (ObjectNamedTwice), and nothing changes");

	bool const many = host::PutPlacedLightMany(&m, Changes(1, host::PlacedLightChange{ unlit, true }), light.data(), light.size()) == host::ObjectEditResult::Done;
	bool const alone = host::PutPlacedLight(&n, unlit.data(), light.data(), light.size()) == host::ObjectEditResult::Done;

	Check(many && alone && (unsigned)m.Identity().swap == kept + 1 && SameBytes(m, n), "PutPlacedLightMany: one put: one rebuild, the bytes of PutPlacedLight alone");

	// 5e. A level with no name, no RIFFNAME or no REBENVDT at all: the game would give every object the all-0 ID (chunk_object.cpp CalculateID), which the strategy look-up
	// refuses (NoName). Measured 2026-12-06: the game's loader refuses such a level (LoaderRefused), so the editor never holds one; checked here both ways. Should it ever take
	// one, the save must answer as before, through its index too: it can't make the simple object it needs (CantBuild), and nothing changes.
	for (int whole = 0; whole < 2; whole++)
	{
		std::string const how = name + (whole ? " with no REBENVDT" : " with no RIFFNAME");
		std::vector<char> nameless;
		OpenLevelFile z;
		bool const made = m.BuildLevel(nameless) && WithoutLevelName(&nameless, whole != 0);
		LevelOpenResult const read = made && z.Open(path) == LevelOpenResult::Opened ? z.ReplaceLevel(nameless) : LevelOpenResult::CantRead;

		if (read != LevelOpenResult::Opened)
		{
			Check(made && read == LevelOpenResult::LoaderRefused, how + ": the game's loader refuses it (" + std::to_string((int)read) + "), so no object of an open level has the all-0 ID");
			continue;
		}

		bool allZero = true;

		for (Id const &id : PlacedIds(z))
		{
			allZero = allZero && id == zero;
		}

		unsigned const zeroKept = (unsigned)z.Identity().swap;
		size_t zeroSaved = 0, zeroChanged = 0;
		bool const refused = host::SimpleObject_SaveAll(&z, &zeroSaved, &zeroChanged) == host::SimpleObjectResult::CantBuild;
		std::vector<char> after;

		Check(allZero && !PlacedIds(z).empty(), how + ": the loader takes it, and every placed object has the all-0 ID");
		Check(refused && (unsigned)z.Identity().swap == zeroKept && z.BuildLevel(after) && after == nameless, how + ": the save refuses (CantBuild), as before, and nothing changes");
	}

	// 5f. THE LIGHT STEP REFUSED: the last lamp of 5b also made a module (an empty MODULEDT put into its chunk). Its draft, its strategy and its write in place go as
	// before (none of them asks whether an object is a module), and only the lights' step refuses it: PutPlacedLightMany puts a light on a placed object, never on a
	// module (NotPlaced). So the save stops after every write, and the objects listed for a light must not be counted as saved.
	OpenLevelFile r;
	Object_Chunk *const toModule = r.Open(path) == LevelOpenResult::Opened && r.ReplaceLevel(lamps) == LevelOpenResult::Opened ? WithId(r, noStrategy[kLamps - 1]) : nullptr;
	std::string const moduleName = toModule && toModule->object_data.o_name ? toModule->object_data.o_name : "";
	std::vector<char> moduleLamp;

	if (moduleName.empty() || !WithModuleDataIn(r, moduleName.c_str(), &moduleLamp) || r.ReplaceLevel(moduleLamp) != LevelOpenResult::Opened)
	{
		Check(false, name + ": the lamp " + moduleName + " is also made a module, and the game's loader reads the level");
		return;
	}

	size_t moduleStrategies = 0, moduleLights = 0, lightsAfter = 0;

	Expect(r, &moduleStrategies, &moduleLights);

	unsigned const moduleKept = (unsigned)r.Identity().swap;
	size_t moduleSaved = 0, moduleChanged = 0;
	host::SimpleObjectResult const moduleResult = host::SimpleObject_SaveAll(&r, &moduleSaved, &moduleChanged);

	Expect(r, &moduleStrategies, &lightsAfter);
	printf("%s with the lamp %s also a module: result %d, %u light changes before and %u after, saved %u of the %u written, %u rebuilds\n", name.c_str(), moduleName.c_str(),
		(int)moduleResult, (unsigned)moduleLights, (unsigned)lightsAfter, (unsigned)moduleSaved, (unsigned)lampsSaved, (unsigned)r.Identity().swap - moduleKept);
	Check(moduleResult != host::SimpleObjectResult::Done && moduleLights >= kLamps, name + " with a lamp that is also a module: the save stops at the lights' step, refused");
	Check(LightsOwnWords(moduleResult, "module"), name + " with a lamp that is also a module: the refusal gives the light's own reason, not the strategy's (\"" +
		host::SimpleObjectWords(moduleResult) + "\")");
	Check(lampsSaved > moduleLights && moduleSaved == lampsSaved - moduleLights, name + " with a lamp that is also a module: the " + std::to_string(moduleLights) +
		" objects listed for a light aren't counted as saved (" + std::to_string(moduleSaved) + " of the " + std::to_string(lampsSaved) + " written)");
	Check(lightsAfter == moduleLights && (unsigned)r.Identity().swap == moduleKept, name + " with a lamp that is also a module: no light put in, and the level not made again");

	// and the write of that lamp alone (SimpleObject_Write, which puts its light in at once): refused at its light, with the same reason
	OpenLevelFile s;
	host::SimpleObjectDraft lampDraft;
	bool const lampRead = s.Open(path) == LevelOpenResult::Opened && s.ReplaceLevel(moduleLamp) == LevelOpenResult::Opened &&
		host::SimpleObject_Read(&s, s.Level(), noStrategy[kLamps - 1].data(), &lampDraft) == host::SimpleObjectResult::Done;
	host::SimpleObjectResult const lampAlone = lampRead ? host::SimpleObject_Write(&s, s.Level(), noStrategy[kLamps - 1].data(), lampDraft) : host::SimpleObjectResult::Done;

	Check(lampRead && lampDraft.type == 16 && lampAlone != host::SimpleObjectResult::Done && LightsOwnWords(lampAlone, "module"),
		name + ": the write of that lamp alone is refused at its light, with the light's own reason (\"" + host::SimpleObjectWords(lampAlone) + "\")");

	// 5g. THE GAME'S LOADER REFUSES THE LIGHTS' REBUILD, the refusal a real level meets past about 42,900 objects: the level would pass the 2^18 chunks the editor takes
	// (level_file.cpp MostChunks). 5b's level with as many renamed copies of a placed object that has its strategy and asks for no light as the loader still takes (found
	// by halving), so only the lights' new chunks pass the limit. The save stops after every write; its words must say no light was changed, never that nothing was.
	OpenLevelFile u, v;
	std::string padName;
	size_t lampStrategies = 0, lampLights = 0;

	if (u.Open(path) == LevelOpenResult::Opened && u.ReplaceLevel(lamps) == LevelOpenResult::Opened && v.Open(path) == LevelOpenResult::Opened)
	{
		Expect(u, &lampStrategies, &lampLights);

		for (size_t i = kLamps; i < noStrategy.size() && padName.empty(); i++)
		{
			Object_Chunk *const object = WithId(u, noStrategy[i]);
			std::string const own = object && object->object_data.o_name ? object->object_data.o_name : "";
			host::SimpleObjectDraft draft;
			bool has = false;

			KindOf(u, noStrategy[i], &has);

			if (has && own.size() >= 7 && object->lookup_single_child("PLOBJLIT") == nullptr &&
				host::SimpleObject_Read(&u, u.Level(), noStrategy[i].data(), &draft) == host::SimpleObjectResult::Done && draft.type != 16)
			{
				padName = own;
			}
		}
	}

	bool onlyChunks = true;
	size_t const takes = !padName.empty() && lampStrategies == 0 ? MostCopiesTaken(u, padName, v, &onlyChunks) : 0;
	bool const padOpen = takes > 0;
	size_t const padPlaced = PlacedIds(v).size();
	unsigned const padKept = (unsigned)v.Identity().swap;
	size_t padSaved = 0, padChanged = 0;
	double const padStart = Now();
	host::SimpleObjectResult const padResult = padOpen ? host::SimpleObject_SaveAll(&v, &padSaved, &padChanged) : host::SimpleObjectResult::Done;
	double const padSeconds = Now() - padStart;

	printf("%s with %u copies of %s (the most the loader takes): %u placed, %u light changes, result %d, saved %u, %u rebuilds, %.2f s\n", name.c_str(), (unsigned)takes,
		padName.c_str(), (unsigned)padPlaced, (unsigned)lampLights, (int)padResult, (unsigned)padSaved, (unsigned)v.Identity().swap - padKept, padSeconds);
	Check(padOpen && onlyChunks, name + ": 5b's level with " + std::to_string(takes) + " copies of " + padName + " is the most the loader takes; one more has too many chunks");
	Check(padResult != host::SimpleObjectResult::Done && (unsigned)v.Identity().swap == padKept && lampLights >= kLamps,
		name + " at the loader's limit: the save stops at the lights' step, and the level isn't made again (no light put in)");
	Check(padPlaced > lampLights && padSaved == padPlaced - lampLights, name + " at the loader's limit: the " + std::to_string(lampLights) + " objects listed for a light aren't counted as saved (" +
		std::to_string(padSaved) + " of the " + std::to_string(padPlaced) + " written)");
	Check(LightsOwnWords(padResult, "the game would not take"), name + " at the loader's limit: the refusal says no light was changed, never that nothing was (\"" +
		host::SimpleObjectWords(padResult) + "\")");

	// 5h. THE GAME'S LOADER REFUSES THE NEW STRATEGIES' REBUILD PARTWAY (added 2026-12-07; a review of the first batch save: one refused object left every object
	// unsaved, where the save of one object at a time kept those before it). The model with 9/10 of the most copies of 5a's object (no strategy) the loader takes: the
	// level opens, but its new strategies pass the 2^18 chunks partway through the list. The save must keep the objects before the first one refused, in the level's
	// order, and stop at exactly the object the save of one object at a time stops at: the one whose strategy alone the loader refuses.
	OpenLevelFile w, x;
	bool chunksOnly = true;
	size_t const most = w.Open(path) == LevelOpenResult::Opened && x.Open(path) == LevelOpenResult::Opened ? MostCopiesTaken(w, copied, x, &chunksOnly) : 0;
	size_t const nineTenths = most / 10 * 9;
	std::vector<char> partway;
	bool const partwayOpen = most > 0 && WithCopiesOf(w, copied.c_str(), nineTenths, true, &partway) && x.ReplaceLevel(partway) == LevelOpenResult::Opened;
	std::vector<Id> const partwayIds = partwayOpen ? PlacedIds(x) : std::vector<Id>();
	unsigned const partwayKept = (unsigned)x.Identity().swap;
	size_t partwaySaved = 0, partwayChanged = 0;
	double const partwayStart = Now();
	host::SimpleObjectResult const partwayResult = partwayOpen ? host::SimpleObject_SaveAll(&x, &partwaySaved, &partwayChanged) : host::SimpleObjectResult::Done;
	double const partwaySeconds = Now() - partwayStart;
	unsigned const partwayParts = (unsigned)x.Identity().swap - partwayKept;
	std::vector<bool> const withStrategy = StrategiesOfPlaced(x);
	size_t firstWithout = 0;

	while (firstWithout < withStrategy.size() && withStrategy[firstWithout])
	{
		firstWithout++;
	}

	bool const inOrder = withStrategy.size() == partwayIds.size() && std::find(withStrategy.begin() + (std::ptrdiff_t)firstWithout, withStrategy.end(), true) == withStrategy.end();
	// the next object, as the save of one object at a time would try it next (this changes the level when it is taken: nothing is checked on it after)
	bool const nextRefused = partwaySaved < partwayIds.size() && host::AssignStrategy(&x, partwayIds[partwaySaved].data(), 62) == host::ObjectEditResult::LoaderRefused;
	std::string const partwayWords = host::SimpleObjectWords(partwayResult);

	printf("%s with %u copies of %s (9/10 of the %u the loader takes): %u placed, result %d, saved %u, %u parts made, %.2f s\n", name.c_str(), (unsigned)nineTenths, copied.c_str(),
		(unsigned)most, (unsigned)partwayIds.size(), (int)partwayResult, (unsigned)partwaySaved, partwayParts, partwaySeconds);
	Check(partwayOpen && chunksOnly, name + ": the model with " + std::to_string(nineTenths) + " copies of " + copied + " (9/10 of the " + std::to_string(most) + " the loader takes) is read");
	Check(partwaySaved > 0 && partwaySaved < partwayIds.size(), name + " with the new strategies refused partway: the objects before the first one refused are saved (" +
		std::to_string(partwaySaved) + " of " + std::to_string(partwayIds.size()) + ")");
	Check(inOrder && firstWithout == partwaySaved, name + " with the new strategies refused partway: the ones saved are the first in the level's order, each with its simple object, "
		"and none after them has one (" + std::to_string(firstWithout) + " with one)");
	Check(nextRefused, name + " with the new strategies refused partway: the save stops at the object the save of one object at a time stops at (its strategy alone is refused)");
	Check(partwayWords.find("would not take") != std::string::npos && partwayWords.find("nothing was changed") == std::string::npos,
		name + " with the new strategies refused partway: the words say the game refused that object's strategy, never that nothing was changed (\"" + partwayWords + "\")");

	// 5i. THE LIGHTS OF THE OBJECTS SAVED BEFORE THAT STOP (added 2026-12-07, a review of h). The save of one object at a time put an object's light in or took it out at
	// that object's own write. h's level with the model's first placed object with no strategy (before every copy) given its simple object, a Type, and a light or none:
	// - Type 1 with a light, which its Type takes out: the save stops where h's does, counts it as saved, and its light is out, as its own write takes it out. RED (the
	//   code before): the stop returned before the lights' step, so it kept its light.
	// - Type 16 ("Placed light") with no light, which its Type puts in (the review's case): the strategies made before the stop fill the level to the loader's limit, so
	//   the light no longer fits. The save of one object at a time lit it first and stopped one object sooner; this save says the lights were refused (no light was
	//   changed) and doesn't count it as saved (12,849 counted, measured 2026-12-07, against h's 12,850).
	struct LampSave
	{
		bool ready = false, before = false, alone = false, after = false;   // the level made; the light as set; its write alone changes it; the light after the save
		host::SimpleObjectResult result = host::SimpleObjectResult::BadCall;
		size_t saved = 0, at = 0, placed = 0;
	};
	Id const lampId = noStrategy.empty() ? Id() : noStrategy[0];
	auto const lampFirst = [&](int32_t type, bool lit) -> LampSave
	{
		LampSave got;
		OpenLevelFile f, alone;
		std::vector<unsigned char> const light = DefaultLight();
		std::vector<char> level;

		got.ready = partwayOpen && !noStrategy.empty() && f.Open(path) == LevelOpenResult::Opened && f.ReplaceLevel(partway) == LevelOpenResult::Opened &&
			host::AssignStrategy(&f, lampId.data(), 62) == host::ObjectEditResult::Done && SetType(f, lampId, type) &&
			(!lit || host::PutPlacedLight(&f, lampId.data(), light.data(), light.size()) == host::ObjectEditResult::Done) && f.BuildLevel(level) &&
			f.ReplaceLevel(level) == LevelOpenResult::Opened && alone.Open(path) == LevelOpenResult::Opened && alone.ReplaceLevel(level) == LevelOpenResult::Opened;

		Object_Chunk *const before = got.ready ? WithId(f, lampId) : nullptr;

		got.before = before && (before->lookup_single_child("PLOBJLIT") != nullptr) == lit;

		// the control: its write alone, the first write of the save of one object at a time, puts its light in or takes it out
		host::SimpleObjectDraft draft;
		bool const read = got.ready && host::SimpleObject_Read(&alone, alone.Level(), lampId.data(), &draft) == host::SimpleObjectResult::Done && draft.type == type;
		Object_Chunk *const written = read && host::SimpleObject_Write(&alone, alone.Level(), lampId.data(), draft) == host::SimpleObjectResult::Done ? WithId(alone, lampId) : nullptr;

		got.alone = written && (written->lookup_single_child("PLOBJLIT") != nullptr) != lit;

		// the save
		size_t changed = 0;

		got.result = got.ready ? host::SimpleObject_SaveAll(&f, &got.saved, &changed) : host::SimpleObjectResult::BadCall;

		std::vector<Id> const ids = got.ready ? PlacedIds(f) : std::vector<Id>();
		Object_Chunk *const after = got.ready ? WithId(f, lampId) : nullptr;

		got.placed = ids.size();
		got.at = (size_t)(std::find(ids.begin(), ids.end(), lampId) - ids.begin());
		got.after = after && after->lookup_single_child("PLOBJLIT") != nullptr;
		return got;
	};

	LampSave const lampOut = lampFirst(1, true);

	printf("%s with h's level and a lit object of Type 1 first: at place %u of %u, result %d, saved %u, lit after %d\n", name.c_str(), (unsigned)lampOut.at, (unsigned)lampOut.placed,
		(int)lampOut.result, (unsigned)lampOut.saved, (int)lampOut.after);
	Check(lampOut.ready && lampOut.before && lampOut.alone, name + " with h's level and a lit object of Type 1 first: it has a light, and its write alone (the save of one object at a "
		"time) takes it out");
	Check(lampOut.result == host::SimpleObjectResult::LoaderRefused && lampOut.at < lampOut.placed && lampOut.saved > lampOut.at, name + " with h's level and a lit object of Type 1 first: "
		"the save is refused partway at a strategy, and that object (place " + std::to_string(lampOut.at) + ") is among the " + std::to_string(lampOut.saved) + " counted as saved");
	Check(lampOut.ready && !lampOut.after, name + " with h's level and a lit object of Type 1 first: saved before the stop, its light is taken out");

	LampSave const lampIn = lampFirst(16, false);

	printf("%s with h's level and an unlit lamp first: at place %u of %u, result %d, saved %u, lit after %d\n", name.c_str(), (unsigned)lampIn.at, (unsigned)lampIn.placed,
		(int)lampIn.result, (unsigned)lampIn.saved, (int)lampIn.after);
	Check(lampIn.ready && lampIn.before && lampIn.alone, name + " with h's level and an unlit lamp first: it has no light, and its write alone (the save of one object at a time) puts it in");
	Check(lampIn.result == host::SimpleObjectResult::LightLoaderRefused && !lampIn.after && lampIn.saved > 0, name + " with h's level and an unlit lamp first: the strategies made before "
		"the stop leave no room for its light, so the save says the lights were refused, puts none in, and keeps the objects written (" + std::to_string(lampIn.saved) + " counted)");
}

// 6. The guess the save makes from an object's shape's file name (simple_object_edit.cpp Guess), on a level whose save makes some (Area52: simple objects of Type 0 and no
// Extra, whose shapes come from outside files): the bytes of the save of one object at a time, and at least one guess seen. A guess gives the Type and Extra its shape's
// name says, if any, and always every platform bit; so one is seen when the Type or Extra changes, or a header that already says which platforms it is for (0x4000) gets
// more platform bits (0x38000: with no 0x4000 the save gives them all anyway).
static void TestGuess(char const *path)
{
	std::string const name = BaseName(path);
	OpenLevelFile f, g;

	if (f.Open(path) != LevelOpenResult::Opened || !f.Level() || g.Open(path) != LevelOpenResult::Opened || !g.Level())
	{
		Check(false, name + ": the level opens for the type guess");
		return;
	}

	// the simple objects with no Type and no Extra yet (the ones the save guesses for), and their header's flags
	std::vector<std::pair<Id, uint32_t>> untyped;

	for (Id const &id : PlacedIds(f))
	{
		host::ObjectStrategy strategy;
		std::vector<unsigned char> bytes, head;
		Object_Chunk *const object = WithId(f, id);

		if (host::FindObjectStrategy(f.Level(), id.data(), &strategy) == host::StrategyFound::Found && f.PayloadOf(strategy.chunk, &bytes) && bytes.size() >= 40 &&
			(Read32(bytes, 8) == 62 || Read32(bytes, 8) == 1003) && Read32(bytes, 20) == 0 && Read32(bytes, 24) == 0 && object && f.PayloadOf(object->get_header(), &head))
		{
			untyped.push_back(std::make_pair(id, Read32(head, 0)));
		}
	}

	size_t saved = 0, changed = 0, loopSaved = 0;
	bool const done = host::SimpleObject_SaveAll(&f, &saved, &changed) == host::SimpleObjectResult::Done;
	bool const loopDone = SaveOneAtATime(g, &loopSaved);
	size_t guessed = 0;

	for (auto const &one : untyped)
	{
		host::ObjectStrategy strategy;
		std::vector<unsigned char> bytes, head;
		Object_Chunk *const object = WithId(f, one.first);
		bool const typed = host::FindObjectStrategy(f.Level(), one.first.data(), &strategy) == host::StrategyFound::Found && f.PayloadOf(strategy.chunk, &bytes) &&
			bytes.size() >= 40 && (Read32(bytes, 20) != 0 || Read32(bytes, 24) != 0);
		bool const platforms = (one.second & 0x4000) != 0 && object && f.PayloadOf(object->get_header(), &head) && ((Read32(head, 0) ^ one.second) & 0x38000) != 0;

		guessed += typed || platforms ? 1 : 0;
	}

	printf("%s: %u simple objects of no Type, %u guessed from the shape's name: saved %u, changed %u\n", name.c_str(), (unsigned)untyped.size(), (unsigned)guessed, (unsigned)saved,
		(unsigned)changed);
	Check(done && guessed > 0, name + ": the save guesses from the shape's name (" + std::to_string(guessed) + " of " + std::to_string(untyped.size()) + ")");
	Check(loopDone && SameBytes(f, g) && loopSaved == saved, name + ": the guess: the same bytes as the save of one object at a time");

	// 6, two shapes of one number. A shape an untyped object uses (x, the first of its number in the level's list) and a later one (y) whose name guesses otherwise,
	// with a number no other shape has, are given one number: y takes x's. The save must still take x's name, the first of the number, as the save of one object at
	// a time does (ShapeFileName always took the first).
	OpenLevelFile h, i;
	bool const opened = h.Open(path) == LevelOpenResult::Opened && h.Level() && i.Open(path) == LevelOpenResult::Opened && i.Level();
	std::vector<host::ShapeChoice> shapes;
	std::set<int32_t> used;   // the shape numbers of the untyped simple objects

	if (opened)
	{
		host::ShapeChooser_List(h.Level(), &h, &shapes);

		for (auto const &one : untyped)
		{
			int32_t number = 0;

			if (host::ShapeChooser_ShapeOfObject(h.Level(), &h, one.first.data(), &number))
			{
				used.insert(number);
			}
		}
	}

	size_t x = shapes.size(), y = shapes.size();

	for (size_t a = 0; a < shapes.size() && y == shapes.size(); a++)
	{
		bool first = used.count(shapes[a].number) != 0;

		for (size_t b = 0; b < a; b++)
		{
			first = first && shapes[b].number != shapes[a].number;
		}

		for (size_t b = a + 1; first && b < shapes.size() && y == shapes.size(); b++)
		{
			if (GuessOfName(shapes[b].name) != GuessOfName(shapes[a].name) && ShapeHeadersNumbered(h, shapes[b].number).size() == 1)
			{
				x = a;
				y = b;
			}
		}
	}

	if (!opened || y == shapes.size())
	{
		Check(false, name + ": a shape an untyped object uses, and a later one whose name guesses otherwise, for two shapes of one number");
		return;
	}

	std::string const pair = shapes[x].name + " and " + shapes[y].name + ", number " + std::to_string(shapes[x].number);
	bool const renumbered = RenumberShape(h, shapes[y].number, shapes[x].number) && RenumberShape(i, shapes[y].number, shapes[x].number);
	size_t twinSaved = 0, twinChanged = 0, twinLoopSaved = 0;
	bool const twinDone = host::SimpleObject_SaveAll(&h, &twinSaved, &twinChanged) == host::SimpleObjectResult::Done;
	bool const twinLoopDone = SaveOneAtATime(i, &twinLoopSaved);

	Check(renumbered && twinDone && twinLoopDone && twinLoopSaved == twinSaved && SameBytes(h, i),
		name + ": two shapes of one number (" + pair + "): the first's name, the bytes of the save of one object at a time");
}

// A whole file as text, or "" if it can't be read (every check on it then fails)
static std::string FileText(char const *path)
{
	std::ifstream file(path, std::ios::binary);
	std::ostringstream text;

	text << file.rdbuf();
	return text.str();
}

// 8. A REFUSED SAVE OF THE PLACED OBJECTS IS SAID ON THE SCREEN (see the top of this file). The refusal needs a level the editor can't be given from its menus (one
// past about 42,900 objects, or 5f's made one), so the words are followed through the code, from the save to the status line.
static void TestSaidOnTheScreen()
{
	std::string const editor = FileText("openinteng/engine/core/editor_main.cpp");
	std::string const call = "SaveEveryPlacedShape();";
	std::string const keepSave = "std::string const placedRefused = ";   // SaveACopy's: the one save a copy (File > Save a copy, the bar's Save, the harness's)
	std::string const keepExit = "std::string const shapesRefused = ";   // ExitTheMode's: put together with a refused flight's words after it
	size_t calls = 0, kept = 0;

	for (size_t at = editor.find(call); at != std::string::npos; at = editor.find(call, at + 1))
	{
		calls++;
		kept += (at >= keepSave.size() && editor.compare(at - keepSave.size(), keepSave.size(), keepSave) == 0) ||
			(at >= keepExit.size() && editor.compare(at - keepExit.size(), keepExit.size(), keepExit) == 0) ? 1 : 0;
	}

	Check(editor.find("\tLogString(refused.c_str());\n\treturn refused;\n}") != std::string::npos,
		"the placed objects' save gives its refusal's words back as well as logging them (editor_main.cpp SaveEveryPlacedShape)");
	Check(calls == 2 && kept == 2, "the two places that save the placed objects, Object Placement's Exit and the one save a copy, both keep those words (" + std::to_string(kept) +
		" of " + std::to_string(calls) + " calls)");
	Check(editor.find("LeaveTheMode(AfterThePlacedSave(placedRefused, savedWords).c_str(), ") != std::string::npos &&
		editor.find("LeaveTheModeOrGoBack(back, placedRefused.c_str());") != std::string::npos,
		"the Exit says them on the status line, with the save's words or alone when there was nothing to save (editor_main.cpp ExitTheMode)");

	// THE ONE SAVE A COPY (SaveACopy): every placed shape's save before the copy, and its refusal on the status line after it, inside the function
	size_t const saveACopy = editor.find("static void SaveACopy()\n{\n");
	size_t const saveACopyEnd = saveACopy == std::string::npos ? std::string::npos : editor.find("\n}\n", saveACopy);
	size_t const saveCall = saveACopy == std::string::npos ? std::string::npos : editor.find(keepSave + call, saveACopy);
	size_t const saveCopy = saveCall == std::string::npos ? std::string::npos : editor.find("SaveTheCopy();", saveCall);
	size_t const saveSaid = saveCopy == std::string::npos ? std::string::npos : editor.find("statusWords = AfterThePlacedSave(placedRefused, savedWords).c_str();", saveCopy);

	Check(saveACopyEnd != std::string::npos && saveSaid != std::string::npos && saveSaid < saveACopyEnd,
		"the one save a copy runs the placed objects' save before its copy, and says a refusal on the status line after it (editor_main.cpp SaveACopy)");
	Check(editor.find("if (host.saveCopy)\n\t{\n\t\tSaveACopy();\n\t}") != std::string::npos, "the bar's Save is that save (editor_main.cpp, host.saveCopy)");

	// the test harness's save (kHarnessSave, added 2026-12-07): the scenarios' save is the mapper's, that same save, inside the harness's own case (before the next one)
	size_t const harness = editor.find("\t\tcase kHarnessSave:\n");
	size_t const harnessEnd = harness == std::string::npos ? std::string::npos : editor.find("\t\tcase ", harness + 1);
	size_t const harnessSave = harness == std::string::npos ? std::string::npos : editor.find("SaveACopy();", harness);

	Check(harnessEnd != std::string::npos && harnessSave != std::string::npos && harnessSave < harnessEnd,
		"the test harness's save is that same save, so it runs the placed objects' save first and says a refusal (editor_main.cpp, case kHarnessSave)");
	Check(editor.find("return refused.empty() || saved.empty() ? refused + saved : refused + \"; \" + saved;") != std::string::npos,
		"the refusal comes first, so a line cut at the window's edge still shows it (editor_main.cpp AfterThePlacedSave)");
}

// 9. "SAVE CHANGES?" ANSWERED NO GOES WITH ITS LEVEL (see the top of this file): wherever the saved count is taken at an open or a save, the No's
// count is let go on the next line
static void TestDeclinedGoesWithItsLevel()
{
	std::string const editor = FileText("openinteng/engine/core/editor_main.cpp");
	std::string const commands = FileText("openinteng/engine/core/editor_commands.cpp");   // SaveTheCopy and the No's count, moved there whole from editor_main.cpp
	std::string const atOpen = "\tcopySavedChanges = openLevel->Changes();";
	std::string const atSave = "\tstatusWords = savedWords.c_str();\n\tcopySavedChanges = open->Changes();";
	std::string const letGo = "\n\tdeclinedChanges = ~0u;";
	size_t const open = editor.find(atOpen), saved = commands.find(atSave);
	size_t const openLineEnd = open == std::string::npos ? std::string::npos : editor.find('\n', open);
	size_t const savedLineEnd = saved == std::string::npos ? std::string::npos : commands.find('\n', saved + atSave.size() - 1);

	Check(openLineEnd != std::string::npos && editor.compare(openLineEnd, letGo.size(), letGo) == 0,
		"a level opened lets go of a \"Save changes?\" No said for the level before it (editor_main.cpp OpenTheLevel)");
	Check(savedLineEnd != std::string::npos && commands.compare(savedLineEnd, letGo.size(), letGo) == 0,
		"a save lets go of it too: every change is saved then (editor_commands.cpp SaveTheCopy)");
	Check(commands.find("unsigned declinedChanges = ~0u;") != std::string::npos && commands.find("unsigned declinedChanges = ~0u;") < saved,
		"the No's count is declared before the save that lets go of it");
}

// 10. The Predator Pick-up says why it has no shape number (added 2026-12-11 for the AvP port, the release's review): it passes its words to
//     ObjectMake_NextShapeNumber, which says the level is full when it is, never that it can't be read. RED: the call before, with no words
static void TestPickupSaysWhyNoNumber()
{
	std::string const editor = FileText("openinteng/engine/core/editor_commands.cpp");   // the Predator Pick-up, moved there whole from editor_main.cpp

	Check(editor.find("host::ObjectMake_NextShapeNumber(open, &number, &why)") != std::string::npos &&
		editor.find("host::ObjectMake_NextShapeNumber(open, &number)") == std::string::npos,
		"the Predator Pick-up passes its words to ObjectMake_NextShapeNumber, so a full level is said as full (editor_commands.cpp)");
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

	unsigned const before = (unsigned)f.Identity().swap;
	std::vector<bool> assigned;

	Check(host::AssignStrategyMany(&f, picked, 62, &assigned) == host::ObjectEditResult::Done && (unsigned)f.Identity().swap - before == 1, "AssignStrategyMany gives " +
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

	unsigned const kept = (unsigned)f.Identity().swap;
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

	Check((unsigned)f.Identity().swap == kept && f.BuildLevel(now) && now == was, "the refusals changed nothing");
}

// 7. TWO NAMES OF ONE ID (see the top of this file). md5("hnpcmarine" + either) starts 7c bc 5e 95 b0 3a 25, and the ID keeps those 7 bytes
static char const *const kTwinNames[2] = { "ibaJ6F4zG4", "LWFth2JH63" };

static void TestTwinNames(char const *path)
{
	std::string const name = BaseName(path);
	std::string const first = kTwinNames[0], second = kTwinNames[1];
	std::string const both = first + " and " + second;
	OpenLevelFile f;

	if (f.Open(path) != LevelOpenResult::Opened || !f.Level())
	{
		Check(false, name + ": the model opens for two names of one ID");
		return;
	}

	// 7a. a copy of the model's first placed object with no strategy and a name as long as the pair's, for each of the pair
	std::string copied;

	for (Id const &id : PlacedIds(f))
	{
		bool has = false;
		Object_Chunk *const object = WithId(f, id);

		KindOf(f, id, &has);

		if (!has && object && NameOf(object).size() == first.size())
		{
			copied = NameOf(object);
			break;
		}
	}

	std::vector<char> image;

	if (copied.empty() || !WithCopiesNamed(f, copied.c_str(), { first, second }, &image) || f.ReplaceLevel(image) != LevelOpenResult::Opened)
	{
		Check(false, name + ": copies of " + copied + " named " + both + " are made and read (" + std::to_string(image.size()) + " bytes)");
		return;
	}

	Id idFirst = {}, idSecond = {};
	size_t placeFirst = 0, placeSecond = 0;
	bool const found = IdOfName(f, first, &idFirst, &placeFirst) && IdOfName(f, second, &idSecond, &placeSecond);
	std::string shown;

	for (uint8_t const byte : idFirst)
	{
		static char const hex[] = "0123456789abcdef";

		shown += hex[byte >> 4];
		shown += hex[byte & 15];
	}

	printf("%s with copies of %s named %s: IDs %s (places %u and %u)\n", name.c_str(), copied.c_str(), both.c_str(), idFirst == idSecond ? shown.c_str() : "not the same",
		(unsigned)placeFirst, (unsigned)placeSecond);
	Check(found && idFirst == idSecond && idFirst != Id{} && placeFirst < placeSecond, name + ": the loader gives " + both + " one ID, " + first +
		" first in the level's list (the pair is one only under the RIFFNAME hnpcmarine)");

	if (!found || idFirst != idSecond)
	{
		return;
	}

	Check(!ObjectHolds(f, first.c_str(), "AVPSTRAT") && !ObjectHolds(f, second.c_str(), "AVPSTRAT") && !ObjectHolds(f, first.c_str(), "PLOBJLIT") &&
		!ObjectHolds(f, second.c_str(), "PLOBJLIT"), name + ": " + both + " start with no strategy and no light");

	Id const id = idFirst;
	OpenLevelFile g, h, k;

	if (g.Open(path) != LevelOpenResult::Opened || g.ReplaceLevel(image) != LevelOpenResult::Opened || h.Open(path) != LevelOpenResult::Opened ||
		h.ReplaceLevel(image) != LevelOpenResult::Opened || k.Open(path) != LevelOpenResult::Opened || k.ReplaceLevel(image) != LevelOpenResult::Opened)
	{
		Check(false, name + ": the level with " + both + " is read three more times");
		return;
	}

	// 7b. the simple object for that ID: AssignStrategyMany against AssignStrategy alone
	bool const many = host::AssignStrategyMany(&f, std::vector<Id>(1, id), 62, nullptr) == host::ObjectEditResult::Done;
	bool const alone = host::AssignStrategy(&g, id.data(), 62) == host::ObjectEditResult::Done;

	Check(many && alone && SameBytes(f, g), name + ": AssignStrategyMany of the ID that " + both + " share gives the bytes of AssignStrategy alone");
	Check(ObjectHolds(f, first.c_str(), "AVPSTRAT") && !ObjectHolds(f, second.c_str(), "AVPSTRAT"), name + ": AssignStrategyMany gives the simple object to " + first +
		", the first object of the ID, and not to " + second);

	// 7c. a placed light for that ID: PutPlacedLightMany against PutPlacedLight alone
	std::vector<unsigned char> const light = DefaultLight();
	std::vector<host::PlacedLightChange> const put(1, host::PlacedLightChange{ id, true });
	bool const lightMany = host::PutPlacedLightMany(&h, put, light.data(), light.size()) == host::ObjectEditResult::Done;
	bool const lightAlone = host::PutPlacedLight(&k, id.data(), light.data(), light.size()) == host::ObjectEditResult::Done;

	Check(lightMany && lightAlone && SameBytes(h, k), name + ": PutPlacedLightMany of the ID that " + both + " share gives the bytes of PutPlacedLight alone");
	Check(ObjectHolds(h, first.c_str(), "PLOBJLIT") && !ObjectHolds(h, second.c_str(), "PLOBJLIT"), name + ": PutPlacedLightMany puts the light in " + first +
		", the first object of the ID, and not in " + second);
}

int main(int argc, char **argv)
{
	if (argc < 4)
	{
		printf("host_placement_exit_test: no files given (<Genshd1> <Area52> <the HUD models ...>), nothing to test: passed\n");
		return 0;
	}

	TestAssignMany(argv[1]);
	TestGuess(argv[2]);
	TestSaidOnTheScreen();
	TestDeclinedGoesWithItsLevel();
	TestPickupSaysWhyNoNumber();

	bool usedForCopy = false;
	bool manyTested = false;

	for (int a = 3; a < argc; a++)
	{
		TestModel(argv[a], &usedForCopy);

		if (_stricmp(BaseName(argv[a]).c_str(), kManyModel) == 0)
		{
			TestMany(argv[a]);
			TestTwinNames(argv[a]);
			manyTested = true;
		}
	}

	Check(usedForCopy, "a model was given two objects of one name");
	Check(notPlacedTested, "an object neither placed nor a module was offered");
	Check(manyTested, std::string("the model ") + kManyModel + " was given, for the many-objects test");

	printf("%d checks, %d failed\n", checks, checksFailed);

	if (checksFailed)
	{
		printf("FAILED host_placement_exit_test\n");
		return 1;
	}

	printf("passed host_placement_exit_test\n");
	return 0;
}
