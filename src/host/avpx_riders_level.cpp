// See avpx_riders.h: the track objects that carry their riders in the OPEN level: what the game accepts (its own three rules, AvPxRules, in its TakeRide's
// order), and the records read and written through the game's own loader (OpenLevelFile), apart from avpx_riders.cpp's bytes so its unit test needs no level,
// no chunk library and no game. Written 2026-12-02 by Melanikus (Vasquez), on avpx_rain_level.cpp's pattern, for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".

#include "avpx_riders.h"

#include <string.h>

#include "avpx_data.h"
#include "avpx_data_rules.h"    // the game's own rules on an AVPXRIDE record: RideRecordWhy, RideObjectWhy, RideTrackWhy (Drake's MUST 2: one rule set)
#include "chunk_object.hpp"     // Object_Chunk, OBJECT_FLAG_PLACED_OBJECT, OBJECT_FLAG_MODULE_OBJECT
#include "chunk_object_name.hpp"   // OBJECT_NAME_BYTES: an object's name field, as RideObjectWhy reads it
#include "level_file.h"         // OpenLevelFile: BuildLevel, ReplaceLevel, Generation
#include "level_store.h"        // LevelStore: the strategy's bytes as the editor holds them now
#include "mishchnk.hpp"         // File_Chunk::list_objects
#include "object_key.h"         // an object's key: its ID, or the editor's own key when its ID is 0 or another object's too
#include "strategy_edit.h"      // LookUpStrategyBytes
#include "strategy_lookup.h"    // FindStrategyOfObject: an object's own strategy chunk
#include "track_edit.h"         // TrackExists, TrackLoad
#include "track_play_game.h"    // TrackPlay_RideTrack: the game's track as it makes it, and its rule on it

extern double local_scale;   // the game's (chunk_load.cpp): the level's scale, the world's units the file's times it, as the game makes a track

namespace host
{
	namespace
	{
		// The object a key names (object_key.h: an editor key, the one object it stands for; an ID, the first object with it)
		Object_Chunk *RideObjectChunk(OpenLevelFile *file, uint8_t const *id)
		{
			return ObjectKey_FindOrFirst(file->Level(), id);
		}

		// The object's OWN strategy kind, as the editor holds it now (the third number of the AVPSTRAT's bytes, after the index and the spare); -1 for
		// none. Read from that object's own strategy chunk, as the game's deal_with_placed_object reads it: until 2026-12-14 it was looked up by the
		// object's ID, which gave the strategy of the FIRST object with that ID, another object's when two share a name
		int32_t RideStrategyKind(OpenLevelFile *file, Object_Chunk *object)
		{
			LevelStore const store(file);
			ObjectStrategy strategy;
			std::vector<unsigned char> held;

			if (FindStrategyOfObject(object, &strategy) != StrategyFound::Found || !store.PayloadOf(strategy.chunk, &held) || held.size() < 12)
			{
				return -1;
			}

			int32_t kind;

			memcpy(&kind, held.data() + 8, sizeof(kind));
			return kind;
		}

		// A placed object, not a module, whose strategy is a Track Object (the game's deal_with_placed_object sends kinds 72 and 80 to add_trackobject)
		bool RideTrackStrategy(OpenLevelFile *file, Object_Chunk *object)
		{
			int const flags = object && object->get_header() ? object->get_header()->flags : 0;
			int32_t const kind = object ? RideStrategyKind(file, object) : -1;

			return (flags & OBJECT_FLAG_PLACED_OBJECT) && !(flags & OBJECT_FLAG_MODULE_OBJECT) && (kind == kRideTrackKind || kind == kRideTrackDestructKind);
		}

		RideObject RideObjectOfChunk(Object_Chunk *object)
		{
			RideObject o;

			o.index = object->object_data.index_num;
			o.name.assign(object->object_data.o_name, strnlen(object->object_data.o_name, sizeof(object->object_data.o_name)));
			return o;
		}

		// WHAT THE GAME ACCEPTS, as its TakeRide decides it (projload.cpp), record by record in the file's order: the records it keeps, and for each one it leaves
		// out that names a number, the game's own words
		struct RideGame
		{
			std::vector<RideObject> accepted;
			std::vector<std::pair<int32_t, std::string>> leftOut;   // the number a record names, and why the game leaves it out
		};

		void RideGameOf(OpenLevelFile *file, std::vector<char> const &image, RideGame *out)
		{
			*out = RideGame();

			AvpxBlock block;

			if (!AvpxData_FromImage(image, &block) || block.damaged)
			{
				return;   // the game reads no ride from a block it can't walk
			}

			std::vector<int> indices;   // the numbers accepted so far, for the game's "named by an earlier record already"
			List<Object_Chunk *> objects;

			file->Level()->list_objects(&objects);

			for (AvpxRecord const &record : block.records)
			{
				if (record.kind != "AVPXRIDE")
				{
					continue;
				}

				// phase 1, the record alone: its version and its body after the 12-byte heading, as the game's walk hands them over (RideRecordWhy reads the
				// body only once its size is the 72 it must be)
				std::vector<char> const &b = record.bytes;
				int version = 0;

				if (b.size() >= 16)
				{
					memcpy(&version, b.data() + 12, sizeof(version));
				}

				AvPxRules::RideRecord ride;
				std::string why = AvPxRules::RideRecordWhy(version, b.data() + 12, (int)(b.size() - 12), (int)out->accepted.size(), (int)kRideMostRecords,
					kRideMostIndex, indices, &ride);

				if (!why.empty())
				{
					int32_t index = -1;

					if (b.size() == kRideRecordBytes)
					{
						memcpy(&index, b.data() + 16, sizeof(index));
					}

					out->leftOut.push_back(std::make_pair(index, why));
					continue;
				}

				// phase 2, the object with that number, the first in the level's own list
				Object_Chunk *object = nullptr;

				for (LIF<Object_Chunk *> each(&objects); !each.done() && !object; each.next())
				{
					if (each() && each()->object_data.index_num == ride.index)
					{
						object = each();
					}
				}

				uint8_t const *const id = object ? (uint8_t const *)&object->object_data.ID : nullptr;
				bool const isTrackObject = object && TrackExists(file, id) && RideTrackStrategy(file, object);
				bool made = false;
				std::string trackWhy;

				if (isTrackObject)
				{
					TrackLoaded loaded;

					if (TrackLoad(file, id, &loaded) == TrackEditResult::Done && loaded.had)
					{
						TrackPlay_RideTrack(loaded.track, local_scale, &made, &trackWhy);   // phase 3's numbers, as the game makes the track
					}
				}

				why = AvPxRules::RideObjectWhy(ride, object != nullptr, isTrackObject, object ? object->object_data.o_name : "", OBJECT_NAME_BYTES, made);

				if (why.empty() && !trackWhy.empty())
				{
					why = AvPxRules::RideNamed(ride) + ": " + trackWhy;   // phase 3, its track
				}

				if (!why.empty())
				{
					out->leftOut.push_back(std::make_pair(ride.index, why));
					continue;
				}

				RideObject o;

				o.index = ride.index;
				o.name = ride.name;
				out->accepted.push_back(o);
				indices.push_back(ride.index);
			}
		}

		// The open level's image, its records as read, and what the game accepts; false (with the result) when it can't be read
		RideResult RideLevel(OpenLevelFile *file, std::vector<char> *image, RideRead *read, RideGame *game, std::string *why)
		{
			AvpxDataResult const got = AvpxData_LevelImage(file, image);

			if (got == AvpxDataResult::NothingOpen)
			{
				return RideResult::NothingOpen;
			}

			if (got != AvpxDataResult::Done)
			{
				*why = "the level can't be put together from its bytes";
				return RideResult::CantRead;
			}

			if (!RideObjects_FromImage(*image, read) || read->damaged)
			{
				*why = read->damage;
				return RideResult::CantRead;
			}

			if (read->containers > 1)
			{
				return RideResult::TwoContainers;
			}

			RideGameOf(file, *image, game);
			return RideResult::Done;
		}

		// The level with its records naming these objects (nothing written when they are the ones read)
		RideResult RideWrite(OpenLevelFile *file, std::vector<char> const &image, RideRead const &read, std::vector<RideObject> const &objects, std::string *why)
		{
			bool same = objects.size() == read.objects.size();

			for (size_t i = 0; same && i < objects.size(); i++)
			{
				same = objects[i].index == read.objects[i].index && objects[i].name == read.objects[i].name;
			}

			if (same)
			{
				return RideResult::Done;
			}

			std::vector<char> made;
			RideResult const built = RideObjects_ToImage(image, objects, &made, why);

			if (built != RideResult::Done)
			{
				return built;
			}

			switch (AvpxData_PutLevel(file, image, made))
			{
				case AvpxDataResult::Done: return RideResult::Done;
				case AvpxDataResult::NothingOpen: return RideResult::NothingOpen;
				case AvpxDataResult::LoaderRefused: return RideResult::LoaderRefused;
				default: return RideResult::CantRead;
			}
		}

		// What the game accepts in the open level, kept until the level changes (the info lines ask every frame): the open level, its loaded level, its Generation
		RideGame const &RideGameNow(OpenLevelFile *file)
		{
			static OpenLevelFile const *readFile = nullptr;
			static File_Chunk const *readLevel = nullptr;
			static unsigned readGeneration = 0;
			static RideGame game;

			if (file != readFile || file->Level() != readLevel || file->Generation() != readGeneration)
			{
				std::vector<char> image;
				RideRead read;
				std::string why;

				game = RideGame();

				if (RideLevel(file, &image, &read, &game, &why) != RideResult::Done)
				{
					game = RideGame();   // a level whose AvPx data can't be read: the editor knows of no ride
				}

				readFile = file;
				readLevel = file->Level();
				readGeneration = file->Generation();
			}

			return game;
		}

		bool RideAccepted(RideGame const &game, RideObject const &object)
		{
			for (RideObject const &a : game.accepted)
			{
				if (a.index == object.index && a.name == object.name)
				{
					return true;
				}
			}

			return false;
		}
	}

	bool RideObject_Of(OpenLevelFile *file, uint8_t const *id, RideObject *out)
	{
		if (!file || !file->Level() || !id)
		{
			return false;
		}

		Object_Chunk *const object = RideObjectChunk(file, id);

		if (!object)
		{
			return false;
		}

		RideObject const o = RideObjectOfChunk(object);

		if (!RideObject_Usable(o))
		{
			return false;
		}

		*out = o;
		return true;
	}

	bool RideObject_OfTrackStrategy(OpenLevelFile *file, uint8_t const *id, RideObject *out, bool *hasTrack)
	{
		*hasTrack = false;

		if (!file || !file->Level() || !id)
		{
			return false;
		}

		Object_Chunk *const object = RideObjectChunk(file, id);

		if (!object || !object->get_header() || !RideTrackStrategy(file, object))
		{
			return false;
		}

		RideObject const o = RideObjectOfChunk(object);

		if (!RideObject_Usable(o))
		{
			return false;
		}

		*hasTrack = TrackExists(file, id);
		*out = o;
		return true;
	}

	RideState Ride_StateOf(OpenLevelFile *file, uint8_t const *id)
	{
		RideState state;

		if (!file || !file->Level() || !id)
		{
			return state;
		}

		RideObject object;
		bool hasTrack = false;

		state.offered = RideObject_OfTrackStrategy(file, id, &object, &hasTrack);

		if (!state.offered && !RideObject_Of(file, id, &object))
		{
			return state;
		}

		RideGame const &game = RideGameNow(file);

		state.carries = RideAccepted(game, object);

		// the game's own words for a record naming its number that it leaves out (none when it carries: a later one is only a second record)
		for (size_t i = 0; !state.carries && i < game.leftOut.size(); i++)
		{
			if (game.leftOut[i].first == object.index)
			{
				state.note = game.leftOut[i].second;
				break;
			}
		}

		return state;
	}

	size_t Ride_AcceptedCount(OpenLevelFile *file, int32_t notIndex)
	{
		if (!file || !file->Level())
		{
			return 0;
		}

		size_t count = 0;

		for (RideObject const &a : RideGameNow(file).accepted)
		{
			count += a.index != notIndex ? 1 : 0;
		}

		return count;
	}

	RideResult Ride_Set(OpenLevelFile *file, uint8_t const *id, bool carries, std::string *why)
	{
		why->clear();

		if (!file || !file->Level() || !id)
		{
			return RideResult::NothingOpen;
		}

		RideObject object;
		bool hasTrack = false;

		if (!RideObject_OfTrackStrategy(file, id, &object, &hasTrack) || (carries && !hasTrack))
		{
			return RideResult::NotATrackObject;
		}

		std::vector<char> image;
		RideRead read;
		RideGame game;
		RideResult const got = RideLevel(file, &image, &read, &game, why);

		if (got != RideResult::Done)
		{
			return got;
		}

		size_t others = 0;

		for (RideObject const &a : game.accepted)
		{
			others += a.index != object.index ? 1 : 0;
		}

		bool full = false;
		std::vector<RideObject> const objects = RideObjects_Set(read.objects, object, carries, others, &full);

		if (full)
		{
			return RideResult::TooMany;
		}

		return RideWrite(file, image, read, objects, why);
	}

	void Ride_AfterRename(OpenLevelFile *file, RideObject const &before, uint8_t const *newId, std::string *words)
	{
		words->clear();

		std::vector<char> image;
		RideRead read;
		RideGame game;
		std::string why;

		if (!file || !file->Level() || RideLevel(file, &image, &read, &game, &why) != RideResult::Done || read.objects.empty())
		{
			return;   // no record to follow
		}

		RideObject after;

		after.index = before.index;

		if (!RideObject_Of(file, newId, &after))
		{
			after.name.clear();   // a name no record holds: the records go (RideObjects_Renamed)
		}

		bool dropped = false;
		std::vector<RideObject> const objects = RideObjects_Renamed(read.objects, before.index, before.name, after.name, &dropped);
		RideResult const written = RideWrite(file, image, read, objects, &why);

		if (written != RideResult::Done)
		{
			*words = std::string("; its riders record (AvPx) could not follow: ") + RideWords(written);
		}
		else if (dropped)
		{
			*words = "; its riders record (AvPx) went: no record holds that name";
		}
		else if (objects.size() == read.objects.size() && !objects.empty())
		{
			for (size_t i = 0; i < objects.size(); i++)
			{
				if (objects[i].name != read.objects[i].name)
				{
					*words = "; its riders record (AvPx) follows the new name";
					break;
				}
			}
		}
	}

	void Ride_AfterDelete(OpenLevelFile *file, RideObject const &before, std::string *words)
	{
		words->clear();

		std::vector<char> image;
		RideRead read;
		RideGame game;
		std::string why;

		if (!file || !file->Level() || RideLevel(file, &image, &read, &game, &why) != RideResult::Done)
		{
			return;
		}

		std::vector<RideObject> const objects = RideObjects_Deleted(read.objects, before.index, before.name);

		if (objects.size() == read.objects.size())
		{
			return;   // it had no record
		}

		RideResult const written = RideWrite(file, image, read, objects, &why);

		*words = written == RideResult::Done ? std::string("; its riders record (AvPx) went with it")
		                                     : std::string("; its riders record (AvPx) could not go: ") + RideWords(written);
	}

	void Ride_AfterCopy(OpenLevelFile *file, uint8_t const *originalId, uint8_t const *copyId, std::string *words)
	{
		words->clear();

		RideObject original;

		if (!file || !file->Level() || !RideObject_Of(file, originalId, &original) || !RideAccepted(RideGameNow(file), original))
		{
			return;   // the original doesn't carry: neither does its copy
		}

		RideObject copy;
		bool hasTrack = false;

		if (!RideObject_OfTrackStrategy(file, copyId, &copy, &hasTrack) || !hasTrack)
		{
			*words = "; the copy carries no riders (AvPx): it isn't a track object with its track";
			return;
		}

		std::vector<char> image;
		RideRead read;
		RideGame game;
		std::string why;

		if (RideLevel(file, &image, &read, &game, &why) != RideResult::Done)
		{
			*words = "; the copy carries no riders (AvPx): the level's AvPx data can't be read";
			return;
		}

		bool full = false;
		std::vector<RideObject> const objects = RideObjects_Copied(read.objects, copy, game.accepted.size(), &full);

		if (full)
		{
			*words = "; the copy carries no riders (AvPx): AvPx takes at most 32 track objects that carry riders";
			return;
		}

		RideResult const written = RideWrite(file, image, read, objects, &why);

		*words = written == RideResult::Done ? std::string("; the copy carries riders too (AvPx)")
		                                     : std::string("; the copy carries no riders (AvPx): ") + RideWords(written);
	}

	void Ride_TrackRead(OpenLevelFile *file, uint8_t const *id, bool *offered, bool *carries)
	{
		RideState const state = Ride_StateOf(file, id);

		*offered = state.offered;
		*carries = state.carries;
	}

	bool Ride_TrackWrite(OpenLevelFile *file, uint8_t const *id, bool carries, std::string *why)
	{
		std::string more;
		RideResult const result = Ride_Set(file, id, carries, &more);

		*why = result == RideResult::Done ? std::string() : std::string(RideWords(result)) + (more.empty() ? "" : ": " + more);
		return result == RideResult::Done;
	}
}
