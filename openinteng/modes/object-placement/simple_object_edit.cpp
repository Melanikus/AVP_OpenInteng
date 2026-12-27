// See simple_object_edit.h. Written 2026-11-16 by Vasquez (Sonnet 5.5) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "simple_object_edit.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <array>
#include <map>
#include <set>

#include "chunk_object.hpp"   // Object_Chunk, Object_Header_Chunk
#include "environment_chunk.hpp"   // Environment_Scale_Chunk (ENVSDSCL): the default placed light's range
#include "mishchnk.hpp"       // File_Chunk::list_objects
#include "level_file.h"       // OpenLevelFile: PayloadOf and SetPayload
#include "object_edit.h"      // AssignStrategy
#include "shape_chooser.h"    // the object's shape and the shapes' outside file names
#include "strategy_lookup.h"  // the object's first strategy

namespace host
{
	namespace
	{
		// the strategy kinds, and where the simple object's numbers lie in the AVPSTRAT chunk's bytes after its heading (strategy_fields.cpp: NewSimpleObject)
		int32_t const kKindSimple = 62;
		int32_t const kKindR6Simple = 1003;
		int32_t const kKindLegacySimple = 53;
		size_t const kKindAt = 8;
		size_t const kTypeAt = 20, kExtraAt = 24, kMassAt = 28, kIntegrityAt = 32, kFlagsAt = 36;
		size_t const kSimpleBytes = 40;   // the fields above end at 40
		int32_t const kTypePlacedLight = 16;   // the Type "Placed light" (0x10): the save gives it a PLOBJLIT (FUN_004e1f90 0x4e2ce5)

		// the header (OBJHEAD1) flag bits the window and the save touch (chunk_object.hpp)
		uint32_t const kMarine = 0x800, kAlien = 0x1000, kPredator = 0x2000;
		uint32_t const kPlatformSet = 0x4000, kPc = 0x8000, kPsx = 0x10000, kSaturn = 0x20000;
		uint32_t const kNotEasy = 0x100000, kNotMedium = 0x200000, kNotHard = 0x400000;
		uint32_t const kPlatformBits = kPc | kPsx | kSaturn;
		uint32_t const kDifficultyBits = kNotEasy | kNotMedium | kNotHard;
		uint32_t const kWriteBits = kMarine | kAlien | kPredator | kPlatformBits | kDifficultyBits;

		// the window's lists, in the DLL's order (edobtype.dll tables 0x1001f918 and the ones after)
		SimpleChoice const typeChoices[] =
		{
			{ "Static", 0 }, { "Furniture", 1 }, { "Weapon", 2 }, { "Ammo", 3 }, { "Medikit", 4 }, { "Armour", 5 }, { "Placed light", 0x10 }, { "Key", 6 },
			{ "Boxed Sentry Gun", 7 }, { "IR Goggles", 8 }, { "Video Screen", 9 }, { "Data Tape", 10 }, { "Motion Tracker Upgrade", 11 }, { "Pheromone Pod", 12 },
			{ "Special Game Pickup Object", 13 }, { "Hit me and I'll destruct base", 14 }, { "Predator field charge", 15 },
		};

		SimpleChoice const weaponChoices[] =
		{
			{ "Pulse Rifle", 0 }, { "Smart Gun", 2 }, { "Flame Thrower", 3 }, { "Sadar", 5 }, { "Grenade Launcher", 6 }, { "Minigun", 7 }, { "Pistol", 0x16 }, { "Skeeter", 0x17 },
		};

		SimpleChoice const ammoChoices[] =
		{
			{ "10MM_CULW", 0 }, { "Shotgun", 1 }, { "Smart Gun", 2 }, { "Flame Thrower", 3 }, { "Plasma", 4 }, { "Sadar_tow", 5 }, { "Grenade", 6 }, { "Minigun", 7 }, { "Pulse Grenade", 8 },
			{ "Speargun", 9 },
		};

		SimpleChoice const medikitChoices[] = { { "Stimpack", 0 }, { "Medkit", 1 }, { "Booster", 2 } };
		SimpleChoice const armourChoices[] = { { "Small", 0 }, { "Big", 1 } };

		SimpleChoice const keyChoices[] =
		{
			{ "Data log", 0 }, { "Pass 1", 1 }, { "Pass 2", 2 }, { "Pass 3", 3 }, { "Pass 4", 4 }, { "Pass 5", 5 }, { "Pass 6", 6 }, { "Pass 7", 7 }, { "Pass 8", 8 }, { "Pass 9", 9 },
			{ "Pass 10", 10 }, { "Pass 11", 11 }, { "Pass 12", 12 }, { "Pass 13", 13 }, { "Pass 14", 14 }, { "Pass 15", 15 }, { "Pass 16", 16 }, { "Pass 17", 17 }, { "Pass 18", 18 },
			{ "Pass 19", 19 }, { "Pass 20", 20 }, { "Pass 30 (Special)", 30 }, { "Pass 31 (Never used)", 31 },   // the last row was missing (edobtype 0x1001fb68, read 11-17)
		};

		SimpleChoice const explosionChoices[] = { { "None", 0 }, { "Small", 1 }, { "Big", 2 }, { "Molotov", 3 } };

		// inteng's shape-name table at 0x5e7b58 (read from the exe): name, type, extra data
		struct ShapeRow { char const *name; int32_t type; int32_t extra; };

		ShapeRow const shapeRows[] =
		{
			{ "sentry", 9, 500 }, { "acarmr", 5, 1 }, { "armour01", 5, 0 }, { "atsham01", 3, 1 }, { "autoshot", 2, 1 }, { "flam01", 3, 3 }, { "flame", 2, 3 }, { "grenade", 2, 6 },
			{ "grenam01", 3, 6 }, { "grenbx01", 3, 6 }, { "medbox01", 4, 0 }, { "minigun", 2, 7 }, { "miniamo", 3, 7 }, { "plasam02", 3, 4 }, { "plasma", 2, 4 }, { "pulam", 3, 0 },
			{ "grenband", 3, 8 }, { "pulse", 2, 0 }, { "rocam01", 3, 5 }, { "6spears", 3, 9 }, { "sadar", 2, 5 }, { "smart", 2, 2 }, { "smrtam01", 3, 2 }, { "pboost", 15, 0 },
			{ "pistol", 2, 22 }, { "skeeter", 2, 23 }, { "bulb", 16, 0 }, { "mine", 16, 0 }, { "simple", 16, 0 },
		};

		// which type shows which list, and which shows the Mass and Integrity boxes (FUN_10004520's switch)
		bool ShowsMass(int32_t type)
		{
			return type == 0 || type == 1 || type == 9 || type == 13 || type == 16;
		}

		int32_t Read32(unsigned char const *at)
		{
			int32_t value;

			memcpy(&value, at, sizeof(value));
			return value;
		}

		void Write32(unsigned char *at, int32_t value)
		{
			memcpy(at, &value, sizeof(value));
		}

		Object_Chunk *ObjectWithId(File_Chunk *level, uint8_t const *id)
		{
			if (!level || !id)
			{
				return nullptr;
			}

			List<Object_Chunk *> found;

			level->list_objects(&found);

			for (LIF<Object_Chunk *> each(&found); !each.done(); each.next())
			{
				Object_Chunk *const object = each();

				if (object && memcmp(&object->object_data.ID, id, 8) == 0)
				{
					return object;
				}
			}

			return nullptr;
		}

		std::string Lower(std::string text)
		{
			for (char &c : text)
			{
				c = (char)tolower((unsigned char)c);
			}

			return text;
		}

		bool IdIsAllZero(uint8_t const *id)
		{
			for (size_t i = 0; i < 8; i++)
			{
				if (id[i] != 0)
				{
					return false;
				}
			}

			return true;
		}

		// THE SAVE'S INDEX (SimpleObject_SaveAll; added 2026-12-06). The save asks about each placed object several times: for its draft, its strategy's kind and its write.
		// Each ask walked the level's whole list of objects, and each guess of a type from the shape listed every shape of the level, so N objects cost N x N steps: 20,000
		// made objects took 208 s at Object Placement's Exit, and 40,000 took 1,118 s. This holds, for each ID, the first object of the level with it (as ObjectWithId finds it),
		// and for each shape number the file name ShapeFileName gives (the first shape of the list with that number). They are made at the first ask, and made again only when
		// the level is made again: a rebuild lets go of every chunk, and the store's identity counts the rebuilds (LevelIdentity::swap).
		class SaveIndex
		{
		public:
			explicit SaveIndex(OpenLevelFile *store) : store(store) {}

			// the first object of the level with this ID, null for none
			Object_Chunk *Object(uint8_t const *id)
			{
				MakeAgainIfOld();

				std::array<uint8_t, 8> key;

				memcpy(key.data(), id, 8);

				auto const found = objects.find(key);

				return found == objects.end() ? nullptr : found->second;
			}

			// the outside file name of the shape with this number, lower case; empty for none
			std::string ShapeFile(int32_t number)
			{
				MakeAgainIfOld();

				if (!shapesListed)
				{
					std::vector<ShapeChoice> shapes;

					ShapeChooser_List(store->Level(), store, &shapes);

					for (ShapeChoice const &one : shapes)
					{
						shapeFiles.emplace(one.number, Lower(one.name));   // emplace keeps the first of a number
					}

					shapesListed = true;
				}

				auto const found = shapeFiles.find(number);

				return found == shapeFiles.end() ? std::string() : found->second;
			}

		private:
			void MakeAgainIfOld()
			{
				if (made && SameLevel(madeOn, store->Identity()))
				{
					return;
				}

				objects.clear();
				shapeFiles.clear();
				shapesListed = false;
				level = store->Level();
				madeOn = store->Identity();
				made = true;

				if (!level)
				{
					return;
				}

				List<Object_Chunk *> all;

				level->list_objects(&all);

				for (LIF<Object_Chunk *> each(&all); !each.done(); each.next())
				{
					if (each())
					{
						std::array<uint8_t, 8> key;

						memcpy(key.data(), &each()->object_data.ID, 8);
						objects.emplace(key, each());   // emplace keeps the first of an ID
					}
				}
			}

			OpenLevelFile *store;
			File_Chunk *level = nullptr;
			LevelIdentity madeOn;   // which open, and which swap of it (level_file.h), this was made from
			bool made = false;
			bool shapesListed = false;
			std::map<std::array<uint8_t, 8>, Object_Chunk *> objects;
			std::map<int32_t, std::string> shapeFiles;
		};

		// The first object with this ID: from the save's index when there is one, else by a walk of the level's objects
		Object_Chunk *FindObject(File_Chunk *level, uint8_t const *id, SaveIndex *index)
		{
			return index && id ? index->Object(id) : ObjectWithId(level, id);
		}

		// The object's first strategy, as FindObjectStrategy gives it: through the save's index when there is one (an all-0 ID is left to FindObjectStrategy, which refuses it)
		StrategyFound StrategyOf(File_Chunk *level, uint8_t const *id, SaveIndex *index, ObjectStrategy *out)
		{
			Object_Chunk *const object = index && id && !IdIsAllZero(id) ? index->Object(id) : nullptr;

			return object ? FindStrategyOfObject(object, out) : FindObjectStrategy(level, id, out);
		}

		// the name of the object's shape's outside file as FUN_004e44c0 makes it: lower case, the extension and folder taken off. Empty when the object's shape has no outside file.
		std::string ShapeFileName(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, SaveIndex *index)
		{
			int32_t number = 0;

			if (index)
			{
				return ShapeChooser_ShapeOfThisObject(index->Object(id), store, &number) ? index->ShapeFile(number) : std::string();
			}

			if (!ShapeChooser_ShapeOfObject(level, store, id, &number))
			{
				return std::string();
			}

			std::vector<ShapeChoice> shapes;

			ShapeChooser_List(level, store, &shapes);

			for (ShapeChoice const &one : shapes)
			{
				if (one.number == number)
				{
					return Lower(one.name);
				}
			}

			return std::string();
		}

		void Guess(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, SimpleObjectDraft *draft, SaveIndex *index)
		{
			std::string const name = ShapeFileName(store, level, id, index);

			if (name.empty())
			{
				return;
			}

			int32_t type = 0, extra = 0;

			if (SimpleShapeGuess(name, &type, &extra))
			{
				draft->type = type;
				draft->extra = extra;
			}

			draft->flags |= kPlatformBits;
		}

		// the chunk's bytes now: the store's when it has them (an edit may have changed them), else none
		bool BytesOf(OpenLevelFile *store, Chunk *chunk, std::vector<unsigned char> *bytes)
		{
			return store && chunk && store->PayloadOf(chunk, bytes);
		}

		// FUN_10005ae0's sscanf "%d": the leading number of the text, else the fallback (the function's own parameter, the type)
		int32_t NumberOr(std::string const &text, int32_t fallback)
		{
			int value = 0;

			if (sscanf(text.c_str(), "%d", &value) == 1)
			{
				return (int32_t)value;
			}

			return fallback;
		}

		SimpleChoice const *FindChoice(SimpleChoice const *list, size_t count, std::string const &typed, bool *numberOnly)
		{
			std::string const lower = Lower(typed);

			for (size_t i = 0; i < count; i++)
			{
				if (Lower(list[i].name) == lower)
				{
					return &list[i];
				}
			}

			// the number, as the list's value
			char *end = nullptr;
			long const n = strtol(typed.c_str(), &end, 10);

			if (end && end != typed.c_str() && *end == 0)
			{
				for (size_t i = 0; i < count; i++)
				{
					if (list[i].value == n)
					{
						if (numberOnly)
						{
							*numberOnly = true;
						}

						return &list[i];
					}
				}
			}

			return nullptr;
		}

		std::string NameOfValue(SimpleChoice const *list, size_t count, int32_t value)
		{
			for (size_t i = 0; i < count; i++)
			{
				if (list[i].value == value)
				{
					return list[i].name;
				}
			}

			return std::string();
		}
	}

	size_t SimpleTypeChoices(SimpleChoice const **list)
	{
		if (list)
		{
			*list = typeChoices;
		}

		return sizeof(typeChoices) / sizeof(typeChoices[0]);
	}

	size_t SimpleExtraChoices(int32_t type, SimpleChoice const **list)
	{
		SimpleChoice const *found = nullptr;
		size_t count = 0;

		switch (type)
		{
		case 2: found = weaponChoices; count = sizeof(weaponChoices) / sizeof(weaponChoices[0]); break;
		case 3: found = ammoChoices; count = sizeof(ammoChoices) / sizeof(ammoChoices[0]); break;
		case 4: found = medikitChoices; count = sizeof(medikitChoices) / sizeof(medikitChoices[0]); break;
		case 5: found = armourChoices; count = sizeof(armourChoices) / sizeof(armourChoices[0]); break;
		case 6: found = keyChoices; count = sizeof(keyChoices) / sizeof(keyChoices[0]); break;
		default: break;
		}

		if (list)
		{
			*list = found;
		}

		return count;
	}

	bool SimpleShapeGuess(std::string const &lowerName, int32_t *type, int32_t *extra)
	{
		for (ShapeRow const &row : shapeRows)
		{
			if (lowerName == row.name)
			{
				if (type)
				{
					*type = row.type;
				}

				if (extra)
				{
					*extra = row.extra;
				}

				return true;
			}
		}

		return false;
	}

	char const *SimpleObjectWords(SimpleObjectResult result)
	{
		switch (result)
		{
		case SimpleObjectResult::Done: return "done";
		case SimpleObjectResult::BadCall: return "no level or no object";
		case SimpleObjectResult::NoObject: return "the level has no object with that name";
		case SimpleObjectResult::NoHeader: return "the object has no header the editor can change";
		case SimpleObjectResult::NotPlaced: return "a module has no simple object data, so none is made on it";
		case SimpleObjectResult::CantBuild: return "the object's strategy could not be put together";
		case SimpleObjectResult::LoaderRefused: return "the game would not take the level with that object's new strategy, so that object was not changed";
		case SimpleObjectResult::LightNotPlaced: return "the object is also a module, and a placed light goes in or out only on a placed object, so no light was changed";
		case SimpleObjectResult::LightRefused: return "the placed light its Type asks for could not be put in or taken out, so no light was changed";
		case SimpleObjectResult::LightLoaderRefused: return "the game would not take the level with the placed lights put in or taken out, so no light was changed";
		}

		return "the object could not be changed";
	}

	// SimpleObject_Read, through the save's index when there is one (SaveIndex, SimpleObject_SaveAll's)
	static SimpleObjectResult ReadDraft(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, SimpleObjectDraft *out, SaveIndex *index)
	{
		if (!out)
		{
			return SimpleObjectResult::BadCall;
		}

		*out = SimpleObjectDraft();

		if (!store || !level || !id)
		{
			return SimpleObjectResult::BadCall;
		}

		Object_Chunk *const object = FindObject(level, id, index);

		if (!object)
		{
			return SimpleObjectResult::NoObject;
		}

		Object_Header_Chunk *const header = object->get_header();
		std::vector<unsigned char> head;

		if (!header || !BytesOf(store, header, &head) || head.size() < 4)
		{
			return SimpleObjectResult::NoHeader;
		}

		// the flags (FUN_004e0ed0 0x4e073f-0x4e087a)
		uint32_t const h = (uint32_t)Read32(head.data());
		uint32_t flags = (h & (kMarine | kAlien | kPredator));

		flags |= (h & kPlatformSet) == 0 ? kPlatformBits : (h & kPlatformBits);
		flags |= h & kDifficultyBits;
		out->flags = flags;
		out->mass = 50;
		out->integrity = 2;

		ObjectStrategy strategy;
		bool guess = false;

		if (StrategyOf(level, id, index, &strategy) == StrategyFound::Found)
		{
			std::vector<unsigned char> bytes;

			if (!BytesOf(store, strategy.chunk, &bytes))
			{
				bytes.assign(strategy.payload.begin(), strategy.payload.end());
			}

			int32_t const kind = bytes.size() >= kKindAt + 4 ? Read32(bytes.data() + kKindAt) : 0;

			out->strategyKind = kind;

			if ((kind == kKindSimple || kind == kKindR6Simple) && bytes.size() >= kSimpleBytes)
			{
				out->type = Read32(bytes.data() + kTypeAt);
				out->extra = Read32(bytes.data() + kExtraAt);
				out->mass = Read32(bytes.data() + kMassAt) & 0xffff;
				out->integrity = Read32(bytes.data() + kIntegrityAt) & 0xffff;
				out->explosion = (Read32(bytes.data() + kFlagsAt) >> 4) & 3;
				guess = out->type == 0 && out->extra == 0;
			}
			else if (kind != kKindLegacySimple)
			{
				// any other strategy: the defaults (inteng does not read it)
			}
		}
		else
		{
			out->flags = kMarine | kAlien | kPredator | kPc;   // 0xb800 (FUN_004e0ed0 0x4e0c9a)
			guess = true;
		}

		if (guess)
		{
			Guess(store, level, id, out, index);
		}

		return SimpleObjectResult::Done;
	}

	SimpleObjectResult SimpleObject_Read(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, SimpleObjectDraft *out)
	{
		return ReadDraft(store, level, id, out, nullptr);
	}

	namespace
	{
		// The bytes into the store only when they are not the ones it holds (OP-130a: a save that changes nothing leaves the level unchanged, so nothing asks to be saved)
		bool SetWhenOther(OpenLevelFile *store, Chunk *chunk, std::vector<unsigned char> const &bytes, bool *changed)
		{
			std::vector<unsigned char> now;

			if (BytesOf(store, chunk, &now) && now == bytes)
			{
				return true;
			}

			if (!store->SetPayload(chunk, bytes))
			{
				return false;
			}

			if (changed)
			{
				*changed = true;
			}

			return true;
		}

		// inteng's DAT_00607bd8: 100 x the level's scale (the first REBENVDT's first ENVSDSCL), 100.0 when the level has none (camera_file.h). A scale that is not above 0 or is past 1,000,000
		// (a hostile file: inteng would divide by it as it is) is taken as 1.
		double HundredTimesScale(File_Chunk *level)
		{
			double scale = 1.0;
			Chunk_With_Children *const envd = level ? dynamic_cast<Chunk_With_Children *>(level->lookup_single_child("REBENVDT")) : nullptr;
			Environment_Scale_Chunk const *const scaleChunk = envd ? dynamic_cast<Environment_Scale_Chunk const *>(envd->lookup_single_child("ENVSDSCL")) : nullptr;

			if (scaleChunk && scaleChunk->scale > 0.0 && scaleChunk->scale <= 1000000.0)
			{
				scale = scaleChunk->scale;
			}

			return 100.0 * scale;
		}

		// THE DEFAULT PLACED LIGHT of an object of Type 16 ("Placed light") that has none (FUN_004e1f90 0x4e2d09-0x4e2db6): the 15 numbers of Placed_Object_Light_Data and the count of extra
		// words (the class's +0x64 / +0x68 left 0): brightness 0x10000 (1.0), spread 0, range = __ftol(1,000,000.0 (0x5ae590) / DAT_00607bd8) (cut toward 0: 10000 at the scale 1), up colour
		// 0xffffff, down colour 0, engine flags 4 (Omni), local flags 0x50 (Runtime 0x10, No PreLight 0x40), fade up / fade down / up / down / start times 0, light type 0 (Standard), on/off
		// type 0 (Standard), flags 1 (Start on); no extra words. The stock lamps (light-closeout-frost.md, the survey): all 2047 are Type 16, all with spread 0, 1983 with local flags 0x50.
		// The range is kept to 1 .. 2^28, which the loader takes (a scale past 1,000,000 or below 1/26,843 would give one it refuses: NAMED, inteng has no limit).
		std::vector<unsigned char> DefaultPlacedLight(File_Chunk *level)
		{
			double const range = 1000000.0 / HundredTimesScale(level);
			int32_t const words[16] = { 0x10000, 0, range < 1.0 ? 1 : (range > (double)(1 << 28) ? (1 << 28) : (int32_t)range), 0xffffff, 0, 4, 0x50, 0, 0, 0, 0, 0, 0, 0, 1, 0 };
			std::vector<unsigned char> bytes(sizeof(words));

			memcpy(bytes.data(), words, sizeof(words));
			return bytes;
		}

		// Whether the object has a strategy, and its kind (the first AVPSTRAT's, from the store's bytes when an edit changed them; 0 when it is too short to hold one)
		bool StrategyKindNow(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, int32_t *kind, SaveIndex *index)
		{
			ObjectStrategy strategy;

			*kind = 0;

			if (StrategyOf(level, id, index, &strategy) != StrategyFound::Found)
			{
				return false;
			}

			std::vector<unsigned char> bytes;

			if (!BytesOf(store, strategy.chunk, &bytes))
			{
				bytes.assign(strategy.payload.begin(), strategy.payload.end());
			}

			*kind = bytes.size() >= kKindAt + 4 ? Read32(bytes.data() + kKindAt) : 0;
			return true;
		}

		// Whether the save writes the object's strategy: WriteObject's "WHICH OBJECTS' STRATEGY THE EDIT WRITES" says which kinds and why
		bool WritesStrategy(bool have, int32_t kind)
		{
			return !have || kind == kKindSimple || kind == kKindR6Simple || kind == kKindLegacySimple || kind == 2000 || kind == 2001 || kind == 2002;
		}

		// Of those, the ones given a NEW simple object in place of what they have (none, a 53, a 2000 to 2002): the step that makes the whole level again (AssignStrategy)
		bool MakesNewStrategy(bool have, int32_t kind)
		{
			return WritesStrategy(have, kind) && (!have || (kind != kKindSimple && kind != kKindR6Simple));
		}

		// AssignStrategy's answer as the save gives it
		SimpleObjectResult FromAssign(ObjectEditResult made)
		{
			return made == ObjectEditResult::LoaderRefused ? SimpleObjectResult::LoaderRefused : made == ObjectEditResult::NotPlaced ? SimpleObjectResult::NotPlaced : SimpleObjectResult::CantBuild;
		}

		// PutPlacedLight's and PutPlacedLightMany's answer as the save gives it: the light's own reason (the three Light answers of simple_object_edit.h)
		SimpleObjectResult FromLight(ObjectEditResult put)
		{
			return put == ObjectEditResult::LoaderRefused ? SimpleObjectResult::LightLoaderRefused : put == ObjectEditResult::NotPlaced ? SimpleObjectResult::LightNotPlaced : SimpleObjectResult::LightRefused;
		}

		// The lights the save's writes put in or take out, each ID once, for ONE rebuild at the save's end (SimpleObject_SaveAll, PutPlacedLightMany)
		struct LightsToPut
		{
			std::vector<PlacedLightChange> changes;
			std::set<std::array<uint8_t, 8>> ids;
		};

		// index and lights: the save's (SimpleObject_SaveAll); both null for the write of one object (SimpleObject_Write), which puts its light in or out at once
		SimpleObjectResult WriteObject(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, SimpleObjectDraft const &draft, bool *changed, SaveIndex *index, LightsToPut *lights);
	}

	SimpleObjectResult SimpleObject_Write(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, SimpleObjectDraft const &draft)
	{
		return WriteObject(store, level, id, draft, nullptr, nullptr, nullptr);
	}

	SimpleObjectResult SimpleObject_SaveAll(OpenLevelFile *store, size_t *saved, size_t *changed)
	{
		if (saved)
		{
			*saved = 0;
		}

		if (changed)
		{
			*changed = 0;
		}

		if (!store || !store->Level())
		{
			return SimpleObjectResult::BadCall;
		}

		// the placed objects by ID first: a save that rebuilds the level (a strategy made, a light put in or taken out) lets go of every chunk
		std::vector<std::array<uint8_t, 8>> ids;
		List<Object_Chunk *> objects;

		store->Level()->list_objects(&objects);

		for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
		{
			Object_Chunk *const object = each();
			std::vector<unsigned char> head;

			// placed (0x400), as the store's bytes of its header say
			if (object && BytesOf(store, object->get_header(), &head) && head.size() >= 4 && ((uint32_t)Read32(head.data()) & 0x400) != 0)
			{
				std::array<uint8_t, 8> id;

				memcpy(id.data(), &object->object_data.ID, 8);
				ids.push_back(id);
			}
		}

		// EVERY DRAFT FIRST, then every new strategy in ONE rebuild, then the writes in place, then every light put in or taken out in ONE rebuild. (Changed 2026-12-06:
		// each object with no strategy made the whole level again in its own write, 257 times on the HUD model hnpcmarine.rif, 25 s, and the editor froze for 42 s at
		// Object Placement's Exit; each object whose Type put in or took out a light did the same, 1,257 of them took 138 s.) The bytes are those of the save one
		// object at a time: each draft is still read before its own object's strategy is made (a write changes no other object's draft), AssignStrategyMany gives
		// each object the bytes AssignStrategy gives it, and PutPlacedLightMany the bytes PutPlacedLight gives it. Every object is found through the save's index
		// (SaveIndex), never by a walk of the whole level for each one.
		SaveIndex index(store);
		struct Pending
		{
			std::array<uint8_t, 8> id;
			SimpleObjectDraft draft;
			// the first of its ID to be given a new simple object: counted as changed, as its own AssignStrategy was. Its write changes the new strategy's integrity word
			// anyway (made as 2, written with its top bit on), so today this never changes the count; it keeps the count right if the new strategy's values change.
			bool madeHere;
		};

		std::vector<Pending> pending;
		std::vector<std::array<uint8_t, 8>> needs;   // the IDs given a new simple object, each once, in the objects' order
		std::set<std::array<uint8_t, 8>> needed;     // the same, to find one fast (a level may hold many thousands of objects)

		for (std::array<uint8_t, 8> const &id : ids)
		{
			SimpleObjectDraft draft;

			// the fields its load gives it (FUN_004e0ed0); an object the load can't read is passed over, as it would not be in inteng's list
			if (ReadDraft(store, store->Level(), id.data(), &draft, &index) != SimpleObjectResult::Done)
			{
				continue;
			}

			// NAMED (OP-130a (b), Bishop 11-17): an object with no strategy gets the simple object as inteng's, but its header keeps its own game-mode and difficulty bits (inteng's load gives it
			// 0xb800, so its save would drop a difficulty bit and any game mode the header did not have)
			if (draft.strategyKind == 0)
			{
				// the header's flags as the store holds them (an edit's bytes; the library's class is not made again after a payload is set)
				Object_Chunk *const object = index.Object(id.data());
				std::vector<unsigned char> head;
				uint32_t const own = object && BytesOf(store, object->get_header(), &head) && head.size() >= 4 ? (uint32_t)Read32(head.data()) : 0;
				uint32_t const kept = kMarine | kAlien | kPredator | kDifficultyBits;

				draft.flags = (draft.flags & ~kept) | (own & kept);
			}

			// whether its write would make it a new simple object, by WriteObject's own test; an ID met again (two objects of one name) is its first object again, which
			// the first meeting already gives one, so the one-at-a-time save made it only once too
			Pending one = { id, draft, false };
			int32_t kind = 0;
			bool const have = StrategyKindNow(store, store->Level(), id.data(), &kind, &index);

			if (MakesNewStrategy(have, kind) && needed.insert(id).second)
			{
				needs.push_back(id);
				one.madeHere = true;
			}

			pending.push_back(one);
		}

		// the new strategies, all in one image and one read by the game's loader. A REFUSAL OF THEM KEEPS THE OBJECTS BEFORE THE ONE REFUSED, as the save of one object
		// at a time did (it stopped at that object): the list is tried again in parts, each half the size of the last part refused, and every part the loader takes is
		// made at once, until a part of one object is refused. The writes then stop at that object. Everything taken: one rebuild, as before.
		// THE COST OF A REFUSAL (in practice only past the loader's limit: the level passing the 2^18 chunks the editor takes, past about 42,900 objects): about twice
		// log2 of the list's length tries, each one read of the level by the loader. Measured 2026-12-07 (host_placement_exit_test 5h, 58,073 objects): 13.4 s, 6 parts
		// made, 12,850 objects kept, against 0.8 s for one refused try that kept none. Kept so (2026-12-07): it does what the released editor's save did, which saved
		// up to the refused object, and the time is paid only on a save the loader refuses.
		size_t given = 0;                                     // needs[0, given) have their new strategy
		ObjectEditResult refused = ObjectEditResult::Done;    // the answer for needs[given] alone, when the loop stopped there
		size_t part = needs.size();

		while (given < needs.size())
		{
			size_t const count = part < needs.size() - given ? part : needs.size() - given;   // (min is a macro of windows.h here)
			std::vector<std::array<uint8_t, 8>> const these(needs.begin() + (std::ptrdiff_t)given, needs.begin() + (std::ptrdiff_t)(given + count));
			ObjectEditResult const made = AssignStrategyMany(store, these, kKindSimple, nullptr);

			if (made == ObjectEditResult::Done)
			{
				given += count;
			}
			else if (count == 1)
			{
				refused = made;
				break;
			}
			else
			{
				part = count / 2;
			}
		}

		std::set<std::array<uint8_t, 8>> const notGiven(needs.begin() + (std::ptrdiff_t)given, needs.end());

		// the writes: each object now has its simple object, so WriteObject changes its numbers and its header in place, as before, and lists the light its Type puts in or
		// takes out (each ID once: an ID met again is its first object again, whose light its first meeting has listed)
		LightsToPut lights;
		SimpleObjectResult stop = SimpleObjectResult::Done;   // why the writes stopped early, if they did: the save's answer once the lights below are put in

		for (Pending const &one : pending)
		{
			// the first object whose new strategy was refused (above): the writes stop there, before its write, and the objects before it are saved
			if (notGiven.count(one.id) != 0)
			{
				stop = FromAssign(refused);
				break;
			}

			bool wrote = one.madeHere;
			SimpleObjectResult const result = WriteObject(store, store->Level(), one.id.data(), one.draft, &wrote, &index, &lights);

			// a write refused: the writes stop at that object (a refused write lists no light), and the objects before it are saved
			if (result != SimpleObjectResult::Done)
			{
				stop = result;
				break;
			}

			if (saved)
			{
				(*saved)++;
			}

			if (wrote && changed)
			{
				(*changed)++;
			}
		}

		// the lights, all in one image and one read by the game's loader, each the default light (DefaultPlacedLight) as the write of one object puts in. A refusal changes
		// no light (the writes above stay, as a refused light left the objects written before it in the save of one object at a time), and the objects listed for a
		// light are not counted as saved: their save isn't whole (the editor's words say "stopped after" that many).
		// ALSO WHEN THE WRITES STOPPED EARLY (above): the objects written before the stop are saved, and the save of one object at a time had put each one's light in or
		// taken it out at its own write, before the object it stopped at. (Until 2026-12-07 a stop returned here first, and those objects kept no light change.)
		if (!lights.changes.empty())
		{
			std::vector<unsigned char> const light = DefaultPlacedLight(store->Level());
			ObjectEditResult const put = PutPlacedLightMany(store, lights.changes, light.data(), light.size());

			if (put != ObjectEditResult::Done)
			{
				if (saved)
				{
					*saved = *saved > lights.changes.size() ? *saved - lights.changes.size() : 0;
				}

				return FromLight(put);
			}
		}

		return stop;
	}

	namespace
	{
	SimpleObjectResult WriteObject(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, SimpleObjectDraft const &draft, bool *changed, SaveIndex *index, LightsToPut *lights)
	{
		if (!store || !level || !id)
		{
			return SimpleObjectResult::BadCall;
		}

		Object_Chunk *const object = FindObject(level, id, index);

		if (!object)
		{
			return SimpleObjectResult::NoObject;
		}

		Object_Header_Chunk *const header = object->get_header();
		std::vector<unsigned char> head;

		if (!header || !BytesOf(store, header, &head) || head.size() < 4)
		{
			return SimpleObjectResult::NoHeader;
		}

		// the strategy first (it may rebuild the level), so a refusal leaves everything as it was
		int32_t kind = 0;
		bool const have = StrategyKindNow(store, level, id, &kind, index);

		// WHICH OBJECTS' STRATEGY THE EDIT WRITES. inteng's load (FUN_004e0ed0 0x4e0aaf-0x4e0bc0) sets the object's +0x5c, and its save (FUN_004e1f90 0x4e2521 / 0x4e2808) writes the
		// strategy only when it is set: no strategy, a legacy 53, a simple object (62, 1003) and the other game's 2000 / 2001 / 2002 are given (or keep) a simple object; ANY OTHER strategy (a
		// door, a switch, a lift ...) is left as it is, and only the header's flags are written. OUR BUG, FIXED 2026-11-17 (Drake): it was replaced by a simple object, so Edit and OK on a door
		// made it stop being a door.
		// (WritesStrategy and MakesNewStrategy, above, hold the kinds, so SimpleObject_SaveAll picks the objects this gives a new strategy by the same test)
		if (WritesStrategy(have, kind))
		{
			if (MakesNewStrategy(have, kind))
			{
				ObjectEditResult const made = AssignStrategy(store, id, kKindSimple);

				if (made != ObjectEditResult::Done)
				{
					return FromAssign(made);
				}

				level = store->Level();

				if (changed)
				{
					*changed = true;
				}
			}

			// the simple object's numbers, in place (a 1003 too: inteng's save changes both in place, 0x4e2914)
			ObjectStrategy strategy;

			if (StrategyOf(level, id, index, &strategy) != StrategyFound::Found)
			{
				return SimpleObjectResult::CantBuild;
			}

			std::vector<unsigned char> bytes;

			if (!BytesOf(store, strategy.chunk, &bytes))
			{
				bytes.assign(strategy.payload.begin(), strategy.payload.end());
			}

			int32_t const nowKind = bytes.size() >= kKindAt + 4 ? Read32(bytes.data() + kKindAt) : 0;

			if (bytes.size() < kSimpleBytes || (nowKind != kKindSimple && nowKind != kKindR6Simple))
			{
				return SimpleObjectResult::CantBuild;
			}

			Write32(bytes.data() + kTypeAt, draft.type);
			Write32(bytes.data() + kExtraAt, draft.extra);
			Write32(bytes.data() + kMassAt, draft.mass & 0xffff);
			Write32(bytes.data() + kIntegrityAt, (int32_t)(((uint32_t)draft.integrity & 0xffff) | 0x80000000u));

			int32_t flagsWord = Read32(bytes.data() + kFlagsAt) & ~0x30;

			if (draft.explosion > 0 && draft.explosion < 4)
			{
				flagsWord |= draft.explosion << 4;
			}

			Write32(bytes.data() + kFlagsAt, flagsWord);

			if (!SetWhenOther(store, strategy.chunk, bytes, changed))
			{
				return SimpleObjectResult::CantBuild;
			}
		}

		// the header's flags: the window's six bits and the three platform bits, and "platform load set" on
		Object_Chunk *const again = FindObject(level, id, index);
		Object_Header_Chunk *const header2 = again ? again->get_header() : nullptr;

		if (!header2 || !BytesOf(store, header2, &head) || head.size() < 4)
		{
			return SimpleObjectResult::NoHeader;
		}

		uint32_t h = (uint32_t)Read32(head.data());

		h = (h & ~kWriteBits) | (draft.flags & kWriteBits) | kPlatformSet;
		Write32(head.data(), (int32_t)h);

		if (!SetWhenOther(store, header2, head, changed))
		{
			return SimpleObjectResult::NoHeader;
		}

		// THE PLACED LIGHT BY THE TYPE (FUN_004e1f90 0x4e2cd5-0x4e2dd8, after the header, whatever the strategy is; AvP only: FUN_0057aa00(0)): Type 16 ("Placed light", the object's +0x44) and no
		// PLOBJLIT: the default one is made (DefaultPlacedLight), the object's last child; any other Type and a PLOBJLIT: it is deleted. (light-closeout-frost.md TB-L2: the second way inteng
		// makes a light; Edit > Type "Placed light", then Exit or Save.)
		// In the save (lights not null) the change is listed for its one rebuild at the end, and counted here as the write of one object counts it.
		Object_Chunk *const lit = FindObject(store->Level(), id, index);
		bool const hasLight = lit && lit->lookup_single_child("PLOBJLIT") != nullptr;

		if ((draft.type == kTypePlacedLight) != hasLight && lights)
		{
			std::array<uint8_t, 8> key;

			memcpy(key.data(), id, 8);

			if (lights->ids.insert(key).second)
			{
				PlacedLightChange const change = { key, draft.type == kTypePlacedLight };

				lights->changes.push_back(change);

				if (changed)
				{
					*changed = true;
				}
			}
		}
		else if ((draft.type == kTypePlacedLight) != hasLight)
		{
			std::vector<unsigned char> const light = DefaultPlacedLight(store->Level());
			ObjectEditResult const put = draft.type == kTypePlacedLight ? PutPlacedLight(store, id, light.data(), light.size()) : PutPlacedLight(store, id, nullptr, 0);

			if (put != ObjectEditResult::Done)
			{
				return FromLight(put);
			}

			if (changed)
			{
				*changed = true;
			}
		}

		return SimpleObjectResult::Done;
	}
	}

	bool SimpleEdit_Begin(OpenLevelFile *store, File_Chunk *level, uint8_t const *id, SimpleObjectEdit *edit)
	{
		if (!edit)
		{
			return false;
		}

		*edit = SimpleObjectEdit();

		if (SimpleObject_Read(store, level, id, &edit->draft) != SimpleObjectResult::Done)
		{
			return false;
		}

		memcpy(edit->id, id, 8);
		edit->massText = std::to_string(edit->draft.mass);
		edit->integrityText = std::to_string(edit->draft.integrity);
		edit->open = true;
		return true;
	}

	SimpleLayout SimpleEdit_LayoutFor(int32_t type)
	{
		SimpleLayout layout;
		SimpleChoice const *list = nullptr;
		size_t const n = SimpleExtraChoices(type, &list);

		layout.extra = n > 0;

		for (size_t i = 0; i < n; i++)
		{
			layout.extraChoices.push_back(list[i].name);
		}

		layout.mass = ShowsMass(type);
		return layout;
	}

	bool SimpleEdit_TypeOfWord(std::string const &word, int32_t *type)
	{
		SimpleChoice const *list = nullptr;
		size_t const types = SimpleTypeChoices(&list);
		SimpleChoice const *const found = word.empty() ? nullptr : FindChoice(list, types, word, nullptr);

		if (found && type)
		{
			*type = found->value;
		}

		return found != nullptr;
	}

	int SimpleEdit_ExtraRow(int32_t type, int32_t extra)
	{
		SimpleChoice const *list = nullptr;
		size_t const n = SimpleExtraChoices(type, &list);

		for (size_t i = 0; i < n; i++)
		{
			if (list[i].value == extra)
			{
				return (int)i;
			}
		}

		return -1;
	}

	void SimpleEdit_Items(SimpleObjectEdit const &edit, std::string *title, std::vector<SimpleFormItem> *items)
	{
		if (title)
		{
			*title = "Edit object properties";
		}

		if (!items)
		{
			return;
		}

		items->clear();

		SimpleFormItem item;
		SimpleChoice const *list = nullptr;
		size_t const types = SimpleTypeChoices(&list);

		item.label = "Type of Object";
		item.value = NameOfValue(list, types, edit.draft.type);
		item.kind = 2;

		for (size_t i = 0; i < types; i++)
		{
			item.choices.push_back(list[i].name);
		}

		items->push_back(item);

		SimpleLayout const layout = SimpleEdit_LayoutFor(edit.draft.type);

		if (layout.extra)
		{
			size_t const extras = SimpleExtraChoices(edit.draft.type, &list);

			item = SimpleFormItem();
			item.label = "Enter type";   // the DLL sets this caption on the list's label (FUN_10004520 0x100045f1)
			item.value = NameOfValue(list, extras, edit.draft.extra);
			item.kind = 2;
			item.choices = layout.extraChoices;
			items->push_back(item);
		}

		if (layout.mass)
		{
			item = SimpleFormItem();
			item.label = "Mass (x100g)";
			item.value = edit.massText;
			item.kind = 0;
			items->push_back(item);
			item.label = "Integrity";
			item.value = edit.integrityText;
			items->push_back(item);
		}

		struct Check { char const *label; uint32_t bit; bool notBit; };
		Check const checks[] =
		{
			{ "Marine", kMarine, false }, { "Alien", kAlien, false }, { "Predator", kPredator, false },
			{ "Easy", kNotEasy, true }, { "Medium", kNotMedium, true }, { "Hard", kNotHard, true },
		};

		for (Check const &one : checks)
		{
			bool const on = one.notBit ? (edit.draft.flags & one.bit) == 0 : (edit.draft.flags & one.bit) != 0;

			item = SimpleFormItem();
			item.label = one.label;
			item.value = on ? "y" : "n";
			item.kind = 1;
			items->push_back(item);
		}

		item = SimpleFormItem();
		item.label = "Explosion";
		item.value = NameOfValue(explosionChoices, 4, edit.draft.explosion);
		item.kind = 3;

		for (SimpleChoice const &one : explosionChoices)
		{
			item.choices.push_back(one.name);
		}

		items->push_back(item);
	}

	SimpleAnswer SimpleEdit_Answer(OpenLevelFile *store, File_Chunk *level, SimpleObjectEdit *edit, std::vector<std::string> const &values, std::string *words)
	{
		if (words)
		{
			words->clear();
		}

		if (!edit || !edit->open)
		{
			return SimpleAnswer::Failed;
		}

		SimpleObjectDraft next = edit->draft;
		size_t at = 0;

		auto take = [&](std::string *text)
		{
			*text = at < values.size() ? values[at] : std::string();
			at++;

			if (text->size() > 63)
			{
				text->resize(63);
			}
		};

		std::string typed;

		take(&typed);

		int32_t pickedType = 0;

		if (SimpleEdit_TypeOfWord(typed, &pickedType))
		{
			next.type = pickedType;
		}

		// what the window shows is what the picked type shows: the list headed "Enter type" and the number boxes
		SimpleLayout const layout = SimpleEdit_LayoutFor(next.type);
		SimpleChoice const *list = nullptr;

		if (layout.extra)
		{
			size_t const extras = SimpleExtraChoices(next.type, &list);

			take(&typed);

			SimpleChoice const *const picked = typed.empty() ? nullptr : FindChoice(list, extras, typed, nullptr);

			if (picked)
			{
				next.extra = picked->value;
			}
		}

		std::string mass = edit->massText, integrity = edit->integrityText;

		if (layout.mass)
		{
			take(&mass);
			take(&integrity);
		}

		uint32_t const bits[6] = { kMarine, kAlien, kPredator, kNotEasy, kNotMedium, kNotHard };

		for (int i = 0; i < 6; i++)
		{
			std::string one;

			take(&one);

			bool const on = !one.empty() && (one[0] == 'y' || one[0] == 'Y');
			bool const notBit = i >= 3;

			if (notBit ? !on : on)
			{
				next.flags |= bits[i];
			}
			else
			{
				next.flags &= ~bits[i];
			}
		}

		take(&typed);

		SimpleChoice const *const picked = typed.empty() ? nullptr : FindChoice(explosionChoices, 4, typed, nullptr);

		if (picked)
		{
			next.explosion = picked->value;
		}

		edit->massText = mass;
		edit->integrityText = integrity;
		edit->draft = next;

		// OK: the numbers (FUN_10005ae0). A text that is no number leaves the type's number (the function's own parameter).
		if (layout.mass)
		{
			int32_t const m = NumberOr(mass, next.type);

			if ((uint32_t)m != ((uint32_t)m & 0xffff))
			{
				if (words)
				{
					*words = "Mass value too big (>65535)\n";
				}

				return SimpleAnswer::Message;
			}

			int32_t const g = NumberOr(integrity, next.type);

			if ((uint32_t)g != ((uint32_t)g & 0xffff))
			{
				if (words)
				{
					*words = "Integrity value too big (>65535)\n";
				}

				return SimpleAnswer::Message;
			}

			next.mass = m;
			next.integrity = g;
			edit->draft = next;
		}

		SimpleObjectResult const written = SimpleObject_Write(store, level, edit->id, next);

		if (written != SimpleObjectResult::Done)
		{
			if (words)
			{
				*words = SimpleObjectWords(written);
			}

			return SimpleAnswer::Failed;
		}

		edit->open = false;
		return SimpleAnswer::Done;
	}
}
