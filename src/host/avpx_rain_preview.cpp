// See avpx_rain_preview.h: the rain's roof preview, the part that reads the GAME (its modules, as AvPx's TakeRain finds their boxes, and the level's polygons as the
// alien ways list them). Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng, on autoplot_grid_game.cpp's pattern. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "3dc.h"
#include "module.h"
#include "inline.h"
#include "strategy_def.h"
#include "gamedef.h"
#include "bh_types.h"

#include "alien_ways_level.h"
#include "alien_ways_map.h"

#include "avpx_rain.h"
#include "avpx_rain_preview.h"
#include "avpx_rain_roofrule.h"
#include "level_file.h"
#include "level_view.h"
#include "polygon_items.h"
#include "track_view.h"

#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

extern double local_scale;   // editor_main.cpp: the level's scale (editor_shared.h)
extern SCENE Global_Scene;   // the game's own declaration (bh_far.cpp:55): which scene of the modules is in use (as level_view.cpp has it)

namespace host
{
	namespace
	{
		void RainPreviewAdd(std::vector<TrackLine> *lines, double x0, double z0, double x1, double z1, int32_t y)
		{
			TrackLine line;

			line.from[0] = (int32_t)x0;
			line.from[1] = y - kRainPreviewLift;
			line.from[2] = (int32_t)z0;
			line.to[0] = (int32_t)x1;
			line.to[1] = y - kRainPreviewLift;
			line.to[2] = (int32_t)z1;
			line.colour = kRainPreviewColour;
			lines->push_back(line);
		}
	}

	bool RainPreview_Lines(OpenLevelFile *open, std::vector<TrackLine> *lines, std::string *words)
	{
		lines->clear();

		SCENEMODULE *const scene = Global_ModulePtr ? Global_ModulePtr[Global_Scene] : nullptr;

		if (!open || !open->Level() || !scene)
		{
			*words = "no level is open";
			return true;
		}

		std::vector<AlienWaysPolygon> polygons;
		std::vector<AlienWaysRange> ranges;
		std::vector<AlienWaysLevelDoor> doors;
		AlienWaysLevelCounts counts = {};
		char const *const refused = AlienWaysLevel_List(&polygons, &ranges, &doors, &counts);

		if (refused)
		{
			*words = std::string("none: the level's polygons: ") + refused;
			return false;
		}

		// THE TICKED MODULES IN AvPx'S ORDER (Vasquez's SHOULD on ccb5193d: the every-module cap gives its cells in the records' order, so the preview goes in it too):
		// every module of the game's scene by the object it is (its own name and place, as the Path screen's tints find it), then the rain records in the file's
		// order, each taking the module whose object has its number and its name, the first record of a number only, as AvPx's TakeRain takes them
		std::map<std::pair<int32_t, std::string>, int32_t> sceneOf;

		for (int32_t m = 0; m < ModuleArraySize; m++)
		{
			MODULE const *const room = scene->sm_marray[m];

			// the level's own rooms only, as AvPx's readers take them: not the infinite module the loader puts at the array's start
			if (!room || room->m_type != mtype_module || (room->m_flags & m_flag_infinite))
			{
				continue;
			}

			std::string name;
			int32_t world[3];
			uint8_t id[8];
			RainModule object;

			if (LevelView_ModuleOwnName(m, &name) && LevelView_ModuleWorld(m, world) &&
				PolygonItems_ModuleObject(open->Level(), name.c_str(), world, local_scale > 0.0 ? local_scale : 1.0, id) && RainModule_OfObject(open, id, &object))
			{
				sceneOf.emplace(std::make_pair(object.index, object.name), m);   // the first module of an object only
			}
		}

		RainRead read;

		RainModules_Read(open, &read);   // a level whose AvPx data can't be read has no rain the editor knows of: no records

		size_t modules = 0, boxOnly = 0, cells = 0, open_ = 0, leftOut = 0;
		long long cellsAll = 0;
		std::set<int32_t> numbers;

		for (RainModule const &record : read.modules)
		{
			auto const found = sceneOf.find(std::make_pair(record.index, record.name));   // auto: Snyk Code can't parse a map iterator spelled out (ca2239be)

			if (numbers.count(record.index) || found == sceneOf.end())
			{
				continue;   // a second record of a number, or one no module of the scene answers: AvPx leaves it out
			}

			numbers.insert(record.index);

			MODULE const *const room = scene->sm_marray[found->second];
			long long const box64[6] = { (long long)room->m_world.vx + room->m_minx, (long long)room->m_world.vy + room->m_miny, (long long)room->m_world.vz + room->m_minz,
			                             (long long)room->m_world.vx + room->m_maxx, (long long)room->m_world.vy + room->m_maxy, (long long)room->m_world.vz + room->m_maxz };
			bool inside = true;

			for (long long const b : box64)
			{
				inside = inside && b >= -kRainRoofFarthest && b <= kRainRoofFarthest;
			}

			if (!inside || box64[3] <= box64[0] || box64[4] <= box64[1] || box64[5] <= box64[2])
			{
				continue;   // AvPx's TakeRain leaves such a module out: it doesn't rain at all
			}

			int32_t const box[6] = { (int32_t)box64[0], (int32_t)box64[1], (int32_t)box64[2], (int32_t)box64[3], (int32_t)box64[4], (int32_t)box64[5] };
			RainRoofMap map;

			RainRoofs_Make(polygons, box, kRainRoofCell, &map);

			long long const mapCells = (long long)map.cellsX * map.cellsZ;

			// EVERY MODULE'S CAP, AvPxRoofs_MakeAll's: a module whose map would pass it rains in its whole box there, so its whole box is outlined, at its bottom
			if (map.cellsX <= 0 || cellsAll + mapCells > kRainRoofMostCellsAll)
			{
				if (lines->size() + 4 > kRainPreviewMostLines)
				{
					leftOut++;
					continue;
				}

				boxOnly++;
				RainPreviewAdd(lines, box[0], box[2], box[3], box[2], box[4]);
				RainPreviewAdd(lines, box[3], box[2], box[3], box[5], box[4]);
				RainPreviewAdd(lines, box[3], box[5], box[0], box[5], box[4]);
				RainPreviewAdd(lines, box[0], box[5], box[0], box[2], box[4]);
				continue;
			}

			cellsAll += mapCells;
			modules++;
			cells += map.stop.size();

			bool full = false;

			for (int32_t j = 0; j < map.cellsZ && !full; j++)
			{
				for (int32_t i = 0; i < map.cellsX && !full; i++)
				{
					size_t const k = (size_t)j * (size_t)map.cellsX + (size_t)i;

					if (!map.open[k])
					{
						continue;
					}

					// THE LINES' CAP, held inside a module too (Vasquez's NIT on ccb5193d): a cell adds at most 4, so it stops before one could pass it
					if (lines->size() + 4 > kRainPreviewMostLines)
					{
						full = true;
						leftOut++;
						break;
					}

					open_++;

					// the cell's square, its sides at the module's edge held inside the box
					double const x0 = (double)box[0] + (double)i * map.cell, z0 = (double)box[2] + (double)j * map.cell;
					double const x1 = x0 + map.cell < (double)box[3] ? x0 + map.cell : (double)box[3], z1 = z0 + map.cell < (double)box[5] ? z0 + map.cell : (double)box[5];
					int32_t const y = map.stop[k];

					// each side whose neighbour doesn't rain, is past the module's edge, or lands more than a step apart
					auto edge = [&](int32_t ni, int32_t nj) {
						if (ni < 0 || nj < 0 || ni >= map.cellsX || nj >= map.cellsZ)
						{
							return true;
						}

						size_t const n = (size_t)nj * (size_t)map.cellsX + (size_t)ni;
						long long const apart = (long long)map.stop[n] - y;

						return !map.open[n] || apart >= kRainPreviewStep || -apart >= kRainPreviewStep;
					};

					if (edge(i - 1, j)) RainPreviewAdd(lines, x0, z0, x0, z1, y);
					if (edge(i + 1, j)) RainPreviewAdd(lines, x1, z0, x1, z1, y);
					if (edge(i, j - 1)) RainPreviewAdd(lines, x0, z0, x1, z0, y);
					if (edge(i, j + 1)) RainPreviewAdd(lines, x0, z1, x1, z1, y);
				}
			}
		}

		*words = "modules " + std::to_string((unsigned long long)modules) + ", cells " + std::to_string((unsigned long long)cells) + ", open " +
			std::to_string((unsigned long long)open_) + ", lines " + std::to_string((unsigned long long)lines->size()) +
			(boxOnly ? ", " + std::to_string((unsigned long long)boxOnly) + " past every module's cap (their whole box)" : "") +
			(leftOut ? ", " + std::to_string((unsigned long long)leftOut) + " cut at " + std::to_string((unsigned long long)kRainPreviewMostLines) + " lines" : "");
		return true;
	}
}
