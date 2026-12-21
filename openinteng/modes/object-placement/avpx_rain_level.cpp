// See avpx_rain.h: the rain of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from avpx_rain.cpp's bytes so its unit
// test needs no level and no chunk library; and the picked modules as records name them. Written 2026-11-29 by Melanikus (Drake), on avpx_water_level.cpp's
// pattern, for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Modified 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng: each room's wind (AVPXRAIN version 3): SetPicked ticks as asked (RainAsk: the intensity and the
// wind), SetWind sets every rain room's wind at once, Ticked gives back the whole record; the read both writes start from shared (RainLevelForAWrite).

#include "avpx_rain.h"

#include <string.h>

#include <map>

#include "avpx_cage.h"        // Cage_IsName: the storage cube is no room that rains
#include "avpx_data.h"
#include "chunk_object.hpp"   // Object_Chunk
#include "chunk_shape.hpp"    // Shape_Chunk, SHAPE_FLAG_EXTERNALFILE: a module on an imported shape is no room the game makes
#include "level_file.h"       // OpenLevelFile: BuildLevel, ReplaceLevel
#include "mishchnk.hpp"       // File_Chunk::list_objects
#include "object_key.h"       // an object's key: its ID, or the editor's own key when its ID is 0 or another object's too

namespace host
{
	RainResult RainModules_Read(OpenLevelFile *file, RainRead *out)
	{
		std::vector<char> image;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		*out = RainRead();

		if (got == AvpxDataResult::NothingOpen)
		{
			return RainResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done || !RainModules_FromImage(image, out))
		{
			return RainResult::CantRead;
		}

		return out->damaged ? RainResult::CantRead : RainResult::Done;
	}

	RainResult RainModules_Write(OpenLevelFile *file, std::vector<RainModule> const &modules, std::string *why)
	{
		std::vector<char> image, made;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		why->clear();

		if (got == AvpxDataResult::NothingOpen)
		{
			return RainResult::NothingOpen;
		}

		if (got != AvpxDataResult::Done)
		{
			*why = "the level can't be put together from its bytes";
			return RainResult::CantRead;
		}

		RainResult const built = RainModules_ToImage(image, modules, &made, why);

		if (built != RainResult::Done)
		{
			return built;
		}

		switch (AvpxData_PutLevel(file, image, made))
		{
			case AvpxDataResult::Done: return RainResult::Done;
			case AvpxDataResult::NothingOpen: return RainResult::NothingOpen;
			case AvpxDataResult::LoaderRefused: return RainResult::LoaderRefused;
			default: return RainResult::CantRead;
		}
	}

	// A ROOM AvPx RAINS IN (added 2026-12-12 for the AvP port): the module flag set and the placed-object flag clear, on a shape of the level's own; the
	// object TakeRain takes, by the game's own rule (projload.cpp IsModuleOfThisLoad). The game makes a module only of an object on such a shape:
	// copy_rif_data gives an imported shape (SHAPE_FLAG_EXTERNALFILE) to placed objects only, so a module flag on one makes no room, and the game
	// leaves its rain record out (the community's xColony_a: its two Pboost0, #294 and #295)
	static bool RainRoom(Object_Chunk *object)
	{
		Object_Header_Chunk *const header = object ? object->get_header() : nullptr;
		int32_t const flags = header ? header->flags : 0;
		Shape_Chunk *const shape = object ? object->get_assoc_shape() : nullptr;
		Shape_Header_Chunk *const shapeHeader = shape ? shape->get_header() : nullptr;
		bool const ownShape = shapeHeader && !(shapeHeader->flags & SHAPE_FLAG_EXTERNALFILE);

		return (flags & OBJECT_FLAG_MODULE_OBJECT) && !(flags & OBJECT_FLAG_PLACED_OBJECT) && ownShape && !host::Cage_IsName(object->object_data.o_name, sizeof(object->object_data.o_name));   // (the storage cube, avpx_cage.h, is no room that rains)
	}

	// The number and name a rain record would hold for this object: its own, the name cut at its first zero byte
	static RainModule RecordOf(Object_Chunk *object)
	{
		RainModule m;

		m.index = object->object_data.index_num;
		m.name.assign(object->object_data.o_name, strnlen(object->object_data.o_name, sizeof(object->object_data.o_name)));
		return m;
	}

	bool RainModule_OfObject(OpenLevelFile *file, uint8_t const *id, RainModule *out)
	{
		if (!file || !file->Level() || !id)
		{
			return false;
		}

		// the object the key names (object_key.h): an editor key, the one object it stands for; an ID, the first object with it, as before
		Object_Chunk *const object = ObjectKey_FindOrFirst(file->Level(), id);

		if (!object || !RainRoom(object))
		{
			return false;   // none, or a room AvPx never rains in, or a placed object
		}

		RainModule const m = RecordOf(object);

		if (!RainModule_Usable(m))
		{
			return false;
		}

		*out = m;
		return true;
	}

	size_t RainModules_FlaggedLeft(OpenLevelFile *file)
	{
		size_t left = 0;

		if (!file || !file->Level())
		{
			return 0;
		}

		List<Object_Chunk *> found;

		file->Level()->list_objects(&found);

		for (LIF<Object_Chunk *> each(&found); !each.done(); each.next())
		{
			Object_Chunk *const object = each();
			Object_Header_Chunk *const header = object ? object->get_header() : nullptr;
			int32_t const flags = header ? header->flags : 0;

			if (!(flags & OBJECT_FLAG_MODULE_OBJECT) || (flags & OBJECT_FLAG_PLACED_OBJECT) || host::Cage_IsName(object->object_data.o_name, sizeof(object->object_data.o_name)))
			{
				continue;   // no module flag, or a placed object: Every room never counts it as a room; nor does it count the storage cube (avpx_cage.h)
			}

			left += RainRoom(object) && RainModule_Usable(RecordOf(object)) ? 0 : 1;
		}

		return left;
	}

	bool RainModules_Ticked(OpenLevelFile *file, uint8_t const *id, RainModule *record)
	{
		// The rain last read, and from what: the open level, its loaded level and its Generation (a write through ReplaceLevel changes both)
		static OpenLevelFile const *readFile = nullptr;
		static File_Chunk const *readLevel = nullptr;
		static unsigned readGeneration = 0;
		static std::vector<RainModule> ticked;

		if (!file || !file->Level() || !id)
		{
			return false;
		}

		if (file != readFile || file->Level() != readLevel || file->Generation() != readGeneration)
		{
			RainRead read;

			RainModules_Read(file, &read);   // a level whose AvPx data can't be read has no rain the editor knows of: read.modules is empty then
			ticked = read.modules;
			readFile = file;
			readLevel = file->Level();
			readGeneration = file->Generation();
		}

		RainModule m;

		if (!RainModule_OfObject(file, id, &m))
		{
			return false;
		}

		// the first record with its number and its name, as AvPx takes it
		for (RainModule const &k : ticked)
		{
			if (k.index == m.index && k.name == m.name)
			{
				if (record)
				{
					*record = k;
				}

				return true;
			}
		}

		return false;
	}

	namespace
	{
		// The level's rain as both writes start from: read (refused when it can't be, or when it holds two AVPXDATA), and the names the level's objects have
		// now, for the pick's one record a number (RainModules_Pick)
		RainResult RainLevelForAWrite(OpenLevelFile *file, RainRead *read, std::map<int32_t, std::string> *liveNames, std::string *why)
		{
			RainResult const got = RainModules_Read(file, read);

			if (got != RainResult::Done)
			{
				*why = read->damage;
				return got;
			}

			if (read->containers > 1)
			{
				return RainResult::TwoContainers;
			}

			List<Object_Chunk *> objects;

			file->Level()->list_objects(&objects);

			for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
			{
				Object_Chunk *const object = each();

				// each number's room AvPx rains in (RainRoom), not the first object with the number: a placed object, or a room with no module flag, may be
				// listed before it (BreakoutB: 132 of its 137 rooms; 2026-12-12)
				if (object && RainRoom(object) && !liveNames->count(object->object_data.index_num))
				{
					(*liveNames)[object->object_data.index_num].assign(object->object_data.o_name, strnlen(object->object_data.o_name, sizeof(object->object_data.o_name)));
				}
			}

			return RainResult::Done;
		}

		// Whether a record can hold what's asked (RainModule_Usable on a stand-in module of number 0, named "a")
		bool RainAskUsable(RainAsk const &asked)
		{
			RainModule standIn;

			standIn.name = "a";
			standIn.intensity = asked.intensity;
			standIn.windDirection = asked.windDirection;
			standIn.windLean = asked.windLean;
			return RainModule_Usable(standIn);
		}
	}

	RainResult RainModules_SetPicked(OpenLevelFile *file, uint8_t const *ids, size_t count, bool add, RainAsk const &asked, size_t *changed, std::string *why,
	                                 size_t *leftAsTheyAre)
	{
		*changed = 0;
		why->clear();

		if (leftAsTheyAre)
		{
			*leftAsTheyAre = 0;
		}

		if (add && !RainAskUsable(asked))
		{
			return RainResult::NotUsable;   // an intensity AvPx would leave out or hold, or a wind it would rain straight down: nothing is changed
		}

		RainRead read;
		std::map<int32_t, std::string> liveNames;
		RainResult const got = RainLevelForAWrite(file, &read, &liveNames, why);

		if (got != RainResult::Done)
		{
			return got;
		}

		// the picked ids as the modules a record names; an id that is no object of the level is passed over
		std::vector<RainModule> picked;

		for (size_t i = 0; i < count; i++)
		{
			RainModule one;

			if (RainModule_OfObject(file, ids + 8 * i, &one))
			{
				picked.push_back(one);
			}
		}

		size_t left = 0;
		std::vector<RainModule> const modules = RainModules_Pick(read, liveNames, picked, add, asked, changed, &left);

		if (leftAsTheyAre)
		{
			*leftAsTheyAre = left;
		}

		if (*changed == 0)
		{
			return RainResult::Done;   // nothing to change: the level is left as it is
		}

		return RainModules_Write(file, modules, why);
	}

	RainResult RainModules_SetWind(OpenLevelFile *file, int32_t windDirection, int32_t windLean, size_t *changed, size_t *rooms, size_t *leftAsTheyAre,
	                               std::string *why)
	{
		RainAsk wind;

		*changed = 0;
		*rooms = 0;
		*leftAsTheyAre = 0;
		why->clear();
		wind.windDirection = windDirection;
		wind.windLean = windLean;

		if (!RainAskUsable(wind))
		{
			return RainResult::NotUsable;   // a wind AvPx would rain straight down, or "no wind" said with a direction: nothing is changed
		}

		RainRead read;
		std::map<int32_t, std::string> liveNames;
		RainResult const got = RainLevelForAWrite(file, &read, &liveNames, why);

		if (got != RainResult::Done)
		{
			return got;
		}

		// the rooms that rain, each given the wind but a room whose record the game takes is one the editor holds back (RainModules_Wind: Frost's NIT 1 on
		// acce9e99), each room left as it is counted once
		std::vector<RainModule> const modules = RainModules_Wind(read, liveNames, windDirection, windLean, changed, rooms, leftAsTheyAre);

		if (*changed == 0)
		{
			return RainResult::Done;   // every room already has this wind: the level is left as it is
		}

		return RainModules_Write(file, modules, why);
	}
}
