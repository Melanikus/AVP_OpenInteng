// See poly_counts.h. Written 2026-11-15 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "poly_counts.h"

#include <string.h>

#include <exception>

#include "chunk.hpp"
#include "chunk_object.hpp"   // Object_Chunk
#include "chunk_shape.hpp"    // Shape_Chunk, Shape_Merge_Data_Chunk
#include "mishchnk.hpp"       // File_Chunk::list_objects
#include "avpx_cage.h"        // Cage_IsName: the storage cube is no row of the map's counts
#include "object_key.h"       // a row's key: the object's ID, or the editor's own key when its ID is 0 or another object's too

namespace host
{
	namespace
	{
		Chunk_With_Children const *AsHolder(Chunk *chunk)
		{
			if (!chunk || chunk->r_u_miscellaneous())
			{
				return nullptr;
			}

			return dynamic_cast<Chunk_With_Children const *>(chunk);
		}

		// count(shape), as poly_counts.h says; bitDoubles false: every polygon once (FUN_004725b0 called with no record, the hub's count)
		int32_t CountOfShape(Shape_Chunk *shape, bool bitDoubles = true)
		{
			if (!shape)
			{
				return 0;
			}

			ChunkShape const &data = shape->shape_data;
			int const polygons = data.num_polys;

			if (polygons <= 0)
			{
				return 0;
			}

			Chunk *const found = shape->lookup_single_child("SHPMRGDT");

			if (!found || found->r_u_miscellaneous())
			{
				return polygons;
			}

			Shape_Merge_Data_Chunk const *const merge = (Shape_Merge_Data_Chunk *)found;

			if (!merge->merge_data || merge->num_polys <= 0)
			{
				return polygons;
			}

			int64_t total = 0;

			for (int i = 0; i < polygons && i < merge->num_polys; i++)
			{
				if (merge->merge_data[i] < i)
				{
					bool const twice = bitDoubles && data.poly_list && ((uint32_t)data.poly_list[i].flags & 0x80000000u) != 0;

					total += twice ? 2 : 1;
				}
			}

			return total > 0x7fffffff ? 0x7fffffff : (int32_t)total;
		}
	}

	void PolyLinkLevel::Build(std::vector<PolyLinkTarget> const &all)
	{
		objects = all;
		placesOf.clear();

		for (size_t at = 0; at < objects.size(); at++)
		{
			placesOf[objects[at].number].push_back(at);
		}
	}

	// An object is used up when it is taken, and the first not used up is always the first not passed: so for each number it is enough to know how far along its places the items have
	// come (the module itself is used first: its place is passed over when it is met)
	void PolyCounts_AddLinked(PolyLinkLevel const &level, size_t self, int32_t const *wanted, size_t items, int32_t *count, int32_t *seen)
	{
		std::unordered_map<int32_t, size_t> along;

		for (size_t i = 0; i < items; i++)
		{
			std::unordered_map<int32_t, std::vector<size_t>>::const_iterator const found = level.placesOf.find(wanted[i]);

			if (found == level.placesOf.end())
			{
				continue;
			}

			std::vector<size_t> const &places = found->second;
			size_t &at = along[wanted[i]];

			while (at < places.size() && places[at] == self)
			{
				at++;
			}

			if (at >= places.size())
			{
				continue;
			}

			PolyLinkTarget const &taken = level.objects[places[at]];

			if (taken.hasShape)
			{
				at++;
				(*seen)++;

				int64_t const sum = (int64_t)*count + taken.count;

				*count = sum > 0x7fffffff ? 0x7fffffff : (int32_t)sum;
			}
		}
	}

	size_t PolyCounts_Read(File_Chunk *level, std::vector<PolyCountRow> *rows)
	{
		if (!rows)
		{
			return 0;
		}

		rows->clear();

		if (!level)
		{
			return 0;
		}

		try
		{
			List<Object_Chunk *> listed;

			level->list_objects(&listed);

			std::vector<Object_Chunk *> objects;

			for (LIF<Object_Chunk *> each(&listed); !each.done(); each.next())
			{
				if (each())
				{
					objects.push_back(each());
				}
			}

			ObjectKeys const keys(level);
			std::vector<PolyLinkTarget> targets;
			PolyLinkLevel linkLevel;

			targets.reserve(objects.size());

			for (Object_Chunk *const one : objects)
			{
				Shape_Chunk *const shape = one->get_assoc_shape();
				PolyLinkTarget target = { (int32_t)one->object_data.index_num, shape != nullptr, shape ? CountOfShape(shape) : 0 };

				targets.push_back(target);
			}

			linkLevel.Build(targets);

			for (size_t at = 0; at < objects.size() && rows->size() < kPolyCountRowsMost; at++)
			{
				Object_Chunk *const object = objects[at];
				Shape_Chunk *const shape = object->get_assoc_shape();

				if (!shape || host::Cage_IsName(object->object_data.o_name, sizeof(object->object_data.o_name)))
				{
					continue;   // (no shape: nothing to count; the storage cube, avpx_cage.h: the editor's, never the map's)
				}

				PolyCountRow row;

				keys.KeyOf(object, row.id);

				size_t length = 0;

				while (length < sizeof(object->object_data.o_name) && object->object_data.o_name[length] != 0)
				{
					length++;
				}

				row.name.assign(object->object_data.o_name, length);
				row.number = (int32_t)object->object_data.index_num;
				row.place[0] = object->object_data.location.x;
				row.place[1] = object->object_data.location.y;
				row.place[2] = object->object_data.location.z;
				row.count = CountOfShape(shape);
				row.seen = 1;
				row.linked = false;
				Object_Header_Chunk *const header = object->get_header();

				row.placed = header && (header->flags & 0x400) != 0;

				// The links: the first MODULEDT's first VMDARRAY (a plain-bytes chunk gives none)
				Chunk_With_Children const *const module = AsHolder(object->lookup_single_child("MODULEDT"));
				Chunk *const array = module ? module->lookup_single_child("VMDARRAY") : nullptr;

				if (array && !array->r_u_miscellaneous())
				{
					VModule_Array_Chunk const *const links = (VModule_Array_Chunk *)array;

					row.linked = links->num_array_items > 0 && links->vmod_array;

					if (row.linked)
					{
						// the objects not yet used (all but this one) are taken in the order of the list's items
						std::vector<int32_t> wanted;

						wanted.reserve((size_t)links->num_array_items);

						for (int i = 0; i < links->num_array_items; i++)
						{
							wanted.push_back((int32_t)links->vmod_array[i].object_index);
						}

						PolyCounts_AddLinked(linkLevel, at, wanted.data(), wanted.size(), &row.count, &row.seen);
					}
				}

				rows->push_back(row);
			}
		}
		catch (std::exception const &)
		{
			rows->clear();
		}

		return rows->size();
	}

	uint32_t PolyCountColour(PolyCountRow const &row)
	{
		if (!row.linked)
		{
			return 0xFFFFFF;
		}

		if (row.count < 1200)
		{
			return 0x00FF00;
		}

		if (row.count < 1500)
		{
			return 0x0000FF;
		}

		if (row.count < 2000)
		{
			return 0xFF7F00;
		}

		return 0xFFFF00;
	}

	std::string PolyCountText(PolyCountRow const &row)
	{
		return std::to_string((long long)row.count) + "\t" + std::to_string((long long)row.seen) + " m\t" + row.name;
	}

	bool PolyCounts_Level(File_Chunk *level, int64_t *shapes, int64_t *placed)
	{
		if (!shapes || !placed)
		{
			return false;
		}

		*shapes = 0;
		*placed = 0;

		if (!level)
		{
			return false;
		}

		try
		{
			List<Shape_Chunk *> listed;

			level->list_shapes(&listed);

			for (LIF<Shape_Chunk *> each(&listed); !each.done(); each.next())
			{
				Shape_Chunk *const shape = each();

				if (!shape)
				{
					continue;
				}

				int64_t const users = shape->list_assoc_objs().size();

				if (users == 0)
				{
					continue;   // 0x472807: a shape no object uses adds nothing
				}

				int64_t const count = CountOfShape(shape, false);

				*shapes += count;
				*placed += users * count;
			}
		}
		catch (std::exception const &)
		{
			*shapes = 0;
			*placed = 0;
			return false;
		}

		return true;
	}
}
