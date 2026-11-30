// See avpx_rain.h: the rain of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from avpx_rain.cpp's bytes so its unit
// test needs no level and no chunk library; and the picked modules as records name them. Written 2026-11-29 by Melanikus (Drake), on avpx_water_level.cpp's
// pattern, for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_rain.h"

#include <string.h>

#include <map>

#include "avpx_data.h"
#include "chunk_object.hpp"   // Object_Chunk
#include "level_file.h"       // OpenLevelFile: BuildLevel, ReplaceLevel
#include "mishchnk.hpp"       // File_Chunk::list_objects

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

	bool RainModule_OfObject(OpenLevelFile *file, uint8_t const *id, RainModule *out)
	{
		if (!file || !file->Level() || !id)
		{
			return false;
		}

		List<Object_Chunk *> found;

		file->Level()->list_objects(&found);

		for (LIF<Object_Chunk *> each(&found); !each.done(); each.next())
		{
			Object_Chunk *const object = each();

			if (object && memcmp(&object->object_data.ID, id, 8) == 0)
			{
				RainModule m;

				m.index = object->object_data.index_num;
				m.name.assign(object->object_data.o_name, strnlen(object->object_data.o_name, sizeof(object->object_data.o_name)));

				if (!RainModule_Usable(m))
				{
					return false;
				}

				*out = m;
				return true;
			}
		}

		return false;
	}

	bool RainModules_Ticked(OpenLevelFile *file, uint8_t const *id, int32_t *intensity)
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
				if (intensity)
				{
					*intensity = k.intensity;
				}

				return true;
			}
		}

		return false;
	}

	RainResult RainModules_SetPicked(OpenLevelFile *file, uint8_t const *ids, size_t count, bool add, int32_t intensity, size_t *changed, std::string *why)
	{
		*changed = 0;
		why->clear();

		if (add && (intensity < kRainLeastIntensity || intensity > kRainMostIntensity))
		{
			return RainResult::NotUsable;   // an intensity AvPx would leave out or hold: nothing is changed
		}

		RainRead read;
		RainResult const got = RainModules_Read(file, &read);

		if (got != RainResult::Done)
		{
			*why = read.damage;
			return got;
		}

		if (read.containers > 1)
		{
			return RainResult::TwoContainers;
		}

		// ONE RECORD A NUMBER, as AvPx takes them (Vasquez's NIT 2 on 95d5c33a): of a number's records, the first whose name is its module's name now, else
		// the first of them. The others of that number go with this write
		std::map<int32_t, std::string> liveNames;
		List<Object_Chunk *> objects;

		file->Level()->list_objects(&objects);

		for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
		{
			Object_Chunk *const object = each();

			if (object && !liveNames.count(object->object_data.index_num))
			{
				liveNames[object->object_data.index_num].assign(object->object_data.o_name, strnlen(object->object_data.o_name, sizeof(object->object_data.o_name)));
			}
		}

		std::vector<RainModule> modules;

		for (size_t a = 0; a < read.modules.size(); a++)
		{
			bool taken = false;

			for (RainModule const &k : modules)
			{
				taken = taken || k.index == read.modules[a].index;
			}

			if (taken)
			{
				continue;
			}

			size_t keep = a;
			// auto, not the map's const_iterator spelled out: Snyk Code's parser (CLI v1.1308.3) refuses that whole file (FAILED_PARSING), as it did
			// npc_grid_rooms.h's (memory: the same family)
			auto const live = liveNames.find(read.modules[a].index);

			for (size_t b = a; live != liveNames.end() && b < read.modules.size(); b++)
			{
				if (read.modules[b].index == read.modules[a].index && read.modules[b].name == live->second)
				{
					keep = b;
					break;
				}
			}

			modules.push_back(read.modules[keep]);
		}

		for (size_t i = 0; i < count; i++)
		{
			RainModule picked;

			if (!RainModule_OfObject(file, ids + 8 * i, &picked))
			{
				continue;
			}

			bool had = false;

			for (size_t k = 0; k < modules.size(); k++)
			{
				if (modules[k].index != picked.index)
				{
					continue;
				}

				had = true;

				if (!add)
				{
					modules.erase(modules.begin() + (long)k);   // its number's record goes, whatever name it held
					(*changed)++;
				}
				else if (modules[k].name != picked.name || modules[k].intensity != intensity)
				{
					modules[k].name = picked.name;   // a record of this number naming another module (renamed, or the number used again): it names this one now
					modules[k].intensity = intensity;   // and rains at the intensity asked
					(*changed)++;
				}

				break;
			}

			if (add && !had)
			{
				picked.intensity = intensity;
				modules.push_back(picked);
				(*changed)++;
			}
		}

		if (*changed == 0)
		{
			return RainResult::Done;   // nothing to change: the level is left as it is
		}

		return RainModules_Write(file, modules, why);
	}
}
