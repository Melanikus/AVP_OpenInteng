// strategy_lookup.h: from what's selected in the editor (an object, by its 8-byte ID) to that object's strategy, the AVPSTRAT chunk
// inside it, in the level that's open. Written 2026-11-14 by Melanikus (Drake) for AVP_OpenInteng (the two-dev sprint: the step between
// the selection and the strategy record). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT DOES. The selection (selection.h) names an object by the 8 bytes the level gives it. The level, as the game's chunk library
// holds it, is a tree: the level holds objects (RBOBJECT), an object that has a strategy holds a project-data chunk (OBJPRJDT), and that
// holds the strategy (AVPSTRAT). This walks that tree, the way the game's own loader does (object_setup.cpp, deal_with_module_object),
// and gives back the strategy's payload: the bytes the AVPSTRAT chunk holds after its 12-byte chunk heading, which is what
// BuildStrategyRecord (strategy_record.h) and the field model (field_model.h) take. The payload is a COPY: the level is never changed
// here, and the copy stays good however long the level stays open.
//
// THE RULES.
// - The level's bytes are hostile. Nothing is read that the game's own loader hasn't already accepted, and a strategy that isn't
//   there, isn't whole, or is far larger than any real one is refused, never guessed at.
// - An object is found by its KEY (object_key.h), never by its place in a list: an editor key (what the lists give an object whose ID is 0
//   or another object's too) finds the one object it stands for, or none; an ID finds the FIRST object with it in the level's own order,
//   as before (no list gives an ID two objects share as a key).
// - An ID that's all 0 is "no name" (the game's own NAME_ISNULL, strategy_def.h:299): it's refused without a search.
// - An object with no strategy (scenery, most of them) is not a mistake: it gives NoStrategy, which the panel shows as "no strategy".
// - The chunk is given back too (ObjectStrategy::chunk), for the edit path to mark as changed (OpenLevelFile::MarkChanged). Nothing
//   here writes to it.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

#include "selection.h"

class File_Chunk;   // the game's chunk library (mishchnk.hpp)
class Object_Chunk; // one object of it (chunk_object.hpp)
class Chunk;        // one chunk of it (chunk.hpp)
class Chunk;        // the game's chunk library (chunk.hpp)

namespace host
{
	// The largest payload that's given back. The largest in the game's own levels is a few hundred bytes; the field model shows nothing
	// larger than a few hundred either. A kind the editor doesn't know can be any size, so a larger one is refused as it is.
	size_t const kStrategyLookupMostBytes = 1u << 20;

	enum class StrategyFound
	{
		Found,            // the object's strategy is in *out
		BadCall,          // no place to put the answer, or no ID to look for
		NoLevel,          // no level is open
		NotAnObject,      // what's selected isn't an object (nothing, or a module)
		NoName,           // the ID is all 0
		NoSuchObject,     // no object in the level has that ID
		NoStrategy,       // the object has no strategy: it has no OBJPRJDT, or none with an AVPSTRAT inside
		NoStrategyBytes,  // the strategy chunk has nothing in it to read (an editor-made one not filled in), or is shorter than any strategy
		TooBig,           // the payload is larger than kStrategyLookupMostBytes
		NoMemory,         // there wasn't memory to copy the payload
	};

	struct ObjectStrategy
	{
		ObjectStrategy() : chunk(0) {}

		Chunk *chunk;                  // the AVPSTRAT chunk (an AVP_Strategy_Chunk), good while the level stays open; null unless Found
		std::vector<uint8_t> payload;  // the chunk's bytes after its 12-byte heading: the index and spare number, then the strategy; empty unless Found
	};

	// What an answer means, in plain words for the panel's status line: static text, never null.
	char const *StrategyFoundWords(StrategyFound found);

	// THE LEVEL'S VIRTUAL OBJECTS (VIOBJECT in REBENVDT > SPECLOBJ, virtual_object.h), as the game's chunk classes hold them: each one's name and ID (VOBJPROP) and its VIOBJECT chunk. A virtual
	// object is found by its ID like any object, so it can be selected, listed and its strategy (AVPSTRAT in its VIOBJECT) shown and edited.
	struct VirtualObjectRef
	{
		std::string name;
		uint8_t id[kSelectionIdBytes];
		Chunk *viobject;
		int32_t place[3] = { 0, 0, 0 };   // its VOBJPROP's location (the level file's units): where inteng's record for it stands (Find Object, S-11)
	};

	size_t const kMostVirtualObjects = 100000;

	void ListVirtualObjects(File_Chunk *level, std::vector<VirtualObjectRef> *out);

	// THE LEVEL'S ENEMIES AND GENERATORS (AVPGENER in REBENVDT > SPECLOBJ: Object Placement's generators and Bad Guys), as the game's chunk classes hold them: each one's name, its ID (the game's own
	// AVP_Generator_Chunk::CalculateID: md5 of the level's RIFFNAME and the name), its type (0 a generator, else the species of an enemy: inteng's record +0x38, S-KC-6) and its AVPGENER chunk. Its strategy
	// is the AVPSTRAT inside the AVPGENEX whose AVPGENNM holds the same name (AVP_Generator_Chunk::get_extra_data_chunk, as the game reads it: object_setup.cpp); found by its ID like any object.
	struct GeneratorRef
	{
		std::string name;
		uint8_t id[kSelectionIdBytes];
		int32_t type;
		int32_t place[3];   // the AVPGENER's location, in the file's units
		Chunk *generator;
	};

	size_t const kMostGenerators = 100000;

	void ListGenerators(File_Chunk *level, std::vector<GeneratorRef> *out);

	// The enemy or generator with this ID (the first, as the game's name lookup takes the first); false when none has it
	bool FindGenerator(File_Chunk *level, uint8_t const *id, GeneratorRef *out);

	// THE LEVEL'S PLACED HIERARCHIES (PLACHIER in REBENVDT > SPECLOBJ, Object Placement's placed hierarchies), each one's name, ID and place as its PLACHIDT holds them (avpx hierplace.hpp), and the
	// PLACHIER chunk. Its strategy is the PLACHIER's AVPSTRAT child (avpx hierplace.cpp: the game takes only kind 76 there). In inteng's Strategy Data each one is a strategy object of wrapper class
	// 0x5afae0 (FUN_00521cb0; reassess/strategy-data-kinds.md S-KC-6, S-K76-W): its name the wrapper's +4 (FUN_0053b6b0: PLACHIDT +0x28), it takes kind 76 only (+8, FUN_0053b780). Vasquez 11-16.
	struct PlacedHierarchyRef
	{
		std::string name;
		uint8_t id[kSelectionIdBytes];
		int32_t place[3];   // the PLACHIDT's location, in the file's units
		Chunk *placed;      // the PLACHIER chunk
	};

	size_t const kMostPlacedHierarchies = 100000;

	void ListPlacedHierarchies(File_Chunk *level, std::vector<PlacedHierarchyRef> *out);

	// The placed hierarchy with this ID (the first); false when none has it
	bool FindPlacedHierarchy(File_Chunk *level, uint8_t const *id, PlacedHierarchyRef *out);

	// THE STRATEGY OBJECTS IN inteng's ORDER (its records DAT_00914954, FUN_00521cb0: each at its object's number, the level's objects first, then the objects it makes for the virtual objects
	// (VIOBJECT), the enemies and generators (AVPGENER) and the placed hierarchies (PLACHIER), each list in the file's order), each with its strategy (kind 0 when none): what the switches' Links are
	// made from (strategy_views.h StrategyView_SwitchLinks). The sounds, particle generators, cut-scenes and traps inteng also keeps hold no switch and are left out. Vasquez 11-16.
	struct StrategyRecordRef;   // strategy_views.h

	void ListStrategyRecords(File_Chunk *level, std::vector<StrategyRecordRef> *out);

	// Looks for the object whose key (object_key.h) is the 8 bytes at id, in level, and gives its strategy in *out (emptied first, whatever happens).
	StrategyFound FindObjectStrategy(File_Chunk *level, uint8_t const *id, ObjectStrategy *out);

	// The same answer for an object the caller has found already: that object's own strategy. It is for a caller that asks about many objects and keeps
	// them (the save's index, simple_object_edit.cpp), so the level's objects aren't walked again for each one, and for a caller that holds the object
	// itself (its ID may be another object's too: avpx_riders_level.cpp). A null object is BadCall. (Added 2026-12-06; any object, 2026-12-14.)
	StrategyFound FindStrategyOfObject(Object_Chunk *object, ObjectStrategy *out);

	// The same for what's selected: only an Object is looked for (selected.objectId); Nothing and a Module give NotAnObject.
	StrategyFound FindSelectedStrategy(File_Chunk *level, Selected const &selected, ObjectStrategy *out);
}
