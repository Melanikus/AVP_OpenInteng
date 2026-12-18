// See shape_mode.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_mode.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include "chunk.hpp"
#include "chunk_object.hpp"   // Object_Chunk
#include "chunk_shape.hpp"    // Shape_Chunk and its children
#include "mishchnk.hpp"       // File_Chunk
#include "level_file.h"       // OpenLevelFile::PayloadOf
#include "level_view.h"       // FlyCamera, LevelViewTriangle, LevelView_WorldTriangles, the hiding calls
#include "object_key.h"       // ObjectKey_FindOrFirst
#include "orbit_camera.h"     // the camera round a point
#include "shape_edit.h"       // ShapeEdit_Read
#include "shape_model.h"      // model::ShapeModel, model::ReadShapeModel
#include "shape_slicer.h"     // model::PieceMeshFromShape, model::SliceShape
#include "world_overlay.h"     // the cut lines
#include "strategy_lookup.h"  // FindObjectStrategy
#include "uv_edit.h"          // UvEdit_ReadAllPolygons
#include "uv_model.h"         // model::PolygonUv

namespace host
{
	namespace
	{
		typedef std::vector<unsigned char> Bytes;

		// A piece the shape already has: its own points and polygons about its own middle, where that middle is in the shape's space (FRAGLOCN, the shape's units),
		// and how many of it one break throws (FRAGDATA, 1 when it has none)
		struct HeldPiece
		{
			model::ShapeModel shape;
			int32_t place[3] = { 0, 0, 0 };
			int32_t count = 1;
		};

		struct Held
		{
			bool has = false;
			model::ShapeModel shape;
			std::vector<model::PolygonUv> uvs;   // each polygon's picture and texture places, as the Texture Map mode reads them (empty when they couldn't be read)
			size_t users = 0;
			double centre[3] = { 0.0, 0.0, 0.0 };   // the middle of the points' box, in the shape's units
			double scale = 1.0;                      // the drawing's units to the shape's: a point drawn at (point - centre) x scale
			std::vector<HeldPiece> pieces;
			std::string pieceNote;                   // why the pieces are none or fewer than the file has, in words ("" when all was read)
			std::string breaks;                      // whether the game would break the object, in words
			std::vector<LevelViewTriangle> shapeTriangles;
			std::vector<LevelViewTriangle> pieceTriangles;
			enum class Showing { Shape, OwnPieces, NewPieces };
			Showing showing = Showing::Shape;
			OrbitCameraState orbit;
			// the slicer (step 2)
			model::PieceMesh mesh;                   // the shape as the slicer takes it
			bool meshOk = false;
			std::string meshWhy;                     // why the shape is not a mesh the slicer takes, in words
			model::SliceSettings settings;
			model::SliceResult result;
			bool sliced = false;                     // result holds pieces
			std::string sliceWords;
			std::vector<LevelViewTriangle> newPieceTriangles;
			std::vector<TrackLine> cutLines;         // result's cut lines in the drawing's units
		};

		Held held;
		bool fromPlacement = false;
		bool hidden = false;          // the level is hidden for the screen now
		bool linesSent = false;       // the cut lines are with the overlay now
		bool cameraKept = false;
		FlyCamera cameraBefore = { 0, 0, 0, 0, 0, 0 };

		// The picture-less colour of a shape's polygon, and the tints a textured one and a piece are drawn in (until the pictures are shown, a step after this one)
		uint8_t const kPlain[3] = { 176, 176, 176 };
		uint8_t const kPictureTints[6][3] = { { 205, 160, 120 }, { 125, 170, 205 }, { 150, 200, 135 }, { 210, 190, 125 }, { 185, 145, 205 }, { 205, 125, 125 } };
		uint8_t const kPieceTints[8][3] = { { 235, 95, 85 }, { 95, 170, 235 }, { 115, 205, 105 }, { 240, 200, 75 }, { 195, 115, 225 }, { 85, 215, 205 }, { 240, 145, 65 }, { 165, 165, 240 } };

		int32_t RoundedTo(double value)
		{
			return (int32_t)floor(value + 0.5);
		}

		void FreshOrbit(Held *to)
		{
			double const radius = kShapeModeDrawRadius;

			to->orbit = OrbitCameraState();
			to->orbit.distance = 2.7 * radius;
			to->orbit.around = 0.7;
			to->orbit.up = 0.6;
			to->orbit.nearest = 1.15 * radius;
			to->orbit.farthest = 40.0 * radius;
		}

		// A polygon made into triangles (a fan from its first corner), each shaded by how its face turns to a light high on the left and ahead, both sides lit alike (the shape is
		// looked at from anywhere). place: where the shape's own space starts in the shape's units (a piece's FRAGLOCN; 0 for the shape).
		void AddPolygon(std::vector<model::ShapePoint> const &points, model::ShapePolygon const &polygon, int32_t const place[3], Held const &about, uint8_t const tint[3], std::vector<LevelViewTriangle> *out)
		{
			if (polygon.cornerCount < 3 || polygon.cornerCount > 5)
			{
				return;
			}

			double corner[5][3];

			for (int c = 0; c < polygon.cornerCount; c++)
			{
				int32_t const number = polygon.corners[c];

				if (number < 0 || (size_t)number >= points.size())
				{
					return;   // a corner that is no point (ReadShapeModel refuses these: this only holds the line)
				}

				model::ShapePoint const &point = points[(size_t)number];

				corner[c][0] = ((double)point.x + (double)place[0] - about.centre[0]) * about.scale;
				corner[c][1] = ((double)point.y + (double)place[1] - about.centre[1]) * about.scale;
				corner[c][2] = ((double)point.z + (double)place[2] - about.centre[2]) * about.scale;
			}

			// the face's normal from its first three corners (the file's own normals are not trusted: they may be wrong or missing)
			double const ux = corner[1][0] - corner[0][0], uy = corner[1][1] - corner[0][1], uz = corner[1][2] - corner[0][2];
			double const vx = corner[2][0] - corner[0][0], vy = corner[2][1] - corner[0][1], vz = corner[2][2] - corner[0][2];
			double nx = uy * vz - uz * vy, ny = uz * vx - ux * vz, nz = ux * vy - uy * vx;
			double const length = sqrt(nx * nx + ny * ny + nz * nz);

			// the light: up (y is down, so -y), to the left and ahead
			double const lx = -0.40, ly = -0.80, lz = -0.45;
			double const lightLength = sqrt(lx * lx + ly * ly + lz * lz);
			double facing = 0.0;

			if (length > 0.0)
			{
				facing = fabs((nx * lx + ny * ly + nz * lz) / (length * lightLength));
			}

			double const shade = 0.36 + 0.64 * facing;
			uint32_t const colour = 0xff000000u | ((uint32_t)(tint[0] * shade) << 16) | ((uint32_t)(tint[1] * shade) << 8) | (uint32_t)(tint[2] * shade);

			for (int c = 1; c + 1 < polygon.cornerCount; c++)
			{
				LevelViewTriangle triangle;

				for (int axis = 0; axis < 3; axis++)
				{
					triangle.a[axis] = RoundedTo(corner[0][axis]);
					triangle.b[axis] = RoundedTo(corner[c][axis]);
					triangle.c[axis] = RoundedTo(corner[c + 1][axis]);
				}

				triangle.colour = colour;
				triangle.group = kLevelViewSolidGroup;   // depth written: the shape hides its own far side
				out->push_back(triangle);
			}
		}

		void MakeTriangles(Held *what)
		{
			static int32_t const none[3] = { 0, 0, 0 };

			what->shapeTriangles.clear();
			what->pieceTriangles.clear();

			for (size_t p = 0; p < what->shape.polygons.size(); p++)
			{
				model::ShapePolygon const &polygon = what->shape.polygons[p];
				bool const textured = p < what->uvs.size() ? what->uvs[p].textured : model::EngineTypeIsTextured(polygon.engineType);
				uint8_t const *const tint = textured ? kPictureTints[(size_t)(model::PolygonPictureNumber(polygon.colour) & 0x7fff) % 6] : kPlain;

				AddPolygon(what->shape.points, polygon, none, *what, tint, &what->shapeTriangles);
			}

			for (size_t k = 0; k < what->pieces.size(); k++)
			{
				HeldPiece const &piece = what->pieces[k];

				for (model::ShapePolygon const &polygon : piece.shape.polygons)
				{
					AddPolygon(piece.shape.points, polygon, piece.place, *what, kPieceTints[k % 8], &what->pieceTriangles);
				}
			}
		}

		// How far the new pieces are pulled apart to be seen, as a part of their distance from the shape's middle
		double const kPullApart = 0.35;

		// The slicer's pieces as triangles: each in its own colour, pulled apart a little from the shape's middle (their places, FRAGLOCN, stay as the slicer gave them), a cap (a face
		// the cut made) lighter, so a cut can be told from the shape's own faces
		void MakeNewPieceTriangles(Held *what)
		{
			what->newPieceTriangles.clear();

			for (size_t k = 0; k < what->result.pieces.size(); k++)
			{
				model::ShapePiece const &piece = what->result.pieces[k];
				std::vector<model::ShapePoint> points(piece.mesh.points.size());

				for (size_t p = 0; p < points.size(); p++)
				{
					points[p].x = piece.mesh.points[p].x;
					points[p].y = piece.mesh.points[p].y;
					points[p].z = piece.mesh.points[p].z;
				}

				int32_t const here[3] = { piece.place.x, piece.place.y, piece.place.z };
				int32_t place[3];

				for (int axis = 0; axis < 3; axis++)
				{
					place[axis] = RoundedTo((double)here[axis] + ((double)here[axis] - what->centre[axis]) * kPullApart);
				}

				uint8_t tint[3], light[3];

				for (int axis = 0; axis < 3; axis++)
				{
					tint[axis] = kPieceTints[k % 8][axis];
					light[axis] = (uint8_t)((tint[axis] + 255 * 2) / 3);
				}

				for (model::PiecePolygon const &polygon : piece.mesh.polygons)
				{
					model::ShapePolygon shaped = {};

					shaped.cornerCount = polygon.cornerCount;

					for (int c = 0; c < polygon.cornerCount && c < 4; c++)
					{
						shaped.corners[c] = polygon.corners[c].point;
					}

					AddPolygon(points, shaped, place, *what, polygon.fromCut ? light : tint, &what->newPieceTriangles);
				}
			}
		}

		// The cut lines in the drawing's units, as the shape is drawn
		void MakeCutLines(Held *what)
		{
			what->cutLines.clear();

			for (model::CutLine const &line : what->result.cutLines)
			{
				TrackLine out;

				out.from[0] = RoundedTo(((double)line.a.x - what->centre[0]) * what->scale);
				out.from[1] = RoundedTo(((double)line.a.y - what->centre[1]) * what->scale);
				out.from[2] = RoundedTo(((double)line.a.z - what->centre[2]) * what->scale);
				out.to[0] = RoundedTo(((double)line.b.x - what->centre[0]) * what->scale);
				out.to[1] = RoundedTo(((double)line.b.y - what->centre[1]) * what->scale);
				out.to[2] = RoundedTo(((double)line.b.z - what->centre[2]) * what->scale);
				out.colour = 0xFFFFE23Au;   // a yellow nothing else on this screen is
				what->cutLines.push_back(out);
			}
		}

		bool Int32At(Bytes const &bytes, size_t at, int32_t *out)
		{
			if (at + 4 > bytes.size())
			{
				return false;
			}

			memcpy(out, bytes.data() + at, 4);
			return true;
		}

		// The shape's own pieces: REBSHAPE > SHPFRAGS > SUBSHAPE, each with its points and polygons, its FRAGDATA (how many) and its FRAGLOCN (where). A SHPFRGTP (a level-wide
		// fragment type) in place of sub-shapes is said and shows none. A sub-shape the model refuses is left out and counted.
		void ReadPieces(File_Chunk *level, OpenLevelFile const *store, uint8_t const *id, Held *into)
		{
			into->pieces.clear();
			into->pieceNote.clear();

			Object_Chunk *const object = ObjectKey_FindOrFirst(level, id);
			Shape_Chunk *const owned = object ? object->get_assoc_shape() : nullptr;
			Chunk *const fragments = owned ? owned->lookup_single_child("SHPFRAGS") : nullptr;
			Chunk_With_Children *const holder = (fragments && !fragments->r_u_miscellaneous()) ? dynamic_cast<Chunk_With_Children *>(fragments) : nullptr;

			if (!holder)
			{
				return;
			}

			if (holder->lookup_single_child("SHPFRGTP"))
			{
				into->pieceNote = "its pieces are a level-wide fragment type (SHPFRGTP), not its own";
				return;
			}

			List<Chunk *> subs;

			holder->lookup_child("SUBSHAPE", subs);

			size_t refused = 0, tooMany = 0;

			for (LIF<Chunk *> each(&subs); !each.done(); each.next())
			{
				Chunk_With_Children *const sub = dynamic_cast<Chunk_With_Children *>(each());

				if (!sub)
				{
					refused++;
					continue;
				}

				if (into->pieces.size() >= 1000)
				{
					tooMany++;
					continue;
				}

				Chunk *const header = sub->lookup_single_child("SUBSHPHD");   // a sub-shape's own header (44 bytes), not the shape's SHPHEAD1
				Chunk *const points = sub->lookup_single_child("SHPRAWVT");
				Chunk *const polygons = sub->lookup_single_child("SHPPOLYS");
				Chunk *const polyNormals = sub->lookup_single_child("SHPPNORM");
				Chunk *const pointNormals = sub->lookup_single_child("SHPVNORM");
				Bytes subHeader, pointBytes, polygonBytes, polyNormalBytes, pointNormalBytes;

				if (!header || !points || !polygons || !store->PayloadOf(header, &subHeader) || subHeader.size() < 44 || !store->PayloadOf(points, &pointBytes) || !store->PayloadOf(polygons, &polygonBytes) ||
					(polyNormals && !store->PayloadOf(polyNormals, &polyNormalBytes)) || (pointNormals && !store->PayloadOf(pointNormals, &pointNormalBytes)))
				{
					refused++;
					continue;
				}

				// the model reads a shape's header (SHPHEAD1: flags, 16 for the user, number, points, polygons, radius, extents, and so on, 68 bytes at least); a sub-shape's is the same numbers
				// in a shorter order (flags, number, points, polygons, radius, extents: chunk_shape.cpp Shape_Sub_Shape_Header_Chunk), so they are put into a header of the longer kind
				Bytes headerBytes(68, 0);

				memcpy(&headerBytes[0], &subHeader[0], 4);        // flags
				memcpy(&headerBytes[20], &subHeader[4], 4);       // the number
				memcpy(&headerBytes[24], &subHeader[8], 8);       // the counts of points and polygons
				memcpy(&headerBytes[32], &subHeader[16], 28);     // the radius and the six extents

				model::ShapeBytes bytes = {};

				bytes.header = headerBytes.data();
				bytes.headerSize = headerBytes.size();
				bytes.points = pointBytes.data();
				bytes.pointsSize = pointBytes.size();
				bytes.polygons = polygonBytes.data();
				bytes.polygonsSize = polygonBytes.size();
				bytes.polyNormals = polyNormalBytes.empty() ? nullptr : polyNormalBytes.data();
				bytes.polyNormalsSize = polyNormalBytes.size();
				bytes.ptNormals = pointNormalBytes.empty() ? nullptr : pointNormalBytes.data();
				bytes.ptNormalsSize = pointNormalBytes.size();

				HeldPiece piece;

				if (model::ReadShapeModel(bytes, &piece.shape) != model::ShapeModelResult::Ok || piece.shape.polygons.size() > kShapeModeMostPolygons)
				{
					refused++;
					continue;
				}

				Chunk *const data = sub->lookup_single_child("FRAGDATA");
				Chunk *const where = sub->lookup_single_child("FRAGLOCN");
				Bytes dataBytes, whereBytes;
				int32_t count = 1;

				if (data && store->PayloadOf(data, &dataBytes) && Int32At(dataBytes, 0, &count))
				{
					piece.count = count;
				}

				if (where && store->PayloadOf(where, &whereBytes))
				{
					// a place that isn't whole numbers within the game's farthest is as no place (the game's own loader refuses the file: chunk.hpp CheckPlace)
					int32_t place[3] = { 0, 0, 0 };

					if (Int32At(whereBytes, 0, &place[0]) && Int32At(whereBytes, 4, &place[1]) && Int32At(whereBytes, 8, &place[2]))
					{
						for (int axis = 0; axis < 3; axis++)
						{
							piece.place[axis] = (place[axis] > -(1 << 24) && place[axis] < (1 << 24)) ? place[axis] : 0;
						}
					}
				}

				into->pieces.push_back(piece);
			}

			if (refused > 0 || tooMany > 0)
			{
				into->pieceNote = std::to_string((unsigned long long)(refused + tooMany)) + " of its pieces could not be read and are left out";
			}
		}

		// Whether the game would break this object, from its strategy (pvisible.cpp: a placed object of integrity 20 or less breaks, 0 at the first hit, above 20 never)
		std::string BreaksWords(File_Chunk *level, uint8_t const *id)
		{
			ObjectStrategy strategy;
			StrategyFound const found = FindObjectStrategy(level, id, &strategy);

			if (found == StrategyFound::NoStrategy)
			{
				return "it has no strategy (scenery): the game never breaks it";
			}

			if (found != StrategyFound::Found)
			{
				return std::string("its strategy could not be read: ") + StrategyFoundWords(found);
			}

			int32_t kind = 0;

			if (!Int32At(strategy.payload, 8, &kind))
			{
				return "its strategy is too short to say";
			}

			if (kind != 62)
			{
				return "its strategy is kind " + std::to_string((long long)kind) + ", not a placed object's (62): another rule decides if it breaks";
			}

			int32_t word = 0, type = 0;

			if (!Int32At(strategy.payload, 32, &word) || !Int32At(strategy.payload, 20, &type))
			{
				return "its strategy is too short to say";
			}

			int const integrity = (int)((uint32_t)word & 0xffu);

			// the types the integrity decides for (pvisible.cpp, add_newsimpleobject: IOT_Static 0, IOT_Furniture 1, IOT_SpecialPickupObject 13, IOT_HitMeAndIllDestroyBase 14): 20 or less breaks, above 20 never
			if (type == 0 || type == 1 || type == 13 || type == 14)
			{
				if (integrity <= 20)
				{
					return "the game breaks it (integrity " + std::to_string((long long)integrity) + ")";
				}

				return "the game never breaks it (integrity " + std::to_string((long long)integrity) + " is over 20)";
			}

			// the other pick-ups (weapons, ammunition, health, armour, ...) have the game's own strength, whatever the integrity says; a video screen (type 9) and the rest follow other rules
			if (type >= 2 && type <= 12 && type != 9)
			{
				return "it is a pick-up: the game gives it its own strength (the integrity is not used)";
			}

			return "its type is " + std::to_string((long long)type) + ": another rule decides if it breaks";
		}
	}

	bool ShapeMode_Take(File_Chunk *level, OpenLevelFile const *store, uint8_t const *id, std::string *words)
	{
		std::string never;

		if (!words)
		{
			words = &never;
		}

		if (!level || !store || !id)
		{
			*words = "Shape Mode: no level is open";
			return false;
		}

		Held next;
		std::string why;
		ShapeEditResult const read = ShapeEdit_Read(level, store, id, &next.shape, &next.users, &why);

		if (read != ShapeEditResult::Done)
		{
			*words = "Shape Mode: " + (why.empty() ? std::string(ShapeEditWords(read)) : why);
			return false;
		}

		if (next.shape.polygons.size() > kShapeModeMostPolygons)
		{
			*words = "Shape Mode: the shape has " + std::to_string((unsigned long long)next.shape.polygons.size()) + " polygons, more than the " + std::to_string((unsigned long long)kShapeModeMostPolygons) + " it shows";
			return false;
		}

		if (next.shape.points.empty())
		{
			*words = "Shape Mode: the shape has no points";
			return false;
		}

		// the middle and the size from the points themselves (the header's extents and radius are the file's word, not trusted)
		double low[3] = { 1e300, 1e300, 1e300 }, high[3] = { -1e300, -1e300, -1e300 };

		for (model::ShapePoint const &point : next.shape.points)
		{
			double const at[3] = { (double)point.x, (double)point.y, (double)point.z };

			for (int axis = 0; axis < 3; axis++)
			{
				if (at[axis] < low[axis]) { low[axis] = at[axis]; }
				if (at[axis] > high[axis]) { high[axis] = at[axis]; }
			}
		}

		double radius = 0.0;

		for (int axis = 0; axis < 3; axis++)
		{
			next.centre[axis] = (low[axis] + high[axis]) / 2.0;
		}

		for (model::ShapePoint const &point : next.shape.points)
		{
			double const dx = (double)point.x - next.centre[0], dy = (double)point.y - next.centre[1], dz = (double)point.z - next.centre[2];

			double const away = sqrt(dx * dx + dy * dy + dz * dz);

			if (away > radius) { radius = away; }
		}

		if (!(radius >= 1.0))
		{
			*words = "Shape Mode: the shape is a single point";
			return false;
		}

		next.scale = kShapeModeDrawRadius / radius;

		std::string uvWhy;

		if (UvEdit_ReadAllPolygons(store, level, id, &next.uvs, &uvWhy) != UvEditResult::Done)
		{
			next.uvs.clear();   // drawn by the polygons' own kind alone
		}

		ReadPieces(level, store, id, &next);
		next.breaks = BreaksWords(level, id);
		MakeTriangles(&next);

		// the shape as the slicer takes it: its texture lists put in the order their numbers give them (each from a polygon that uses it)
		{
			std::vector<model::UvList> lists;

			for (model::PolygonUv const &polygon : next.uvs)
			{
				if (polygon.textured && polygon.uvListNumber >= 0 && polygon.uvListNumber < 65536)
				{
					if ((size_t)polygon.uvListNumber >= lists.size())
					{
						model::UvList empty = {};

						lists.resize((size_t)polygon.uvListNumber + 1, empty);
					}

					lists[(size_t)polygon.uvListNumber] = polygon.uv;
				}
			}

			next.meshOk = model::PieceMeshFromShape(next.shape, lists, &next.mesh, &next.meshWhy);
		}

		next.has = true;
		next.showing = Held::Showing::Shape;
		FreshOrbit(&next);

		held = next;

		*words = ShapeMode_Words();
		return true;
	}

	bool ShapeMode_Has()
	{
		return held.has;
	}

	std::string ShapeMode_Words()
	{
		if (!held.has)
		{
			return "Shape Mode: no shape yet; in Object Placement, select a placed object and right-click, Shape Mode (AvPx)";
		}

		std::string words = "Shape Mode: " + std::to_string((unsigned long long)held.shape.polygons.size()) + " polygons";

		words += held.users > 1 ? ", " + std::to_string((unsigned long long)held.users) + " objects use it" : ", this object only";
		words += "; " + held.breaks;

		if (!held.pieces.empty())
		{
			words += "; " + std::to_string((unsigned long long)held.pieces.size()) + " pieces of its own";
			words += held.showing == Held::Showing::OwnPieces ? " (shown)" : " (Shape menu shows them)";
		}
		else
		{
			words += "; no pieces of its own";
		}

		if (!held.pieceNote.empty())
		{
			words += "; " + held.pieceNote;
		}

		return words;
	}

	std::string ShapeMode_StateWords()
	{
		if (!held.has)
		{
			return "off";
		}

		return "shape polygons=" + std::to_string((unsigned long long)held.shape.polygons.size()) + " triangles=" + std::to_string((unsigned long long)held.shapeTriangles.size()) +
			" pieces=" + std::to_string((unsigned long long)held.pieces.size()) + " piecetriangles=" + std::to_string((unsigned long long)held.pieceTriangles.size()) +
			" showing=" + (held.showing == Held::Showing::OwnPieces ? "pieces" : held.showing == Held::Showing::NewPieces ? "newpieces" : "shape") + " users=" + std::to_string((unsigned long long)held.users) +
			" meshok=" + (held.meshOk ? "1" : "0") + " sliced=" + std::to_string((unsigned long long)(held.sliced ? held.result.pieces.size() : 0)) + " cutlines=" + std::to_string((unsigned long long)held.cutLines.size()) +
			" newtriangles=" + std::to_string((unsigned long long)held.newPieceTriangles.size()) + " openshell=" + (held.sliced && held.result.openShell ? "1" : "0");
	}

	void ShapeMode_SetFromPlacement(bool value)
	{
		fromPlacement = value;
	}

	bool ShapeMode_CameFromPlacement()
	{
		return fromPlacement;
	}

	void ShapeMode_ScreenChanged(size_t was, size_t now, FlyCamera *camera)
	{
		bool const wasHere = ShapeModeScreen_Is(was), isHere = ShapeModeScreen_Is(now);

		if (!wasHere && isHere && camera)
		{
			cameraBefore = *camera;   // the level's camera kept, given back on leaving
			cameraKept = true;
		}
		else if (wasHere && !isHere)
		{
			if (camera && cameraKept)
			{
				*camera = cameraBefore;
			}

			cameraKept = false;
			held = Held();
			fromPlacement = false;
		}
	}

	std::string ShapeMode_ResetView()
	{
		if (!held.has)
		{
			return ShapeMode_Words();
		}

		FreshOrbit(&held);
		return "Shape Mode: the view is as it began";
	}

	std::string ShapeMode_TogglePieces()
	{
		if (!held.has)
		{
			return ShapeMode_Words();
		}

		if (held.pieces.empty())
		{
			return "Shape Mode: this shape has no pieces of its own to show" + (held.pieceNote.empty() ? std::string() : "; " + held.pieceNote);
		}

		held.showing = held.showing == Held::Showing::OwnPieces ? Held::Showing::Shape : Held::Showing::OwnPieces;
		return ShapeMode_Words();
	}

	model::SliceSettings ShapeMode_Settings()
	{
		return held.settings;
	}

	bool ShapeMode_CanSlice(std::string *why)
	{
		std::string never;

		if (!why)
		{
			why = &never;
		}

		if (!held.has)
		{
			*why = "no shape is taken: in Object Placement, select a placed object and right-click, Shape Mode (AvPx)";
			return false;
		}

		if (!held.meshOk)
		{
			*why = "this shape can't be cut: " + held.meshWhy;
			return false;
		}

		return true;
	}

	bool ShapeMode_Slice(model::SliceSettings const &settings, std::string *words)
	{
		std::string never;

		if (!words)
		{
			words = &never;
		}

		std::string why;

		if (!ShapeMode_CanSlice(&why))
		{
			*words = "Shape Mode: " + why;
			held.sliceWords = *words;
			return false;
		}

		if (settings.pieces < 2 || settings.pieces > model::kMostPieces || settings.offCentre < 0 || settings.offCentre > 90 || settings.thinnest < 1)
		{
			*words = "Shape Mode: nothing cut: pieces are 2 to " + std::to_string((long long)model::kMostPieces) + ", off centre 0 to 90 percent, thinnest 1 mm or more" + std::string(held.sliced ? " (the earlier cut stays)" : "");
			held.sliceWords = *words;
			return false;
		}

		model::SliceResult made = model::SliceShape(held.mesh, settings);

		held.settings = settings;

		if (!made.refused.empty() || made.pieces.empty())
		{
			// a refusal gives no pieces: what was shown before is let go, so the screen never shows pieces that are not the settings'
			held.result = model::SliceResult();
			held.sliced = false;
			held.newPieceTriangles.clear();
			held.cutLines.clear();
			if (held.showing == Held::Showing::NewPieces)
			{
				held.showing = Held::Showing::Shape;
			}

			*words = "Shape Mode: nothing cut: " + (made.refused.empty() ? std::string("the slicer gave no pieces") : made.refused);
			held.sliceWords = *words;
			return false;
		}

		held.result = made;
		held.sliced = true;
		MakeNewPieceTriangles(&held);
		MakeCutLines(&held);

		*words = "Shape Mode: " + std::to_string((unsigned long long)made.pieces.size()) + " pieces, seed " + std::to_string((unsigned long long)settings.seed) + ", " + std::to_string((unsigned long long)made.cutLines.size()) +
			" cut lines (yellow on the shape)";

		if (made.openShell)
		{
			*words += "; the shape has an open edge, so the cuts are not closed with caps";
		}
		else if (settings.closeCuts)
		{
			*words += "; each cap takes the picture of the face it was cut from, at that face's size";
		}

		held.sliceWords = *words;
		return true;
	}

	std::string ShapeMode_SliceWords()
	{
		return held.sliceWords;
	}

	std::string ShapeMode_ToggleNewPieces()
	{
		if (!held.has)
		{
			return ShapeMode_Words();
		}

		if (!held.sliced)
		{
			return "Shape Mode: no new pieces yet: Shape > Slice the shape... makes them";
		}

		held.showing = held.showing == Held::Showing::NewPieces ? Held::Showing::Shape : Held::Showing::NewPieces;

		return held.showing == Held::Showing::NewPieces ? "Shape Mode: the " + std::to_string((unsigned long long)held.result.pieces.size()) + " new pieces, pulled apart a little to be seen (Shape > Show the new pieces goes back)" : ShapeMode_Words();
	}

	bool ShapeMode_CameraFrame(FlyCamera *camera, int zoom, double seconds, int turn4096, int look4096)
	{
		if (!camera || !held.has)
		{
			return false;
		}

		static double const middle[3] = { 0.0, 0.0, 0.0 };
		double centreNow[3], eye[3];
		int turn = 0, look = 0;

		OrbitCamera_Aim(&held.orbit, middle, false);
		OrbitCamera_Step(&held.orbit, zoom, seconds, turn4096, look4096);
		OrbitCamera_Seen(held.orbit, centreNow, eye, &turn, &look);

		camera->x = RoundedTo(eye[0] - centreNow[0]);
		camera->y = RoundedTo(eye[1] - centreNow[1]);
		camera->z = RoundedTo(eye[2] - centreNow[2]);
		camera->turn = turn;
		camera->look = look;
		camera->roll = 0;
		FlyCamera_Hold(camera);
		return true;
	}

	void ShapeMode_Frame(bool onTheScreen)
	{
		if (!onTheScreen)
		{
			if (hidden)
			{
				LevelView_HideModules(nullptr, 0, false);
				LevelView_HideObjects(nullptr, 0, false);
				LevelView_WorldTriangles(nullptr, 0);
				hidden = false;
			}

			if (linesSent)
			{
				WorldOverlay_Lines(nullptr, 0);
				linesSent = false;
			}

			return;
		}

		LevelView_HideModules(nullptr, 0, true);
		LevelView_HideObjects(nullptr, 0, true);
		hidden = true;

		if (!held.has)
		{
			LevelView_WorldTriangles(nullptr, 0);
			return;
		}

		std::vector<LevelViewTriangle> const &shown = held.showing == Held::Showing::OwnPieces ? held.pieceTriangles :
			held.showing == Held::Showing::NewPieces ? held.newPieceTriangles : held.shapeTriangles;

		LevelView_WorldTriangles(shown.data(), shown.size());

		// the cut lines of the last slice, on the shape (not on the pieces: they are cut there already)
		bool const lines = held.sliced && held.showing == Held::Showing::Shape && !held.cutLines.empty();

		if (lines)
		{
			WorldOverlay_Lines(held.cutLines.data(), held.cutLines.size());
			linesSent = true;
		}
		else if (linesSent)
		{
			WorldOverlay_Lines(nullptr, 0);
			linesSent = false;
		}
	}
}
