// See level_objects.h. Written 2026-11-14 by Melanikus (Dietrich) for AVP_OpenInteng (F3). AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "level_objects.h"

#include <string.h>

#include <set>
#include <string>

#include <windows.h>          // MAX_PATH

#include "chunk_object.hpp"   // Object_Chunk
#include "mishchnk.hpp"       // File_Chunk::list_objects
#include "level_file.h"       // OpenLevelFile: the editor's own open of the level
#include "level_view.h"       // LevelView_FilePath
#include "object_key.h"       // an object's key: its ID, or the editor's own key when its ID is 0 or another object's too
#include "strategy_lookup.h"   // ListVirtualObjects

// The editor's own open of the level, which the three lookups below read (LevelObjects_Use). Not owned here.
static OpenLevelFile const *theOpenLevel = nullptr;

// The same open, when the editor gave it to be changed (LevelObjects_Hold): for the edits that add or take away an object
static OpenLevelFile *theOpenLevelForEdit = nullptr;

// How many times a level was given (or taken away) here: LevelObjects_Generation (Vasquez, 2026-11-23). A level opened again in the same OpenLevelFile has
// the same address, so only this tells that the level changed
static uint64_t theGeneration = 0;

// An object's ID is the game's ObjectID, two ints: the 8 bytes a pick compares
static_assert(sizeof(ObjectID) == host::kObjectIdBytes, "an ObjectID is the 8 bytes a pick in the view compares");

// The name the header record copies is the game's whole o_name, so the record's bound is the game's
static_assert(sizeof(ChunkObject::o_name) == host::kHeaderNameBytes, "an object's name is the 64 bytes the game keeps (OBJECT_NAME_BYTES)");

void LevelObjects_Use(OpenLevelFile const *open)
{
	theOpenLevel = open;
	theOpenLevelForEdit = nullptr;
	theGeneration++;
	host::ObjectKeys_Forget();   // the editor's own keys were for the level given before (object_key.h)
}

// The object a key names, for the lookups below that take one (object_key.h ObjectKey_FindOrFirst): an editor key, the one object it stands for; an
// ID, the FIRST object with it, as these lookups always took it (an ID two objects share is never a key: the lists give each of them an editor key)
static Object_Chunk *ObjectOfKey(File_Chunk *level, uint8_t const *key)
{
	return host::ObjectKey_FindOrFirst(level, key);
}

uint64_t LevelObjects_Generation()
{
	return theGeneration;
}

OpenLevelFile *LevelObjects_OpenForEdit()
{
	return theOpenLevelForEdit;
}

LevelOpenResult LevelObjects_Hold(OpenLevelFile *open)
{
	if (!open)
	{
		LevelObjects_Use(nullptr);
		return LevelOpenResult::NoPath;
	}

	// The path the game loaded the level from, so the picture and the objects are of one file. When no level is open it's empty, which
	// Open refuses as NoPath, and lets go of any level it held before.
	char path[MAX_PATH] = "";

	LevelView_FilePath(path, sizeof(path));

	LevelOpenResult const result = open->Open(path);

	LevelObjects_Use(open);
	theOpenLevelForEdit = open;
	return result;
}

// The level the editor's open holds at this moment: null when none was given, or the open holds no level (it holds none after a refused
// open, and none after it let go). Asked at each call, so a level it has let go of is never read.
static File_Chunk *TheLevel()
{
	return theOpenLevel ? theOpenLevel->Level() : nullptr;
}

bool LevelObjects_Read(std::vector<host::LevelObject> *objects)
{
	objects->clear();

	File_Chunk *const level = TheLevel();

	if (!level)
	{
		return false;
	}

	List<Object_Chunk *> found;

	level->list_objects(&found);

	// each row's key: its ID, or the editor's own key when the ID is 0 or another object's too (object_key.h), so a row never names another object
	host::ObjectKeys const keys(level);

	for (LIF<Object_Chunk *> each(&found); !each.done() && objects->size() <= host::kObjectListMost; each.next())
	{
		Object_Chunk *const object = each();

		if (!object)
		{
			continue;
		}

		host::LevelObject row;

		row.name = object->object_data.o_name;
		keys.KeyOf(object, row.id);
		objects->push_back(row);
	}

	// the level's virtual objects are rows too (they are objects in inteng's table: FUN_005396d0 puts one there), with their names and IDs
	std::vector<host::VirtualObjectRef> virtuals;

	host::ListVirtualObjects(level, &virtuals);

	// The rows point at their names. A set never moves or frees a name it holds, so a row keeps its name however many reads come after it (another level's, or another
	// feature's in the middle of a walk over these rows); it holds each name seen once, so reading again adds nothing. (Before 2026-11-18 one vector was emptied and filled
	// again by every read: the rows of the read before pointed at the next read's names, or at freed memory. tests/host_level_objects_names_test.cpp.)
	static std::set<std::string> names;

	for (host::VirtualObjectRef const &one : virtuals)
	{
		if (objects->size() > host::kObjectListMost)
		{
			break;
		}

		host::LevelObject row;

		row.name = names.insert(one.name).first->c_str();
		memcpy(row.id, one.id, host::kObjectIdBytes);
		objects->push_back(row);
	}

	return true;
}

bool LevelObjects_FindHeader(const uint8_t *id, host::ObjectHeader *header)
{
	File_Chunk *const level = TheLevel();

	if (!id || !header || !level)
	{
		return false;
	}

	// The object the key names (ObjectOfKey); its key, not its ID, goes in the header, so what is done with the header is done to this object
	if (Object_Chunk *const object = ObjectOfKey(level, id))
	{
		Object_Header_Chunk *const head = object->get_header();

		if (!head)
		{
			return false;
		}

		// The name to its first 0, and never past the game's 64 bytes, as a level's own bytes are hostile
		const char *const name = object->object_data.o_name;
		const void *const zero = memchr(name, 0, sizeof(object->object_data.o_name));
		const size_t length = zero ? (size_t)((const char *)zero - name) : sizeof(object->object_data.o_name);

		header->name.assign(name, length);
		memcpy(header->id, id, host::kSelectionIdBytes);
		header->flags = (uint32_t)head->flags;
		return true;
	}

	// a virtual object has no object header: one is made for it, named and numbered as it is, with the placed bit (it is placed by its own place, not a module)
	{
		std::vector<host::VirtualObjectRef> virtuals;

		host::ListVirtualObjects(level, &virtuals);

		for (host::VirtualObjectRef const &one : virtuals)
		{
			if (memcmp(one.id, id, host::kSelectionIdBytes) == 0)
			{
				header->name = one.name;
				memcpy(header->id, one.id, host::kSelectionIdBytes);
				header->flags = 0x400;
				return true;
			}
		}
	}

	return false;
}

bool LevelObjects_ShapeGroup(const uint8_t *id, std::vector<host::LevelObject> *objects)
{
	if (objects)
	{
		objects->clear();
	}

	File_Chunk *const level = TheLevel();

	if (!id || !objects || !level)
	{
		return false;
	}

	List<Object_Chunk *> found;

	level->list_objects(&found);

	// The clicked one is the object the key names (ObjectOfKey); its shape is FUN_004d0fd0's (none without a header)
	Object_Chunk *const clicked = ObjectOfKey(level, id);

	if (!clicked)
	{
		return false;
	}

	Shape_Chunk *const shape = clicked->get_assoc_shape();
	host::ObjectKeys const keys(level);   // each row's key, as the object list's rows have them

	for (LIF<Object_Chunk *> each(&found); !each.done(); each.next())
	{
		Object_Chunk *const object = each();

		if (!object || object->get_assoc_shape() != shape)
		{
			continue;
		}

		host::LevelObject row;

		row.name = object->object_data.o_name;
		keys.KeyOf(object, row.id);
		objects->push_back(row);
	}

	return true;
}

File_Chunk *LevelObjects_Level()
{
	return TheLevel();
}

bool LevelObjects_Places(std::vector<int32_t> *places)
{
	File_Chunk *const level = TheLevel();

	if (!places)
	{
		return false;
	}

	places->clear();

	if (!level)
	{
		return false;
	}

	List<Object_Chunk *> objects;

	level->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		places->push_back(each()->object_data.location.x);
		places->push_back(each()->object_data.location.y);
		places->push_back(each()->object_data.location.z);
	}

	return true;
}

bool LevelObjects_PlaceOf(const uint8_t *id, int32_t place[3])
{
	File_Chunk *const level = TheLevel();

	if (!level || !id || !place)
	{
		return false;
	}

	Object_Chunk *const object = ObjectOfKey(level, id);

	if (!object)
	{
		return false;
	}

	place[0] = object->object_data.location.x;
	place[1] = object->object_data.location.y;
	place[2] = object->object_data.location.z;
	return true;
}

bool LevelObjects_IdIsShared(const uint8_t *id)
{
	File_Chunk *const level = TheLevel();

	if (!level || !id)
	{
		return false;
	}

	List<Object_Chunk *> found;
	size_t same = 0;

	level->list_objects(&found);

	for (LIF<Object_Chunk *> each(&found); !each.done() && same < 2; each.next())
	{
		same += (each() && memcmp(&each()->object_data.ID, id, host::kObjectIdBytes) == 0) ? 1 : 0;
	}

	return same > 1;
}
