// See sky_ships_view.h. Written 2026-12-14 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE BAKE: the game never opens a shape file, so "Add a shape..." copies the shape's points, triangles and picture into the level's
// record, through the readers the placement picker uses, each of which takes the file as hostile (shape_search.h, shape_import.h,
// shape_thumb.h, the picker's RIM reading). The record written is read back by the game's own reader before it is kept.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <string>
#include <vector>

#include "sky_ships_view.h"

#include "avpx_data.h"
#include "dialog_box.h"
#include "dialogs.h"
#include "level_file.h"
#include "level_objects.h"
#include "level_view.h"
#include "gizmo.h"
#include "pick_ray.h"
#include "ship_record.h"
#include "sky_map_balls.h"
#include "sky_map_handles.h"
#include "shape_import.h"
#include "shape_picker_screen.h"
#include "shape_search.h"
#include "shape_thumb.h"
#include "shape_thumb_render.h"
#include "star_edit.h"
#include "star_proof_view.h"
#include "state_line.h"
#include "track_view.h"
#include "editor_keys.h"   // the editor's own key and message names
#include "editor_window.h"   // EditorWindow_KeyHeld

namespace
{
	// ON SKY MAP A SHIP IS AN ICON, not to scale: a real ship would be far less than a pixel (its apparent size is for the preview, the
	// sky as seen). ITS CHEAT (added 2026-12-14): its orbit is drawn outside its parent's gimbal (the handles of a selected body,
	// sky_map_handles.h, whether or not that body is selected), "the cheated orbit and ship size must be larger than the gimbals for the
	// parent planet"; the real radius shows once it is the larger one. Its length is at least half its parent's drawn width at every
	// zoom and never under kSkyShipCheatPixels while the parent is small, easing to kSkyShipLeastPixels as the parent's real disc grows
	double const kSkyShipLeastShare = 100.0;   // the bodies' least half-width: the eye's distance over this (StarOrbit_Draw)
	double const kSkyShipCheatPixels = 64.0;   // zoomed out, its length on the screen
	double const kSkyShipLeastPixels = 32.0;   // zoomed in, its least length
	double const kSkyShipOfParent = 0.5;       // never under this share of its parent's drawn width: "at least half the planet's size"
	double const kSkyShipCheatGone = 10.0;     // the length has eased once the parent's real disc is this many bodies' least widths wide
	double const kSkyShipPastGimbal = 0.15;    // the sky left between the gimbal and the ship, as a share of the gimbal's reach
	double const kSkyShipBoxReach = 2.3;       // the selected body's box reaches about this many of its half-widths on the screen
	double viewFocal = 500.0;   // the view's pixels for a unit of width a unit ahead (SkyShips_Focal), for the sizes in pixels
	double const kSkyShipHitLeast = 8.0;   // a press takes a ship within this many pixels of its middle, or half its length if that is more

	// Each ship as the last frame drew it, in the order of Ships()
	struct DrawnShip
	{
		bool drawn = false;
		double centre[3] = {};   // its place, before it is pulled toward the eye
		double half = 0.0;       // half its drawn length, the level's millimetres
		double reach = 0.0;      // the pixels round its middle a press takes it within
		double axis[3][3] = {};  // the axes its yaw, pitch and roll turn about, in the world
		double ring = 0.0;       // its rings' radius, the level's millimetres
		double factor = 1.0;     // how much its orbit is drawn larger than it is (to clear the parent's gimbal)
		host::SkyHandles grips;  // the selected one's orbit grips
		StarSystem::Way follow = { 0.0, 0.0, 0.0 };   // where it is drawn, as a place of the system (kilometres)
	};

	bool ringsShown = false;       // the selected one's three rings: on "Set orientation"
	int64_t shipClock = 0;         // the clock as last drawn
	StarSystem::System gripSystem; // the level's system at a drag's press

	double const kSkyShipGripOfTheEye = 1.0 / 90.0;   // a grip's half-width over its distance from the eye, as the bodies' (sky_map_handles.cpp)

	// the grip drag: the handle held, the record and the grips as they were at the press
	host::SkyHandle gripHeld = host::SkyHandle::None;
	ShipRecord::Ship gripWas = {};
	host::SkyHandles gripAtPress;
	double gripFactor = 1.0;
	host::PickCamera gripCamera;
	host::GizmoFrame gripFrame;
	double gripFrom[3] = {};

	// The ship's orbit as a body's (star_system.h), in kilometres: a body's distances are thousands of them, so it is given kilometres and
	// what comes back is a thousand times too long
	StarSystem::Body ShipBody(ShipRecord::Ship const &ship)
	{
		StarSystem::Body body = {};
		body.closest = ship.closestKm;
		body.farthest = ship.farthestKm;
		body.node = ship.node;
		body.tilt = ship.tilt;
		body.closestAngle = ship.closestAngle;
		return body;
	}

	// THE ORBIT'S GRIPS, as a body's: periapsis and apoapsis (amber), the node out past where the orbit rises through the flat and the tilt
	// on its arm above it (cyan). parentAt: the parent's drawn middle; mmPerKm: the orbit's drawn scale
	host::SkyHandles ShipGrips(ShipRecord::Ship const &ship, int32_t const parentAt[3], double mmPerKm, host::StarOrbitLook const &look)
	{
		host::SkyHandles grips;
		StarSystem::Body const body = ShipBody(ship);
		StarSystem::Orbit const orbit = StarSystem::OrbitOf(body);
		StarSystem::Way along, quarter, square;
		StarSystem::CircleWays(body, &along, &quarter, &square);
		StarSystem::Way const node = StarSystem::Times(StarSystem::FromNode(body, 0.0), 1.0 / 1000.0);   // kilometres
		double nodeWay[3], arm[3], closestWay[3];

		host::StarOrbit_WorldWay(node, nodeWay);
		host::StarOrbit_WorldWay(StarSystem::Times(StarSystem::Plus(quarter, square), 1.0 / sqrt(2.0)), arm);
		host::StarOrbit_WorldWay(orbit.closestWay, closestWay);
		host::StarOrbit_WorldWay(square, grips.square);
		host::StarOrbit_WorldWay(StarSystem::Way { 0.0, 0.0, 1.0 }, grips.up);

		auto halfAt = [&](double const at[3]) {
			double const dx = at[0] - look.eye[0], dy = at[1] - look.eye[1], dz = at[2] - look.eye[2];
			return look.eyeKnown ? sqrt(dx * dx + dy * dy + dz * dz) * kSkyShipGripOfTheEye : 300.0;
		};

		double *const closest = grips.at[(int)host::SkyHandle::Closest], *const farthest = grips.at[(int)host::SkyHandle::Farthest];
		double *const nodeGrip = grips.at[(int)host::SkyHandle::Node], *const tilt = grips.at[(int)host::SkyHandle::Tilt];

		for (int k = 0; k < 3; k++)
		{
			grips.parent[k] = parentAt[k];
			grips.closestWay[k] = closestWay[k];
			closest[k] = grips.parent[k] + closestWay[k] * (double)ship.closestKm * mmPerKm;
			farthest[k] = grips.parent[k] - closestWay[k] * (double)ship.farthestKm * mmPerKm;
			nodeGrip[k] = grips.parent[k] + nodeWay[k] * 1.25 * mmPerKm;
		}

		double const armLength = std::max(0.35 * (double)(ship.closestKm + ship.farthestKm) / 2.0 * mmPerKm, 7.0 * halfAt(nodeGrip));

		for (int k = 0; k < 3; k++)
		{
			tilt[k] = nodeGrip[k] + arm[k] * armLength;
		}

		for (host::SkyHandle const grip : { host::SkyHandle::Closest, host::SkyHandle::Farthest, host::SkyHandle::Node, host::SkyHandle::Tilt })
		{
			grips.on[(int)grip] = true;
			grips.half[(int)grip] = halfAt(grips.at[(int)grip]);
		}

		grips.scale = mmPerKm;
		grips.grip = grips.half[(int)host::SkyHandle::Node];
		grips.shown = mmPerKm > 0.0;
		return grips;
	}

	double const kSkyShipRingPixels = 40.0;   // the rings' least radius on the screen; wider than the ship where that is more

	// the ring drag: 0 yaw, 1 pitch, 2 roll, -1 none
	int ringHeld = -1;
	host::PickCamera ringCamera;
	host::GizmoFrame ringFrame;
	double ringFrom[3] = {};
	int ringAngleWas = 0;

	// A place on one of a drawn ship's rings, a share of a turn round from its start
	void RingPoint(DrawnShip const &ship, int ring, double round, double out[3])
	{
		double const *const axis = ship.axis[ring];
		double const spare[3] = { fabs(axis[0]) < 0.9 ? 1.0 : 0.0, fabs(axis[0]) < 0.9 ? 0.0 : 1.0, 0.0 };
		double const u[3] = { axis[1] * spare[2] - axis[2] * spare[1], axis[2] * spare[0] - axis[0] * spare[2], axis[0] * spare[1] - axis[1] * spare[0] };
		double const length = sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);
		double const v[3] = { axis[1] * u[2] - axis[2] * u[1], axis[2] * u[0] - axis[0] * u[2], axis[0] * u[1] - axis[1] * u[0] };
		double const angle = round * 2.0 * StarSystem::kPi;

		for (int k = 0; k < 3; k++)
		{
			out[k] = ship.centre[k] + ship.ring * (u[k] * cos(angle) + v[k] * sin(angle)) / (length > 0.0 ? length : 1.0);
		}
	}

	int &AngleOf(ShipRecord::Ship &ship, int ring)
	{
		return ring == 0 ? ship.yaw : ring == 1 ? ship.pitch : ship.roll;
	}

	std::vector<DrawnShip> drawnShips;
	int shipSelected = -1;   // its place in Ships(), -1 for none
	bool liningUp = false;   // lining up the rooms with the home ship's hull (SkyShips_LiningUp)

	int32_t Whole(double value)
	{
		return (int32_t)std::max(-1.0e9, std::min(1.0e9, value));
	}

	// Where a place of the world lands on the view; false when it is not ahead of the eye
	bool OnScreen(host::PickCamera const &camera, double const world[3], double *x, double *y, double *ahead)
	{
		int32_t const at[3] = { Whole(world[0]), Whole(world[1]), Whole(world[2]) };

		return host::PickRay_Project(camera, at, x, y, ahead) && *ahead > 0.0 && fabs(*x) < 1.0e6 && fabs(*y) < 1.0e6;
	}

	// A name as the status line and the state line can carry it
	std::string SaidName(char const *name, size_t most)
	{
		std::string said(name, strnlen(name, most));

		for (char &c : said)
		{
			c = (c == '"') ? '\'' : (c == '|' || c == '~') ? ' ' : c;
		}

		return said;
	}

	std::wstring Wide(std::string const &narrow)
	{
		int const letters = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), nullptr, 0);
		std::wstring wide(letters > 0 ? (size_t)letters : 0, L'\0');

		if (letters > 0)
		{
			MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), &wide[0], letters);
		}

		return wide;
	}

	// The level's records, and its star system when the level holds one (not a draft)
	bool ReadLevel(host::AvpxBlock *block, StarSystem::System *system)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || host::AvpxData_Read(open, block) != host::AvpxDataResult::Done || block->damaged)
		{
			return false;
		}

		bool has = false;
		size_t taken = 0;
		host::StarOrbit_TakeRecord(block->records, system, &has, &taken);
		return has;
	}

	// The ships in the records, each read by the game's reader; read again when the level's bytes change
	std::vector<ShipRecord::Ship> &Ships()
	{
		static std::vector<ShipRecord::Ship> ships;   // a ring's drag turns one here until the release writes it
		static LevelSeen seen;   // the level the list was read from (level_file.h)
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		switch (seen.Look(open))
		{
			case LevelSeenAs::TheSame:
				if (open)
				{
					return ships;
				}

				break;   // (no level: the empty list, made again below, as it always was)
			case LevelSeenAs::AnotherOpen:
				shipSelected = -1;   // another level: its ships are others
				liningUp = false;
				break;
			case LevelSeenAs::ChangedSince:
				break;   // the same level, edited: read again, the selection kept
		}

		ships.clear();
		host::AvpxBlock block;

		if (open && host::AvpxData_Read(open, &block) == host::AvpxDataResult::Done && !block.damaged)
		{
			for (host::AvpxRecord const &record : block.records)
			{
				ShipRecord::Ship ship = {};

				if (record.kind == ShipRecord::kRecordName && record.bytes.size() > 12 && (int)ships.size() < ShipRecord::kMostShips
					&& ShipRecord::Read(record.bytes.data() + 12, (int)record.bytes.size() - 12, &ship).read)
				{
					ships.push_back(std::move(ship));
				}
			}
		}

		return ships;
	}

	// The picture brought to a size the record takes, in 256 colours (a RIM's own colours are that already)
	void BakePicture(host::ShapeThumbTexture const &texture, ShipRecord::Ship *ship)
	{
		int const width = (int)texture.width, height = (int)texture.height;
		int const wide = std::max(16, std::min(512, width) / 16 * 16);
		int const high = std::max(16, std::min(512, height));
		std::vector<uint32_t> colours((size_t)wide * high);

		for (int y = 0; y < high; y++)
		{
			for (int x = 0; x < wide; x++)
			{
				uint8_t const *const pixel = texture.bgra.data() + ((size_t)(y * height / high) * width + x * width / wide) * 4;
				colours[(size_t)y * wide + x] = (uint32_t)pixel[2] << 16 | (uint32_t)pixel[1] << 8 | pixel[0];
			}
		}

		std::map<uint32_t, int> numbers;

		for (uint32_t const colour : colours)
		{
			if (numbers.size() <= 256)
			{
				numbers.emplace(colour, 0);
			}
		}

		// more than 256 colours: cut to 3 bits of red, 3 of green and 2 of blue
		uint32_t const mask = numbers.size() > 256 ? 0xE0E0C0u : 0xFFFFFFu;
		numbers.clear();
		ship->width = wide;
		ship->height = high;
		ship->palette.assign(ShipRecord::kPaletteBytes, 0);
		ship->pixels.clear();

		for (uint32_t const colour : colours)
		{
			auto const found = numbers.emplace(colour & mask, (int)numbers.size());
			int const number = std::min(found.first->second, 255);

			if (found.second && number < 256)
			{
				ship->palette[(size_t)number * 3] = (uint8_t)((colour & mask) >> 16);
				ship->palette[(size_t)number * 3 + 1] = (uint8_t)((colour & mask) >> 8);
				ship->palette[(size_t)number * 3 + 2] = (uint8_t)(colour & mask);
			}

			ship->pixels.push_back((uint8_t)number);
		}
	}

	// THE SHAPE TURNED TO THE RECORD'S FRAME (added 2026-12-14: a ship stood across its own path, "pointing along it's top/down axis which
	// is weird"). The record's nose is toward -z and its deck up (-y: the game's y is down), but a shape file can lie any way. So the
	// longest of its axes becomes z, nose to tail, with the thinner end taken for the nose (engines make a tail bulky). A file lying along
	// x keeps its up; one standing along y is laid down. Turns only, never a mirror, so the outer side stays outer
	void TurnNoseForward(std::vector<float> *points, float const centre[3])
	{
		float lo[3] = { 0.0f, 0.0f, 0.0f }, hi[3] = { 0.0f, 0.0f, 0.0f };

		for (size_t i = 0; i + 2 < points->size(); i += 3)
		{
			for (int k = 0; k < 3; k++)
			{
				float const from = (*points)[i + k] - centre[k];
				lo[k] = std::min(lo[k], from);
				hi[k] = std::max(hi[k], from);
			}
		}

		float const size[3] = { hi[0] - lo[0], hi[1] - lo[1], hi[2] - lo[2] };
		int const along = (size[2] >= size[0] && size[2] >= size[1]) ? 2 : (size[0] >= size[1] ? 0 : 1);
		int const side = along == 0 ? 2 : 0, other = along == 1 ? 2 : 1;   // the two axes across it

		// how far from the middle line each end's last tenth reaches
		float low = 0.0f, high = 0.0f;

		for (size_t i = 0; i + 2 < points->size(); i += 3)
		{
			float const at = (*points)[i + along] - centre[along];
			float const out = hypotf((*points)[i + side] - centre[side], (*points)[i + other] - centre[other]);

			if (at <= lo[along] + size[along] / 10.0f)
			{
				low = std::max(low, out);
			}

			if (at >= hi[along] - size[along] / 10.0f)
			{
				high = std::max(high, out);
			}
		}

		float const nose = low <= high ? 1.0f : -1.0f;   // 1: the nose is the low end

		for (size_t i = 0; i + 2 < points->size(); i += 3)
		{
			float const x = (*points)[i] - centre[0], y = (*points)[i + 1] - centre[1], z = (*points)[i + 2] - centre[2];
			float turned[3];

			if (along == 0)
			{
				turned[0] = -nose * z;
				turned[1] = y;
				turned[2] = nose * x;
			}
			else if (along == 1)
			{
				turned[0] = x;
				turned[1] = -nose * z;
				turned[2] = nose * y;
			}
			else
			{
				turned[0] = nose * x;
				turned[1] = y;
				turned[2] = nose * z;
			}

			for (int k = 0; k < 3; k++)
			{
				(*points)[i + k] = turned[k] + centre[k];
			}
		}
	}

	bool Bake(std::string const &folderSetting, std::string const &gameFolder, std::string const &name, ShipRecord::Ship *ship, std::string *why)
	{
		host::ShapeSearchFolder found;
		std::vector<char> bytes;
		std::string fileName;
		host::ShapeThumbModel model;

		if (host::ShapeSearch_Find(host::ShapeSearch_Order(folderSetting, gameFolder), name, &found, why) != host::ShapeSearchResult::Found)
		{
			return false;
		}

		if (host::ShapeImport_Read(found.path.c_str(), name, &bytes, &fileName) != host::ShapeImportResult::Done)
		{
			*why = "the shape's file couldn't be read";
			return false;
		}

		if (!host::ShapeThumb_Read(bytes, &model, why))
		{
			return false;
		}

		if (model.pictures.size() != 1)
		{
			*why = "a ship takes a shape with one picture; this one has " + std::to_string((long long)model.pictures.size());
			return false;
		}

		host::ShapeThumbTexture texture;
		uint64_t tile = 0;

		ShapePickerPictures_Begin();
		bool const read = ShapePickerScreen_ReadPicture(model.pictures[0], &texture, why, &tile);
		ShapePickerPictures_End();

		if (!read || texture.width == 0 || texture.height == 0 || texture.bgra.size() != (size_t)texture.width * texture.height * 4)
		{
			return false;
		}

		BakePicture(texture, ship);
		TurnNoseForward(&model.points, model.centre);

		// the points, about the middle of their box, in steps of whole millimetres that fit 16 bits
		float farthest = 1.0f;

		for (size_t i = 0; i < model.points.size(); i++)
		{
			farthest = std::max(farthest, fabsf(model.points[i] - model.centre[i % 3]));
		}

		int const step = (int)ceilf(farthest / 32767.0f);

		if (step < 1 || step > ShipRecord::kMostStep || model.points.size() / 3 > (size_t)ShipRecord::kMostPoints)
		{
			*why = "the shape is too big for a ship: at most 10,000 points";
			return false;
		}

		ship->stepMm = step;
		ship->points.clear();

		for (size_t i = 0; i < model.points.size(); i++)
		{
			ship->points.push_back((int16_t)lrintf((model.points[i] - model.centre[i % 3]) / (float)step));
		}

		ship->corners.clear();
		ship->places.clear();
		double volume = 0.0;
		float const across = (float)texture.width, down = (float)texture.height;

		for (host::ShapeThumbPolygon const &polygon : model.polygons)
		{
			for (int i = 1; i + 1 < polygon.cornerCount; i++)
			{
				int const three[3] = { 0, i, i + 1 };
				float u[3], v[3];

				for (int k = 0; k < 3; k++)
				{
					int const corner = polygon.corners[three[k]];

					if (corner < 0 || (size_t)corner >= model.points.size() / 3)
					{
						*why = "a polygon's corner is past the shape's points";
						return false;
					}

					ship->corners.push_back((uint16_t)corner);
					u[k] = (polygon.picture == 0 ? polygon.texels[three[k]][0] : 0.0f) * (float)ship->width / across;
					v[k] = (polygon.picture == 0 ? polygon.texels[three[k]][1] : 0.0f) * (float)ship->height / down;
				}

				// the picture repeats, so a whole number of it can be taken off all three corners to keep them in the record's range
				float const offU = floorf(u[0] / (float)ship->width) * (float)ship->width, offV = floorf(v[0] / (float)ship->height) * (float)ship->height;

				for (int k = 0; k < 3; k++)
				{
					ship->places.push_back((int16_t)std::max(-32768.0f, std::min(32767.0f, (u[k] - offU) * 16.0f)));
					ship->places.push_back((int16_t)std::max(-32768.0f, std::min(32767.0f, (v[k] - offV) * 16.0f)));
				}

				int16_t const *const a = &ship->points[(size_t)ship->corners[ship->corners.size() - 3] * 3];
				int16_t const *const b = &ship->points[(size_t)ship->corners[ship->corners.size() - 2] * 3];
				int16_t const *const c = &ship->points[(size_t)ship->corners.back() * 3];
				volume += (double)a[0] * ((double)b[1] * c[2] - (double)b[2] * c[1]) - (double)a[1] * ((double)b[0] * c[2] - (double)b[2] * c[0])
					+ (double)a[2] * ((double)b[0] * c[1] - (double)b[1] * c[0]);
			}
		}

		if (ship->corners.empty() || ship->corners.size() / 3 > (size_t)ShipRecord::kMostTriangles)
		{
			*why = "a ship takes 1 to 32,768 triangles";
			return false;
		}

		// the record's outer side is (p1 - p0) x (p2 - p0): a shape wound the other way (its volume comes out negative) is turned over
		if (volume < 0.0)
		{
			for (size_t at = 0; at < ship->corners.size(); at += 3)
			{
				std::swap(ship->corners[at + 1], ship->corners[at + 2]);
				std::swap(ship->places[at * 2 + 2], ship->places[at * 2 + 4]);
				std::swap(ship->places[at * 2 + 3], ship->places[at * 2 + 5]);
			}
		}

		strncpy_s(ship->name, name.c_str(), StarSystem::kNameBytes - 1);
		ship->apparent = ShipRecord::kDefaultApparent;
		return true;
	}

	// The names of the shape files in the shape folders, each once, sorted
	std::vector<std::string> ShapeNames(std::string const &folderSetting, std::string const &gameFolder)
	{
		std::vector<std::string> names;

		for (host::ShapeSearchFolder const &folder : host::ShapeSearch_Order(folderSetting, gameFolder))
		{
			bool missing = false;

			if (!host::ShapeSearch_FolderWhyNot(folder, &missing).empty() || missing)
			{
				continue;
			}

			WIN32_FIND_DATAW data;
			HANDLE const search = FindFirstFileW((Wide(folder.path) + L"\\*.rif").c_str(), &data);

			if (search == INVALID_HANDLE_VALUE)
			{
				continue;
			}

			do
			{
				std::string name;

				for (wchar_t const *letter = data.cFileName; *letter; letter++)
				{
					name += (*letter > 0 && *letter < 128) ? (char)*letter : '?';
				}

				name.resize(name.size() >= 4 ? name.size() - 4 : 0);

				if (host::ShapeImport_NameIsPlain(name) && names.size() < 4096
					&& std::none_of(names.begin(), names.end(), [&name](std::string const &had) { return _stricmp(had.c_str(), name.c_str()) == 0; }))
				{
					names.push_back(name);
				}
			}
			while (FindNextFileW(search, &data));

			FindClose(search);
		}

		std::sort(names.begin(), names.end(), [](std::string const &a, std::string const &b) { return _stricmp(a.c_str(), b.c_str()) < 0; });
		return names;
	}

	// How long one orbit takes, by Kepler's law, round a parent of the Earth's density: in hundredths of a system hour
	int TurnFor(double parentRadiusKm, double orbitKm)
	{
		double const radius = parentRadiusKm * 1000.0, a = orbitKm * 1000.0;
		double const mass = 4.0 / 3.0 * StarSystem::kPi * radius * radius * radius * 5500.0;
		double const seconds = 2.0 * StarSystem::kPi * sqrt(a * a * a / (6.674e-11 * (mass > 1.0 ? mass : 1.0)));
		double const hundredths = seconds / 36.0;

		return !(hundredths >= 10.0) ? 10 : hundredths > (double)ShipRecord::kMostTurn ? ShipRecord::kMostTurn : (int)(hundredths + 0.5);
	}

	void AddShip(std::string const &folderSetting, std::string const &gameFolder, std::string const &name, int parent,
	             host::StarEditHost const &editor)
	{
		host::AvpxBlock block;
		StarSystem::System system = {};
		ShipRecord::Ship ship = {};
		std::string why;

		if (!ReadLevel(&block, &system) || parent < 0 || parent >= system.count)
		{
			editor.say("Sky Map: nothing added: the level's star system can't be read");
			return;
		}

		if (!Bake(folderSetting, gameFolder, name, &ship, &why))
		{
			editor.say("Sky Map: " + name + " not added: " + why);
			return;
		}

		double const parentRadius = (double)system.bodies[parent].sizeKm / 2.0;
		double const out = std::min((double)ShipRecord::kMostKm, floor(parentRadius * 1.5 + ShipRecord::RadiusMm(ship) / 1000000.0) + 1.0);

		ship.parent = parent;
		memcpy(ship.parentName, system.bodies[parent].name, sizeof(ship.parentName));
		ship.closestKm = ship.farthestKm = (int)out;
		ship.turn = TurnFor(parentRadius, out);

		std::vector<unsigned char> body;
		ShipRecord::Ship back = {};
		int ships = 0;
		long long bytes = 0;

		for (host::AvpxRecord const &record : block.records)
		{
			if (record.kind == ShipRecord::kRecordName)
			{
				ships++;
				bytes += (long long)record.bytes.size();
			}
		}

		if (!ShipRecord::Write(ship, &body) || !ShipRecord::Read(body.data(), (int)body.size(), &back).read)
		{
			editor.say("Sky Map: " + name + " not added: it doesn't make a ship the game would read");
			return;
		}

		if (ships >= ShipRecord::kMostShips || bytes + (long long)body.size() > ShipRecord::kMostAllBytes)
		{
			editor.say("Sky Map: " + name + " not added: a level holds at most 8 ships, and 4 MB of them");
			return;
		}

		std::vector<host::AvpxRecord> records = block.records;
		records.push_back(host::AvpxData_Record(ShipRecord::kRecordName, std::vector<char>(body.begin(), body.end())));

		if (host::AvpxData_Write(LevelObjects_OpenForEdit(), records, &why) != host::AvpxDataResult::Done)
		{
			editor.say("Sky Map: " + name + " not added: " + why);
			return;
		}

		editor.levelSwapped();
		host::StarEdit_RecordsChanged(block.records);   // Ctrl+Z takes it out again (star_edit.h)
		editor.say("Sky Map: " + name + " added, going round " + system.bodies[parent].name);
	}
}

namespace
{
	std::string Degrees(int hundredths)
	{
		char text[32];
		sprintf_s(text, "%s%d.%02d", hundredths < 0 ? "-" : "", abs(hundredths) / 100, abs(hundredths) % 100);
		return text;
	}

	// The level's ship records, by their place among the records, each with its ship
	std::vector<std::pair<size_t, ShipRecord::Ship> > ShipRecords(host::AvpxBlock const &block)
	{
		std::vector<std::pair<size_t, ShipRecord::Ship> > ships;

		for (size_t i = 0; i < block.records.size(); i++)
		{
			ShipRecord::Ship ship = {};
			host::AvpxRecord const &record = block.records[i];

			if (record.kind == ShipRecord::kRecordName && record.bytes.size() > 12
				&& ShipRecord::Read(record.bytes.data() + 12, (int)record.bytes.size() - 12, &ship).read)
			{
				ships.push_back(std::make_pair(i, std::move(ship)));
			}
		}

		return ships;
	}

	// The record at place i changed (ship) or taken out (null), and the level written; false when nothing was
	bool WriteShip(size_t i, ShipRecord::Ship const *ship, std::string const &said, host::StarEditHost const &editor)
	{
		host::AvpxBlock block;
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || host::AvpxData_Read(open, &block) != host::AvpxDataResult::Done || block.damaged || i >= block.records.size()
			|| block.records[i].kind != ShipRecord::kRecordName)
		{
			editor.say("Sky Map: nothing changed: the level's ships can't be read");
			return false;
		}

		std::vector<host::AvpxRecord> records = block.records;

		if (ship)
		{
			std::vector<unsigned char> body;
			ShipRecord::Ship back = {};

			if (!ShipRecord::Write(*ship, &body) || !ShipRecord::Read(body.data(), (int)body.size(), &back).read)
			{
				editor.say("Sky Map: nothing changed: it doesn't make a ship the game would read");
				return false;
			}

			records[i] = host::AvpxData_Record(ShipRecord::kRecordName, std::vector<char>(body.begin(), body.end()));
		}
		else
		{
			records.erase(records.begin() + (std::ptrdiff_t)i);
		}

		std::string why;

		if (host::AvpxData_Write(open, records, &why) != host::AvpxDataResult::Done)
		{
			editor.say("Sky Map: nothing changed: " + why);
			return false;
		}

		editor.levelSwapped();
		host::StarEdit_RecordsChanged(block.records);   // Ctrl+Z writes them back as they were (star_edit.h)
		editor.say(said);
		return true;
	}

	void GripDrag(int selected, int32_t x, int32_t y, std::string *words);
	void GripRelease(host::StarEditHost const &editor, std::string *words);

	// The record of the ship at this place among the level's ships, or false
	bool RecordOfShip(int place, size_t *record, ShipRecord::Ship *ship)
	{
		host::AvpxBlock block;
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (place < 0 || !open || host::AvpxData_Read(open, &block) != host::AvpxDataResult::Done || block.damaged)
		{
			return false;
		}

		std::vector<std::pair<size_t, ShipRecord::Ship> > ships = ShipRecords(block);

		if ((size_t)place >= ships.size())
		{
			return false;
		}

		*record = ships[(size_t)place].first;
		*ship = std::move(ships[(size_t)place].second);
		return true;
	}

	// The selected ship's record, or false
	bool SelectedRecord(size_t *record, ShipRecord::Ship *ship)
	{
		return RecordOfShip(shipSelected, record, ship);
	}

	std::string OrbitWords(ShipRecord::Ship const &ship)
	{
		return "periapsis " + std::to_string((long long)ship.closestKm) + " km, apoapsis " + std::to_string((long long)ship.farthestKm) +
			" km, inclination " + Degrees(ship.tilt) + ", node " + Degrees(ship.node);
	}

	// How long the changed orbit takes, set from its shape as a ship's is when it is added
	void TimeTheOrbit(ShipRecord::Ship *ship, ShipRecord::Ship const &was)
	{
		host::AvpxBlock block;
		StarSystem::System system = {};

		if ((ship->closestKm != was.closestKm || ship->farthestKm != was.farthestKm) && ReadLevel(&block, &system)
			&& ship->parent >= 0 && ship->parent < system.count)
		{
			ship->turn = TurnFor((double)system.bodies[ship->parent].sizeKm / 2.0, ((double)ship->closestKm + ship->farthestKm) / 2.0);
		}
	}

	// The least a periapsis may be: just over the parent's surface
	int LeastKm(ShipRecord::Ship const &ship)
	{
		host::AvpxBlock block;
		StarSystem::System system = {};

		return (ReadLevel(&block, &system) && ship.parent >= 0 && ship.parent < system.count) ? system.bodies[ship.parent].sizeKm / 2 + 1 : 1;
	}

	void GripDrag(int selected, int32_t x, int32_t y, std::string *words)
	{
		ShipRecord::Ship changed = gripWas;

		if (gripHeld == host::SkyHandle::Body)
		{
			// where the pointer's line meets the orbit's plane, from the parent, and the start angle that puts the ship there now: the
			// bodies' own sum (star_edit.h StarEdit_SetPlace), on a system holding the ship's orbit alone
			double hit[3];

			if (!host::Gizmo_OnRingPlane(gripCamera, gripFrame, 2, x, y, hit))
			{
				return;
			}

			StarSystem::Body body = ShipBody(gripWas);
			body.kind = StarSystem::kPlanet;
			body.used = true;
			body.parent = -1;
			body.turn = gripWas.turn;
			body.startAngle = gripWas.startAngle;
			StarSystem::Orbit const orbit = StarSystem::OrbitOf(body);
			StarSystem::Way const way = host::StarOrbit_FromWorldWay(hit);
			StarSystem::System alone = gripSystem;
			alone.count = 1;
			alone.bodies[0] = body;
			host::StarEditDone const made = host::StarEdit_SetPlace(alone, 0, shipClock,
				atan2(StarSystem::DotOf(way, orbit.aheadWay), StarSystem::DotOf(way, orbit.closestWay)));

			if (made.done)
			{
				changed.startAngle = made.system.bodies[0].startAngle;
			}
		}
		else if (gripHeld == host::SkyHandle::Closest || gripHeld == host::SkyHandle::Farthest)
		{
			double out = 0.0;

			if (!host::Gizmo_AlongAxis(gripCamera, gripFrame, 0, x, y, &out) || !(gripAtPress.scale > 0.0))
			{
				return;
			}

			bool const closest = gripHeld == host::SkyHandle::Closest;
			double const km = (closest ? out : -out) / gripAtPress.scale;
			int const value = (int)std::max((double)LeastKm(gripWas), std::min((double)ShipRecord::kMostKm, km));

			(closest ? changed.closestKm : changed.farthestKm) = value;

			// past the other end's distance: the two trade names, and the closest point turns half round, so the grip stays under the hand
			if (changed.closestKm > changed.farthestKm)
			{
				std::swap(changed.closestKm, changed.farthestKm);
				changed.closestAngle = (changed.closestAngle + 18000) % 36000;
			}
		}
		else
		{
			double now[3];
			int const plane = gripHeld == host::SkyHandle::Node ? 2 : 1;

			if (!host::Gizmo_OnRingPlane(gripCamera, gripFrame, plane, x, y, now))
			{
				return;
			}

			int const turned = (int)lround(host::Gizmo_AngleAbout(gripFrame.axis[plane], gripFrom, now) / StarSystem::kDegree * 100.0);

			if (gripHeld == host::SkyHandle::Node)
			{
				changed.node = ((gripWas.node + turned) % 36000 + 36000) % 36000;
			}
			else
			{
				changed.tilt = std::max((int)StarSystem::kLeastTilt, std::min((int)StarSystem::kMostTilt, gripWas.tilt + turned));
			}
		}

		Ships()[(size_t)selected] = changed;

		if (words)
		{
			*words = "Sky Map: " + std::string(changed.name, strnlen(changed.name, sizeof(changed.name))) + " " +
				(gripHeld == host::SkyHandle::Body ? "moved along its orbit" : OrbitWords(changed));
		}
	}

	void GripRelease(host::StarEditHost const &editor, std::string *words)
	{
		int const selected = host::SkyShips_Selected();
		gripHeld = host::SkyHandle::None;

		if (words)
		{
			words->clear();   // the write says its own
		}

		size_t record = 0;
		ShipRecord::Ship kept = {};

		if (selected < 0 || !SelectedRecord(&record, &kept))
		{
			return;
		}

		ShipRecord::Ship changed = Ships()[(size_t)selected];

		bool const moved = changed.startAngle != kept.startAngle;

		if (!moved && changed.closestKm == kept.closestKm && changed.farthestKm == kept.farthestKm && changed.node == kept.node && changed.tilt == kept.tilt)
		{
			return;
		}

		TimeTheOrbit(&changed, kept);

		if (!WriteShip(record, &changed, "Sky Map: " + host::SkyShips_SelectedName() + " " + (moved ? "moved along its orbit" : OrbitWords(changed)), editor))
		{
			Ships()[(size_t)selected] = gripWas;
		}
	}

	// THE SHIP'S SETTINGS (a form, as a body's): its apparent size and its orbit's shape
	void AskShip(size_t record, ShipRecord::Ship const &ship, host::StarEditHost const &editor)
	{
		std::string const name = SaidName(ship.name, sizeof(ship.name));
		char const *const labels[5] = { "Apparent size, degrees of sky (0.01 to 45)", "Periapsis, km from the planet's middle", "Apoapsis, km",
			"Inclination, degrees (-180 to 180)", "Ascending node, degrees (0 to 359.99)" };
		std::string const now[5] = { Degrees(ship.apparent), std::to_string((long long)ship.closestKm), std::to_string((long long)ship.farthestKm),
			Degrees(ship.tilt), Degrees(ship.node) };
		host::DialogFormSpec spec;
		int32_t y = 0x12;

		spec.title = "Sky Map: " + name + "'s settings";
		spec.width = 520;

		for (int i = 0; i < 5; i++)
		{
			host::DialogWidget edit, label;

			edit.type = host::DialogWidgetType::Edit;
			edit.box = { 0x1e, y, 0x96, 0x12 };
			edit.text = now[i];
			edit.most = 10;
			label.type = host::DialogWidgetType::Label;
			label.box = { 0xbe, y, 0x140, 0x12 };
			label.text = labels[i];
			spec.widgets.push_back(edit);
			spec.widgets.push_back(label);
			y += 0x18;
		}

		host::DialogWidget ok, cancel;

		ok.type = cancel.type = host::DialogWidgetType::Button;
		ok.box = { spec.width / 4, y + 6, 0x32, 0x10 };
		ok.text = "Ok";
		ok.answer = host::kDialogOk;
		cancel.box = { spec.width / 2, y + 6, 0x32, 0x10 };
		cancel.text = "Cancel";
		cancel.answer = host::kDialogEscape;
		spec.widgets.push_back(ok);
		spec.widgets.push_back(cancel);
		spec.height = y + 6 + 0x3c;

		host::Dialogs_Form(spec, [record, ship, name, editor](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			double typed[5] = {};
			int read = 0;

			if (answer != host::kDialogOk)
			{
				editor.say("Sky Map: " + name + ": its settings as they were");
				return;
			}

			for (host::DialogWidget const &widget : widgets)
			{
				if (widget.type != host::DialogWidgetType::Edit || read >= 5)
				{
					continue;
				}

				char *end = nullptr;
				typed[read] = strtod(widget.text.c_str(), &end);

				if (widget.text.empty() || end != widget.text.c_str() + widget.text.size())
				{
					editor.say("Sky Map: nothing changed: each setting is a number");
					return;
				}

				read++;
			}

			int const least = LeastKm(ship);

			if (read != 5 || !(typed[0] >= 0.01 && typed[0] <= 45.0) || !(typed[1] >= least && typed[1] <= ShipRecord::kMostKm)
				|| !(typed[2] >= typed[1] && typed[2] <= ShipRecord::kMostKm) || !(typed[3] >= -180.0 && typed[3] <= 180.0) || !(typed[4] >= 0.0 && typed[4] < 360.0))
			{
				editor.say("Sky Map: nothing changed: apparent size 0.01 to 45; periapsis at least " + std::to_string((long long)least) +
					" km (over the surface); apoapsis no nearer than the periapsis; inclination -180 to 180; node 0 to 359.99");
				return;
			}

			ShipRecord::Ship changed = ship;
			changed.apparent = (int)(typed[0] * 100.0 + 0.5);
			changed.closestKm = (int)typed[1];
			changed.farthestKm = (int)typed[2];
			changed.tilt = (int)lround(typed[3] * 100.0);
			changed.node = (int)lround(typed[4] * 100.0) % 36000;
			TimeTheOrbit(&changed, ship);
			WriteShip(record, &changed, "Sky Map: " + name + "'s apparent size is " + Degrees(changed.apparent) + " degrees, " + OrbitWords(changed), editor);
		});
	}
}

int host::SkyShips_At(PickCamera const &camera, double x, double y, double *ahead)
{
	int taken = -1;
	double best = 0.0;

	if (liningUp)
	{
		return -1;   // no icons are drawn: the hull is
	}

	for (size_t i = 0; i < drawnShips.size(); i++)
	{
		double px = 0.0, py = 0.0, front = 0.0;

		if (!drawnShips[i].drawn || !OnScreen(camera, drawnShips[i].centre, &px, &py, &front))
		{
			continue;
		}

		double const off = sqrt((px - x) * (px - x) + (py - y) * (py - y));

		if (off <= drawnShips[i].reach && (taken < 0 || off < best))
		{
			taken = (int)i;
			best = off;
			*ahead = front;
		}
	}

	return taken;
}

void host::SkyShips_Select(int ship)
{
	shipSelected = (ship >= 0 && ship < ShipRecord::kMostShips) ? ship : -1;
}

bool host::SkyShips_HomeMark(StarOrbitMark *mark, std::string *said)
{
	int const home = ShipRecord::HomeIndex(Ships());

	if (home < 0 || (size_t)home >= drawnShips.size() || !drawnShips[(size_t)home].drawn)
	{
		return false;
	}

	ShipRecord::Ship const &ship = Ships()[(size_t)home];

	mark->body = -1;

	for (int k = 0; k < 3; k++)
	{
		mark->at[k] = Whole(drawnShips[(size_t)home].centre[k]);
	}

	mark->half = Whole(drawnShips[(size_t)home].half / 2.0);   // the home's diamond is 2.2 of these: just round the ship
	*said = SaidName(ship.name, sizeof(ship.name)) + ", round " + SaidName(ship.parentName, sizeof(ship.parentName));
	return true;
}

bool host::SkyShips_HomeIsShip()
{
	return ShipRecord::HomeIndex(Ships()) >= 0;
}

int host::SkyShips_Selected()
{
	return (shipSelected >= 0 && (size_t)shipSelected < drawnShips.size() && drawnShips[(size_t)shipSelected].drawn
		&& (size_t)shipSelected < Ships().size()) ? shipSelected : -1;
}

std::string host::SkyShips_SelectedName()
{
	int const ship = SkyShips_Selected();

	return ship < 0 ? std::string() : SaidName(Ships()[(size_t)ship].name, sizeof(Ships()[(size_t)ship].name));
}

int host::SkyShips_Count()
{
	return (int)Ships().size();
}

ShipRecord::Ship const *host::SkyShips_Record(int ship, std::string *name)
{
	std::vector<ShipRecord::Ship> const &ships = Ships();

	if (ship < 0 || (size_t)ship >= ships.size())
	{
		return nullptr;
	}

	if (name)
	{
		*name = SaidName(ships[(size_t)ship].name, sizeof(ships[(size_t)ship].name));
	}

	return &ships[(size_t)ship];
}

bool host::SkyShips_SelectedMark(StarOrbitMark *mark)
{
	int const ship = SkyShips_Selected();

	if (ship < 0)
	{
		return false;
	}

	mark->body = -1;

	for (int k = 0; k < 3; k++)
	{
		mark->at[k] = Whole(drawnShips[(size_t)ship].centre[k]);
	}

	mark->half = Whole(drawnShips[(size_t)ship].half);
	return true;
}

bool host::SkyShips_RingPress(PickCamera const &camera, int32_t x, int32_t y, std::string *words)
{
	int const selected = SkyShips_Selected();

	if (selected < 0 || ringHeld >= 0 || gripHeld != SkyHandle::None || liningUp)
	{
		return false;
	}

	DrawnShip const &ship = drawnShips[(size_t)selected];
	double const atX = (double)x + 0.5, atY = (double)y + 0.5;

	double best = kGizmoHitPixels;
	int taken = -1;

	for (int ring = 0; ringsShown && ring < 3; ring++)
	{
		for (int i = 0; i < 96; i++)
		{
			double point[3], px = 0.0, py = 0.0, ahead = 0.0;
			RingPoint(ship, ring, i / 96.0, point);

			if (OnScreen(camera, point, &px, &py, &ahead) && hypot(px - atX, py - atY) < best)
			{
				best = hypot(px - atX, py - atY);
				taken = ring;
			}
		}
	}

	// an orbit grip, or a ring: whichever is nearer the pointer (a grip can be drawn right by the ship)
	SkyHandle const grip = SkyHandle_Hit(camera, ship.grips, atX, atY);

	if (grip != SkyHandle::None && (taken < 0 || SkyHandle_PixelsFrom(camera, ship.grips, grip, atX, atY) < best))
	{
		gripWas = Ships()[(size_t)selected];
		gripAtPress = ship.grips;
		gripFactor = ship.factor;
		gripCamera = camera;
		gripFrame = GizmoFrame();
		StarSystem::Body const body = ShipBody(gripWas);
		StarSystem::Way along, quarter, square;
		StarSystem::CircleWays(body, &along, &quarter, &square);
		int plane = 0;

		for (int k = 0; k < 3; k++)
		{
			gripFrame.centre[k] = gripAtPress.parent[k];
		}

		if (grip == SkyHandle::Node)
		{
			memcpy(gripFrame.axis[2], gripAtPress.up, sizeof(gripFrame.axis[2]));
			plane = 2;
		}
		else if (grip == SkyHandle::Tilt)
		{
			StarOrbit_WorldWay(along, gripFrame.axis[1]);
			memcpy(gripFrame.centre, gripAtPress.at[(int)SkyHandle::Node], sizeof(gripFrame.centre));
			plane = 1;
		}
		else
		{
			memcpy(gripFrame.axis[0], gripAtPress.closestWay, sizeof(gripFrame.axis[0]));
		}

		if ((grip == SkyHandle::Node || grip == SkyHandle::Tilt) && !Gizmo_OnRingPlane(camera, gripFrame, plane, x, y, gripFrom))
		{
			return false;
		}

		gripHeld = grip;

		if (words)
		{
			*words = "Sky Map: dragging " + SkyShips_SelectedName() + "'s " + SkyHandle_Name(grip) + " (Esc gives it up)";
		}

		return true;
	}

	if (taken < 0)
	{
		return false;
	}

	ringFrame = GizmoFrame();

	for (int k = 0; k < 3; k++)
	{
		ringFrame.centre[k] = ship.centre[k];
		memcpy(ringFrame.axis[k], ship.axis[k], sizeof(ringFrame.axis[k]));
	}

	ringFrame.radius = ship.ring;
	ringCamera = camera;

	if (!Gizmo_OnRingPlane(camera, ringFrame, taken, x, y, ringFrom))
	{
		return false;   // the ring seen edge on
	}

	ringHeld = taken;
	ringAngleWas = AngleOf(Ships()[(size_t)selected], taken);

	if (words)
	{
		*words = "Sky Map: turning " + SkyShips_SelectedName() + " (" + (taken == 0 ? "yaw" : taken == 1 ? "pitch" : "roll") +
			"); Shift by 15 degrees, Esc gives it up";
	}

	return true;
}

bool host::SkyShips_BodyPress(PickCamera const &camera, int32_t x, int32_t y, std::string *words)
{
	int const selected = SkyShips_Selected();
	AvpxBlock block;

	if (selected < 0 || ringHeld >= 0 || gripHeld != SkyHandle::None || liningUp || !ReadLevel(&block, &gripSystem))
	{
		return false;
	}

	gripWas = Ships()[(size_t)selected];
	gripAtPress = drawnShips[(size_t)selected].grips;
	gripFactor = drawnShips[(size_t)selected].factor;
	gripCamera = camera;
	gripFrame = GizmoFrame();

	for (int k = 0; k < 3; k++)
	{
		gripFrame.centre[k] = gripAtPress.parent[k];
		gripFrame.axis[2][k] = gripAtPress.square[k];
	}

	gripHeld = SkyHandle::Body;
	(void)x;
	(void)y;

	if (words && words->empty())
	{
		*words = "Sky Map: dragging " + SkyShips_SelectedName() + " along its orbit (Esc gives it up)";
	}

	return true;
}

void host::SkyShips_ShowRings(bool shown)
{
	ringsShown = shown && SkyShips_Selected() >= 0;
}

bool host::SkyShips_RingsShown()
{
	return ringsShown && SkyShips_Selected() >= 0;
}

bool host::SkyShips_FollowPlace(int ship, StarSystem::Way *km)
{
	if (ship < 0 || (size_t)ship >= drawnShips.size() || !drawnShips[(size_t)ship].drawn)
	{
		return false;
	}

	*km = drawnShips[(size_t)ship].follow;
	return true;
}

double host::SkyShips_RadiusKm(int ship)
{
	if (ship < 0 || (size_t)ship >= Ships().size())
	{
		return 0.0;
	}

	return ShipRecord::RadiusMm(Ships()[(size_t)ship]) / 1000000.0;
}

bool host::SkyShips_Dragging()
{
	return ringHeld >= 0 || gripHeld != SkyHandle::None;
}

bool host::SkyShips_Drag(int32_t x, int32_t y, std::string *words)
{
	int const selected = SkyShips_Selected();

	if (gripHeld != SkyHandle::None && selected >= 0)
	{
		GripDrag(selected, x, y, words);
		return true;
	}

	if (ringHeld < 0 || selected < 0)
	{
		return false;
	}

	double now[3];

	if (Gizmo_OnRingPlane(ringCamera, ringFrame, ringHeld, x, y, now))
	{
		double turned = Gizmo_AngleAbout(ringFrame.axis[ringHeld], ringFrom, now);

		if (EditorWindow_KeyHeld(kKeyShift))
		{
			turned = Gizmo_Snap(turned, kGizmoSnapRadians);
		}

		ShipRecord::Ship &ship = Ships()[(size_t)selected];
		int const angle = ringAngleWas + (int)lround(turned / StarSystem::kDegree * 100.0);

		AngleOf(ship, ringHeld) = ((angle + 18000) % 36000 + 36000) % 36000 - 18000;

		if (words)
		{
			*words = "Sky Map: " + SkyShips_SelectedName() + " yaw " + Degrees(ship.yaw) + ", pitch " + Degrees(ship.pitch) + ", roll " + Degrees(ship.roll);
		}
	}

	return true;
}

bool host::SkyShips_Release(StarEditHost const &editor, std::string *words)
{
	if (gripHeld != SkyHandle::None)
	{
		GripRelease(editor, words);
		return true;
	}

	if (ringHeld < 0)
	{
		return false;
	}

	int const ring = ringHeld;
	int const selected = SkyShips_Selected();
	ringHeld = -1;

	if (words)
	{
		words->clear();   // the write says its own
	}

	size_t record = 0;
	ShipRecord::Ship kept = {};

	if (selected < 0 || !SelectedRecord(&record, &kept))
	{
		return true;
	}

	ShipRecord::Ship turned = Ships()[(size_t)selected];

	if (AngleOf(turned, ring) != AngleOf(kept, ring)
		&& !WriteShip(record, &turned, "Sky Map: " + SkyShips_SelectedName() + " turned: yaw " + Degrees(turned.yaw) + ", pitch "
			+ Degrees(turned.pitch) + ", roll " + Degrees(turned.roll), editor))
	{
		AngleOf(Ships()[(size_t)selected], ring) = ringAngleWas;
	}

	return true;
}

bool host::SkyShips_Escape(std::string *words)
{
	if (gripHeld != SkyHandle::None)
	{
		int const chosen = SkyShips_Selected();

		if (chosen >= 0)
		{
			Ships()[(size_t)chosen] = gripWas;
		}

		gripHeld = SkyHandle::None;

		if (words)
		{
			*words = "Sky Map: the drag given up; the orbit is as it was";
		}

		return true;
	}

	if (ringHeld < 0)
	{
		return false;
	}

	int const selected = SkyShips_Selected();

	if (selected >= 0)
	{
		AngleOf(Ships()[(size_t)selected], ringHeld) = ringAngleWas;
	}

	ringHeld = -1;

	if (words)
	{
		*words = "Sky Map: the turn given up; the ship is as it was";
	}

	return true;
}

void host::SkyShips_EditSelected(StarEditHost const &editor)
{
	size_t record = 0;
	ShipRecord::Ship ship = {};

	if (!SelectedRecord(&record, &ship))
	{
		editor.say("Sky Map: nothing changed: the level's ships can't be read");
		return;
	}

	AskShip(record, ship, editor);
}

void host::SkyShips_RemoveSelected(StarEditHost const &editor)
{
	size_t record = 0;
	ShipRecord::Ship ship = {};

	if (!SelectedRecord(&record, &ship))
	{
		editor.say("Sky Map: nothing changed: the level's ships can't be read");
		return;
	}

	if (WriteShip(record, nullptr, std::string("Sky Map: ") + SaidName(ship.name, sizeof(ship.name)) + " removed from the sky", editor))
	{
		shipSelected = -1;
	}
}

void host::SkyShips_StateLine(PickCamera const *camera)
{
	std::string boxes;

	for (size_t i = 0; camera && i < drawnShips.size() && i < Ships().size(); i++)
	{
		double px = 0.0, py = 0.0, ahead = 0.0;

		if (drawnShips[i].drawn && OnScreen(*camera, drawnShips[i].centre, &px, &py, &ahead))
		{
			boxes += (boxes.empty() ? "" : "|") + SaidName(Ships()[i].name, sizeof(Ships()[i].name)) + "~" +
				std::to_string((long long)floor(px) - 4) + " " + std::to_string((long long)floor(py) - 4) + " 8 8";
		}
	}

	std::string const selected = SkyShips_SelectedName();
	std::string rings;
	int const ringsOf = camera ? SkyShips_Selected() : -1;
	int const ringsAsked = ringsShown ? ringsOf : -1;

	// a place on each ring clear of the other two (so a press there takes that ring), and one further round the same ring
	for (int ring = 0; ringsAsked >= 0 && ring < 3; ring++)
	{
		for (int step = 0; step < 24; step++)
		{
			double point[3], other[3], px = 0.0, py = 0.0, ox = 0.0, oy = 0.0, tx = 0.0, ty = 0.0, ahead = 0.0;
			bool clear = true;

			RingPoint(drawnShips[(size_t)ringsOf], ring, step / 24.0, point);

			if (!OnScreen(*camera, point, &px, &py, &ahead))
			{
				continue;
			}

			for (int i = 0; clear && i < 3 * 96; i++)
			{
				if (i / 96 == ring)
				{
					continue;
				}

				RingPoint(drawnShips[(size_t)ringsOf], i / 96, (i % 96) / 96.0, other);
				clear = !OnScreen(*camera, other, &ox, &oy, &ahead) || hypot(ox - px, oy - py) > 3.0;   // a press takes the nearest ring
			}

			RingPoint(drawnShips[(size_t)ringsOf], ring, step / 24.0 + 0.125, other);

			if (clear && OnScreen(*camera, other, &tx, &ty, &ahead))
			{
				char const *const names[3] = { "yaw", "pitch", "roll" };

				rings += (rings.empty() ? "" : "|") + std::string(names[ring]) + "~" + std::to_string((long long)floor(px)) + " " +
					std::to_string((long long)floor(py)) + " 1 1|" + names[ring] + "to~" + std::to_string((long long)floor(tx)) + " " +
					std::to_string((long long)floor(ty)) + " 1 1";
				break;
			}
		}
	}

	StateLine_Add("skyshiprings", rings);

	// skyshipgrips: each orbit grip of the selected ship, and a place to drag it to ("...to")
	std::string gripsSaid;

	if (ringsOf >= 0)
	{
		SkyHandles const &held = drawnShips[(size_t)ringsOf].grips;
		SkyHandle const kinds[4] = { SkyHandle::Closest, SkyHandle::Farthest, SkyHandle::Node, SkyHandle::Tilt };
		char const *const names[4] = { "periapsis", "apoapsis", "node", "tilt" };

		for (int i = 0; i < 4; i++)
		{
			double const *const at = held.at[(int)kinds[i]];
			double to[3], px = 0.0, py = 0.0, tx = 0.0, ty = 0.0, ahead = 0.0;

			for (int k = 0; k < 3; k++)
			{
				// an apsis farther out along its own way; the node and the tilt a little way across
				to[k] = i < 2 ? held.parent[k] + (at[k] - held.parent[k]) * 1.3 : at[k] + (held.closestWay[k] + held.square[k]) * 8.0 * held.half[(int)kinds[i]];
			}

			if (held.shown && OnScreen(*camera, at, &px, &py, &ahead) && OnScreen(*camera, to, &tx, &ty, &ahead))
			{
				gripsSaid += (gripsSaid.empty() ? "" : "|") + std::string(names[i]) + "~" + std::to_string((long long)floor(px)) + " " +
					std::to_string((long long)floor(py)) + " 1 1|" + names[i] + "to~" + std::to_string((long long)floor(tx)) + " " +
					std::to_string((long long)floor(ty)) + " 1 1";
			}
		}
	}

	if (ringsOf >= 0)
	{
		DrawnShip const &held = drawnShips[(size_t)ringsOf];
		double out[3], to[3], px = 0.0, py = 0.0, tx = 0.0, ty = 0.0, ahead = 0.0;
		double const *const axis = held.grips.square;
		double const turn = 40.0 * StarSystem::kDegree;

		for (int k = 0; k < 3; k++)
		{
			out[k] = held.centre[k] - held.grips.parent[k];
		}

		double const across[3] = { axis[1] * out[2] - axis[2] * out[1], axis[2] * out[0] - axis[0] * out[2], axis[0] * out[1] - axis[1] * out[0] };

		for (int k = 0; k < 3; k++)
		{
			to[k] = held.grips.parent[k] + out[k] * cos(turn) + across[k] * sin(turn);
		}

		if (OnScreen(*camera, held.centre, &px, &py, &ahead) && OnScreen(*camera, to, &tx, &ty, &ahead))
		{
			gripsSaid += (gripsSaid.empty() ? "" : "|") + std::string("body~") + std::to_string((long long)floor(px)) + " " + std::to_string((long long)floor(py)) +
				" 1 1|bodyto~" + std::to_string((long long)floor(tx)) + " " + std::to_string((long long)floor(ty)) + " 1 1";
		}
	}

	StateLine_Add("skyshipgrips", gripsSaid);
	StateLine_Add("skyshipboxes", boxes);
	StateLine_Add("skyshipselected", selected.empty() ? std::string("none") : selected);

	int const home = ShipRecord::HomeIndex(Ships());

	StateLine_Add("skyshiphome", (home < 0) ? std::string("none") : SaidName(Ships()[(size_t)home].name, sizeof(Ships()[(size_t)home].name)));
}

void host::SkyShips_Focal(double pixels)
{
	if (pixels > 1.0 && pixels < 100000.0)
	{
		viewFocal = pixels;
	}
}

bool host::SkyShips_CanEdit(std::string *whyOff)
{
	AvpxBlock block;
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || AvpxData_Read(open, &block) != AvpxDataResult::Done || block.damaged || ShipRecords(block).empty())
	{
		*whyOff = "Sky Map: no ship in this level's sky yet: select a body, then Add a shape";
		return false;
	}

	return true;
}

void host::SkyShips_Edit(StarEditHost const &editor)
{
	AvpxBlock block;
	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!open || AvpxData_Read(open, &block) != AvpxDataResult::Done || block.damaged)
	{
		editor.say("Sky Map: the level's ships can't be read");
		return;
	}

	std::vector<std::pair<size_t, ShipRecord::Ship> > const ships = ShipRecords(block);
	std::vector<std::string> rows;

	for (auto const &one : ships)
	{
		rows.push_back(std::string(one.second.name) + ": apparent size " + Degrees(one.second.apparent) + " degrees");
		rows.push_back(std::string(one.second.name) + ": remove from the sky");
	}

	Dialogs_List("Edit a ship", rows, [ships, editor](int32_t row)
	{
		if (row < 0 || (size_t)row / 2 >= ships.size())
		{
			return;
		}

		auto const &one = ships[(size_t)row / 2];

		if (row % 2 == 0)
		{
			AskShip(one.first, one.second, editor);
		}
		else
		{
			WriteShip(one.first, nullptr, std::string("Sky Map: ") + one.second.name + " removed from the sky", editor);
		}
	});
}

bool host::SkyShips_CanAdd(std::string *whyOff)
{
	AvpxBlock block;
	StarSystem::System system = {};
	int const selected = StarProof_Selected();

	if (!ReadLevel(&block, &system))
	{
		*whyOff = "Sky Map: a ship needs the level's star system: right-click, Add a planet first";
		return false;
	}

	if (selected < 0 || selected >= system.count)
	{
		*whyOff = "Sky Map: select a body first (click it), then right-click, Add a shape";
		return false;
	}

	return true;
}

void host::SkyShips_Add(std::string const &folderSetting, std::string const &gameFolder, StarEditHost const &editor)
{
	std::vector<std::string> const names = ShapeNames(folderSetting, gameFolder);
	int const parent = StarProof_Selected();

	if (names.empty())
	{
		editor.say("Sky Map: no shape file in the shape folders (the game's shape_rifs)");
		return;
	}

	Dialogs_List("Add a shape", names, [folderSetting, gameFolder, names, parent, editor](int32_t row)
	{
		if (row >= 0 && (size_t)row < names.size())
		{
			AddShip(folderSetting, gameFolder, names[(size_t)row], parent, editor);
		}
	});
}

namespace
{
	// THE HULL'S COLOUR over triangle t (its first corner's place in ship.corners): its picture's colour, the mean of its corners, its edges' middles
	// and its middle. Most triangles on the orbits are smaller than a pixel, and one texel each made the hull a grain of noise
	void HullColour(ShipRecord::Ship const &ship, size_t t, int colour[3])
	{
		static int const kShares[7][3] = { { 4, 1, 1 }, { 1, 4, 1 }, { 1, 1, 4 }, { 3, 3, 0 }, { 0, 3, 3 }, { 3, 0, 3 }, { 2, 2, 2 } };   // of 6

		colour[0] = colour[1] = colour[2] = 0;

		for (auto const &share : kShares)
		{
			int const u = (share[0] * ship.places[t * 2] + share[1] * ship.places[t * 2 + 2] + share[2] * ship.places[t * 2 + 4]) / 96;
			int const v = (share[0] * ship.places[t * 2 + 1] + share[1] * ship.places[t * 2 + 3] + share[2] * ship.places[t * 2 + 5]) / 96;
			int const x = ((u % ship.width) + ship.width) % ship.width, y = ((v % ship.height) + ship.height) % ship.height;
			uint8_t const *const texel = &ship.palette[(size_t)ship.pixels[(size_t)y * ship.width + x] * 3];

			for (int k = 0; k < 3; k++)
			{
				colour[k] += texel[k];
			}
		}

		for (int k = 0; k < 3; k++)
		{
			colour[k] /= 7;
		}
	}
}

void host::SkyShips_Draw(StarSystem::System const &system, int64_t clock, StarOrbitLook const &look, std::vector<StarOrbitMark> const &marks,
                         std::vector<TrackLine> *lines, std::vector<LevelViewTriangle> *triangles)
{
	shipClock = clock;

	// each body's true place at the clock, for the star that lights each ship
	StarSystem::Way places[StarSystem::kMostBodies];
	StarSystem::PlacesAt(system, clock, places);

	std::string sizes;   // the state line's skyshipsizes

	drawnShips.assign(Ships().size(), DrawnShip());

	// THE SHIPS IN THEIR OWN TEXTURES (2026-12-14, relayed: "Also no textures ?", then "in 4"): each ship's picture goes to the renderer as picture number
	// its place in Ships() (LevelView_SetPicture; sent to the card only when it changes), and its triangles wear it, pixel by pixel. Its colours are lifted
	// toward white as the one colour of a triangle was (a dark hull in a few pixels is lost against its orbit line), and the light is the triangle's
	std::string pictured;   // the state line's skyshippictures
	static size_t picturesGiven = 0;   // how many numbers the last frame gave: the ones past the ships now are taken away
	static std::vector<uint32_t> argb;

	for (size_t number = Ships().size(); number < picturesGiven && number < (size_t)kLevelViewMostPictures; number++)
	{
		LevelView_SetPicture((int32_t)number, nullptr, 0, 0);
	}

	picturesGiven = Ships().size();

	for (size_t number = 0; number < Ships().size(); number++)
	{
		ShipRecord::Ship const &ship = Ships()[number];
		// its picture: each pixel's colour number through its palette, lifted (the record's reader has checked every number is in the palette and the sizes)
		bool hasPicture = false;

		if (number < (size_t)kLevelViewMostPictures && ship.width > 0 && ship.height > 0 && ship.pixels.size() == (size_t)ship.width * ship.height
			&& ship.palette.size() == (size_t)ShipRecord::kPaletteBytes)
		{
			argb.resize(ship.pixels.size());

			for (size_t i = 0; i < ship.pixels.size(); i++)
			{
				uint8_t const *const colour = &ship.palette[(size_t)ship.pixels[i] * 3];
				auto lift = [](uint8_t part) { return (uint32_t)(80 + (int)part * 175 / 255); };

				argb[i] = 0xFF000000u | lift(colour[0]) << 16 | lift(colour[1]) << 8 | lift(colour[2]);
			}

			hasPicture = LevelView_SetPicture((int32_t)number, argb.data(), ship.width, ship.height);
		}
		else if (number < (size_t)kLevelViewMostPictures)
		{
			LevelView_SetPicture((int32_t)number, nullptr, 0, 0);
		}

		if (hasPicture)
		{
			pictured += (pictured.empty() ? "" : "; ") + SaidName(ship.name, sizeof(ship.name)) + " " + std::to_string((long long)ship.width) + "x" + std::to_string((long long)ship.height);
		}
		StarOrbitMark const *parent = nullptr;

		for (StarOrbitMark const &mark : marks)
		{
			if (mark.body == ship.parent && ship.parent < system.count
				&& strncmp(system.bodies[ship.parent].name, ship.parentName, StarSystem::kNameBytes) == 0)
			{
				parent = &mark;
			}
		}

		if (!parent)
		{
			continue;
		}

		double const radiusMm = ShipRecord::RadiusMm(ship);
		double const trueScale = look.trueScale > 0.0 ? look.trueScale : (double)parent->half * 2.0 / system.bodies[ship.parent].sizeKm;

		// HOW MUCH OF THE CHEAT (1 all of it, 0 none): by the parent's REAL width on the screen, against the bodies' least width
		double parentAway = (double)parent->half * 4.0;

		if (look.eyeKnown)
		{
			double const px = (double)parent->at[0] - look.eye[0], py = (double)parent->at[1] - look.eye[1], pz = (double)parent->at[2] - look.eye[2];
			parentAway = sqrt(px * px + py * py + pz * pz);
		}

		parentAway = parentAway > 1.0 ? parentAway : 1.0;

		double const focal = viewFocal > 1.0 ? viewFocal : 1.0;
		double const leastPixels = 2.0 * focal / kSkyShipLeastShare;
		double const realPixels = focal * (double)system.bodies[ship.parent].sizeKm * trueScale / parentAway;
		double const gone = std::max(0.0, std::min(1.0, log(std::max(1.0, realPixels / leastPixels)) / log(kSkyShipCheatGone)));
		double const cheat = 1.0 - gone * gone * (3.0 - 2.0 * gone);   // eased at both ends
		double const parentPixels = 2.0 * focal * (double)parent->half / parentAway;   // the parent as drawn
		// the selected ship is the one the camera goes round: its length is not half its planet's width then (that grows without end as the eye comes
		// down to the ship and the planet fills the sky), but its icon's, or its true size when that is the larger (below, with the hull's size)
		double const pixels = std::max(kSkyShipLeastPixels + (kSkyShipCheatPixels - kSkyShipLeastPixels) * cheat, (int)number == shipSelected ? 0.0 : kSkyShipOfParent * parentPixels);

		// THE PARENT'S GIMBAL as it is drawn when selected: how far it reaches from the parent's middle
		SkyHandles const gimbal = SkyHandle_Of(system, clock, look, ship.parent);
		double reach = (double)parent->half * kSkyShipBoxReach;

		for (int const handle : { (int)SkyHandle::Axis, (int)SkyHandle::Lean })
		{
			if (gimbal.on[handle])
			{
				double const out = handle == (int)SkyHandle::Axis ? gimbal.axisOut : gimbal.leanOut;
				reach = std::max(reach, out + gimbal.half[handle]);
			}
		}

		// the radius that keeps the whole ship outside it
		double clearRadius = reach * (1.0 + kSkyShipPastGimbal) + parentAway * pixels / 2.0 / focal;

		// where a point of its orbit is drawn: the whole orbit at its real size, or larger so that even its closest point clears (its
		// shape is kept: periapsis, apoapsis and tilt show as they are)
		double const closestDrawn = std::max(1.0e-9, (double)ship.closestKm * trueScale);
		bool const gripped = gripHeld != SkyHandle::None && (int)number == shipSelected;   // held while a grip is dragged
		double factor = gripped ? gripFactor : std::max(1.0, clearRadius / closestDrawn);
		// THE PARENT'S PLACE the ship is placed from: its drawn mark, unless that was held to the world's edge (kStarOrbitMostWorld: with the camera
		// a few kilometres from a ship, its planet is thousands of times farther than the eye's distance in the world's millimetres, and its mark was
		// brought in along its way, so the ship was placed from a parent that was not where the orbit puts it and went off the screen): then
		// worked out again from its true place, in kilometres from the middle of the drawing, as the mark is
		double parentWorld[3] = { (double)parent->at[0], (double)parent->at[1], (double)parent->at[2] };

		if (std::max(std::abs((double)parent->at[0]), std::max(std::abs((double)parent->at[1]), std::abs((double)parent->at[2]))) >= (double)kStarOrbitMostWorld * 0.99)
		{
			StarOrbit_WorldWay(StarSystem::Times(StarSystem::Minus(places[ship.parent], look.middleKm), trueScale), parentWorld);
		}

		auto place = [&](StarSystem::Way offsetKm, double out[3]) {
			double world[3];
			StarOrbit_WorldWay(offsetKm, world);
			double const length = sqrt(world[0] * world[0] + world[1] * world[1] + world[2] * world[2]);
			double const times = length > 0.0 ? trueScale * factor : 0.0;

			for (int k = 0; k < 3; k++)
			{
				out[k] = parentWorld[k] + world[k] * times;
			}
		};
		auto whole = [](double value) { return (int32_t)std::max(-1.0e9, std::min(1.0e9, value)); };

		// half the ship is as big as its own distance from the eye makes it, and the radius sets that distance: worked round a few
		// times (close to the planet the ship is much farther from the eye than the planet is, or much nearer)
		StarSystem::Way motion = {};
		StarSystem::Way const offset = ShipRecord::OffsetKm(ship, system, clock, &motion);

		for (int pass = 0; look.eyeKnown && pass < 4; pass++)
		{
			double there[3];
			place(offset, there);
			double const dx = there[0] - look.eye[0], dy = there[1] - look.eye[1], dz = there[2] - look.eye[2];
			double const shipAway = std::min(sqrt(dx * dx + dy * dy + dz * dz), parentAway * 4.0);
			clearRadius = reach * (1.0 + kSkyShipPastGimbal) + shipAway * pixels / 2.0 / focal;
			factor = gripped ? gripFactor : std::max(1.0, clearRadius / closestDrawn);
		}

		// its orbit's line
		int64_t const turnSteps = (int64_t)ship.turn * system.pace;

		for (int segment = 0; segment < 96 && turnSteps > 0; segment++)
		{
			double a[3], b[3];
			place(ShipRecord::OffsetKm(ship, system, turnSteps * segment / 96, nullptr), a);
			place(ShipRecord::OffsetKm(ship, system, turnSteps * (segment + 1) / 96, nullptr), b);
			TrackLine line = {};
			for (int k = 0; k < 3; k++)
			{
				line.from[k] = whole(a[k]);
				line.to[k] = whole(b[k]);
			}
			line.colour = 0xFF9FB4C8u;
			lines->push_back(line);
		}

		ShipRecord::Facing const facing = ShipRecord::FacingFor(ship, StarSystem::Times(offset, -1.0), motion);
		double centre[3], axes[3][3];
		place(offset, centre);
		double const centreAsPlaced[3] = { centre[0], centre[1], centre[2] };
		StarOrbit_WorldWay(facing.x, axes[0]);
		StarOrbit_WorldWay(facing.y, axes[1]);
		StarOrbit_WorldWay(facing.z, axes[2]);

		double away = (double)parent->half * 4.0;

		if (look.eyeKnown)
		{
			double const dx = centre[0] - look.eye[0], dy = centre[1] - look.eye[1], dz = centre[2] - look.eye[2];
			away = sqrt(dx * dx + dy * dy + dz * dz);
		}

		// THE HULL AT ITS TRUE SIZE WHEN THE EYE IS NEAR (added 2026-12-14, the ask: "model is still too small and I can't zoom in further"): the
		// icon's length is a number of pixels, so zooming in never made the hull larger; it is never under its true size either, so close to
		// it the camera finds the whole model (the real size is the larger one only within a few kilometres of a ship a few hundred metres long)
		double const half = std::max(away * pixels / 2.0 / focal, radiusMm / 1000000.0 * trueScale);
		double const perStep = radiusMm > 0.0 ? half * ShipRecord::MmPerStep(ship) / radiusMm : 0.0;

		// for a press and the selected one's box (SkyShips_At, SkyShips_SelectedMark)
		DrawnShip &drawn = drawnShips[number];
		drawn.drawn = true;
		memcpy(drawn.centre, centre, sizeof(drawn.centre));
		drawn.half = half;
		drawn.reach = std::max(kSkyShipHitLeast, pixels / 2.0);
		drawn.factor = factor;
		drawn.follow = StarSystem::Plus(places[ship.parent], StarSystem::Times(offset, factor));

		// the selected one's orbit grips
		if ((int)number == shipSelected)
		{
			drawn.grips = ShipGrips(ship, parent->at, trueScale * factor, look);
			SkyHandles shown = drawn.grips;

			if (look.eyeKnown && away > 400000.0)   // pulled as its triangles are
			{
				double const pull = 400000.0 / away;

				for (int k = 0; k < 3; k++)
				{
					shown.parent[k] = look.eye[k] + (shown.parent[k] - look.eye[k]) * pull;

					for (int grip = 0; grip < kSkyHandleKinds; grip++)
					{
						shown.at[grip][k] = look.eye[k] + (shown.at[grip][k] - look.eye[k]) * pull;
					}
				}

				for (double &half : shown.half)
				{
					half *= pull;
				}
			}

			SkyHandle_Lines(shown, gripHeld, SkyHandle::None, lines);
		}
		drawn.ring = away * std::max(kSkyShipRingPixels, pixels * 0.65) / focal;

		// what each angle turns about (ship_record.h FacingFor: roll first, then pitch, then yaw): yaw the way to the parent, pitch the right
		// once yawed, roll the nose
		{
			ShipRecord::Ship flat = ship;
			flat.yaw = flat.pitch = flat.roll = 0;
			StarSystem::Way const toParent = StarSystem::Times(offset, -1.0);
			ShipRecord::Facing const level = ShipRecord::FacingFor(flat, toParent, motion);
			StarSystem::Way const down = level.y, right = StarSystem::Times(level.x, -1.0), nose = StarSystem::Times(level.z, -1.0);
			double const yaw = (double)ship.yaw / 100.0 * StarSystem::kDegree;
			StarSystem::Way const turned[3] = { down, StarSystem::Plus(StarSystem::Times(right, cos(yaw)), StarSystem::Times(nose, -sin(yaw))),
				StarSystem::Times(facing.z, -1.0) };

			for (int ring = 0; ring < 3; ring++)
			{
				StarOrbit_WorldWay(turned[ring], drawn.axis[ring]);
			}
		}

		// the selected one's rings, red, green and blue as a placed object's, the one dragged yellow: once asked for
		if ((int)number == shipSelected && ringsShown)
		{
			uint32_t const colours[3] = { kGizmoColourX, kGizmoColourY, kGizmoColourZ };
			double const pull = (look.eyeKnown && away > 400000.0) ? 400000.0 / away : 1.0;   // as its triangles are pulled

			for (int ring = 0; ring < 3; ring++)
			{
				for (int i = 0; i < 48; i++)
				{
					double a[3], b[3];
					RingPoint(drawn, ring, i / 48.0, a);
					RingPoint(drawn, ring, (i + 1) / 48.0, b);
					TrackLine line = {};

					for (int k = 0; k < 3; k++)
					{
						double const eye = look.eyeKnown ? (double)look.eye[k] : 0.0;
						line.from[k] = whole(eye + (a[k] - eye) * pull);
						line.to[k] = whole(eye + (b[k] - eye) * pull);
					}

					line.colour = ring == ringHeld ? kGizmoColourHot : colours[ring];
					lines->push_back(line);
				}
			}
		}

		// for the harness: its drawn length, how much of the cheat, its drawn radius as a percent of the real one, and the sky between the
		// parent's disc and the ship as a percent of the disc's half-width
		{
			double const real = sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
			double wayOut[3] = { centreAsPlaced[0] - parent->at[0], centreAsPlaced[1] - parent->at[1], centreAsPlaced[2] - parent->at[2] };
			double const radius = sqrt(wayOut[0] * wayOut[0] + wayOut[1] * wayOut[1] + wayOut[2] * wayOut[2]);
			double const radiusPercent = real * trueScale > 0.0 ? 100.0 * radius / (real * trueScale) : 0.0;
			double const clear = parent->half > 0 ? 100.0 * (radius - half - (double)parent->half) / (double)parent->half : 0.0;
			double const past = reach > 0.0 ? 100.0 * (radius - half - reach) / reach : 0.0;   // the sky between the gimbal and the ship
			auto percent = [](double value) { return std::to_string((long long)std::max(-1.0e9, std::min(1.0e9, floor(value + 0.5)))); };

			sizes += (sizes.empty() ? "" : "|") + std::string(ship.name, strnlen(ship.name, sizeof(ship.name))) + " length " + percent(pixels) +
				" cheat " + percent(cheat * 100.0) + " radius " + percent(radiusPercent) + " clear " + percent(clear) + " past " + percent(past) + " of " + percent(100.0 * pixels / (parentPixels > 1.0 ? parentPixels : 1.0));
		}

		std::vector<double> at(ship.points.size());

		for (size_t i = 0; i + 2 < ship.points.size(); i += 3)
		{
			for (int k = 0; k < 3; k++)
			{
				at[i + k] = centre[k] + perStep * (axes[0][k] * ship.points[i] + axes[1][k] * ship.points[i + 1] + axes[2][k] * ship.points[i + 2]);
			}
		}

		// PULLED TOWARD THE EYE when past the far plane, as the orbit's lines are (star_proof_view.cpp kOrbitLinesMost): the same picture
		if (look.eyeKnown && away > 400000.0)
		{
			for (size_t i = 0; i < at.size(); i++)
			{
				at[i] = look.eye[i % 3] + (at[i] - look.eye[i % 3]) * (400000.0 / away);
			}
		}

		// LIT AS THE PLANET BALLS ARE (2026-12-14, "I want the ship lit like the planets"): by the star giving its true place the most light,
		// toward it as drawn, in its colour, with a ball's dark side, day line and rim (sky_map_balls.h)
		int const lamp = SkyMapBalls_Lamp(system, places, StarSystem::Plus(places[ship.parent], offset));
		double light[3] = { 0.0, 0.0, 0.0 };
		int lampColour[3] = { 255, 255, 255 };

		for (StarOrbitMark const &mark : marks)
		{
			if (mark.body == lamp)
			{
				for (int k = 0; k < 3; k++)
				{
					light[k] = (double)mark.at[k] - centre[k];
				}
			}
		}

		if (lamp >= 0)
		{
			lampColour[0] = system.bodies[lamp].red;
			lampColour[1] = system.bodies[lamp].green;
			lampColour[2] = system.bodies[lamp].blue;
		}

		double const lightLength = sqrt(light[0] * light[0] + light[1] * light[1] + light[2] * light[2]);

		for (double &part : light)
		{
			part = lightLength > 0.0 ? part / lightLength : 0.0;
		}

		for (size_t t = 0; t + 2 < ship.corners.size(); t += 3)
		{
			double const *const a = &at[(size_t)ship.corners[t] * 3];
			double const *const b = &at[(size_t)ship.corners[t + 1] * 3];
			double const *const c = &at[(size_t)ship.corners[t + 2] * 3];
			double const e1[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, e2[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
			double normal[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
			double const length = sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
			// the face turned toward the eye before it is lit, as the game sky turns it: the pixel seen is the hull's outer skin, whatever way
			// round the shape's file wound that triangle
			double toEye = 1.0, turned = 1.0;

			if (look.eyeKnown && length > 0.0)
			{
				double out[3];
				double far2 = 0.0;

				for (int k = 0; k < 3; k++)
				{
					out[k] = (double)look.eye[k] - (a[k] + b[k] + c[k]) / 3.0;
					far2 += out[k] * out[k];
				}

				double const facing = far2 > 0.0 ? (normal[0] * out[0] + normal[1] * out[1] + normal[2] * out[2]) / length / sqrt(far2) : 1.0;
				turned = facing < 0.0 ? -1.0 : 1.0;
				toEye = fabs(facing);
			}

			double const facingStar = length > 0.0 ? turned * (normal[0] * light[0] + normal[1] * light[1] + normal[2] * light[2]) / length : 0.0;
			double const shade = SkyMapBalls_Light((float)facingStar, (float)toEye);

			int colour[3];
			HullColour(ship, t, colour);

			LevelViewTriangle triangle = {};
			triangle.group = kLevelViewSolidGroup;   // depth written: the ship hides its own far side

			for (int k = 0; k < 3; k++)
			{
				triangle.a[k] = whole(a[k]);
				triangle.b[k] = whole(b[k]);
				triangle.c[k] = whole(c[k]);
			}

			// with its picture: the corners' places on it (sixteenths of a texel, over the picture's size), and the triangle's colour is only the light, as on a ball
			if (hasPicture)
			{
				triangle.picture = (int32_t)number;

				for (int k = 0; k < 3; k++)
				{
					triangle.u[k] = (float)ship.places[t * 2 + (size_t)k * 2] / (16.0f * (float)ship.width);
					triangle.v[k] = (float)ship.places[t * 2 + (size_t)k * 2 + 1] / (16.0f * (float)ship.height);
				}

				auto light = [shade, &lampColour](int channel) { return (uint32_t)std::min(255.0, std::max(0.0, shade * lampColour[channel])); };

				triangle.colour = 0xFF000000u | light(0) << 16 | light(1) << 8 | light(2);
				triangles->push_back(triangle);
				continue;
			}

			// its own colour lifted toward white (a dark hull in a few pixels is lost against its orbit line), then the light as on a ball
			auto lifted = [shade, &lampColour](int part, int channel) {
				return (uint32_t)((80.0 + (double)part * 175.0 / 255.0) * shade * lampColour[channel] / 255.0);
			};

			triangle.colour = 0xFF000000u | lifted(colour[0], 0) << 16 | lifted(colour[1], 1) << 8 | lifted(colour[2], 2);
			triangles->push_back(triangle);
		}
	}

	StateLine_Add("skyshipsdrawn", std::to_string((long long)Ships().size()) + " triangles " + std::to_string((long long)triangles->size()));
	StateLine_Add("skyshippictures", pictured.empty() ? "none" : pictured);   // the ships drawn in their own pictures, and each picture's size
	StateLine_Add("skyshipsizes", sizes);
}

// LINING UP THE ROOMS (sky_ships_view.h)
namespace
{
	uint32_t const kRoomLineColour = 0xFF40FF40u;   // the rooms, green as an object's own shape in the three views
	size_t const kLineUpMostRoomLines = 400000;     // of the world lines' 524288 (level_view.h kLevelViewWorldLinesMax)
	double const kLineUpPull = 400000.0;            // the picture is pulled toward the eye, whole, to keep its farthest point this near (past the far plane)
	double const kLineUpLeastRadius = 1000.0;       // a hull's radius is taken as at least this many millimetres, for the camera's limits
	double const kLineUpFitTimes = 2.0;             // "Size the ship to fit the rooms": the hull this many times as long as the rooms (asked 2026-12-14)
	uint32_t const kLineUpHullAlpha = 0x50;        // how much of the see-through hull's own colour each of its triangles gives, of 255 (ours, picked for the look)

	// the rooms' lines in the level's places, and their box: read again when the level's bytes change
	std::vector<host::TrackLine> roomLines;
	bool roomBoxKnown = false;
	int32_t roomMins[3] = {}, roomMaxs[3] = {};
	LevelIdentity roomLinesOn;   // which open, and which swap of it (level_file.h), the room's lines were read from

	void ReadRoomLines()
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (open && SameLevel(roomLinesOn, open->Identity()))
		{
			return;
		}

		roomLines.clear();
		LevelView_RoomLines(kRoomLineColour, kLineUpMostRoomLines, &roomLines);
		roomBoxKnown = LevelView_LevelBox(roomMins, roomMaxs);
		roomLinesOn = open ? open->Identity() : LevelIdentity();
	}

	// the middle of the hull's box, in the model's millimetres at its size (its points as drawn): halfway between its least and its most
	// point along each axis
	ShipRecord::Point HullMiddle(ShipRecord::Ship const &ship)
	{
		double least[3] = { 0.0, 0.0, 0.0 }, most[3] = { 0.0, 0.0, 0.0 };

		for (size_t i = 0; i < ship.points.size(); i++)
		{
			double const at = (double)ship.points[i];
			size_t const k = i % 3;
			least[k] = i < 3 ? at : std::min(least[k], at);
			most[k] = i < 3 ? at : std::max(most[k], at);
		}

		double const mm = ShipRecord::MmPerStep(ship);

		return { (least[0] + most[0]) / 2.0 * mm, (least[1] + most[1]) / 2.0 * mm, (least[2] + most[2]) / 2.0 * mm };
	}

	// the middle of the rooms' box in the model's millimetres, as the record turns and moves them (the level's box must be known)
	ShipRecord::Point RoomsMiddle(ShipRecord::Ship const &ship)
	{
		return ShipRecord::RoomsToModel(ship, { ((double)roomMins[0] + roomMaxs[0]) / 2.0, ((double)roomMins[1] + roomMaxs[1]) / 2.0,
			((double)roomMins[2] + roomMaxs[2]) / 2.0 });
	}

	// how far the rooms' middle is from the hull's, in millimetres
	double RoomsOffHull(ShipRecord::Ship const &ship)
	{
		ShipRecord::Point const rooms = RoomsMiddle(ship), hull = HullMiddle(ship);
		double const dx = rooms.x - hull.x, dy = rooms.y - hull.y, dz = rooms.z - hull.z;

		return sqrt(dx * dx + dy * dy + dz * dz);
	}

	// the home ship while lining up, else null
	ShipRecord::Ship const *LineUpShip()
	{
		int const home = liningUp ? ShipRecord::HomeIndex(Ships()) : -1;

		return home >= 0 ? &Ships()[(size_t)home] : nullptr;
	}

	// a point of the model (millimetres) in the mode's space
	ShipRecord::Point InSpace(ShipRecord::Point model)
	{
		return { -model.x, model.y, -model.z };
	}

	// THE ROOMS' TURN AS WHOLE NUMBERS: where the level's east, down and north go (the columns), along the model's right, belly and nose
	struct Turn
	{
		int way[3][3];
	};

	Turn TurnOf(ShipRecord::Ship const &ship)
	{
		Turn turn = {};
		ShipRecord::Point const units[3] = { { 1.0, 0.0, 0.0 }, { 0.0, 1.0, 0.0 }, { 0.0, 0.0, 1.0 } };

		for (int j = 0; j < 3; j++)
		{
			ShipRecord::Point const turned = ShipRecord::RoomsTurned(ship, units[j]);   // the model's x, y, z: the right is -x, the nose -z
			turn.way[j][0] = (int)lround(-turned.x);
			turn.way[j][1] = (int)lround(turned.y);
			turn.way[j][2] = (int)lround(-turned.z);
		}

		return turn;
	}

	// The record's three quarter turns that make this turn (the smallest numbers first: 0, then 90, -90, 180); false for none (never, for a turn
	// made of quarter turns: the 64 sets make all 24)
	bool QuarterTurnsFor(Turn const &want, ShipRecord::Ship *ship)
	{
		static int const kAngles[4] = { 0, 9000, -9000, 18000 };
		ShipRecord::Ship trial = *ship;

		for (int roll : kAngles)
		{
			for (int pitch : kAngles)
			{
				for (int yaw : kAngles)
				{
					trial.roomsRoll = roll;
					trial.roomsPitch = pitch;
					trial.roomsYaw = yaw;

					if (memcmp(TurnOf(trial).way, want.way, sizeof(want.way)) == 0)
					{
						*ship = trial;
						return true;
					}
				}
			}
		}

		return false;
	}
}

bool host::SkyShips_CanLineUp(std::string *whyOff)
{
	int const home = ShipRecord::HomeIndex(Ships());

	if (home < 0 || SkyShips_Selected() != home)
	{
		if (whyOff)
		{
			*whyOff = home < 0 ? "Sky Map: the level has no home ship to line its rooms up with" : "Sky Map: only the home ship holds the level's rooms: select it first";
		}

		return false;
	}

	return true;
}

void host::SkyShips_LineUpStart(std::string *words)
{
	std::string why;

	if (!SkyShips_CanLineUp(&why))
	{
		if (words)
		{
			*words = why;
		}

		return;
	}

	ringsShown = false;
	liningUp = true;

	if (words)
	{
		*words = "Sky Map: lining up the rooms with " + SkyShips_SelectedName() + ": right-click to turn them a quarter turn; Esc ends";
	}
}

bool host::SkyShips_LiningUp()
{
	return LineUpShip() != nullptr;
}

void host::SkyShips_LineUpEnd(std::string *words)
{
	bool const was = liningUp;
	liningUp = false;

	if (words && was)
	{
		*words = "Sky Map: lining up done; the rooms' turns are in the level, and its next save keeps them";
	}
}

void host::SkyShips_LineUpTurn(int axis, StarEditHost const &editor)
{
	int const home = ShipRecord::HomeIndex(Ships());
	size_t record = 0;
	ShipRecord::Ship ship = {};

	if (!liningUp || home < 0 || axis < 0 || axis > 2 || !RecordOfShip(home, &record, &ship))
	{
		editor.say("Sky Map: nothing changed: the home ship's record can't be read");
		return;
	}

	// a quarter turn about the ship's up (its belly's way: the nose goes right), its right (the nose goes up) or its nose (the right side goes down),
	// after the turn the rooms have: as the record's yaw, pitch and roll turn (ship_record.h FacingFor), each column a way along right, belly, nose
	Turn const was = TurnOf(ship);
	Turn now = was;

	for (int j = 0; j < 3; j++)
	{
		int const r = was.way[j][0], d = was.way[j][1], f = was.way[j][2];
		int const turned[3][3] = { { f, d, -r }, { r, -f, d }, { -d, r, f } };

		memcpy(now.way[j], turned[axis], sizeof(now.way[j]));
	}

	if (!QuarterTurnsFor(now, &ship))
	{
		editor.say("Sky Map: nothing changed: that turn is no set of quarter turns");
		return;
	}

	static char const *const kAbout[3] = { "up", "right", "nose" };

	WriteShip(record, &ship, "Sky Map: the rooms turned a quarter turn about the ship's " + std::string(kAbout[axis]) + ": roll " + Degrees(ship.roomsRoll)
		+ ", pitch " + Degrees(ship.roomsPitch) + ", yaw " + Degrees(ship.roomsYaw), editor);
}

void host::SkyShips_LineUpFit(StarEditHost const &editor)
{
	int const home = ShipRecord::HomeIndex(Ships());
	size_t record = 0;
	ShipRecord::Ship ship = {};

	ReadRoomLines();

	if (!liningUp || home < 0 || !RecordOfShip(home, &record, &ship))
	{
		editor.say("Sky Map: nothing changed: the home ship's record can't be read");
		return;
	}

	if (!roomBoxKnown)
	{
		editor.say("Sky Map: nothing changed: the level has no rooms to fit the ship to");
		return;
	}

	// the rooms' box along the model's three axes, as the turn puts it (a quarter turn only swaps the axes and their signs), and the hull's at
	// its size as made: the axis the rooms are longest along, and the size that makes the hull as long along it
	Turn const turn = TurnOf(ship);
	double const rooms[3] = { (double)roomMaxs[0] - roomMins[0], (double)roomMaxs[1] - roomMins[1], (double)roomMaxs[2] - roomMins[2] };
	double along[3] = { 0.0, 0.0, 0.0 };   // the model's right, belly, nose

	for (int j = 0; j < 3; j++)
	{
		for (int k = 0; k < 3; k++)
		{
			along[k] += fabs((double)turn.way[j][k]) * rooms[j];
		}
	}

	int const longest = (along[0] >= along[1] && along[0] >= along[2]) ? 0 : (along[1] >= along[2] ? 1 : 2);
	double least = 0.0, most = 0.0;

	for (size_t i = longest; i < ship.points.size(); i += 3)
	{
		double const at = (double)ship.points[i] * ship.stepMm;
		least = i == (size_t)longest ? at : std::min(least, at);
		most = i == (size_t)longest ? at : std::max(most, at);
	}

	double const hull = most - least;

	if (!(hull > 0.0))
	{
		editor.say("Sky Map: nothing changed: the hull has no length to grow");
		return;
	}

	// twice the rooms' length (asked 2026-12-14: "make it 2x the size of the rooms it must fit"), within the record's tenth to ten times
	ship.size = (int)std::max((double)ShipRecord::kLeastSize, std::min((double)ShipRecord::kMostSize, floor(kLineUpFitTimes * along[longest] / hull * 1000.0 + 0.5)));

	static char const *const kAxis[3] = { "across", "up and down", "nose to tail" };

	WriteShip(record, &ship, "Sky Map: the ship sized to fit the rooms: " + Degrees(ship.size / 10) + " times as made (its " + kAxis[longest] + " "
		+ std::to_string((long long)floor(hull * ship.size / 1000.0 / 1000.0 + 0.5)) + " m, twice the rooms' " + std::to_string((long long)floor(along[longest] / 1000.0 + 0.5))
		+ " m; " + std::to_string((long long)floor(hull / 1000.0 + 0.5)) + " m as made)", editor);
}

void host::SkyShips_LineUpCentre(StarEditHost const &editor)
{
	int const home = ShipRecord::HomeIndex(Ships());
	size_t record = 0;
	ShipRecord::Ship ship = {};

	ReadRoomLines();

	if (!liningUp || home < 0 || !RecordOfShip(home, &record, &ship))
	{
		editor.say("Sky Map: nothing changed: the home ship's record can't be read");
		return;
	}

	if (!roomBoxKnown)
	{
		editor.say("Sky Map: nothing changed: the level has no rooms to centre in the hull");
		return;
	}

	// the offset that puts the rooms' box middle, as they are turned, on the hull's box middle: the hull's middle less where the turn alone puts
	// the rooms' middle (the offset is added after the turn, ship_record.h RoomsToModel)
	double const was = RoomsOffHull(ship);
	ShipRecord::Ship unmoved = ship;
	unmoved.roomsX = unmoved.roomsY = unmoved.roomsZ = 0;
	ShipRecord::Point const turned = RoomsMiddle(unmoved), hull = HullMiddle(ship);
	double const want[3] = { hull.x - turned.x, hull.y - turned.y, hull.z - turned.z };

	for (double const mm : want)
	{
		if (!(fabs(mm) <= (double)ShipRecord::kMostRoomsMm))
		{
			editor.say("Sky Map: nothing changed: the rooms' middle is more than 10 km from the hull's");
			return;
		}
	}

	ship.roomsX = (int)floor(want[0] + 0.5);
	ship.roomsY = (int)floor(want[1] + 0.5);
	ship.roomsZ = (int)floor(want[2] + 0.5);

	WriteShip(record, &ship, "Sky Map: the rooms centred in the hull: their middle moved " + std::to_string((long long)floor(was / 1000.0 + 0.5))
		+ " m onto the hull's middle", editor);
}

bool host::SkyShips_LineUpMiddle(double middle[3], double *radius)
{
	ShipRecord::Ship const *const ship = LineUpShip();

	if (!ship || !middle || !radius)
	{
		return false;
	}

	ReadRoomLines();

	ShipRecord::Point rooms = { 0.0, 0.0, 0.0 };

	if (roomBoxKnown)
	{
		rooms = { ((double)roomMins[0] + roomMaxs[0]) / 2.0, ((double)roomMins[1] + roomMaxs[1]) / 2.0, ((double)roomMins[2] + roomMaxs[2]) / 2.0 };
	}

	ShipRecord::Point const at = InSpace(ShipRecord::RoomsToModel(*ship, rooms));
	middle[0] = at.x;
	middle[1] = at.y;
	middle[2] = at.z;
	// the camera's reach: the hull's, or the rooms' when they reach farther (half their box's diagonal)
	double roomsReach = 0.0;

	if (roomBoxKnown)
	{
		double const dx = (double)roomMaxs[0] - roomMins[0], dy = (double)roomMaxs[1] - roomMins[1], dz = (double)roomMaxs[2] - roomMins[2];
		roomsReach = sqrt(dx * dx + dy * dy + dz * dz) / 2.0;
	}

	*radius = std::max(kLineUpLeastRadius, std::max(ShipRecord::RadiusMm(*ship), roomsReach));
	return true;
}

void host::SkyShips_LineUpDraw(double const middle[3], double scale, std::vector<TrackLine> *lines, std::vector<LevelViewTriangle> *triangles)
{
	ShipRecord::Ship const *const shipFound = LineUpShip();

	if (!shipFound || !middle || !lines || !triangles || !(scale > 0.0))
	{
		return;
	}

	ShipRecord::Ship const &ship = *shipFound;
	ReadRoomLines();

	auto drawnAt = [middle, scale](ShipRecord::Point model, double out[3]) {
		ShipRecord::Point const q = InSpace(model);
		out[0] = (q.x - middle[0]) * scale;
		out[1] = (q.y - middle[1]) * scale;
		out[2] = (q.z - middle[2]) * scale;
	};

	int32_t eyeAt[3] = { 0, 0, 0 };
	LevelView_EyePlace(eyeAt);   // left at 0, 0, 0 when it isn't known
	double const eye[3] = { (double)eyeAt[0], (double)eyeAt[1], (double)eyeAt[2] };

	// the hull's points, and the rooms' lines' ends, where they are drawn
	std::vector<double> hull(ship.points.size());

	for (size_t i = 0; i + 2 < ship.points.size(); i += 3)
	{
		double const mm = ShipRecord::MmPerStep(ship);
		drawnAt({ (double)ship.points[i] * mm, (double)ship.points[i + 1] * mm, (double)ship.points[i + 2] * mm }, &hull[i]);
	}

	std::vector<double> rooms(roomLines.size() * 6);

	for (size_t i = 0; i < roomLines.size(); i++)
	{
		host::TrackLine const &line = roomLines[i];
		drawnAt(ShipRecord::RoomsToModel(ship, { (double)line.from[0], (double)line.from[1], (double)line.from[2] }), &rooms[i * 6]);
		drawnAt(ShipRecord::RoomsToModel(ship, { (double)line.to[0], (double)line.to[1], (double)line.to[2] }), &rooms[i * 6 + 3]);
	}

	// PULLED TOWARD THE EYE, whole, when its farthest point is past kLineUpPull: the picture from the eye is the same, and nothing is past the far plane
	double farthest = 0.0;

	for (std::vector<double> const *list : { &hull, &rooms })
	{
		for (size_t i = 0; i + 2 < list->size(); i += 3)
		{
			double const dx = (*list)[i] - eye[0], dy = (*list)[i + 1] - eye[1], dz = (*list)[i + 2] - eye[2];
			farthest = std::max(farthest, sqrt(dx * dx + dy * dy + dz * dz));
		}
	}

	double const pull = farthest > kLineUpPull ? kLineUpPull / farthest : 1.0;

	for (std::vector<double> *list : { &hull, &rooms })
	{
		for (size_t i = 0; i < list->size(); i++)
		{
			(*list)[i] = eye[i % 3] + ((*list)[i] - eye[i % 3]) * pull;
		}
	}

	// THE WHOLE HULL, SEE-THROUGH (changed 2026-12-14; asked that day: "make it ... transparent", and of the near half cut away until then, which
	// followed the eye: "as I rotate different parts fo the ship dissappear", and from outside showed the far half's inner side: "Ship's being
	// drawn inside out"): every triangle, from every side, blended over what is behind it (kLineUpHullAlpha), so the rooms show inside it. They
	// are laid far to near, the nearer over the farther, as a see-through model must be (avpx renderer.h kEditorSeeThroughGroup). A triangle is
	// lit from the eye, whichever way the shape's file wound it
	size_t hullDrawn = 0;
	std::vector<std::pair<double, LevelViewTriangle>> hullFaces;   // each with how far its middle is from the eye
	hullFaces.reserve(ship.corners.size() / 3);

	for (size_t t = 0; t + 2 < ship.corners.size(); t += 3)
	{
		double const *const a = &hull[(size_t)ship.corners[t] * 3];
		double const *const b = &hull[(size_t)ship.corners[t + 1] * 3];
		double const *const c = &hull[(size_t)ship.corners[t + 2] * 3];
		double toEye[3];

		for (int k = 0; k < 3; k++)
		{
			toEye[k] = eye[k] - (a[k] + b[k] + c[k]) / 3.0;
		}

		double const e1[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, e2[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
		double const normal[3] = { e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0] };
		double const length = sqrt(normal[0] * normal[0] + normal[1] * normal[1] + normal[2] * normal[2]);
		double const away = sqrt(toEye[0] * toEye[0] + toEye[1] * toEye[1] + toEye[2] * toEye[2]);
		double const facing = (length > 0.0 && away > 0.0) ? fabs(normal[0] * toEye[0] + normal[1] * toEye[1] + normal[2] * toEye[2]) / length / away : 1.0;
		double const shade = 0.35 + 0.65 * facing;
		int colour[3];
		HullColour(ship, t, colour);

		LevelViewTriangle triangle = {};
		triangle.group = kLevelViewSeeThroughGroup;

		for (int k = 0; k < 3; k++)
		{
			triangle.a[k] = Whole(a[k]);
			triangle.b[k] = Whole(b[k]);
			triangle.c[k] = Whole(c[k]);
		}

		auto lit = [shade](int part) { return (uint32_t)std::min(255.0, (40.0 + (double)part * 215.0 / 255.0) * shade); };
		triangle.colour = kLineUpHullAlpha << 24 | lit(colour[0]) << 16 | lit(colour[1]) << 8 | lit(colour[2]);
		hullFaces.push_back(std::make_pair(away, triangle));
	}

	std::stable_sort(hullFaces.begin(), hullFaces.end(), [](std::pair<double, LevelViewTriangle> const &x, std::pair<double, LevelViewTriangle> const &y)
		{ return x.first > y.first; });

	for (std::pair<double, LevelViewTriangle> const &face : hullFaces)
	{
		triangles->push_back(face.second);
		hullDrawn++;
	}

	// THE ROOMS, as lines
	for (size_t i = 0; i < roomLines.size(); i++)
	{
		TrackLine line = {};

		for (int k = 0; k < 3; k++)
		{
			line.from[k] = Whole(rooms[i * 6 + k]);
			line.to[k] = Whole(rooms[i * 6 + 3 + k]);
		}

		line.colour = kRoomLineColour;
		lines->push_back(line);
	}

	// for the harness: the home's rooms' turns and middle, and what was drawn
	StateLine_Add("skylineup", SaidName(ship.name, sizeof(ship.name)) + " roll " + Degrees(ship.roomsRoll) + " pitch " + Degrees(ship.roomsPitch) + " yaw "
		+ Degrees(ship.roomsYaw) + " middle " + std::to_string((long long)ship.roomsX) + " " + std::to_string((long long)ship.roomsY) + " "
		+ std::to_string((long long)ship.roomsZ) + " hull " + std::to_string((long long)hullDrawn) + " of " + std::to_string((long long)(ship.corners.size() / 3))
		+ " size " + Degrees(ship.size == 0 ? ShipRecord::kSizeAsMade / 10 : ship.size / 10) + " rooms " + std::to_string((long long)roomLines.size()) + " box " + (roomBoxKnown ? std::to_string((long long)roomMaxs[0] - roomMins[0]) + " "
		+ std::to_string((long long)roomMaxs[1] - roomMins[1]) + " " + std::to_string((long long)roomMaxs[2] - roomMins[2]) + " at "
		+ std::to_string(((long long)roomMins[0] + roomMaxs[0]) / 2) + " " + std::to_string(((long long)roomMins[1] + roomMaxs[1]) / 2) + " "
		+ std::to_string(((long long)roomMins[2] + roomMaxs[2]) / 2) + " off " + std::to_string((long long)floor(RoomsOffHull(ship) / 1000.0 + 0.5)) + " m"
		: std::string("none"))
		+ " hull radius " + std::to_string((long long)ShipRecord::RadiusMm(ship)));
}
