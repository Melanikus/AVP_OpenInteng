// See avpx_cage.h. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_cage.h"

#include <math.h>
#include <string.h>

#include "avpx_data_rules.h"   // the game's walk of AVPXDATA and its link rule (AvPxRules::Walk, ParentRecordWhy)
#include "avpx_parent_sums.h"
#include "chunk_shape.hpp"     // Shape_Header_Chunk::Max_File_Id_Num: the highest shape number the game's loader takes
#include "environment_chunk.hpp"   // LevelScaleWithin: the scale as the game's loader holds it

namespace host
{
	namespace
	{
		size_t const kHead = 12;                     // a chunk's name (8 bytes) and its size (4)
		double const kMostGame = 1000000.0;          // the far hierarchy's assert, game units (hmodel.cpp ProveHModel_Far)
		double const kClearGame = 100000.0;          // the cage's room from the level, game units: 100 m
		uint32_t const kModuleFlag = 0x200;          // OBJHEAD1's module flag
		uint32_t const kPlacedFlag = 0x400;          // and its placed-object flag
		int const kMostLinks = 1024;                 // the game's kAvPxParentMost (avpx_parent.h)
		int const kMostIndex = 65535;                // Object_Chunk::Max_Index_Num
		size_t const kObjectHeadLeast = 61;          // an OBJHEAD1 the cage copies: its 60 fixed bytes (flags to shape id) and at least a name's zero
		size_t const kShapeHeadLeast = 68;           // a SHPHEAD1 the cage copies: up to its version (+60) and its count of users (+64), both rewritten
		size_t const kShapeHeadRead = 60;            // a SHPHEAD1 the cage reads: its file id (+20) and its extents (+36 to +56)
		size_t const kSaidNameMost = 64;             // the most letters of a name the words say (SaidName)

		uint32_t U32(std::vector<char> const &b, size_t at)
		{
			uint32_t v = 0;

			memcpy(&v, b.data() + at, 4);
			return v;
		}

		int32_t I32(std::vector<char> const &b, size_t at)
		{
			int32_t v = 0;

			memcpy(&v, b.data() + at, 4);
			return v;
		}

		void PutI32(std::vector<char> *b, size_t at, int32_t v)
		{
			memcpy(b->data() + at, &v, 4);
		}

		struct Chunk
		{
			std::string id;
			size_t at = 0;     // its heading
			size_t size = 0;   // heading and body
		};

		// The chunks directly inside [start, end), each size checked as the loader checks it; false at a size that can't be real
		bool Children(std::vector<char> const &b, size_t start, size_t end, std::vector<Chunk> *out)
		{
			out->clear();

			for (size_t at = start; at < end;)
			{
				if (end - at < kHead)
				{
					return false;
				}

				uint32_t const size = U32(b, at + 8);

				if (size < kHead || size > end - at)
				{
					return false;
				}

				Chunk one;

				one.id.assign(b.data() + at, 8);
				one.at = at;
				one.size = size;
				out->push_back(one);
				at += size;
			}

			return true;
		}

		Chunk const *Find(std::vector<Chunk> const &list, char const *id)
		{
			for (Chunk const &c : list)
			{
				if (c.id == id)
				{
					return &c;
				}
			}

			return nullptr;
		}

		// A name field from `at` to its first zero, read no further than `end`
		std::string NameAt(std::vector<char> const &b, size_t at, size_t end)
		{
			size_t n = at;

			while (n < end && b[n])
			{
				n++;
			}

			return std::string(b.data() + at, n - at);
		}

		// A name from the file as the refusal's words say it (added 2026-12-11, Tao 3): the words go to the status line and the log, so each letter
		// that isn't a plain printable one (a space to a ~, as avpx_rain.cpp's RainNamePrintable takes) is said as a '?', so a crafted name can't
		// start a line of its own there, and at most kSaidNameMost letters are said, then "...", so a name as long as its chunk can't fill them
		std::string SaidName(std::string const &name)
		{
			std::string said;

			for (char const c : name)
			{
				if (said.size() >= kSaidNameMost)
				{
					return said + "...";
				}

				said += ((unsigned char)c >= 32 && (unsigned char)c <= 126) ? c : '?';
			}

			return said;
		}

		struct Object
		{
			Chunk ob;               // its RBOBJECT
			size_t head = 0;        // its OBJHEAD1's body
			uint32_t flags = 0;
			int32_t index = 0;
			int32_t shape = 0;
			std::string name;
			bool links = false;     // a module whose MODULEDT holds an ADJMDLEP or a VMDARRAY
			size_t track = 0;       // its OBJTRAK2's body, and its length; 0 for none
			size_t trackBytes = 0;
		};

		struct Shape
		{
			Chunk sh;
			size_t head = 0;        // its SHPHEAD1's body
			int32_t ext[6] = {};    // max x, min x, max y, min y, max z, min z (SHPHEAD1 +36)
		};

		struct Sound
		{
			size_t body = 0;
			std::string name;
			uint32_t outer = 0;     // its outer range, file units (SOUNDOB2 +16)
		};

		struct Link
		{
			AvPxRules::ParentRecord record;
			size_t place = 0;       // where the child's place is in the image (OBJHEAD1 +20 or SOUNDOB2 +0)
			size_t turn = 0;        // and its turn (OBJHEAD1 +32, x y z w), for a placed object
			size_t body = 0;        // where the link's own item body is in the image (its stored place at +140, its turn at +152)
			bool none = false;      // no parent (AvP #430): its stored place and turn are the child's own in the level
			Object const *parent = nullptr;
			Sound const *sound = nullptr;
		};

		struct Level
		{
			std::vector<Chunk> top;
			double scale = 1.0;
			std::vector<Object> objects;
			std::vector<Shape> shapes;
			std::vector<Sound> sounds;
			std::vector<size_t> generators;   // each AVPGENER's body (its place at +0)
			size_t avpxData = 0;              // the first AVPXDATA's heading, 0 for none
			std::vector<Link> links;
		};

		// The level read as far as the cage needs it. False, with *why, for an image the loader wouldn't take
		bool ReadLevel(std::vector<char> const &b, Level *level, std::string *why)
		{
			if (b.size() < kHead || memcmp(b.data(), "REBINFF2", 8) != 0 || U32(b, 8) != b.size() || !Children(b, kHead, b.size(), &level->top))
			{
				*why = "the level's bytes aren't a level the game reads";
				return false;
			}

			for (Chunk const &c : level->top)
			{
				std::vector<Chunk> kids;

				if (!Children(b, c.at + kHead, c.at + c.size, &kids) && c.id != "AVPXDATA")
				{
					continue;
				}

				if (c.id == "RBOBJECT")
				{
					Chunk const *head = Find(kids, "OBJHEAD1");

					if (!head || head->size - kHead < kObjectHeadLeast)
					{
						continue;
					}

					Object one;

					one.ob = c;
					one.head = head->at + kHead;
					one.flags = U32(b, one.head);
					one.index = I32(b, one.head + 48);
					one.shape = I32(b, one.head + 56);
					one.name = NameAt(b, one.head + 60, head->at + head->size);

					Chunk const *moduleData = Find(kids, "MODULEDT");
					std::vector<Chunk> moduleKids;

					one.links = moduleData && Children(b, moduleData->at + kHead, moduleData->at + moduleData->size, &moduleKids) &&
						(Find(moduleKids, "ADJMDLEP") || Find(moduleKids, "VMDARRAY"));

					Chunk const *track = Find(kids, "OBJTRAK2");

					if (track)
					{
						one.track = track->at + kHead;
						one.trackBytes = track->size - kHead;
					}

					level->objects.push_back(one);
				}
				else if (c.id == "REBSHAPE")
				{
					Chunk const *head = Find(kids, "SHPHEAD1");

					if (!head || head->size - kHead < kShapeHeadRead)
					{
						continue;
					}

					Shape one;

					one.sh = c;
					one.head = head->at + kHead;

					for (int i = 0; i < 6; i++)
					{
						one.ext[i] = I32(b, one.head + 36 + 4 * i);
					}

					level->shapes.push_back(one);
				}
				else if (c.id == "REBENVDT")
				{
					Chunk const *scale = Find(kids, "ENVSDSCL");

					if (scale && scale->size - kHead >= 8)
					{
						double s = 1.0;

						memcpy(&s, b.data() + scale->at + kHead, 8);
						// as the game's loader holds it: a real number above 0 from 1/16 to 16, and any other refuses the level there, so 1 here
						// (changed 2026-12-12: it kept 0.5 to 1 only, the loader's old limit)
						double const held = LevelScaleWithin(s);

						level->scale = (IsRealNumber(held) && held > 0.0) ? held : 1.0;
					}

					Chunk const *special = Find(kids, "SPECLOBJ");
					std::vector<Chunk> specials;

					if (special && Children(b, special->at + kHead, special->at + special->size, &specials))
					{
						for (Chunk const &s : specials)
						{
							if (s.id == "SOUNDOB2" && s.size - kHead >= 41)
							{
								Sound one;

								one.body = s.at + kHead;
								one.name = NameAt(b, one.body + 40, s.at + s.size);
								one.outer = U32(b, one.body + 16);
								level->sounds.push_back(one);
							}
							else if (s.id == "AVPGENER" && s.size - kHead >= 12)
							{
								level->generators.push_back(s.at + kHead);
							}
						}
					}
				}
				else if (c.id == "AVPXDATA" && !level->avpxData)
				{
					level->avpxData = c.at;
				}
			}

			// THE LINKS, as the game reads them (its walk and its link rule): each child found by its index and name (a placed object that isn't a module)
			// or its name (a placed sound), each parent a placed track object by its index and name. A link the game would leave out is left out here
			if (level->avpxData)
			{
				Chunk data;

				for (Chunk const &c : level->top)
				{
					if (c.at == level->avpxData)
					{
						data = c;
					}
				}

				std::vector<AvPxRules::ParentRecord> earlier;

				for (AvPxRules::Found const &found : AvPxRules::Walk(b.data() + data.at + kHead, (int)(data.size - kHead)))
				{
					if (found.kind != 'P' || found.item == 0)
					{
						continue;
					}

					Link link;

					if (!AvPxRules::ParentRecordWhy(found.version, found.body, found.bytes, (int)earlier.size(), kMostLinks, kMostIndex, earlier, &link.record).empty())
					{
						continue;
					}

					earlier.push_back(link.record);
					link.body = (size_t)(found.body - b.data());   // the walk's bodies are inside the image it was given
					link.none = link.record.parentIndex == AvPxRules::kParentNone;

					// the first object with the parent's index, as the game's ObjectWithIndex (projload.cpp) takes it, and only if it is the named placed
					// track object the link says: a later object with the same index is never taken in its place
					for (Object const &o : level->objects)
					{
						if (!link.none && o.index == link.record.parentIndex)
						{
							if (o.name == link.record.parentName && (o.flags & kPlacedFlag) && !(o.flags & kModuleFlag) && o.track)
							{
								link.parent = &o;
							}

							break;
						}
					}

					if (link.record.childIndex == AvPxRules::kParentChildIsASound)
					{
						for (Sound const &s : level->sounds)
						{
							if (!link.sound && s.name == link.record.childName)
							{
								link.sound = &s;
								link.place = s.body;
							}
						}
					}
					else
					{
						// the child too: the first object with its index, and only if it is the named placed object
						for (Object const &o : level->objects)
						{
							if (o.index == link.record.childIndex)
							{
								if (o.name == link.record.childName && (o.flags & kPlacedFlag) && !(o.flags & kModuleFlag))
								{
									link.place = o.head + 20;
									link.turn = o.head + 32;
								}

								break;
							}
						}
					}

					// a link with no parent has no parent to find: its child alone is enough (AvP #430)
					if ((link.parent || link.none) && link.place)
					{
						level->links.push_back(link);
					}
				}
			}

			return true;
		}

		// Whether a module and its shape may be copied for the storage cube (added 2026-12-09 for the AvP port, after a review found a crafted level's
		// short shape heading copied past its end). Every part the cage copies is read whole first, so no copy below reads past what it was given: the
		// module holds one OBJHEAD1 of kObjectHeadLeast bytes or more and one MODULEDT whose chunks read; its shape holds one SHPHEAD1 of kShapeHeadLeast
		// bytes or more (the game's own are 68 or longer: chunk_shape.cpp reads the version at +60 and the count of users at +64). A module that isn't
		// whole is never copied: the next one is, or the save is refused in words.
		bool ModelFits(std::vector<char> const &b, Object const &o, Shape const &s)
		{
			std::vector<Chunk> kids, inner, parts;
			int heads = 0, data = 0, shapeHeads = 0;

			if (!Children(b, o.ob.at + kHead, o.ob.at + o.ob.size, &kids) || !Children(b, s.sh.at + kHead, s.sh.at + s.sh.size, &parts))
			{
				return false;
			}

			for (Chunk const &c : kids)
			{
				if (c.id == "OBJHEAD1")
				{
					heads++;

					if (c.size - kHead < kObjectHeadLeast)
					{
						return false;
					}
				}
				else if (c.id == "MODULEDT")
				{
					data++;

					if (!Children(b, c.at + kHead, c.at + c.size, &inner))
					{
						return false;
					}
				}
			}

			for (Chunk const &p : parts)
			{
				if (p.id == "SHPHEAD1")
				{
					shapeHeads++;

					if (p.size - kHead < kShapeHeadLeast)
					{
						return false;
					}
				}
			}

			return heads == 1 && data == 1 && shapeHeads == 1;
		}

		// The box of a module, file units: its place plus its shape's extents; false when its shape isn't in the level
		bool BoxOf(std::vector<char> const &b, Level const &level, Object const &o, double lo[3], double hi[3])
		{
			for (Shape const &s : level.shapes)
			{
				if (I32(b, s.head + 20) == o.shape)
				{
					for (int i = 0; i < 3; i++)
					{
						double const at = I32(b, o.head + 20 + 4 * i);

						lo[i] = at + s.ext[2 * i + 1];
						hi[i] = at + s.ext[2 * i];
					}

					return true;
				}
			}

			return false;
		}

		bool Inside(double const lo[3], double const hi[3], std::vector<char> const &b, size_t place)
		{
			for (int i = 0; i < 3; i++)
			{
				double const v = I32(b, place + 4 * i);

				if (v < lo[i] || v > hi[i])
				{
					return false;
				}
			}

			return true;
		}

		bool WithinGame(double const lo[3], double const hi[3], double scale)
		{
			for (int i = 0; i < 3; i++)
			{
				if (fabs(lo[i] * scale) >= kMostGame || fabs(hi[i] * scale) >= kMostGame)
				{
					return false;
				}
			}

			return true;
		}

		// The level's cage: none, one that is a cage (its box in lo and hi), or a refusal in words (d)
		enum class CageFound { None, One, NotACage };

		CageFound FindCage(std::vector<char> const &b, Level const &level, Object const **cage, double lo[3], double hi[3], std::string *why)
		{
			*cage = nullptr;

			for (Object const &o : level.objects)
			{
				if (o.name != kCageName)
				{
					continue;
				}

				if (*cage)
				{
					*why = "the level holds two AVPXCAGE modules: a level has one storage cube";
					return CageFound::NotACage;
				}

				*cage = &o;
			}

			if (!*cage)
			{
				return CageFound::None;
			}

			Object const &o = **cage;

			if (!(o.flags & kModuleFlag))
			{
				*why = "AVPXCAGE isn't a module: the name is the storage cube's own";
				return CageFound::NotACage;
			}

			if (o.links)
			{
				*why = "AVPXCAGE links to other modules (ADJMDLEP or VMDARRAY): a storage cube links to none, so it isn't one";
				return CageFound::NotACage;
			}

			if (!BoxOf(b, level, o, lo, hi))
			{
				*why = "AVPXCAGE's shape isn't in the level";
				return CageFound::NotACage;
			}

			if (!WithinGame(lo, hi, level.scale))
			{
				*why = "AVPXCAGE's box is past 1,000,000 game units from the level's middle (the game's far hierarchy check)";
				return CageFound::NotACage;
			}

			return CageFound::One;
		}

		// The distance from a place to the level's box (every module but the cage), file units; 0 inside it
		double ToTheLevel(std::vector<char> const &b, Level const &level, Object const *cage, double const at[3])
		{
			double best = -1.0;

			for (Object const &o : level.objects)
			{
				double lo[3], hi[3];

				if (&o == cage || !(o.flags & kModuleFlag) || !BoxOf(b, level, o, lo, hi))
				{
					continue;
				}

				double d2 = 0.0;

				for (int i = 0; i < 3; i++)
				{
					double const off = at[i] < lo[i] ? lo[i] - at[i] : (at[i] > hi[i] ? at[i] - hi[i] : 0.0);

					d2 += off * off;
				}

				best = (best < 0.0 || d2 < best) ? d2 : best;
			}

			return best < 0.0 ? 1e30 : sqrt(best);
		}
	}

	CageResult Cage_Put(std::vector<char> const &image, std::vector<char> *out, std::string *why)
	{
		why->clear();

		Level level;

		if (!ReadLevel(image, &level, why))
		{
			return CageResult::Refused;
		}

		if (level.links.empty())
		{
			return CageResult::Unchanged;
		}

		Object const *cage = nullptr;
		double lo[3], hi[3];
		CageFound const found = FindCage(image, level, &cage, lo, hi, why);

		if (found == CageFound::NotACage)
		{
			return CageResult::Refused;
		}

		// THE NEW CAGE, when the level has none: a copy of its first module with a shape, placed on the first side with room
		std::vector<char> cageBytes;
		double middle[3] = { 0.0, 0.0, 0.0 };

		if (found == CageFound::None)
		{
			Object const *model = nullptr;
			Shape const *modelShape = nullptr;
			int32_t mostIndex = -1, mostShape = -1;

			for (Object const &o : level.objects)
			{
				mostIndex = o.index > mostIndex ? o.index : mostIndex;
			}

			for (Shape const &s : level.shapes)
			{
				int32_t const id = I32(image, s.head + 20);

				mostShape = id > mostShape ? id : mostShape;
			}

			for (Object const &o : level.objects)
			{
				for (Shape const &s : level.shapes)
				{
					if (!model && (o.flags & kModuleFlag) && I32(image, s.head + 20) == o.shape && ModelFits(image, o, s))
					{
						model = &o;
						modelShape = &s;
					}
				}
			}

			if (!model)
			{
				*why = "the level has no whole module to copy the storage cube from (one OBJHEAD1, one MODULEDT that reads, a shape with one SHPHEAD1 of " +
					std::to_string(kShapeHeadLeast) + " bytes or more)";
				return CageResult::Refused;
			}

			// The cage's numbers are the level's largest + 1 (below), and both largest come from the file as it is: compared, never added to, so a file
			// holding the largest a 32-bit number holds can't make a sum past it (modified 2026-12-11, the review's MUST: mostIndex + 1 was the test)
			if (mostIndex >= kMostIndex)
			{
				*why = "no object number is left for the storage cube: the level's largest is " + std::to_string(mostIndex) + ", and the game's largest is " +
					std::to_string(kMostIndex);
				return CageResult::Refused;
			}

			// The game's loader takes shape numbers up to Max_File_Id_Num only and refuses the whole level past it (chunk_shape.hpp; mishchnk.cpp).
			// It's 2^30 - 1, our bound, chosen 2026-12-12 for R-RIF-2 (it was 65,535). Every save reads the caged level back through that loader,
			// so a cage shape past it would have each save refused, with no word on why (modified 2026-12-11, the release review's NOTE: the test
			// was INT32_MAX, which no level the editor holds can have)
			if (mostShape >= Shape_Header_Chunk::Max_File_Id_Num)
			{
				*why = "no shape number is left for the storage cube: the level's largest shape number is " + std::to_string(mostShape) +
					", and the game's largest is " + std::to_string(Shape_Header_Chunk::Max_File_Id_Num);
				return CageResult::Refused;
			}

			// the level's box, file units
			double levelLo[3] = { 1e30, 1e30, 1e30 }, levelHi[3] = { -1e30, -1e30, -1e30 };

			for (Object const &o : level.objects)
			{
				double a[3], z[3];

				if ((o.flags & kModuleFlag) && BoxOf(image, level, o, a, z))
				{
					for (int i = 0; i < 3; i++)
					{
						levelLo[i] = a[i] < levelLo[i] ? a[i] : levelLo[i];
						levelHi[i] = z[i] > levelHi[i] ? z[i] : levelHi[i];
					}
				}
			}

			// the first side with room: +y, -y, +z, -z, +x, -x. The cage's box round its middle is the model's extents
			int const axes[6] = { 1, 1, 2, 2, 0, 0 };
			int const signs[6] = { 1, -1, 1, -1, 1, -1 };
			double const clear = kClearGame / level.scale;
			bool placed = false;

			for (int k = 0; k < 6 && !placed; k++)
			{
				int const a = axes[k];
				double m[3] = { 0.0, 0.0, 0.0 };

				m[a] = signs[k] > 0 ? levelHi[a] + clear - modelShape->ext[2 * a + 1] : levelLo[a] - clear - modelShape->ext[2 * a];

				double cl[3], ch[3];

				for (int i = 0; i < 3; i++)
				{
					cl[i] = floor(m[i]) + modelShape->ext[2 * i + 1];
					ch[i] = floor(m[i]) + modelShape->ext[2 * i];
				}

				if (WithinGame(cl, ch, level.scale))
				{
					for (int i = 0; i < 3; i++)
					{
						middle[i] = floor(m[i]);
						lo[i] = cl[i];
						hi[i] = ch[i];
					}

					placed = true;
				}
			}

			if (!placed)
			{
				*why = "the level reaches too far for a storage cube: there is no room for one within 1,000,000 game units of its middle and 100 m clear of it";
				return CageResult::Refused;
			}

			// the shape: the model's, its file id the largest + 1, and the objects that use it (SHPHEAD1: after its version at +60, a count at +64 and
			// the names from +68, as the game's reader takes them, chunk_shape.cpp) the cage alone, as the editor's own save would list them
			std::vector<char> shape;
			{
				std::vector<Chunk> parts;
				std::vector<char> inner;

				// each copy from the model is checked here too, so it is safe by itself whatever chose the model (ModelFits already makes these false)
				if (!Children(image, modelShape->sh.at + kHead, modelShape->sh.at + modelShape->sh.size, &parts))
				{
					*why = "the module the storage cube is copied from isn't whole";
					return CageResult::Refused;
				}

				for (Chunk const &p : parts)
				{
					if (p.id != "SHPHEAD1")
					{
						inner.insert(inner.end(), image.begin() + p.at, image.begin() + p.at + p.size);
						continue;
					}

					if (p.size - kHead < kShapeHeadLeast)
					{
						*why = "the module the storage cube is copied from isn't whole";
						return CageResult::Refused;
					}

					std::vector<char> head(image.begin() + p.at + kHead, image.begin() + p.at + kHead + 64);

					PutI32(&head, 20, mostShape + 1);
					head.resize(68, 0);
					PutI32(&head, 64, 1);
					head.insert(head.end(), kCageName, kCageName + sizeof(kCageName));   // with its zero

					while (head.size() % 4)
					{
						head.push_back(0);
					}

					char heading[kHead] = {};
					uint32_t const headSize = (uint32_t)(kHead + head.size());

					memcpy(heading, "SHPHEAD1", 8);
					memcpy(heading + 8, &headSize, 4);
					inner.insert(inner.end(), heading, heading + kHead);
					inner.insert(inner.end(), head.begin(), head.end());
				}

				char heading[kHead] = {};
				uint32_t const shapeSize = (uint32_t)(kHead + inner.size());

				memcpy(heading, "REBSHAPE", 8);
				memcpy(heading + 8, &shapeSize, 4);
				shape.assign(heading, heading + kHead);
				shape.insert(shape.end(), inner.begin(), inner.end());
			}

			// the module: its children, MODULEDT without ADJMDLEP and VMDARRAY, OBJHEAD1 with the cage's place, index, shape and name
			std::vector<Chunk> kids;
			std::vector<char> body;

			if (!Children(image, model->ob.at + kHead, model->ob.at + model->ob.size, &kids))
			{
				*why = "the module the storage cube is copied from isn't whole";
				return CageResult::Refused;
			}

			auto addChunk = [&body](char const *id, std::vector<char> const &inner)
			{
				char head[kHead] = {};
				uint32_t const size = (uint32_t)(kHead + inner.size());

				memcpy(head, id, 8);
				memcpy(head + 8, &size, 4);
				body.insert(body.end(), head, head + kHead);
				body.insert(body.end(), inner.begin(), inner.end());
			};

			for (Chunk const &c : kids)
			{
				if (c.id == "MODULEDT")
				{
					std::vector<Chunk> inner;
					std::vector<char> kept;

					if (!Children(image, c.at + kHead, c.at + c.size, &inner))
					{
						*why = "the module the storage cube is copied from isn't whole";
						return CageResult::Refused;
					}

					for (Chunk const &k : inner)
					{
						if (k.id != "ADJMDLEP" && k.id != "VMDARRAY")
						{
							kept.insert(kept.end(), image.begin() + k.at, image.begin() + k.at + k.size);
						}
					}

					addChunk("MODULEDT", kept);
				}
				else if (c.id == "OBJHEAD1")
				{
					// the 60 fixed bytes, then the cage's own name: the game reads nothing after an OBJHEAD1's name (its name fills the rest of the
					// chunk, chunk_object.cpp), so nothing the model held after its own name is lost
					if (c.size - kHead < kObjectHeadLeast)
					{
						*why = "the module the storage cube is copied from isn't whole";
						return CageResult::Refused;
					}

					std::vector<char> head(image.begin() + c.at + kHead, image.begin() + c.at + kHead + 60);

					for (int i = 0; i < 3; i++)
					{
						PutI32(&head, 20 + 4 * i, (int32_t)middle[i]);
					}

					PutI32(&head, 48, mostIndex + 1);
					PutI32(&head, 56, mostShape + 1);
					head.insert(head.end(), kCageName, kCageName + sizeof(kCageName));   // with its zero

					while (head.size() % 4)
					{
						head.push_back(0);
					}

					addChunk("OBJHEAD1", head);
				}
				else
				{
					body.insert(body.end(), image.begin() + c.at, image.begin() + c.at + c.size);
				}
			}

			// the shape, then the module: its heading round its children
			cageBytes = shape;

			char head[kHead] = {};
			uint32_t const size = (uint32_t)(kHead + body.size());

			memcpy(head, "RBOBJECT", 8);
			memcpy(head + 8, &size, 4);
			cageBytes.insert(cageBytes.end(), head, head + kHead);
			cageBytes.insert(cageBytes.end(), body.begin(), body.end());
		}

		// where the children go: the middle of the cage's box (a module's place need not be inside its own box)
		double centre[3];

		for (int i = 0; i < 3; i++)
		{
			centre[i] = floor((lo[i] + hi[i]) / 2.0);
		}

		// b. nothing in the cage but linked children
		for (Object const &o : level.objects)
		{
			if (&o == cage || (o.flags & kModuleFlag))
			{
				continue;
			}

			bool linked = false;

			for (Link const &l : level.links)
			{
				linked = linked || l.place == o.head + 20;
			}

			if (!linked && Inside(lo, hi, image, o.head + 20))
			{
				*why = "'" + SaidName(o.name) + "' is inside the storage cube but follows nothing: only objects that follow a track object may be in it";
				return CageResult::Refused;
			}
		}

		for (size_t g : level.generators)
		{
			if (Inside(lo, hi, image, g))
			{
				*why = "a generator is inside the storage cube: its NPCs would be made there";
				return CageResult::Refused;
			}
		}

		// c. a caged sound's range must not reach the level
		double const toLevel = ToTheLevel(image, level, cage, centre);

		for (Link const &l : level.links)
		{
			if (l.sound && (double)l.sound->outer >= toLevel)
			{
				*why = "the placed sound '" + SaidName(l.sound->name) + "' would be heard in the level from the storage cube: its outer range reaches " +
					std::to_string(l.sound->outer) + " units and the level is " + std::to_string((long long)toLevel) + " away";
				return CageResult::Refused;
			}
		}

		// THE CHILDREN, each not in the cage already to its box's middle
		std::vector<char> made = image;
		bool changed = !cageBytes.empty();

		for (Link const &l : level.links)
		{
			if (!Inside(lo, hi, image, l.place))
			{
				// NO PARENT (AvP #430): its own place and turn, as the editor holds them now, go into its link first (the game puts it there once),
				// and the link is checked again by the game's own rule as it will be written: a place or turn the game would refuse refuses the save
				if (l.none)
				{
					std::vector<char> item(image.begin() + l.body, image.begin() + l.body + AvPxRules::kParentBodyBytes);

					memcpy(item.data() + AvPxRules::kParentPlaceAt, image.data() + l.place, 12);
					memcpy(item.data() + AvPxRules::kParentPlaceAt + 12, image.data() + l.turn, 16);

					std::string const ruled = AvPxRules::ParentRecordWhy(1, item.data(), (int)item.size(), 0, kMostLinks, kMostIndex, {}, nullptr);

					if (!ruled.empty())
					{
						*why = "'" + l.record.childName + "' has no parent, and its place and turn can't be stored in its link: " + ruled;
						return CageResult::Refused;
					}

					memcpy(made.data() + l.body + AvPxRules::kParentPlaceAt, item.data() + AvPxRules::kParentPlaceAt, 28);
				}

				for (int i = 0; i < 3; i++)
				{
					PutI32(&made, l.place + 4 * i, (int32_t)centre[i]);
				}

				changed = true;
			}
		}

		if (!changed)
		{
			return CageResult::Unchanged;
		}

		if (!cageBytes.empty())
		{
			size_t const cut = level.avpxData ? level.avpxData : made.size();

			made.insert(made.begin() + cut, cageBytes.begin(), cageBytes.end());
			PutI32(&made, 8, (int32_t)made.size());
		}

		out->swap(made);
		return CageResult::Changed;
	}

	int Cage_ForTheFile(std::vector<char> const &image, std::vector<char> *out, std::string *why)
	{
		CageResult const result = Cage_Put(image, out, why);

		return result == CageResult::Changed ? 1 : (result == CageResult::Refused ? 2 : 0);
	}

	CageResult Cage_Take(std::vector<char> const &image, CagePoseFn pose, std::vector<char> *out, std::string *why)
	{
		why->clear();

		Level level;

		if (!ReadLevel(image, &level, why))
		{
			return CageResult::Refused;
		}

		Object const *cage = nullptr;
		double lo[3], hi[3];
		CageFound const found = FindCage(image, level, &cage, lo, hi, why);

		if (found == CageFound::None || level.links.empty())
		{
			return CageResult::Unchanged;
		}

		if (found == CageFound::NotACage)
		{
			return CageResult::Refused;   // left as the file has it: nothing in it trusted or moved
		}

		std::vector<char> made;
		bool changed = false;

		for (Link const &l : level.links)
		{
			if (!Inside(lo, hi, image, l.place))
			{
				continue;
			}

			int32_t parentPlace[3], parentMatrix[9], place[3];

			if (l.none)
			{
				// no parent (AvP #430): its stored place is its own in the level, so it goes back there as it is
				for (int i = 0; i < 3; i++)
				{
					place[i] = l.record.place[i];
				}
			}
			else if (!pose || !pose(reinterpret_cast<uint8_t const *>(image.data()) + l.parent->track, l.parent->trackBytes, parentPlace, parentMatrix) ||
				!ParentSums_PlaceFromParentFrame(parentPlace, parentMatrix, l.record.place, place))
			{
				*why = "'" + l.record.childName + "' is in the storage cube, and its parent's place at its track's start can't be worked out: it stays there";
				continue;
			}

			if (!changed)
			{
				made = image;
				changed = true;
			}

			for (int i = 0; i < 3; i++)
			{
				PutI32(&made, l.place + 4 * i, place[i]);
			}
		}

		if (!changed)
		{
			return CageResult::Unchanged;
		}

		out->swap(made);
		return CageResult::Changed;
	}
}
