// object_key.h: ONE KEY FOR EACH OBJECT OF THE OPEN LEVEL, and one way back from a key to its object. Written 2026-12-14 for the AvP port.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY. The editor names an object by 8 bytes everywhere: the selection, the lists, the picks. Those 8 bytes were the object's ID, the game's own
// name for it: the first 8 bytes of an md5 of the level's name (its RIFFNAME) and the object's name, with the eighth byte made 0 (avpx
// avpx/engine/files/chunk_object.cpp, Object_Chunk::CalculateID, line 425 "buffer[7]=0;" at the avpx the editor builds with, fa5bdb6c). So an ID is not
// always one object's:
//   - a level with no RIFFNAME gives every object the ID 0 (9 of the community's 248 maps), and the selection refuses 0, so none of their
//     objects could be picked;
//   - two objects with one name share one ID (29 community maps, 796 objects), and a lookup by ID took the first: Set Parent on BreakoutB's PACK
//     #127 wrote PACK #121 as the child, and moved #121.
//
// THE KEY is 8 bytes, as the ID was:
//   - an object whose ID isn't 0, and no other object of the level has it: its ID, as before. It is the game's own name for it, so every lookup
//     by ID still finds it;
//   - any other object: an EDITOR KEY, the editor's own name for the object while it runs. Its eighth byte is never 0, and an ID the game makes
//     always has 0 there, so a lookup by ID that hasn't moved to ObjectKey_Find finds no object for an editor key: it does nothing, and never does
//     it to another object. Its other bytes are drawn at random, from the system's own random source, so a level file can't hold an ID made to
//     match one. (A file can hold any 8 bytes there: the IDs of virtual objects and placed hierarchies are read from the file as it holds them,
//     strategy_chunk.cpp and hierplace.cpp.)
// AN EDITOR KEY NEVER GOES INTO A FILE: it means nothing to the game. Every place that writes an object's ID into a file asks
// ObjectKey_MayGoInAFile first, and refuses with words when it says no.
//
// WHAT AN EDITOR KEY STANDS FOR: the object's number (OBJHEAD1's index_num), its kind (a module, a placed object, both or neither: OBJHEAD1's
// flags 0x200 and 0x400) and its exact name. The game's own records find an object the same way (avpx AvPxRules::ObjectForRecord: its number,
// its kind, its name). Two objects with the same number, kind and name are not told apart, as no record could name either of them: the key finds
// neither, and the editor does nothing to them rather than guess.
//
// THE RESOLVER, ObjectKey_Find: from a key to its object, in the level as it is NOW:
//   - an ID: the one object with it; none when no object has it, or two or more do;
//   - an editor key: the one object with what it stands for; none when no object has that, or two or more do.
// So a key kept from before an object was taken out, put in, moved in the list or renamed finds the same object (found again by its number, kind
// and name) or none, never another object.
//
// The editor keys are made for one open level: ObjectKeys_Forget (LevelObjects_Use calls it) lets them all go when another level is given.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <map>
#include <string>

class File_Chunk;     // the game's chunk library (mishchnk.hpp): the open level
class Object_Chunk;   // one object of it (chunk_object.hpp)

namespace host
{
	size_t const kObjectKeyBytes = 8;

	// Whether a key is an editor key: its eighth byte isn't 0, which no ID the game makes has (above)
	inline bool ObjectKey_IsEditorKey(uint8_t const *key)
	{
		return key && key[7] != 0;
	}

	// Whether an object's 8 bytes may be written into a file: never an editor key's. Every writer of an object's ID into a file asks this, and
	// refuses with kObjectKeyNotInAFile when it says no, writing nothing.
	inline bool ObjectKey_MayGoInAFile(uint8_t const *id)
	{
		return id && id[7] == 0;
	}

	// The same for an ID held as the two numbers a strategy's field holds (the first four bytes, then the last four, each lowest byte first)
	inline bool ObjectKey_MayGoInAFile(uint32_t first, uint32_t second)
	{
		(void)first;
		return (second >> 24) == 0;
	}

	char const *const kObjectKeyNotInAFile = "that object has no ID of its own in this level (its ID is 0, or another object's too), so the game can't be told "
		"which object is meant: nothing written";

	// The keys of one level's objects, worked out once for a walk over them all: which IDs more than one object has is counted when it's made.
	// The level must not change while it's in use.
	class ObjectKeys
	{
	public:
		explicit ObjectKeys(File_Chunk *level);

		// The key of an object of that level, into key (8 bytes). False, with 8 zero bytes in key, for a null object or when no editor key could
		// be made (the system's random source failed): the object then can't be picked, as an object with the ID 0 never could.
		bool KeyOf(Object_Chunk *object, uint8_t key[kObjectKeyBytes]) const;

	private:
		std::map<uint64_t, size_t> idCounts;   // each ID of the level, and how many objects have it
	};

	// The key of one object of the level (an ObjectKeys made for this one object)
	bool ObjectKey_Of(File_Chunk *level, Object_Chunk *object, uint8_t key[kObjectKeyBytes]);

	// THE RESOLVER (above): the object the key names in the level as it is now, or null, with *why (when given) saying why not in words for the
	// status line
	Object_Chunk *ObjectKey_Find(File_Chunk *level, uint8_t const *key, std::string *why);

	// The object a key names when the key is an editor key (ObjectKey_Find), else the FIRST object with the ID, as every lookup by ID took it
	// before keys: for the lookups that also take a raw ID from callers not yet moved to keys (an ID two objects share is never a key, so a key
	// finds the same object either way). Null for none.
	Object_Chunk *ObjectKey_FindOrFirst(File_Chunk *level, uint8_t const *key);

	// THE ONE TEST FOR "IS THIS OBJECT A MODULE": the game's own rule, every object whose header has no placed flag (OBJECT_FLAG_PLACED_OBJECT, 0x400), whatever its module flag (0x200)
	// holds: the loader makes a module of each, and the editor itself takes 0x200 off a module in normal use (WriteTheLinks, Add Reverse Links). An object with no header has no placed flag, so
	// it is one. False for a null object. The editor's storage cube (avpx_cage.h) has no placed flag either, so this calls it a module: the map maker's lists leave it out themselves
	// (level_chunks.cpp), and the gizmo gives it no pose, as a module gets none.
	bool ObjectKey_IsAModule(Object_Chunk *object);

	// WHAT AN OBJECT IS KNOWN BY IN THE LEVEL'S BYTES (for an edit that finds the object's RBOBJECT in the bytes the next save writes,
	// level_file.h BuildLevel, rather than in the chunk library): its number, its kind and its name, as an editor key stands for them
	struct ObjectKeyIdentity
	{
		int32_t number = 0;
		uint32_t kind = 0;
		std::string name;
	};

	// The identity of an object of the open level; false for a null object
	bool ObjectKey_IdentityOf(Object_Chunk *object, ObjectKeyIdentity *identity);

	// Whether an OBJHEAD1 chunk's payload (its bytes after the 12-byte heading: flags at +0, the number at +48, the name from +60 to its first 0)
	// is the header of an object of that identity. The bytes are the level's, hostile: nothing is read past length, and a header too short to
	// hold a number and a name, or a name with no 0 in the payload, is no one's
	bool ObjectKey_HeaderIs(uint8_t const *payload, size_t length, ObjectKeyIdentity const &identity);

	// What an editor key stands for, in words for the status line ("PACK #127"), or false for a key that isn't one of this run's editor keys
	bool ObjectKey_Words(uint8_t const *key, std::string *words);

	// Lets every editor key go: none finds an object after this. For another level given (LevelObjects_Use), and for the tests
	void ObjectKeys_Forget();
}
