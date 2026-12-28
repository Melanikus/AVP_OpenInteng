// verify_parents.cpp: A SAVED LEVEL'S SET PARENT LINKS, READ BACK AS THE GAME READS THEM (added 2026-12-08: Set Parent's editor side,
// "right click it, 'Set Parent (AvPx)'"). The level is opened by the game's own loader (OpenLevelFile), its AVPXDATA found among its top chunks (each
// size checked against what is left before it is used: the file is hostile input), and its records walked by the game's own walk (AvPxRules::Walk, as
// projload.cpp's AvPxData_ReadLevel). Each AVPXPRNT item is then judged as projload.cpp's TakeParent judges it:
//   - BORN PACKED: a link counts only as an item of a packed AVPXPRNT record (a record of its own is left out, as the game leaves it out);
//   - the item alone, by the game's own AvPxRules::ParentRecordWhy (its version and size, the cap, both indices, both names, the place, the turn);
//   - its child: the object with its index, a placed object and not a module, its name the one stored; or a placed sound, named by its name alone,
//     found as the game's SoundWithName finds it (SPECLOBJ's SOUNDOB2, the first with that name), and checked further for the editor's own rules: no other
//     sound has the name, it names a sound file, and its turn is none (0 0 0 1);
//   - its parent: the object with its index, a placed track object as the game makes one (placed, not a module, with a track, OBJTRAK2, and a track
//     object's strategy, kind 72 or 80), its name the one stored;
//   - its parent: NONE (#430's parent none: parent index -1, its name all zeros, the place and turn the child's own in the world): no parent to find,
//     and the child's place in the file inside the cage, the level's one AVPXCAGE module (avpx_cage.h);
//   - CHAINS, once every link is read (asked for on 2026-12-17: "Allow chains"): AvPxRules::ParentChainsWhy (no loop, at most kParentMostDepth links in a chain).
// Each link is printed: its indices, names, place (the level's units, in its parent's frame) and turn (x y z w), and the game's words on it.
//   verify_parents <level.rif> <links> [<child name>@<parent name>] ...     (a name's spaces written as _; <child>@none: a link with no parent, so a
//                                                                              track object named none can't be asked for)
// <links>: how many links the game keeps; each <child>@<parent> must be one of them. Exit 0 only when every check passes. Written 2026-12-08 for
// AVP_OpenInteng. <child>#<index>@<parent>: the link's child must also be the object with that index (its OBJHEAD1 number), for a level whose
// objects share a name: which one of them follows (added 2026-12-12 for objects that share an id). A child whose own name ends in # and digits is
// always asked for with its index, as the last # and its digits are read as the index. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's
// own code".
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "avpx_data_rules.h"
#include "chunk_object.hpp"
#include "chunk_object_name.hpp"
#include "chunk_shape.hpp"         // Shape_Chunk: the cage's shape, for its box
#include "chunk_sound.hpp"         // Sound_Object_Chunk: a placed sound (SOUNDOB2)
#include "environment_chunk.hpp"   // Environment_Data_Chunk (REBENVDT), Special_Objects_Chunk (SPECLOBJ)
#include "level_file.h"
#include "mishchnk.hpp"
#include "strategy_chunk.hpp"
#include "checker_arguments.h"

static int checks = 0, checksFailed = 0;

// The most links a level keeps: the game's kAvPxParentMost (avpx_parent.h, which needs the game's 3dc.h, so it is not included here)
static int const kMostLinks = 1024;

// what the game's chunk code calls (as verify_sun.cpp gives it)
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

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

// A whole number, 0 to 4096, and nothing after it; -1 when the words are anything else
static int CountFrom(char const *text)
{
	int value = 0, digits = 0;

	for (char const *at = text; *at; at++)
	{
		if (*at < '0' || *at > '9' || ++digits > 4)
		{
			return -1;
		}

		value = value * 10 + (*at - '0');
	}

	return digits > 0 && value <= 4096 ? value : -1;
}

// The level image's AVPXDATA payload: the first top chunk of that name, each chunk's size checked against the bytes left before it is used. False when
// there is none, or a size can't be real
static bool AvpxDataIn(std::vector<char> const &image, size_t *at, size_t *bytes)
{
	size_t const kHeading = 12;
	uint32_t whole = 0;

	if (image.size() < kHeading)
	{
		return false;
	}

	memcpy(&whole, image.data() + 8, 4);

	if (whole != image.size())
	{
		return false;
	}

	for (size_t here = kHeading; here + kHeading <= image.size();)
	{
		uint32_t size = 0;

		memcpy(&size, image.data() + here + 8, 4);

		if (size < kHeading || size > image.size() - here)
		{
			return false;
		}

		if (memcmp(image.data() + here, "AVPXDATA", 8) == 0)
		{
			*at = here + kHeading;
			*bytes = size - kHeading;
			return true;
		}

		here += size;
	}

	return false;
}

// The object with this index, in the level's own list (as projload.cpp's TakeRide and TakeParent find it); null for none
static Object_Chunk *ObjectWithIndex(OpenLevelFile &level, int index)
{
	List<Object_Chunk *> objects;

	level.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		if (each() && each()->object_data.index_num == index)
		{
			return each();
		}
	}

	return nullptr;
}

static bool PlacedNotAModule(Object_Chunk *object)
{
	Object_Header_Chunk *const header = object ? object->get_header() : nullptr;
	int const flags = header ? header->flags : 0;

	return (flags & OBJECT_FLAG_PLACED_OBJECT) && !(flags & OBJECT_FLAG_MODULE_OBJECT);
}

// A track object as the game makes one (projload.cpp, as TakeRide): placed, not a module, with a track and a track object's strategy (OBJPRJDT > AVPSTRAT,
// kinds 72 and 80)
static bool IsATrackObject(Object_Chunk *object)
{
	Chunk *const project = object ? object->lookup_single_child("OBJPRJDT") : nullptr;
	Chunk *const strategy = project ? ((Object_Project_Data_Chunk *)project)->lookup_single_child("AVPSTRAT") : nullptr;
	AvpStrat const *const kind = strategy ? ((AVP_Strategy_Chunk *)strategy)->Strategy : nullptr;

	return PlacedNotAModule(object) && object->lookup_single_child("OBJTRAK2") && kind &&
	       (kind->StrategyType == StratTrack || kind->StrategyType == StratTrackDestruct);
}

// The level's placed sound with that name, as projload.cpp's SoundWithName finds it: REBENVDT > SPECLOBJ's SOUNDOB2 chunks, the first with that name, one
// kept as plain bytes (the loader couldn't read it as a sound) never taken; each chunk asked for its kind, never cast blind. *sharing: how many of the
// level's readable sounds have the name. Null for none
static Sound_Object_Chunk *SoundWithName(OpenLevelFile &level, std::string const &name, int *sharing)
{
	Environment_Data_Chunk *const environment = level.Level()->lookup_single_child_of_kind<Environment_Data_Chunk>("REBENVDT");
	Special_Objects_Chunk *const special = environment ? environment->lookup_single_child_of_kind<Special_Objects_Chunk>("SPECLOBJ") : nullptr;
	Sound_Object_Chunk *first = nullptr;

	*sharing = 0;

	if (!special)
	{
		return nullptr;
	}

	List<Chunk *> sounds;

	special->lookup_child("SOUNDOB2", sounds);

	for (LIF<Chunk *> each(&sounds); !each.done(); each.next())
	{
		Sound_Object_Chunk *const sound = each() && !each()->r_u_miscellaneous() ? dynamic_cast<Sound_Object_Chunk *>(each()) : nullptr;

		if (sound && sound->snd_name && name == sound->snd_name)
		{
			first = first ? first : sound;
			(*sharing)++;
		}
	}

	return first;
}

static std::string NameOf(Object_Chunk *object)
{
	return object ? std::string(object->object_data.o_name, strnlen(object->object_data.o_name, OBJECT_NAME_BYTES)) : std::string();
}

// A link's parent index for "no parent" (#430, the record agreed on 2026-12-08: its parent's name then all zeros). The game's own rule takes it
// once #430's game side lands (AvPxRules::ParentRecordWhy); until then the game, and so this, leaves such a link out. To be the game's own constant when it has one
static int const kParentNone = AvPxRules::kParentNone;   // the game's own (avpx_data_rules.h, AvP #430)

// The cage (avpx_cage.h: Set Parent's storage cube, the module named AVPXCAGE): how many modules of the level have the name, and, for the first, its box
// in file units, its place plus its shape's extents (as the editor's own cage code reckons it). False when there is none, or its shape isn't found
static bool CageBox(OpenLevelFile &level, int *cages, int lo[3], int hi[3])
{
	List<Object_Chunk *> objects;
	Object_Chunk *cage = nullptr;

	*cages = 0;
	level.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		Object_Header_Chunk *const header = each() ? each()->get_header() : nullptr;

		if (header && (header->flags & OBJECT_FLAG_MODULE_OBJECT) && NameOf(each()) == "AVPXCAGE")
		{
			cage = cage ? cage : each();
			(*cages)++;
		}
	}

	Shape_Chunk *const shape = cage ? cage->get_assoc_shape() : nullptr;

	if (!shape)
	{
		return false;
	}

	ChunkVectorInt const &at = cage->object_data.location;
	int const place[3] = { at.x, at.y, at.z };
	int const least[3] = { shape->shape_data.min.x, shape->shape_data.min.y, shape->shape_data.min.z };
	int const most[3] = { shape->shape_data.max.x, shape->shape_data.max.y, shape->shape_data.max.z };

	for (int i = 0; i < 3; i++)
	{
		lo[i] = place[i] + least[i];
		hi[i] = place[i] + most[i];
	}

	return true;
}

// A child's index from the end of the scene's child words: the last # and 1 to 6 digits after it, taken off *words. -1 when they don't end so
static int ChildIndexFrom(std::string *words)
{
	size_t const hash = words->rfind('#');

	if (hash == std::string::npos || hash + 1 == words->size() || words->size() - hash - 1 > 6)
	{
		return -1;
	}

	int value = 0;

	for (size_t at = hash + 1; at < words->size(); at++)
	{
		char const digit = (*words)[at];

		if (digit < '0' || digit > '9')
		{
			return -1;
		}

		value = value * 10 + (digit - '0');
	}

	words->erase(hash);
	return value;
}

// A name from the scene's words: each _ a space
static std::string Spaced(std::string words)
{
	for (char &c : words)
	{
		c = c == '_' ? ' ' : c;
	}

	return words;
}

int main(int argc, char **argv)
{
	// a word this checker does not take is refused before anything is opened (checker_arguments.h)
	{
		std::string const refused = checker_arguments::Refusal("verify_parents", argc, argv, checker_arguments::kAnyNumber, {});

		if (!refused.empty())
		{
			printf("  FAILED  %s\n", refused.c_str());
			return 2;
		}
	}

	int const wanted = argc >= 3 ? CountFrom(argv[2]) : -1;

	if (argc < 3 || wanted < 0)
	{
		printf("usage: verify_parents <level.rif> <links 0 to 4096> [<child name>[#<child index>]@<parent name>] ...\n");
		return 2;
	}

	OpenLevelFile level;
	std::vector<char> image;

	Check(level.Open(argv[1]) == LevelOpenResult::Opened && level.Level(), std::string("the game's loader reads the level: ") + argv[1]);

	if (checksFailed || !level.BuildLevel(image))
	{
		printf("%d checks, %d failed\n", checks, checksFailed + 1);
		return 1;
	}

	size_t at = 0, bytes = 0;
	bool const hasData = AvpxDataIn(image, &at, &bytes);

	Check(hasData || wanted == 0, "the level holds an AVPXDATA block (its top chunks' sizes right)");

	std::vector<AvPxRules::ParentRecord> kept, earlier;
	std::vector<AvPxRules::Found> const found = hasData ? AvPxRules::Walk(image.data() + at, (int)bytes) : std::vector<AvPxRules::Found>();
	int packedRecord = 0;

	for (AvPxRules::Found const &one : found)
	{
		if (one.kind != 'P')
		{
			continue;
		}

		char where[64];

		snprintf(where, sizeof(where), "AVPXDATA record %d, item %d", one.record, one.item);

		// BORN PACKED, and in ONE packed record (the level holds one record per kind)
		if (one.item == 0)
		{
			Check(false, std::string(where) + ": a Set Parent link comes only as an item of a packed AVPXPRNT record");
			continue;
		}

		Check(packedRecord == 0 || packedRecord == one.record, std::string(where) + ": every link is in the one packed AVPXPRNT record");
		packedRecord = one.record;

		AvPxRules::ParentRecord link;
		std::string why = AvPxRules::ParentRecordWhy(one.version, one.body, one.bytes, (int)earlier.size(), kMostLinks, Object_Chunk::Max_Index_Num, earlier, &link);

		if (!why.empty())
		{
			Check(false, std::string(where) + ": the game leaves it out: " + why);
			continue;
		}

		earlier.push_back(link);

		// its two ends, against the level's objects (a placed sound by its name alone, against the level's sounds, as the game finds it); the child's
		// place in the file kept for a link with no parent (below)
		bool ends = true, childPlaced = false;
		int childPlace[3] = { 0, 0, 0 };

		if (link.childIndex == AvPxRules::kParentChildIsASound)
		{
			int sharing = 0;
			Sound_Object_Chunk *const sound = SoundWithName(level, link.childName, &sharing);

			ends = sound != nullptr;
			Check(ends, std::string(where) + ": its child, placed sound \"" + link.childName + "\", is one of the level's placed sounds (SPECLOBJ's SOUNDOB2, by "
			      "its name, as the game's SoundWithName finds it)");

			if (sound)
			{
				Check(sharing == 1, std::string(where) + ": no other placed sound has its name (the game would carry only the first): " + std::to_string(sharing) +
				      " have it");
				Check(sound->wav_name && sound->wav_name[0], std::string(where) + ": it names a sound file (the game makes no sound of one that doesn't)");
				Check(link.turn[0] == 0.0f && link.turn[1] == 0.0f && link.turn[2] == 0.0f && link.turn[3] == 1.0f,
				      std::string(where) + ": its turn is none, 0 0 0 1 (the game moves only a sound's place)");
				printf("    %s: the sound stands at %d %d %d in the file (file units), its sound file \"%s\"\n", where, sound->position.x, sound->position.y,
				       sound->position.z, sound->wav_name ? sound->wav_name : "");
				childPlace[0] = sound->position.x;
				childPlace[1] = sound->position.y;
				childPlace[2] = sound->position.z;
				childPlaced = true;
			}
		}
		else
		{
			Object_Chunk *const child = ObjectWithIndex(level, link.childIndex);

			ends = child && PlacedNotAModule(child) && NameOf(child) == link.childName;
			Check(ends, std::string(where) + ": its child, object #" + std::to_string(link.childIndex) + " \"" + link.childName +
			      "\", is a placed object (not a module) of that index and name");

			if (child)
			{
				childPlace[0] = child->object_data.location.x;
				childPlace[1] = child->object_data.location.y;
				childPlace[2] = child->object_data.location.z;
				childPlaced = true;
			}
		}

		// PARENT NONE (#430; the record agreed on 2026-12-08): a link with no parent, its parent index kParentNone and its parent's name all zeros (the
		// game's own rule, ParentRecordWhy, judged that above), its place and turn the child's own in the world: AvPx puts the child there as the level
		// starts. The file keeps the child in the cage, so Steam's AvP never shows it: its place in the file must be inside the AVPXCAGE module's box
		if (link.parentIndex == kParentNone)
		{
			int cages = 0;
			int lo[3] = { 0, 0, 0 }, hi[3] = { 0, 0, 0 };
			bool const caged = CageBox(level, &cages, lo, hi);

			Check(cages == 1 && caged, std::string(where) + ": the level holds one AVPXCAGE module, with its shape (" + std::to_string(cages) + " found)");

			bool inside = caged && childPlaced;

			for (int i = 0; i < 3 && inside; i++)
			{
				inside = childPlace[i] >= lo[i] && childPlace[i] <= hi[i];
			}

			Check(inside, std::string(where) + ": its child stands in the file at " + std::to_string(childPlace[0]) + " " + std::to_string(childPlace[1]) + " " +
			      std::to_string(childPlace[2]) + ", inside the cage's box " + std::to_string(lo[0]) + " " + std::to_string(lo[1]) + " " + std::to_string(lo[2]) +
			      " to " + std::to_string(hi[0]) + " " + std::to_string(hi[1]) + " " + std::to_string(hi[2]) + " (file units)");

			if (ends && cages == 1 && inside)
			{
				kept.push_back(link);
			}

			printf("    %s: \"%s\" placed by AvPx at %d %d %d (the world, the level's units); turn %.5f %.5f %.5f %.5f\n", where, link.childName.c_str(),
			       link.place[0], link.place[1], link.place[2], link.turn[0], link.turn[1], link.turn[2], link.turn[3]);
			continue;
		}

		Object_Chunk *const parent = ObjectWithIndex(level, link.parentIndex);
		bool const parentRight = parent && IsATrackObject(parent) && NameOf(parent) == link.parentName;

		Check(parentRight, std::string(where) + ": its parent, object #" + std::to_string(link.parentIndex) + " \"" + link.parentName +
		      "\", is a placed track object (72 or 80, with a track) of that index and name");

		if (ends && parentRight)
		{
			kept.push_back(link);
		}

		printf("    %s: %s; place %d %d %d (its parent's frame, the level's units); turn %.5f %.5f %.5f %.5f\n", where, AvPxRules::ParentNamed(link).c_str(),
		       link.place[0], link.place[1], link.place[2], link.turn[0], link.turn[1], link.turn[2], link.turn[3]);
	}

	// ONE LEVEL ONLY: a link whose parent follows another track object is left out
	std::vector<std::string> const chains = AvPxRules::ParentChainsWhy(kept);
	std::vector<AvPxRules::ParentRecord> following;

	for (size_t i = 0; i < kept.size(); i++)
	{
		if (i < chains.size() && !chains[i].empty())
		{
			Check(false, AvPxRules::ParentNamed(kept[i]) + ": the game leaves it out: " + chains[i]);
			continue;
		}

		following.push_back(kept[i]);
	}

	Check((int)following.size() == wanted, "the game keeps " + std::to_string(following.size()) + " links; the scene made " + std::to_string(wanted));

	for (int i = 3; i < argc; i++)
	{
		std::string const pair = argv[i];
		size_t const atSign = pair.find('@');
		bool there = false;

		if (atSign != std::string::npos)
		{
			std::string childWords = pair.substr(0, atSign);
			int const childIndex = ChildIndexFrom(&childWords);   // -1: any index
			std::string const childName = Spaced(childWords), parentName = Spaced(pair.substr(atSign + 1));

			// <child>@none: a kept link with no parent
			for (AvPxRules::ParentRecord const &link : following)
			{
				there = there || (link.childName == childName && (childIndex < 0 || link.childIndex == childIndex) &&
				                 (parentName == "none" ? link.parentIndex == kParentNone : link.parentName == parentName));
			}
		}

		Check(there, "a kept link: " + Spaced(pair));
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
