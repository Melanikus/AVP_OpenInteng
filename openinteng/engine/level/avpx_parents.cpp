// avpx_parents.cpp: SET PARENT (AvPx), the editor's side (avpx_parents.h says what and why). Written 2026-12-08 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "avpx_parents.h"

#include <stdlib.h>
#include <string.h>

#include <algorithm>

#include "avpx_data.h"
#include "avpx_data_rules.h"    // the game's own rules on an AVPXPRNT item: ParentRecordWhy, ParentChainsWhy, the item's layout
#include "avpx_parent_sums.h"   // a turned parent's sums, by the game's own maths
#include "avpx_riders.h"        // RideObject_Of, RideObject_OfTrackStrategy, Ride_StateOf: an object's number and name as a record names it
#include "chunk_object.hpp"     // Object_Chunk, OBJECT_FLAG_PLACED_OBJECT, OBJECT_FLAG_MODULE_OBJECT
#include "level_file.h"         // OpenLevelFile
#include "level_store.h"        // LevelStore: the strategy's bytes as the editor holds them now
#include "light_keys.h"         // PlacedLight_Exists
#include "mishchnk.hpp"         // File_Chunk::list_objects
#include "object_key.h"         // an object's key: its ID, or the editor's own key when its ID is 0 or another object's too
#include "special_objects_edit.h"   // SpecialObjects_Read: the level's placed sounds, for a sound child
#include "strategy_edit.h"      // LookUpStrategyBytes
#include "track_edit.h"         // TrackLoad, TrackObjectPlace
#include "track_play_game.h"    // TrackPlay_PoseAtStart: the parent where the game's own track code puts it at its track's start

namespace host
{
	namespace
	{
		// the strategy kind the editor reads a simple object's Type from (strategy_fields.cpp StrategyKinds; the rule on what follows is avpx_parent_kind.h)
		int32_t const kKindSimple = 62;

		// a simple object's Type that is a data tape (simple_object_edit.cpp typeChoices)
		int32_t const kTypeDataTape = 10;

		// the AVPSTRAT's bytes after its heading: the kind is the third number, a simple object's Type the sixth (simple_object_edit.cpp kKindAt, kTypeAt)
		size_t const kStrategyKindAt = 8, kSimpleTypeAt = 20;

		size_t const kHeadingBytes = 12;   // a record's kind (8 letters) and size (4 bytes), before its body

		// The most links a level keeps: the game's kAvPxParentMost (avpx_parent.h, which needs the game's 3dc.h, so it is not included here)
		int const kMostLinks = 1024;

		// The object a key names (object_key.h): an editor key, the one object it stands for; an ID, the first object with it
		Object_Chunk *ObjectWithId(OpenLevelFile *file, uint8_t const *id)
		{
			return ObjectKey_FindOrFirst(file->Level(), id);
		}

		// The object's strategy as the editor holds it now: its kind, and a simple object's Type (-1 for none)
		void StrategyOf(OpenLevelFile *file, uint8_t const *id, int32_t *kind, int32_t *simpleType)
		{
			LevelStore const store(file);
			ObjectStrategy strategy;

			*kind = -1;
			*simpleType = -1;

			if (LookUpStrategyBytes(file->Level(), store, id, &strategy) != StrategyFound::Found || strategy.payload.size() < kStrategyKindAt + 4)
			{
				return;
			}

			memcpy(kind, strategy.payload.data() + kStrategyKindAt, 4);

			if (*kind == kKindSimple && strategy.payload.size() >= kSimpleTypeAt + 4)
			{
				memcpy(simpleType, strategy.payload.data() + kSimpleTypeAt, 4);
			}
		}

		// A name in the status words, in single quotes: never double ones, which end the status in the harness's state line (the team's rule, 11-20); a name
		// is the level's own, so a double quote in it is made a single one too
		std::string Quoted(std::string name)
		{
			for (char &c : name)
			{
				c = (c == '"') ? '\'' : c;
			}

			return "'" + name + "'";
		}

		// An AVPXPRNT record's link, read by the game's own rule (its version first); false, with *why, when the game would leave it out
		bool LinkOf(AvpxRecord const &record, std::vector<AvPxRules::ParentRecord> const &earlier, AvPxRules::ParentRecord *link, std::string *why)
		{
			if (record.bytes.size() < kHeadingBytes + 4)
			{
				*why = "an AVPXPRNT record with no version";
				return false;
			}

			int32_t version = 0;

			memcpy(&version, record.bytes.data() + kHeadingBytes, 4);
			*why = AvPxRules::ParentRecordWhy(version, record.bytes.data() + kHeadingBytes, (int)(record.bytes.size() - kHeadingBytes), (int)earlier.size(),
				kMostLinks, Object_Chunk::Max_Index_Num, earlier, link);
			return why->empty();
		}

		// THE GAME FINDS IT BY ITS LINK (added 2026-12-14 for the AvP port). A link names its child and its parent by number and name, never by ID, and the
		// game takes the FIRST object of the level with the number (projload.cpp ObjectWithIndex, in the avpx the editor builds with; the avpx after it takes,
		// of the objects with the number, the one of the kind the link wants with the link's name, AvPxRules::ObjectForRecord). The editor's storage cube
		// takes the first too (avpx_cage.cpp). So a link is written only for an object that is the first with its number, and that no other object of the
		// level has the same number and name as: every one of those ways then finds this object. False, with *why, for any other
		bool LinkFindsIt(OpenLevelFile *file, Object_Chunk *object, std::string *why)
		{
			List<Object_Chunk *> found;
			Object_Chunk *first = nullptr;
			int sameName = 0;

			if (!file || !file->Level() || !object)
			{
				*why = "that object isn't in the level now";
				return false;
			}

			file->Level()->list_objects(&found);

			for (LIF<Object_Chunk *> each(&found); !each.done(); each.next())
			{
				Object_Chunk *const one = each();

				if (!one || one->object_data.index_num != object->object_data.index_num)
				{
					continue;
				}

				first = first ? first : one;
				sameName += strncmp(one->object_data.o_name, object->object_data.o_name, sizeof(object->object_data.o_name)) == 0 ? 1 : 0;
			}

			std::string const number = "#" + std::to_string(object->object_data.index_num);

			if (first != object)
			{
				std::string const other = first ? std::string(first->object_data.o_name, strnlen(first->object_data.o_name, sizeof(first->object_data.o_name))) : "";

				*why = "a link names an object by its number, and the game takes the first object numbered " + number + ", " + Quoted(other) +
					", not this one";
				return false;
			}

			if (sameName > 1)
			{
				*why = std::to_string(sameName) + " objects are numbered " + number + " and named alike, so the game can't tell which one a link means";
				return false;
			}

			return true;
		}
	}

	bool Parents_IsTurned(int32_t const matrix[9])
	{
		int32_t const kOne = 65536, kGive = 8;

		for (int i = 0; i < 9; i++)
		{
			int32_t const want = (i == 0 || i == 4 || i == 8) ? kOne : 0;

			if (abs(matrix[i] - want) > kGive)
			{
				return true;
			}
		}

		return false;
	}

	void Parents_OffsetUnturned(int32_t const parentPlace[3], int32_t const childPlace[3], float const childQuat[4], int32_t place[3], float turn[4])
	{
		for (int i = 0; i < 3; i++)
		{
			place[i] = childPlace[i] - parentPlace[i];
		}

		for (int i = 0; i < 4; i++)
		{
			turn[i] = childQuat[i];
		}
	}

	bool Parents_Body(int32_t childIndex, std::string const &childName, int32_t parentIndex, std::string const &parentName, int32_t const place[3],
		float const turn[4], std::vector<char> *body)
	{
		int const nameBytes = AvPxRules::kParentNameBytes;

		// PARENT NONE: index AvPxRules::kParentNone and no name (its 64 bytes all zeros); any other parent has a name
		bool const none = parentIndex == AvPxRules::kParentNone;

		if (childName.empty() || (none ? !parentName.empty() : parentName.empty()) || (int)childName.size() >= nameBytes || (int)parentName.size() >= nameBytes)
		{
			return false;
		}

		int32_t const version = 1;

		body->assign((size_t)AvPxRules::kParentBodyBytes, 0);
		memcpy(body->data() + 0, &version, 4);
		memcpy(body->data() + 4, &childIndex, 4);
		memcpy(body->data() + 8, childName.data(), childName.size());
		memcpy(body->data() + 8 + nameBytes, &parentIndex, 4);
		memcpy(body->data() + 12 + nameBytes, parentName.data(), parentName.size());
		memcpy(body->data() + AvPxRules::kParentPlaceAt, place, 12);
		memcpy(body->data() + AvPxRules::kParentPlaceAt + 12, turn, 16);
		return true;
	}

	std::vector<ParentTrackObject> Parents_TrackObjects(OpenLevelFile *file)
	{
		std::vector<ParentTrackObject> out;

		if (!file || !file->Level())
		{
			return out;
		}

		List<Object_Chunk *> found;

		file->Level()->list_objects(&found);

		// each one by its key (object_key.h), never by its ID, which may be another object's too: the row picked is the object the link then names
		ObjectKeys const keys(file->Level());

		for (LIF<Object_Chunk *> each(&found); !each.done(); each.next())
		{
			Object_Chunk *const object = each();
			uint8_t key[kObjectKeyBytes];
			uint8_t const *const id = key;
			RideObject ride;
			bool hasTrack = false;

			if (!object || !keys.KeyOf(object, key) || !RideObject_OfTrackStrategy(file, id, &ride, &hasTrack))
			{
				continue;
			}

			ParentTrackObject one;

			memcpy(one.id, id, 8);
			one.index = ride.index;
			one.name = ride.name;
			one.hasTrack = hasTrack;
			one.carries = Ride_StateOf(file, id).carries;
			out.push_back(one);
		}

		std::stable_sort(out.begin(), out.end(), [](ParentTrackObject const &a, ParentTrackObject const &b)
		{
			return a.carries != b.carries ? a.carries : a.index < b.index;
		});

		return out;
	}

	std::vector<ParentChildName> Parents_Children(OpenLevelFile *file)
	{
		std::vector<ParentChildName> children;
		AvpxBlock block;

		if (!file || !file->Level() || AvpxData_Read(file, &block) != AvpxDataResult::Done || block.damaged)
		{
			return children;
		}

		std::vector<AvPxRules::ParentRecord> earlier;

		for (AvpxRecord const &record : block.records)
		{
			AvPxRules::ParentRecord link;
			std::string why;

			if (record.kind == "AVPXPRNT" && LinkOf(record, earlier, &link, &why))
			{
				earlier.push_back(link);

				ParentChildName one;

				one.index = link.childIndex;
				one.name = link.childName;
				children.push_back(one);
			}
		}

		return children;
	}

	std::vector<std::string> Parents_ChildrenOf(OpenLevelFile *file, uint8_t const *parentId)
	{
		std::vector<std::string> names;
		RideObject parent;
		AvpxBlock block;

		if (!file || !file->Level() || !parentId || !RideObject_Of(file, parentId, &parent) || AvpxData_Read(file, &block) != AvpxDataResult::Done || block.damaged)
		{
			return names;
		}

		std::vector<AvPxRules::ParentRecord> earlier;

		for (AvpxRecord const &record : block.records)
		{
			AvPxRules::ParentRecord link;
			std::string why;

			// the same reading as Parents_Children: a record the game would leave out is not a link, whoever it names
			if (record.kind == "AVPXPRNT" && LinkOf(record, earlier, &link, &why))
			{
				earlier.push_back(link);

				if (link.parentIndex == parent.index && link.parentName == parent.name)
				{
					names.push_back(link.childName);
				}
			}
		}

		return names;
	}

	std::vector<ParentRider> Parents_RidersOf(OpenLevelFile *file, uint8_t const *parentId, size_t most, size_t *more)
	{
		std::vector<ParentRider> riders;
		RideObject parent;
		AvpxBlock block;

		if (!file || !file->Level() || !parentId || !RideObject_Of(file, parentId, &parent) || AvpxData_Read(file, &block) != AvpxDataResult::Done || block.damaged)
		{
			return riders;
		}

		List<Object_Chunk *> objects;

		file->Level()->list_objects(&objects);

		ObjectKeys const keys(file->Level());
		std::vector<AvPxRules::ParentRecord> earlier;

		for (AvpxRecord const &record : block.records)
		{
			AvPxRules::ParentRecord link;
			std::string why;

			// the same reading as Parents_ChildrenOf: a record the game would leave out is not a link, whoever it names
			if (record.kind != "AVPXPRNT" || !LinkOf(record, earlier, &link, &why))
			{
				continue;
			}

			earlier.push_back(link);

			if (link.parentIndex != parent.index || link.parentName != parent.name || link.childIndex < 0)
			{
				continue;
			}

			// past the most asked for, a link is only counted: its object and its track are never read (a level may name a thousand riders of one object)
			if (riders.size() >= most)
			{
				if (more)
				{
					(*more)++;
				}

				continue;
			}

			// the child as the game finds it: the FIRST object of the level with the number (LinkFindsIt says why a link is written only for that one)
			Object_Chunk *child = nullptr;

			for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
			{
				if (each() && each()->object_data.index_num == link.childIndex)
				{
					child = each();
					break;
				}
			}

			uint8_t key[kObjectKeyBytes];

			if (!child || !keys.KeyOf(child, key))
			{
				continue;
			}

			ParentRider rider;

			memcpy(rider.id, key, 8);
			rider.name = link.childName;

			// the game's rule (avpx_parent.cpp KindOf): a track object (72, 80) or a switch that moves on its own track (52, 61, 66) with a track keeps moving on it
			{
				int32_t kind = -1, simpleType = -1;

				StrategyOf(file, key, &kind, &simpleType);

				if ((kind == 72 || kind == 80 || kind == 52 || kind == 61 || kind == 66) && TrackExists(file, key))
				{
					TrackLoaded own;

					if (TrackLoad(file, key, &own) == TrackEditResult::Done && own.had && TrackPlay_PoseAtStart(own.track, rider.ownPlace, rider.ownMatrix))
					{
						rider.ownMotion = true;
						rider.ownTrack = own.track;
						rider.ownPlaysAtStart = (own.track.flags & 0x2u) != 0;
					}
				}
			}

			for (int i = 0; i < 3; i++)
			{
				rider.place[i] = link.place[i];
			}

			for (int i = 0; i < 4; i++)
			{
				rider.turn[i] = link.turn[i];
			}

			riders.push_back(rider);
		}

		return riders;
	}

	ParentChildKind Parents_ChildKind(OpenLevelFile *file, uint8_t const *childId, std::string *words)
	{
		Object_Chunk *const object = file && file->Level() ? ObjectWithId(file, childId) : nullptr;

		if (!object)
		{
			*words = "no object of the level has that ID";
			return ParentChildKind::Never;
		}

		Object_Header_Chunk *const header = object->get_header();
		int const flags = header ? header->flags : 0;
		ParentChildFacts facts;

		facts.placed = (flags & OBJECT_FLAG_PLACED_OBJECT) != 0;
		facts.module = (flags & OBJECT_FLAG_MODULE_OBJECT) != 0;
		StrategyOf(file, childId, &facts.strategyKind, &facts.simpleType);
		facts.placedLight = PlacedLight_Exists(file, childId);
		facts.hasTrack = TrackExists(file, childId);
		return Parents_ChildKindOf(facts, words);
	}

	namespace
	{
		// A LINK'S CHILD: a placed object (its object index and name) or one of the level's placed sounds (kParentChildIsASound, named by its name alone, as
		// the game finds it: projload.cpp SoundWithName); its place in the file's units, and its own turn (a sound has none: the game moves only its place)
		struct LinkChild
		{
			int32_t index = 0;
			std::string name;
			int32_t place[3] = { 0, 0, 0 };
			float quat[4] = { 0, 0, 0, 1 };
			bool sound = false;
			std::string kindWords;
		};

		std::string Named(LinkChild const &child)
		{
			return (child.sound ? "placed sound " : "") + Quoted(child.name);
		}

		bool SameChild(AvPxRules::ParentRecord const &link, int32_t index, std::string const &name)
		{
			return link.childIndex == index && link.childName == name;
		}

		// THE LEVEL'S LINKS, written: the child's own link (if it had one) taken out, every other one kept as it is, in its place; the new one (body, an
		// AVPXPRNT item's) judged by the game's own rules against them, then put where the first link was (the write packs them all into one record there),
		// or at the end. False, with *words (`what` first), when nothing was written. The same for a link to a track object and for parent none
		bool PutLink(OpenLevelFile *file, int32_t index, std::string const &name, std::vector<char> const &body, std::string const &what, std::string *words)
		{
			AvpxBlock block;

			if (AvpxData_Read(file, &block) != AvpxDataResult::Done || block.damaged)
			{
				*words = what + "the level's AvPx data can't be read whole, so nothing is written";
				return false;
			}

			std::vector<AvpxRecord> records;
			std::vector<AvPxRules::ParentRecord> earlier;
			size_t firstLink = (size_t)-1;

			for (AvpxRecord const &record : block.records)
			{
				if (record.kind == "AVPXPRNT")
				{
					AvPxRules::ParentRecord link;
					std::string why;

					firstLink = firstLink < records.size() ? firstLink : records.size();   // (min is a macro in the game's headers)

					if (LinkOf(record, earlier, &link, &why) && SameChild(link, index, name))
					{
						continue;   // the child's own link before: replaced
					}

					if (why.empty())
					{
						earlier.push_back(link);
					}
				}

				records.push_back(record);
			}

			AvPxRules::ParentRecord made;
			AvpxRecord const record = AvpxData_Record("AVPXPRNT", body);
			std::string why;

			if (!LinkOf(record, earlier, &made, &why))
			{
				*words = what + "the game would leave the link out: " + why;
				return false;
			}

			std::vector<AvPxRules::ParentRecord> all = earlier;

			all.push_back(made);

			std::vector<std::string> const before = AvPxRules::ParentChainsWhy(earlier);
			std::vector<std::string> const chains = AvPxRules::ParentChainsWhy(all);

			if (!chains.empty() && !chains.back().empty())
			{
				*words = what + "the game would leave the link out: " + chains.back();
				return false;
			}

			// a new link can make the game leave out one it kept (it closes a loop through it, or puts a chain past the most): refused too, naming it
			for (size_t i = 0; i < earlier.size() && i < before.size() && i < chains.size(); i++)
			{
				if (before[i].empty() && !chains[i].empty())
				{
					*words = what + "the game would then leave out the link of " + AvPxRules::ParentNamed(earlier[i]) + ": " + chains[i];
					return false;
				}
			}

			records.insert(firstLink < records.size() ? records.begin() + (std::ptrdiff_t)firstLink : records.end(), record);

			if (AvpxData_Write(file, records, &why) != AvpxDataResult::Done)
			{
				*words = what + "the level wasn't changed: " + why;
				return false;
			}

			return true;
		}

		// The child made to follow the track object parentId: its link (a link it had before replaced), judged by the game's own rules, written into the level
		// the editor holds. The parent's checks, its frame and the record's write are the same for an object and a sound
		bool SetLink(OpenLevelFile *file, LinkChild const &child, uint8_t const *parentId, std::string *words)
		{
			RideObject parent;
			bool hasTrack = false;

			if (!RideObject_OfTrackStrategy(file, parentId, &parent, &hasTrack))
			{
				RideObject other;

				*words = "Set Parent (AvPx): " + (RideObject_Of(file, parentId, &other) ? Quoted(other.name) : std::string("that object")) +
					" is not a track object: a parent is a placed track object";
				return false;
			}

			if (!hasTrack)
			{
				*words = "Set Parent (AvPx): " + Quoted(parent.name) + " has no track yet (Object > Edit Track makes one)";
				return false;
			}

			// the game finds the parent by the link's number and name (LinkFindsIt)
			std::string why;

			if (!LinkFindsIt(file, ObjectWithId(file, parentId), &why))
			{
				*words = "Set Parent (AvPx): " + Quoted(parent.name) + " can't be a parent in this level: " + why;
				return false;
			}

			// THE PARENT'S FRAME: where the game's own track code puts it at its track's start
			TrackLoaded loaded;
			int32_t parentPlace[3] = {}, parentMatrix[9] = {};

			if (TrackLoad(file, parentId, &loaded) != TrackEditResult::Done || !TrackPlay_PoseAtStart(loaded.track, parentPlace, parentMatrix))
			{
				*words = "Set Parent (AvPx): where " + Quoted(parent.name) + " stands at its track's start can't be worked out";
				return false;
			}

			int32_t place[3] = {};
			float turn[4] = {};

			// an unturned parent: the two places' difference and the child's own turn, exactly; a turned one: the game's own maths (avpx_parent_sums.h), checked
			// the game's way
			if (!Parents_IsTurned(parentMatrix))
			{
				Parents_OffsetUnturned(parentPlace, child.place, child.quat, place, turn);
			}
			else if (!ParentSums_ChildInParentFrame(parentPlace, parentMatrix, child.place, child.quat, place, turn))
			{
				*words = "Set Parent (AvPx): " + Named(child) + " is too far from " + Quoted(parent.name) + " for the game to keep it bolted on exactly";
				return false;
			}

			// A SOUND HAS NO TURN: the game moves only its place (avpx_parent.cpp, Kind::Sound) and never reads the stored turn, which the game's rule still wants
			// to be a turn: none, 0 0 0 1
			if (child.sound)
			{
				turn[0] = turn[1] = turn[2] = 0.0f;
				turn[3] = 1.0f;
			}

			std::vector<char> body;

			if (!Parents_Body(child.index, child.name, parent.index, parent.name, place, turn, &body))
			{
				*words = "Set Parent (AvPx): a name can't be kept in a link (1 to 63 plain letters)";
				return false;
			}

			if (!PutLink(file, child.index, child.name, body, "Set Parent (AvPx): ", words))
			{
				return false;
			}

			*words = "Set Parent (AvPx): " + Named(child) + " (" + child.kindWords + ") follows " + Quoted(parent.name) + ", " + std::to_string(place[0]) + " " +
				std::to_string(place[1]) + " " + std::to_string(place[2]) + " from it; in the level held, saved with Mode > Save or Mode > Exit";
			return true;
		}

		// Whether the child with that index and name follows a parent in the open level; *parentName, that parent's name
		bool ParentOfLink(OpenLevelFile *file, int32_t index, std::string const &name, std::string *parentName)
		{
			AvpxBlock block;

			if (!file || !file->Level() || AvpxData_Read(file, &block) != AvpxDataResult::Done || block.damaged)
			{
				return false;
			}

			std::vector<AvPxRules::ParentRecord> earlier;

			for (AvpxRecord const &record : block.records)
			{
				AvPxRules::ParentRecord link;
				std::string why;

				if (record.kind == "AVPXPRNT" && LinkOf(record, earlier, &link, &why))
				{
					earlier.push_back(link);

					if (SameChild(link, index, name))
					{
						*parentName = link.parentName;
						return true;
					}
				}
			}

			return false;
		}

		// The child's link taken out; every other record kept as it is, in its place (a link the game would leave out too, as it is)
		bool ClearLink(OpenLevelFile *file, int32_t index, std::string const &name, std::string const &named, std::string *words)
		{
			AvpxBlock block;

			if (AvpxData_Read(file, &block) != AvpxDataResult::Done || block.damaged)
			{
				*words = "Clear Parent (AvPx): the level's AvPx data can't be read whole, so nothing is written";
				return false;
			}

			std::vector<AvpxRecord> records;
			std::vector<AvPxRules::ParentRecord> earlier;
			std::string parentName;

			for (AvpxRecord const &record : block.records)
			{
				AvPxRules::ParentRecord link;
				std::string why;

				if (record.kind == "AVPXPRNT" && LinkOf(record, earlier, &link, &why))
				{
					earlier.push_back(link);

					if (SameChild(link, index, name))
					{
						parentName = link.parentName;
						continue;
					}
				}

				records.push_back(record);
			}

			if (records.size() == block.records.size())
			{
				*words = "Clear Parent (AvPx): " + named + " follows no parent; nothing changed";
				return false;
			}

			std::string why;

			if (AvpxData_Write(file, records, &why) != AvpxDataResult::Done)
			{
				*words = "Clear Parent (AvPx): the level wasn't changed: " + why;
				return false;
			}

			*words = "Clear Parent (AvPx): " + named + " no longer follows " + Quoted(parentName) + "; it stays where it was placed; in the level held, "
				"saved with Mode > Save or Mode > Exit";
			return true;
		}
	}

	bool Parents_Set(OpenLevelFile *file, uint8_t const *childId, uint8_t const *parentId, std::string *words)
	{
		RideObject object;
		LinkChild child;

		if (!file || !file->Level())
		{
			*words = "Set Parent (AvPx): no level is open";
			return false;
		}

		if (!RideObject_Of(file, childId, &object))
		{
			*words = "Set Parent (AvPx): the object's number or name can't be kept in a link (a name of 1 to 63 plain letters)";
			return false;
		}

		child.index = object.index;
		child.name = object.name;

		if (Parents_ChildKind(file, childId, &child.kindWords) != ParentChildKind::Follows)
		{
			*words = "Set Parent (AvPx): " + Quoted(child.name) + ": " + child.kindWords;
			return false;
		}

		// the game finds the child by the link's number and name (LinkFindsIt): never a link that would move another object
		std::string why;

		if (!LinkFindsIt(file, ObjectWithId(file, childId), &why))
		{
			*words = "Set Parent (AvPx): " + Quoted(child.name) + " can't follow a parent in this level: " + why;
			return false;
		}

		if (memcmp(childId, parentId, 8) == 0)
		{
			*words = "Set Parent (AvPx): an object can't be its own parent";
			return false;
		}

		if (!TrackObjectPlace(file, childId, child.place, child.quat))
		{
			*words = "Set Parent (AvPx): " + Quoted(child.name) + "'s place can't be read";
			return false;
		}

		return SetLink(file, child, parentId, words);
	}

	bool Parents_ParentOf(OpenLevelFile *file, uint8_t const *childId, std::string *parentName)
	{
		RideObject child;

		return file && file->Level() && RideObject_Of(file, childId, &child) && ParentOfLink(file, child.index, child.name, parentName);
	}

	bool Parents_Clear(OpenLevelFile *file, uint8_t const *childId, std::string *words)
	{
		RideObject child;

		if (!file || !file->Level() || !RideObject_Of(file, childId, &child))
		{
			*words = "Clear Parent (AvPx): no placed object of the level has that ID";
			return false;
		}

		// A PREDATOR PICK-UP always keeps a link: off a trolley it goes back to parent none; with parent none already, Clear is refused (without a link Steam's AvP
		// would draw a dead data tape where AvPx would draw nothing)
		std::string word, parentName;

		if (Parents_IsPredatorPickup(file, childId, &word))
		{
			if (!ParentOfLink(file, child.index, child.name, &parentName) || parentName.empty())
			{
				*words = "Clear Parent (AvPx): " + Quoted(child.name) + " is a Predator pick-up (" + word + "): it is AvPx only and keeps its link (without one, Steam's "
					"AvP would draw a dead data tape)";
				return false;
			}

			if (!Parents_SetNone(file, childId, words))
			{
				return false;
			}

			*words = "Clear Parent (AvPx): " + Quoted(child.name) + " no longer follows " + Quoted(parentName) + "; a Predator pick-up, it is AvPx only again: AvPx places "
				"it where it stands as the level starts; in the level held, saved with Mode > Save or Mode > Exit";
			return true;
		}

		return ClearLink(file, child.index, child.name, Quoted(child.name), words);
	}

	bool Parents_IsPredatorPickup(OpenLevelFile *file, uint8_t const *childId, std::string *word)
	{
		RideObject child;
		int32_t kind = -1, simpleType = -1;

		if (!file || !file->Level() || !RideObject_Of(file, childId, &child))
		{
			return false;
		}

		StrategyOf(file, childId, &kind, &simpleType);

		if (simpleType != kTypeDataTape)
		{
			return false;
		}

		// the words the game reads (weapon_pickups.h, AvP #430: case matters, anything may follow); never the wristblade
		static char const *const kWords[] = { "WPPISTOL", "WPSPEAR", "WPCASTER", "WPDISC", "WPMEDI" };

		for (char const *one : kWords)
		{
			if (child.name.compare(0, strlen(one), one) == 0)
			{
				*word = one;
				return true;
			}
		}

		return false;
	}

	bool Parents_SetNone(OpenLevelFile *file, uint8_t const *childId, std::string *words)
	{
		RideObject child;

		if (!file || !file->Level() || !RideObject_Of(file, childId, &child))
		{
			*words = "Predator Pick-up (AvPx): the object's number or name can't be kept in a link (a name of 1 to 63 plain letters)";
			return false;
		}

		// the game finds the child by the link's number and name (LinkFindsIt): never a link that would move another object
		std::string why;

		if (!LinkFindsIt(file, ObjectWithId(file, childId), &why))
		{
			*words = "Predator Pick-up (AvPx): " + Quoted(child.name) + " can't be given a link in this level: " + why;
			return false;
		}

		// its own place and turn: where AvPx puts it as the level starts (the save keeps the file's copy of it in the storage cube)
		int32_t place[3] = {};
		float turn[4] = { 0, 0, 0, 1 };
		std::vector<char> body;

		if (!TrackObjectPlace(file, childId, place, turn))
		{
			*words = "Predator Pick-up (AvPx): " + Quoted(child.name) + "'s place can't be read";
			return false;
		}

		if (!Parents_Body(child.index, child.name, AvPxRules::kParentNone, std::string(), place, turn, &body))
		{
			*words = "Predator Pick-up (AvPx): " + Quoted(child.name) + ": a name can't be kept in a link (1 to 63 plain letters)";
			return false;
		}

		if (!PutLink(file, child.index, child.name, body, "Predator Pick-up (AvPx): ", words))
		{
			return false;
		}

		*words = "Predator Pick-up (AvPx): " + Quoted(child.name) + " is AvPx only: AvPx places it where it stands as the level starts, and Steam's AvP never "
			"draws it; in the level held, saved with Mode > Save or Mode > Exit";
		return true;
	}

	bool Parents_SoundOf(OpenLevelFile *file, size_t number, ParentSound *sound)
	{
		std::vector<SpecialObject> all;

		if (!file || !file->Level() || SpecialObjects_Read(file, &all) != SpecialResult::Done)
		{
			return false;
		}

		SpecialObject const *found = nullptr;

		for (SpecialObject const &one : all)
		{
			found = (!found && one.kind == SpecialKind::Sound && one.number == number) ? &one : found;
		}

		if (!found)
		{
			return false;
		}

		*sound = ParentSound();
		sound->name = found->name;
		sound->hasWav = !found->wav.empty();

		for (int i = 0; i < 3; i++)
		{
			sound->place[i] = found->place[i];
		}

		sound->sharing = 0;

		for (SpecialObject const &one : all)
		{
			sound->sharing += (one.kind == SpecialKind::Sound && one.name == found->name) ? 1 : 0;
		}

		return true;
	}

	bool Parents_SoundCanFollow(ParentSound const &sound, std::string *words)
	{
		// THE GAME'S OWN WAYS WITH A PLACED SOUND: it makes none of one with no sound file (object_setup.cpp), so there would be nothing to carry; and it takes
		// a link's sound by its name, the first of the level's sounds with it (projload.cpp SoundWithName), so a name two sounds share would carry the first
		if (!sound.hasWav)
		{
			*words = "Set Parent (AvPx): placed sound " + Quoted(sound.name) + " names no sound file, so the game makes no sound of it to carry";
			return false;
		}

		if (sound.sharing > 1)
		{
			*words = "Set Parent (AvPx): " + std::to_string(sound.sharing) + " placed sounds are named " + Quoted(sound.name) +
				", and the game carries only the first: give this one a name of its own first";
			return false;
		}

		return true;
	}

	bool Parents_SetSound(OpenLevelFile *file, size_t number, uint8_t const *parentId, std::string *words)
	{
		ParentSound sound;

		if (!file || !file->Level())
		{
			*words = "Set Parent (AvPx): no level is open";
			return false;
		}

		if (!Parents_SoundOf(file, number, &sound))
		{
			*words = "Set Parent (AvPx): the level has no placed sound of that number now";
			return false;
		}

		LinkChild child;

		child.index = AvPxRules::kParentChildIsASound;
		child.name = sound.name;
		child.sound = true;
		child.kindWords = "a placed sound";

		for (int i = 0; i < 3; i++)
		{
			child.place[i] = sound.place[i];
		}

		if (!Parents_SoundCanFollow(sound, words))
		{
			return false;
		}

		return SetLink(file, child, parentId, words);
	}

	bool Parents_ParentOfSound(OpenLevelFile *file, std::string const &soundName, std::string *parentName)
	{
		return !soundName.empty() && ParentOfLink(file, AvPxRules::kParentChildIsASound, soundName, parentName);
	}

	bool Parents_ClearSound(OpenLevelFile *file, std::string const &soundName, std::string *words)
	{
		if (!file || !file->Level() || soundName.empty())
		{
			*words = "Clear Parent (AvPx): no placed sound of the level has that name";
			return false;
		}

		return ClearLink(file, AvPxRules::kParentChildIsASound, soundName, "placed sound " + Quoted(soundName), words);
	}
}
