// See pred_models.h. Written 2026-12-09 for the AvP port. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code".

#include "pred_models.h"

#include "picture_zero.h"   // no shape brought into a level numbers a picture 0

#include "shape_maths.h"
#include "shape_merge.h"
#include "shape_model.h"

#include <stdint.h>
#include <string.h>

#include <math.h>

namespace host
{
	namespace
	{
		size_t const kHead = 12;                    // a chunk's name (8 bytes) and its size (4)
		size_t const kObjectHeadLeast = 61;         // an OBJHEAD1: its 60 fixed bytes and at least a name's zero
		size_t const kShapeHeadLeast = 68;          // a SHPHEAD1: up to its version (+60) and its count of users (+64)
		uint32_t const kOutsideShapeFlag = 0x1000;  // SHPHEAD1's flag for a shape taken in from another file (shape_import.cpp)
		int32_t const kFarthestPlace = 1 << 24;     // the loader's limit for a place (chunk.hpp CheckPlace)

		char const *const kNotTaken[] = { "SHPEXTFL", "ANIMSEQU", "TEXTANIM", "SHPMORPH", "CONSHAPE", "SHPMRGDT" };

		struct Span
		{
			std::string id;
			size_t at = 0;     // its heading
			size_t size = 0;   // heading and body
		};

		using Bytes = std::vector<char>;

		bool Say(std::string *why, std::string const &words)
		{
			*why = words;
			return false;
		}

		int32_t I32(Bytes const &b, size_t at)
		{
			int32_t v;

			memcpy(&v, b.data() + at, 4);
			return v;
		}

		void AddI32(Bytes *b, int32_t v)
		{
			char raw[4];

			memcpy(raw, &v, 4);
			b->insert(b->end(), raw, raw + 4);
		}

		// The chunks directly inside [start, end), each size checked; false at a size that can't be real
		bool Children(Bytes const &b, size_t start, size_t end, std::vector<Span> *out)
		{
			out->clear();

			for (size_t at = start; at < end;)
			{
				if (end - at < kHead)
				{
					return false;
				}

				uint32_t size;

				memcpy(&size, b.data() + at + 8, 4);

				if (size < kHead || size > end - at)
				{
					return false;
				}

				Span one;

				one.id.assign(b.data() + at, 8);
				one.at = at;
				one.size = size;
				out->push_back(one);
				at += size;
			}

			return true;
		}

		Span const *Find(std::vector<Span> const &list, char const *id)
		{
			for (Span const &s : list)
			{
				if (s.id == id)
				{
					return &s;
				}
			}

			return nullptr;
		}

		// A name from `at` to its first zero, read no further than `end`
		std::string NameAt(Bytes const &b, size_t at, size_t end)
		{
			size_t n = at;

			while (n < end && b[n])
			{
				n++;
			}

			return std::string(b.data() + at, n - at);
		}

		Bytes Chunk(char const *id, Bytes const &body)
		{
			Bytes c(id, id + 8);

			AddI32(&c, (int32_t)(kHead + body.size()));
			c.insert(c.end(), body.begin(), body.end());
			return c;
		}

		Bytes Copy(Bytes const &b, Span const &s)
		{
			return Bytes(b.begin() + (std::ptrdiff_t)s.at, b.begin() + (std::ptrdiff_t)(s.at + s.size));
		}

		// One hierarchy section (an OBJCHIER): its section name (OBJHIERD: a count, that many whole numbers, then the name) and the sections under
		// it, each added to *names with its parent's name. The top OBJCHIER (the hierarchy itself) has no OBJHIERD: its name is ""
		bool Sections(Bytes const &b, Span const &c, std::string const &parent, int depth, std::vector<std::pair<std::string, std::string> > *names)
		{
			if (depth > kPredModelMostDepth)
			{
				return false;
			}

			std::vector<Span> kids;

			if (!Children(b, c.at + kHead, c.at + c.size, &kids))
			{
				return false;
			}

			std::string name;
			Span const *const data = Find(kids, "OBJHIERD");

			if (data)
			{
				size_t const body = data->at + kHead, end = data->at + data->size;

				if (end - body < 4)
				{
					return false;
				}

				int32_t const extra = I32(b, body);

				if (extra < 0 || (size_t)extra > (end - body - 4) / 4)
				{
					return false;
				}

				name = NameAt(b, body + 4 + 4 * (size_t)extra, end);
				names->push_back(std::make_pair(name, parent));
			}

			for (Span const &k : kids)
			{
				if (k.id == "OBJCHIER" && !Sections(b, k, name, depth + 1, names))
				{
					return false;
				}
			}

			return true;
		}

		// One part, read and turned
		struct Part
		{
			std::string name;
			int32_t place[3] = { 0, 0, 0 };
			float turn[4] = { 0, 0, 0, 1 };
			int32_t version = 0;
			Bytes head;                    // its SHPHEAD1's body
			model::ShapeModel model;
			int32_t uvCount = 0;
			Bytes uvLists;                 // the lists after SHPUVCRD's count
		};

		// A shape's UV lists (SHPUVCRD's body): a count, then each list a number of corners (0 to 4) and 8 bytes a corner; exactly that many bytes
		bool UvLists(Bytes const &b, Span const *uv, int32_t *count, Bytes *lists)
		{
			*count = 0;
			lists->clear();

			if (!uv)
			{
				return true;
			}

			size_t const body = uv->at + kHead, end = uv->at + uv->size;

			if (end - body < 4)
			{
				return false;
			}

			int32_t const n = I32(b, body);

			if (n < 0 || (size_t)n > (end - body - 4) / 4)
			{
				return false;
			}

			size_t at = body + 4;

			for (int32_t i = 0; i < n; i++)
			{
				if (end - at < 4)
				{
					return false;
				}

				int32_t const corners = I32(b, at);

				if (corners < 0 || corners > 4 || (size_t)(end - at - 4) < 8 * (size_t)corners)
				{
					return false;
				}

				at += 4 + 8 * (size_t)corners;
			}

			*count = n;
			lists->assign(b.begin() + (std::ptrdiff_t)(body + 4), b.begin() + (std::ptrdiff_t)at);
			return true;
		}

		bool Unturned(float const turn[4])
		{
			return turn[0] == 0.0f && turn[1] == 0.0f && turn[2] == 0.0f;
		}

		PredWeaponParts const kPistol = { "pred + pistol", "pistol", { "pistol", "Pistol MECH", "Pistol C", "Pistol B", "Pistol A" } };
		PredWeaponParts const kSpeargun = { "Speargun", "staff gun root",
			{ "staff gun root", "staff gun rear", "staff barrel", "staff pump", "staff spike l", "staff spike r", "staff sight" } };
	}

	PredWeaponParts const &PredModel_Parts(PredWeapon weapon)
	{
		return weapon == PredWeapon::Speargun ? kSpeargun : kPistol;
	}

	bool PredModel_Shape(std::vector<char> const &b, std::string const &fileName, PredWeapon weapon, double levelScale, int32_t newShapeNumber,
		std::vector<char> *shapeChunk, std::string *why)
	{
		why->clear();

		PredWeaponParts const &wanted = PredModel_Parts(weapon);

		if (!(levelScale >= 0.5 && levelScale <= 1.0))
		{
			return Say(why, "the level's scale isn't from 0.5 to 1 (a Predator weapon is made only for those; the loader takes 1/16 to 16)");
		}

		// the file: an unpacked level, its chunks walking
		std::vector<Span> top;

		if (b.size() < kHead || memcmp(b.data(), "REBINFF2", 8) != 0 || (size_t)(uint32_t)I32(b, 8) != b.size() || !Children(b, kHead, b.size(), &top))
		{
			return Say(why, "the model file isn't an unpacked level whose chunks walk");
		}

		std::vector<Span> env;
		Span const *const envChunk = Find(top, "REBENVDT");

		if (!envChunk || !Children(b, envChunk->at + kHead, envChunk->at + envChunk->size, &env) || !Find(env, "BMPNAMES") || !Find(env, "RIFFNAME"))
		{
			return Say(why, "the model file has no picture list or no name");
		}

		// the model file's own scale (ENVSDSCL, 0.5 to 1; 1 when it has none, as the Predator's has none): its points times it are the game's
		// units, so the weapon's points are its file's times the model's scale, divided by the level's
		double modelScale = 1.0;

		if (Span const *const scale = Find(env, "ENVSDSCL"))
		{
			if (scale->size - kHead < 8)
			{
				return Say(why, "the model file's scale (ENVSDSCL) is cut short");
			}

			memcpy(&modelScale, b.data() + scale->at + kHead, 8);

			if (!(modelScale >= 0.5 && modelScale <= 1.0))
			{
				return Say(why, "the model file's scale isn't from 0.5 to 1");
			}
		}

		double const factor = modelScale / levelScale;

		// the hierarchy: its sections, and which are under the root
		std::vector<std::pair<std::string, std::string> > sections;
		bool foundHierarchy = false;

		for (Span const &c : top)
		{
			std::vector<Span> kids;

			if (c.id != "OBJCHIER" || !Children(b, c.at + kHead, c.at + c.size, &kids))
			{
				continue;
			}

			Span const *const name = Find(kids, "OBHIERNM");

			if (name && NameAt(b, name->at + kHead, name->at + name->size) == wanted.hierarchy)
			{
				if (!Sections(b, c, "", 0, &sections))
				{
					return Say(why, std::string("the hierarchy \"") + wanted.hierarchy + "\" doesn't walk");
				}

				foundHierarchy = true;
				break;
			}
		}

		if (!foundHierarchy)
		{
			return Say(why, std::string("the model file has no hierarchy \"") + wanted.hierarchy + "\"");
		}

		auto under = [&sections, &wanted](std::string const &name)
		{
			// the root itself, or a section whose parents lead to it (as many steps as there are sections at most)
			for (std::pair<std::string, std::string> const &s : sections)
			{
				if (s.first != name)
				{
					continue;
				}

				std::string at = name;

				for (size_t step = 0; step <= sections.size(); step++)
				{
					if (at == wanted.root)
					{
						return true;
					}

					std::string parent;
					bool known = false;

					for (std::pair<std::string, std::string> const &t : sections)
					{
						if (t.first == at)
						{
							parent = t.second;
							known = true;
							break;
						}
					}

					if (!known || parent.empty())
					{
						break;
					}

					at = parent;
				}
			}

			return false;
		};

		// the parts: each in the hierarchy under the root, its object, its shape, read
		std::vector<Part> parts;

		for (char const *const partName : wanted.parts)
		{
			if (!under(partName))
			{
				return Say(why, std::string("\"") + partName + "\" isn't under \"" + wanted.root + "\" in the hierarchy \"" + wanted.hierarchy + "\"");
			}

			Part part;
			int32_t shapeNumber = 0;
			bool foundObject = false;

			part.name = partName;

			for (Span const &c : top)
			{
				std::vector<Span> kids;

				if (c.id != "RBOBJECT" || !Children(b, c.at + kHead, c.at + c.size, &kids))
				{
					continue;
				}

				Span const *const head = Find(kids, "OBJHEAD1");

				if (!head || head->size - kHead < kObjectHeadLeast || NameAt(b, head->at + kHead + 60, head->at + head->size) != partName)
				{
					continue;
				}

				size_t const h = head->at + kHead;

				for (int i = 0; i < 3; i++)
				{
					part.place[i] = I32(b, h + 20 + 4 * i);
				}

				memcpy(part.turn, b.data() + h + 32, 16);
				shapeNumber = I32(b, h + 56);
				foundObject = true;
				break;
			}

			if (!foundObject)
			{
				return Say(why, std::string("the model file has no object \"") + partName + "\" (whole)");
			}

			bool foundShape = false;

			for (Span const &c : top)
			{
				std::vector<Span> kids;

				if (c.id != "REBSHAPE" || !Children(b, c.at + kHead, c.at + c.size, &kids))
				{
					continue;
				}

				Span const *const head = Find(kids, "SHPHEAD1");

				if (!head || head->size - kHead < 24 || I32(b, head->at + kHead + 20) != shapeNumber)
				{
					continue;
				}

				if (head->size - kHead < kShapeHeadLeast)
				{
					return Say(why, std::string("\"") + partName + "\"'s shape heading (SHPHEAD1) is shorter than 68 bytes");
				}

				for (char const *const refused : kNotTaken)
				{
					if (Find(kids, refused))
					{
						return Say(why, std::string("\"") + partName + "\"'s shape has a " + refused + " chunk, which this doesn't take");
					}
				}

				Span const *const points = Find(kids, "SHPRAWVT");
				Span const *const polygons = Find(kids, "SHPPOLYS");
				Span const *const polyNormals = Find(kids, "SHPPNORM");
				Span const *const pointNormals = Find(kids, "SHPVNORM");

				if (!points || !polygons)
				{
					return Say(why, std::string("\"") + partName + "\"'s shape has no points or no polygons");
				}

				auto bodyOf = [&b](Span const *s) { return s ? reinterpret_cast<uint8_t const *>(b.data() + s->at + kHead) : nullptr; };
				auto sizeOf = [](Span const *s) { return s ? s->size - kHead : 0; };

				model::ShapeBytes bytes = { bodyOf(head), sizeOf(head), bodyOf(points), sizeOf(points), bodyOf(polygons), sizeOf(polygons),
					bodyOf(polyNormals), sizeOf(polyNormals), bodyOf(pointNormals), sizeOf(pointNormals) };
				model::ShapeModelResult const read = model::ReadShapeModel(bytes, &part.model);

				if (read != model::ShapeModelResult::Ok)
				{
					return Say(why, std::string("\"") + partName + "\"'s shape can't be read: " + model::ShapeModelWords(read));
				}

				if (!UvLists(b, Find(kids, "SHPUVCRD"), &part.uvCount, &part.uvLists))
				{
					return Say(why, std::string("\"") + partName + "\"'s UV lists (SHPUVCRD) don't hold what their count says");
				}

				part.head.assign(b.begin() + (std::ptrdiff_t)(head->at + kHead), b.begin() + (std::ptrdiff_t)(head->at + head->size));
				part.version = I32(b, head->at + kHead + 60);
				foundShape = true;
				break;
			}

			if (!foundShape)
			{
				return Say(why, std::string("the model file has no shape ") + std::to_string(shapeNumber) + " for \"" + partName + "\"");
			}

			// its own turn baked in, as Merge Objects bakes an object's (shape_merge_edit.cpp TB-C8h)
			if (!Unturned(part.turn) && model::TurnShapeByTurn(&part.model, part.turn) != model::ShapeMathsResult::Ok)
			{
				return Say(why, std::string("\"") + partName + "\"'s turn would take its points out of range (or isn't a number)");
			}

			parts.push_back(part);
		}

		// THE MERGE: into the root (the first part), each at its place less the root's, in the list's order
		Part &root = parts[0];
		model::ShapeModel whole = root.model;
		model::ShapePoint wholePlace = { 0, 0, 0 };
		int32_t uvCount = root.uvCount;
		Bytes uvLists = root.uvLists;

		for (size_t i = 1; i < parts.size(); i++)
		{
			int64_t place[3];

			for (int a = 0; a < 3; a++)
			{
				place[a] = (int64_t)parts[i].place[a] - (int64_t)root.place[a];

				if (place[a] < -kFarthestPlace || place[a] > kFarthestPlace)
				{
					return Say(why, std::string("\"") + parts[i].name + "\" stands too far from \"" + root.name + "\"");
				}
			}

			model::ShapePoint const at = { (int32_t)place[0], (int32_t)place[1], (int32_t)place[2] };
			model::ShapeMergeOutcome outcome;
			model::ShapeMergeResult const merged = model::MergeShapes(&whole, wholePlace, parts[i].model, at, (size_t)uvCount, false, &outcome);

			if (merged != model::ShapeMergeResult::Ok)
			{
				return Say(why, std::string("\"") + parts[i].name + "\" wouldn't merge: " + model::ShapeMergeWords(merged));
			}

			wholePlace.x += outcome.centre.x;
			wholePlace.y += outcome.centre.y;
			wholePlace.z += outcome.centre.z;

			if ((int64_t)uvCount + parts[i].uvCount > INT32_MAX)
			{
				return Say(why, "too many UV lists");
			}

			uvCount += parts[i].uvCount;
			uvLists.insert(uvLists.end(), parts[i].uvLists.begin(), parts[i].uvLists.end());
		}

		// back to the root's own axes: turned by the inverse of the root's turn
		float const back[4] = { -root.turn[0], -root.turn[1], -root.turn[2], root.turn[3] };

		if (!Unturned(back) && model::TurnShapeByTurn(&whole, back) != model::ShapeMathsResult::Ok)
		{
			return Say(why, "the weapon's turn back to its root's axes would take its points out of range");
		}

		// the scales: the loader multiplies the level's points by the level's scale, so the points are the model's (times its own scale) divided by it
		if (factor != 1.0 && model::RescaleShape(&whole, factor) != model::ShapeMathsResult::Ok)
		{
			return Say(why, "the weapon's points wouldn't take the level's scale");
		}

		if (model::ShapeExtentsOf(whole.points, &whole.extents) != model::ShapeMathsResult::Ok)
		{
			return Say(why, "the weapon has no points");
		}

		whole.radius = model::ShapeRadiusOf(whole.points);
		whole.flags = (int32_t)kOutsideShapeFlag;
		whole.number = newShapeNumber;

		// THE CHUNKS. SHPHEAD1 as ShapeImport_Build makes it: the flag, no lock user, the number, the root's header from +24 to +64, no user yet
		Bytes head;

		AddI32(&head, (int32_t)kOutsideShapeFlag);
		head.insert(head.end(), 16, 0);
		AddI32(&head, newShapeNumber);
		head.insert(head.end(), root.head.begin() + 24, root.head.begin() + 64);
		AddI32(&head, 0);

		std::vector<uint8_t> headBytes(head.begin(), head.end());
		std::vector<uint8_t> pointsBytes(whole.points.size() * model::kShapePointBytes);
		std::vector<uint8_t> polygonBytes(whole.polygons.size() * model::kShapePolygonBytes);
		std::vector<uint8_t> polyNormalBytes(whole.polygonNormals.size() * model::kShapeNormalBytes);
		std::vector<uint8_t> pointNormalBytes(whole.pointNormals.size() * model::kShapeNormalBytes);

		if (model::WriteShapeHeaderSettingCounts(whole, &headBytes) != model::ShapeModelResult::Ok ||
			model::WriteShapePoints(whole, &pointsBytes) != model::ShapeModelResult::Ok ||
			model::WriteShapePolygons(whole, &polygonBytes) != model::ShapeModelResult::Ok ||
			model::WriteShapeNormals(whole.polygonNormals, &polyNormalBytes) != model::ShapeModelResult::Ok ||
			model::WriteShapeNormals(whole.pointNormals, &pointNormalBytes) != model::ShapeModelResult::Ok)
		{
			return Say(why, "the weapon's numbers wouldn't go into chunks");
		}

		auto asBytes = [](std::vector<uint8_t> const &u) { return Bytes(u.begin(), u.end()); };

		// SHPEXTFL: SHPEXTFN (the rescale, the root's version, the file's name), the file's picture list as BMPLSTST, BMNAMEXT, BMNAMVER, RIFFNAME
		Bytes extName(8);
		double const rescale = factor;

		memcpy(extName.data(), &rescale, 8);
		AddI32(&extName, root.version);
		extName.insert(extName.end(), fileName.begin(), fileName.end());
		extName.push_back(0);

		while (extName.size() % 4)
		{
			extName.push_back(0);
		}

		Bytes outside = Chunk("SHPEXTFN", extName);
		Bytes list = Copy(b, *Find(env, "BMPNAMES"));

		memcpy(list.data(), "BMPLSTST", 8);
		outside.insert(outside.end(), list.begin(), list.end());

		for (char const *const id : { "BMNAMEXT", "BMNAMVER", "RIFFNAME" })
		{
			if (Span const *const s = Find(env, id))
			{
				Bytes const c = Copy(b, *s);

				outside.insert(outside.end(), c.begin(), c.end());
			}
		}

		// SHPCENTR: the middle of the extents (each sum halved toward zero) and the radius about it, as Merge Objects remakes it
		Bytes centre(16);
		int32_t const mid[3] =
		{
			(int32_t)(((int64_t)whole.extents.maxX + whole.extents.minX) / 2),
			(int32_t)(((int64_t)whole.extents.maxY + whole.extents.minY) / 2),
			(int32_t)(((int64_t)whole.extents.maxZ + whole.extents.minZ) / 2),
		};
		float const aboutCentre = model::ShapeRadiusAboutCentre(whole);

		memcpy(centre.data(), mid, 12);
		memcpy(centre.data() + 12, &aboutCentre, 4);

		Bytes body;

		for (Bytes const &c : { Chunk("SHPHEAD1", asBytes(headBytes)), Chunk("SHPEXTFL", outside), Chunk("SHPCENTR", centre), Chunk("SHPRAWVT", asBytes(pointsBytes)),
			Chunk("SHPVNORM", asBytes(pointNormalBytes)), Chunk("SHPPNORM", asBytes(polyNormalBytes)), Chunk("SHPPOLYS", asBytes(polygonBytes)) })
		{
			body.insert(body.end(), c.begin(), c.end());
		}

		if (uvCount > 0)
		{
			Bytes uv;

			AddI32(&uv, uvCount);
			uv.insert(uv.end(), uvLists.begin(), uvLists.end());

			Bytes const c = Chunk("SHPUVCRD", uv);

			body.insert(body.end(), c.begin(), c.end());
		}

		if (body.size() > (size_t)INT32_MAX - kHead)
		{
			return Say(why, "the weapon's shape is too big for a chunk");
		}

		Bytes out = Chunk("REBSHAPE", body);

		// NO PICTURE NUMBERED 0 (picture_zero.h). The model file is from outside, and its picture list is now this shape's own. A picture it numbers 0 is given a
		// free number of that list, with the polygons that named it; a shape whose picture numbers can't be walked is refused whole, as every other refusal here
		PictureZeroSpace space;
		bool ownList = false;
		std::string zeroWhy;

		if (!PictureZero_SpaceOfShape(out, 0, out.size(), &space, &ownList, &zeroWhy) ||
			(ownList && PictureZero_Renumber(&out, space, nullptr, &zeroWhy) == PictureZeroResult::Refused))
		{
			return Say(why, "the weapon's picture numbers can't be read: " + zeroWhy);
		}

		shapeChunk->swap(out);
		return true;
	}
}
