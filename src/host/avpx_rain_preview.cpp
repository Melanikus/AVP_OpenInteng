// See avpx_rain_preview.h: the rain's roof preview, the part that reads the GAME (its modules, as AvPx's TakeRain finds their boxes, and the level's polygons as the
// alien ways list them). Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng, on autoplot_grid_game.cpp's pattern. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
// Modified 2026-12-01 by Melanikus (Frost) for AVP_OpenInteng, at the avpx pin move to AvP #329's merge (dffb2c3c): AvPx's own rule, from the sky, and its overlap
// rule, through the pin, in place of the editor's copy of the old rule (Bishop's Q2 (a): "the preview shows exactly what the game rains")
// Modified 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng: the drops' lean (avpx_rain_preview.h), each room's wind through AvPx's own Drift; each room's
// record as the game takes it (RainModules_Taken: a held-back version 3 drawn straight down; Frost's NIT 1 on acce9e99, Bishop 12-01).

#include "3dc.h"
#include "module.h"
#include "inline.h"
#include "strategy_def.h"
#include "gamedef.h"
#include "bh_types.h"

#include "alien_ways_level.h"
#include "alien_ways_map.h"

#include "avpx_rain_roofs.h"   // AvPx's own rule: the roof maps from the sky (AvPxRoofs_MakeAll)
#include "avpx_rain_world.h"   // AvPx's overlap rule: one owner and one landing for every spot (CellOwnedByAnother, PointOwner)

#include "avpx_rain.h"
#include "avpx_rain_preview.h"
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

		// THE DROPS' LEAN: one line from where a drop lands at (x, y, z), a little above it as the edges are, up kRainPreviewLeanRise and back the way the wind
		// came: a drop moves (driftX, driftZ) for each unit it falls (AvPx's Drift), so over its last kRainPreviewLeanRise it came from that far upwind. y grows down
		void RainPreviewLean(std::vector<TrackLine> *lines, double x, double z, int32_t y, double driftX, double driftZ)
		{
			TrackLine line;

			line.from[0] = (int32_t)x;
			line.from[1] = y - kRainPreviewLift;
			line.from[2] = (int32_t)z;
			line.to[0] = (int32_t)(x - driftX * kRainPreviewLeanRise);   // the drift is at most tan 30 a unit: within 2 m of x, inside AvPx's bound
			line.to[1] = y - kRainPreviewLift - kRainPreviewLeanRise;
			line.to[2] = (int32_t)(z - driftZ * kRainPreviewLeanRise);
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

		// THE SKY, as AvPx's AvPxRain_BuildRoofs works it out (avpx_rain_roofs_level.cpp): the highest top (the smallest y: y grows down) of every module of the
		// scene but the infinite one, the list read until its first null as the game walks it, held to AvPx's bound on a place. Each ticked box's lines start
		// there (AvPxRoofs_Make holds them to at most 64 m above its own top). Ten lines of the game's, kept the same; the game's sits inside the function that
		// reads the loaded level, which the preview can't call: it shows the open level's ticks, edits not yet saved included
		long long sky = 0;
		bool haveSky = false;
		MODULE **const sceneList = MainSceneArray[0] ? MainSceneArray[0]->sm_marray : 0;

		for (int32_t m = 0; sceneList && sceneList[m]; m++)
		{
			MODULE const *const module = sceneList[m];

			if (module->m_flags & m_flag_infinite)
			{
				continue;
			}

			long long const top = (long long)module->m_world.vy + module->m_miny;

			if (top >= -kAvPxRoofFarthest && top <= kAvPxRoofFarthest && (!haveSky || top < sky))
			{
				sky = top;
				haveSky = true;
			}
		}

		RainRead read;

		RainModules_Read(open, &read);   // a level whose AvPx data can't be read has no rain the editor knows of: no records

		// THE TICKED BOXES, in AvPx's order, each with the sky as its 7th number, as AvPxRain_BuildRoofs gives them to AvPxRoofs_MakeAll
		std::vector<std::vector<int> > boxes;
		std::vector<AvPxRainWorld::Box> rooms;
		std::vector<std::pair<int32_t, int32_t> > winds;   // each box's room's wind: its direction and its lean (kRainNoWind: AvPx's own drift)
		std::set<int32_t> numbers;

		// THE RECORD THE GAME TAKES for each room (RainModules_Taken, Frost's rule from the pin; Bishop 12-01: "the preview shows exactly what the game rains"):
		// the first record AvPx keeps whose name is its module's, a held-back version 3 among them, drawn as AvPx rains it, straight down
		std::map<int32_t, std::string> sceneNames;

		for (auto const &one : sceneOf)   // auto: Snyk Code can't parse a map iterator spelled out (ca2239be)
		{
			sceneNames.emplace(one.first.first, one.first.second);
		}

		for (RainAsAvPx const &takenRecord : RainModules_Taken(read, sceneNames))
		{
			RainModule const &record = takenRecord.module;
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
				inside = inside && b >= -kAvPxRoofFarthest && b <= kAvPxRoofFarthest;
			}

			if (!inside || box64[3] <= box64[0] || box64[4] <= box64[1] || box64[5] <= box64[2])
			{
				continue;   // AvPx's TakeRain leaves such a module out: it doesn't rain at all
			}

			AvPxRainWorld::Box world;

			world.xMin = box64[0];
			world.yMin = box64[1];
			world.zMin = box64[2];
			world.xMax = box64[3];
			world.yMax = box64[4];
			world.zMax = box64[5];
			rooms.push_back(world);
			winds.push_back(std::make_pair(record.windDirection, record.windLean));
			boxes.push_back({ (int)box64[0], (int)box64[1], (int)box64[2], (int)box64[3], (int)box64[4], (int)box64[5], haveSky ? (int)sky : (int)box64[1] });
		}

		// AvPx's ROOF MAPS, its own rule and its every-module cap (AvPxRoofs_MakeAll), with every door open: a door only hides drops while it is shut, and the
		// stops are the level with every door open. A module past the cap rains in its whole box (kept false)
		std::vector<AvPxRoofMap> maps;
		std::vector<bool> kept;

		AvPxRoofs_MakeAll(polygons, boxes, kAvPxRoofCell, kAvPxRoofMostCellsAll, &maps, &kept, nullptr);

		// AvPx'S OVERLAP RULE, as its RainWorld_Make reads it: every ticked box through the grid, under AvPx's bound of room reads. A cell wholly another
		// room's is left to it (CellOwnedByAnother), and a kept cell is drawn at the landing PointOwner gives the middle of its part inside the box
		std::vector<AvPxRoofMap const *> mapOf(boxes.size(), nullptr);

		for (size_t r = 0; r < boxes.size() && r < maps.size() && r < kept.size(); r++)
		{
			mapOf[r] = kept[r] && maps[r].cellsX > 0 && maps[r].cellsZ > 0 && maps[r].cell > 0 ? &maps[r] : nullptr;
		}

		AvPxRainWorld::RoomGrid grid;
		long long readsLeft = AvPxRainWorld::kMostRoomReads;
		AvPxRainWorld::Others others;

		grid.Build(rooms);
		others.boxes = &rooms;
		others.maps = &mapOf;
		others.grid = &grid;
		others.readsLeft = &readsLeft;

		size_t modules = 0, boxOnly = 0, cells = 0, open_ = 0, leftOut = 0, leftToAnother = 0, leanLines = 0;
		double firstDx = 0.0, firstDz = 0.0;   // the first lean line's: how far a drop moves in x and z over its last kRainPreviewLeanRise

		// a lean line at a cell's middle (x, z), landing at y, for box r, while the cap leaves room; the first one's lean kept for the words
		auto const lean = [&](size_t r, double x, double z, int32_t y) {
			double driftX = 0.0, driftZ = 0.0;

			AvPxRainWorld::Drift(winds[r].first, winds[r].second, AvPxRainWorld::kStockMeanSlant, &driftX, &driftZ);

			if (lines->size() + 1 > kRainPreviewMostLines)
			{
				return false;
			}

			if (leanLines == 0)
			{
				firstDx = driftX * kRainPreviewLeanRise;
				firstDz = driftZ * kRainPreviewLeanRise;
			}

			RainPreviewLean(lines, x, z, y, driftX, driftZ);
			leanLines++;
			return true;
		};

		for (size_t r = 0; r < boxes.size(); r++)
		{
			std::vector<int> const &box = boxes[r];

			// a module past every module's cap (no map): it rains in its whole box there, so its whole box is outlined, at its bottom
			if (!mapOf[r])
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

				bool room = true;

				for (long long z = (long long)box[2] + kAvPxRoofCell * kRainPreviewLeanEvery / 2; room && z < box[5]; z += (long long)kAvPxRoofCell * kRainPreviewLeanEvery)
				{
					for (long long x = (long long)box[0] + kAvPxRoofCell * kRainPreviewLeanEvery / 2; room && x < box[3]; x += (long long)kAvPxRoofCell * kRainPreviewLeanEvery)
					{
						room = lean(r, (double)x, (double)z, box[4]);
					}
				}

				leftOut += room ? 0 : 1;
				continue;
			}

			AvPxRoofMap const &map = *mapOf[r];
			size_t const mapCells = (size_t)map.cellsX * (size_t)map.cellsZ;
			std::vector<char> rains(mapCells, 0);
			std::vector<long long> lands(mapCells, 0);

			modules++;
			cells += mapCells;

			for (int const k : map.open)
			{
				if (k < 0 || (size_t)k >= mapCells || (size_t)k >= map.stop.size())
				{
					continue;
				}

				if (AvPxRainWorld::CellOwnedByAnother(others, (int)r, map, k))
				{
					leftToAnother++;
					continue;
				}

				// where its drops land: the landing PointOwner gives the middle of its part inside the box (its own stop if not known)
				long long const x0 = (long long)box[0] + (long long)(k % map.cellsX) * map.cell, z0 = (long long)box[2] + (long long)(k / map.cellsX) * map.cell;
				long long const x1 = x0 + map.cell < box[3] ? x0 + map.cell : box[3], z1 = z0 + map.cell < box[5] ? z0 + map.cell : box[5];
				long long landing = map.stop[(size_t)k];

				AvPxRainWorld::PointOwner(others, (x0 + x1) / 2, (z0 + z1) / 2, &landing);
				rains[(size_t)k] = 1;
				lands[(size_t)k] = landing;
				open_++;
			}

			bool full = false;

			for (int32_t j = 0; j < map.cellsZ && !full; j++)
			{
				for (int32_t i = 0; i < map.cellsX && !full; i++)
				{
					size_t const k = (size_t)j * (size_t)map.cellsX + (size_t)i;

					if (!rains[k])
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

					// the cell's square, its sides at the module's edge held inside the box
					double const x0 = (double)box[0] + (double)i * map.cell, z0 = (double)box[2] + (double)j * map.cell;
					double const x1 = x0 + map.cell < (double)box[3] ? x0 + map.cell : (double)box[3], z1 = z0 + map.cell < (double)box[5] ? z0 + map.cell : (double)box[5];
					int32_t const y = (int32_t)lands[k];   // a stop of one of AvPx's maps: inside its bound

					// each side whose neighbour doesn't rain, is past the module's edge, or lands more than a step apart
					auto edge = [&](int32_t ni, int32_t nj) {
						if (ni < 0 || nj < 0 || ni >= map.cellsX || nj >= map.cellsZ)
						{
							return true;
						}

						size_t const n = (size_t)nj * (size_t)map.cellsX + (size_t)ni;
						long long const apart = lands[n] - y;

						return !rains[n] || apart >= kRainPreviewStep || -apart >= kRainPreviewStep;
					};

					if (edge(i - 1, j)) RainPreviewAdd(lines, x0, z0, x0, z1, y);
					if (edge(i + 1, j)) RainPreviewAdd(lines, x1, z0, x1, z1, y);
					if (edge(i, j - 1)) RainPreviewAdd(lines, x0, z0, x1, z0, y);
					if (edge(i, j + 1)) RainPreviewAdd(lines, x0, z1, x1, z1, y);
				}
			}

			// ITS LEAN: the middle cell of every kRainPreviewLeanEvery x kRainPreviewLeanEvery block that rains, at the height its drops land
			bool room = !full;

			for (int32_t j = kRainPreviewLeanEvery / 2; room && j < map.cellsZ; j += kRainPreviewLeanEvery)
			{
				for (int32_t i = kRainPreviewLeanEvery / 2; room && i < map.cellsX; i += kRainPreviewLeanEvery)
				{
					size_t const k = (size_t)j * (size_t)map.cellsX + (size_t)i;

					if (!rains[k])
					{
						continue;
					}

					double const x0 = (double)box[0] + (double)i * map.cell, z0 = (double)box[2] + (double)j * map.cell;
					double const x1 = x0 + map.cell < (double)box[3] ? x0 + map.cell : (double)box[3], z1 = z0 + map.cell < (double)box[5] ? z0 + map.cell : (double)box[5];

					room = lean(r, (x0 + x1) / 2, (z0 + z1) / 2, (int32_t)lands[k]);
				}
			}

			leftOut += (!full && !room) ? 1 : 0;
		}

		*words = "modules " + std::to_string((unsigned long long)modules) + ", cells " + std::to_string((unsigned long long)cells) + ", open " +
			std::to_string((unsigned long long)open_) + ", lines " + std::to_string((unsigned long long)lines->size()) +
			(leftToAnother ? ", " + std::to_string((unsigned long long)leftToAnother) + " left to another room (AvPx's overlap rule)" : "") +
			(boxOnly ? ", " + std::to_string((unsigned long long)boxOnly) + " past every module's cap (their whole box)" : "") +
			(leftOut ? ", " + std::to_string((unsigned long long)leftOut) + " cut at " + std::to_string((unsigned long long)kRainPreviewMostLines) + " lines" : "") +
			", lean lines " + std::to_string((unsigned long long)leanLines) + (leanLines ? ", the first leans dx " + std::to_string(std::llround(firstDx)) + " dz " +
			std::to_string(std::llround(firstDz)) + " over " + std::to_string((long long)kRainPreviewLeanRise) : "");
		return true;
	}
}
