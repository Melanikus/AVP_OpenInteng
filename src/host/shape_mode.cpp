// See shape_mode.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_mode.h"

#include <math.h>
#include <string.h>

#include <algorithm>
#include <string>
#include <vector>

#include <map>
#include <set>

#include "RimLoader.h"        // the game's own RIM reader: the shape's pictures
#include "level_file_name.h"  // LevelFileName_WhyRefused: the level's own rule for a picture's name
#include "bitmap_names.hpp"     // Chunk_With_BMPs: BMPNAMES, the level's pictures by number
#include "level_chunks.h"       // FindEnvironmentChildren
#include "chunk.hpp"
#include "chunk_object.hpp"   // Object_Chunk
#include "chunk_shape.hpp"    // Shape_Chunk and its children
#include "mishchnk.hpp"       // File_Chunk
#include "level_file.h"       // OpenLevelFile::PayloadOf
#include "level_view.h"       // FlyCamera, LevelViewTriangle, LevelView_WorldTriangles, the hiding calls
#include "object_key.h"       // ObjectKey_FindOrFirst
#include "orbit_camera.h"     // the camera round a point
#include "shape_edit.h"       // ShapeEdit_Read
#include "gizmo.h"            // the gizmo's maths
#include "pick_game.h"        // PickGame_Camera
#include "pick_ray.h"         // PickRay_FromClick
#include "shape_model.h"      // model::ShapeModel, model::ReadShapeModel
#include "shape_pieces_write.h" // ShapePieces_Try / PutBack: the new pieces in the level for a look
#include "level_objects.h"     // LevelObjects_OpenForEdit
#include "shape_slicer.h"     // model::PieceMeshFromShape, model::SliceShape
#include "world_overlay.h"     // the cut lines
#include "strategy_lookup.h"  // FindObjectStrategy
#include "uv_edit.h"          // UvEdit_ReadAllPolygons
#include "uv_model.h"         // model::PolygonUv

void ShowTheWorkingBytesAgain();   // editor_screen_keys.cpp: the view loaded again from what the editor holds, edited or not (editor_shared.h)
extern double local_scale;     // the level's scale: the game's units are the file's times it
bool PlacementGravityOn();     // editor_main.cpp: Object Placement's Gravity (editor_shared.h)
void LevelMark_Keep(bool *wasChanged, unsigned *savedAt);
void LevelMark_FollowAfterPutBack(bool wasChanged, unsigned savedAt);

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
			std::vector<model::UvList> lists;   // its own texture places (SHPUVCRD), by the list number its polygons' colour words hold
			int32_t place[3] = { 0, 0, 0 };
			int32_t count = 1;
			// THE STACK VIEW (step A): what this piece is among the others
			uint64_t meshHash = 0;          // its points and faces, not its place
			int sameAs = -1;                // the first earlier piece with the same points, faces and place (-1: none)
			int atPlace = 1;                // how many pieces sit at this very place (itself included)
			int32_t spread[3] = { 0, 0, 0 };   // where Shape > Pull the pieces apart puts it, beside the others at its place (drawn only)
		};

		// A picture read for the screen, as LevelView_SetPicture takes it
		struct ShownPicture
		{
			std::vector<uint32_t> argb;
			int32_t width = 0, height = 0;
		};

		// Where a polygon's picture is and where each of its corners lies on it (0 to 1 across and down it)
		struct PolyLook
		{
			int slot = -1;
			int cornerCount = 0;
			float u[4] = { 0, 0, 0, 0 }, v[4] = { 0, 0, 0, 0 };
		};

		struct Held
		{
			bool has = false;
			model::ShapeModel shape;
			std::vector<model::PolygonUv> uvs;   // each polygon's picture and texture places, as the Texture Map mode reads them (empty when they couldn't be read)
			size_t users = 0;
			double centre[3] = { 0.0, 0.0, 0.0 };   // the middle of the points' box, in the shape's units
			double scale = 1.0;                      // the drawing's units to the shape's: a point drawn at (point - centre) x scale
			double radius = 1.0;                     // the farthest point from the middle, in the shape's own units
			uint8_t id[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   // the object it was taken from (Play finds the game's block by it)
			std::vector<HeldPiece> pieces;
			std::string pieceNote;                   // why the pieces are none or fewer than the file has, in words ("" when all was read)
			// the stack view of the shape's own pieces
			size_t places = 0, mostAtPlace = 0, different = 0, setSize = 0, setRepeats = 1, atOrigin = 0;
			bool piecesMissTheShape = false;         // the pieces' box and the shape's do not overlap (the file puts them elsewhere)
			int lit = -1;                            // the piece the list lights (-1 none)
			bool spread = false;                     // pieces that share a place are drawn side by side
			std::string breaks;                      // whether the game would break the object, in words
			std::vector<LevelViewTriangle> shapeTriangles;
			std::vector<LevelViewTriangle> pieceTriangles;
			// the pictures (steps 1 and 2: the shape's own, as the level draws it; flat tints when Textures is off or a picture can't be read)
			std::vector<std::string> names;          // the shape's picture names by picture number (SHPTEXFN), which its pieces use too (the game gives them the parent's list)
			std::vector<ShownPicture> pictures;      // each slot as LevelView_SetPicture takes it
			std::map<std::string, int> slotOf;       // a picture's name, folded, to its slot (-1: it could not be read)
			uint64_t pictureBytes = 0;
			std::string pictureNote;                 // what could not be read, in words
			std::map<int32_t, std::string> lost;     // picture numbers a face asked for and no picture came of: why
			bool textures = true;
			bool outsideList = false;                // the names came from the outside file's own picture list
			bool outsideShape = false;               // the shape comes from an outside file (SHPEXTFL): its pictures are that file's list, not the level's
			size_t pieceFacesTextured = 0, pieceFacesOfTexturedKind = 0, pieceLists = 0;   // what the pieces' own faces came to (the state line)
			size_t flatFaces = 0;                    // faces of the shape that name a picture and are drawn flat because none came of it
			bool picturesGiven = false;              // the slots are with the renderer now
			bool editing = false;                    // Shape > Edit the pieces: the working pieces drawn in place and picked with a gizmo
			bool editedByHand = false;               // a piece was moved or turned by hand: a new slice would throw that away, and asks first
			bool fromOwnPieces = false;              // the working pieces were taken from the shape's own
			bool discardAsked = false;               // the question before a re-slice has been put, once
			int selectedPiece = -1;                  // the piece picked (-1: none)
			std::vector<int> newPieceOwner;          // for each triangle of newPieceTriangles, the piece it belongs to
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
		bool playing = false;         // Play the break is running: the game's own break in the level's room
		uint32_t playSeed = 1;        // the game's random numbers start from this, a new one each play
		int playFrames = 0;
		int playMostPieces = 0;
		bool trialHeld = false;       // the slicer's pieces are in the level for a look; they are taken out again before anything else happens (ShapePieces_PutBack)
		host::ShapePiecesWayBack trialBack;
		bool trialWasChanged = false;   // the level's "changed since save" mark at the Try, and the last save's count then: the trial must leave the mark as it was
		unsigned trialSavedAt = 0;
		bool appliedHeld = false;     // the last Apply can be put back (it is dropped when the screen is left)
		host::ShapePiecesWayBack appliedBack;
		int playWait = 0;             // frames to wait after the trial's reload before the break starts: the view shows each object only after its first drawing

		std::string EndTrial();       // below: the trial pieces out of the level and the view loaded as it was
		std::string EditWords();      // below: the status line while the pieces are edited

		// THE PIECE GIZMO's state (Shape > Edit the pieces)
		int gizmoViewX = 0, gizmoViewY = 0, gizmoViewW = 0, gizmoViewH = 0;
		PickCamera gizmoCamera;                 // the camera of the last frame drawn
		bool gizmoCameraKnown = false;
		GizmoFrame gizmoFrame;
		bool gizmoShown = false;                // a frame was made for the picked piece
		bool gizmoSent = false;                 // its lines are with the overlay now
		int pointerX = -1, pointerY = -1;       // the pointer in the view's pixels
		bool dragging = false;
		GizmoHandle dragHandle = GizmoHandle::None;
		GizmoHandle hotHandle = GizmoHandle::None;
		int32_t dragStartPlace[3] = { 0, 0, 0 };
		model::PieceMesh dragStartMesh;
		double dragStartAlong = 0.0;
		double dragStartOnRing[3] = { 0.0, 0.0, 0.0 };
		std::string ringPixels;                 // a point on each ring, as gizmoPixels
		std::string gizmoPixels;                // where the gizmo's centre and arrow tips are on the view, for the harness's state line

		std::string playEnd;          // how the last play ended, in words
		OrbitCameraState playOrbit;   // the camera round the object in the room (true size, the game's units)
		int pictureSlotsGiven = 0;    // the slots the renderer holds for the screen now (0 to this number)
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

		// THE MOST OF PICTURES: a slot each (LevelView_SetPicture takes 64), each side up to 2048, and all of them together this many bytes
		uint64_t const kMostPictureBytes = 96ull * 1024 * 1024;

		std::string Folded(std::string const &name)
		{
			std::string folded = name;

			for (char &letter : folded)
			{
				letter = letter >= 'A' && letter <= 'Z' ? (char)(letter - 'A' + 'a') : (letter == '\\' ? '/' : letter);
			}

			return folded;
		}

		// The slot of the picture a polygon's picture number names (read once, by the name its shape's list holds), or -1 when it has none or it could not be read (said in pictureNote). The name is the
		// level's, so hostile: it is held to the rule the game holds a level's picture name to before anything is opened, and the picture is read and checked by the game's own RIM reader
		int PictureSlot(Held *h, int32_t number)
		{
			if (number < 0 || (size_t)number >= h->names.size() || h->names[(size_t)number].empty())
			{
				h->lost[number] = "no picture is named by that number";
				return -1;
			}

			std::string const &name = h->names[(size_t)number];
			std::string const key = Folded(name);
			auto const known = h->slotOf.find(key);

			if (known != h->slotOf.end())
			{
				return known->second;
			}

			h->slotOf[key] = -1;

			auto const note = [h, number, &name](std::string const &why) { h->lost[number] = why + " (" + name + ")"; if (h->pictureNote.empty()) { h->pictureNote = why; } };

			if (h->pictures.size() >= (size_t)kLevelViewMostPictures)
			{
				note("more pictures than the " + std::to_string((long long)kLevelViewMostPictures) + " the screen holds");
				return -1;
			}

			char const *const refused = LevelFileName_WhyRefused(name.c_str());

			if (refused)
			{
				note(std::string("a picture's name is refused: ") + refused);
				return -1;
			}

			RimLoaderToolAllowance const allowance;
			RimLoader loader;

			if (!loader.Open("graphics/" + Folded(name)))
			{
				note(std::string("a picture could not be read: ") + RimLoader_ProblemWords(loader.Problem()));
				return -1;
			}

			uint32_t width = 0, height = 0;

			loader.GetDimensions(width, height);

			if (width == 0 || height == 0 || width > 2048 || height > 2048 || h->pictureBytes + (uint64_t)width * height * 4 > kMostPictureBytes)
			{
				note("a picture is too big for the screen");
				return -1;
			}

			std::vector<uint8_t> bgra((size_t)width * height * 4, 0);

			if (!loader.Decode(bgra.data(), width * 4))
			{
				note(std::string("a picture could not be decoded: ") + RimLoader_ProblemWords(loader.Problem()));
				return -1;
			}

			ShownPicture picture;

			picture.width = (int32_t)width;
			picture.height = (int32_t)height;
			picture.argb.resize((size_t)width * height);

			for (size_t p = 0; p < picture.argb.size(); p++)
			{
				// blue, green, red, alpha as the reader lays them down; opaque here (a see-through picture shows its colours, not holes)
				picture.argb[p] = 0xff000000u | ((uint32_t)bgra[p * 4 + 2] << 16) | ((uint32_t)bgra[p * 4 + 1] << 8) | (uint32_t)bgra[p * 4];
			}

			h->pictureBytes += (uint64_t)width * height * 4;
			h->pictures.push_back(std::move(picture));
			h->slotOf[key] = (int)h->pictures.size() - 1;
			return (int)h->pictures.size() - 1;
		}

		// A polygon's look from its colour word and its texture places in texels; false (untextured, drawn in its tint) when it has no picture or the places are not as many as its corners
		bool LookOf(Held *h, int32_t colourWord, model::UvList const &list, int polygonCorners, PolyLook *out)
		{
			if (!h->textures || polygonCorners < 3 || polygonCorners > 4 || list.cornerCount < polygonCorners)
			{
				return false;
			}

			int const slot = PictureSlot(h, model::PolygonPictureNumber(colourWord));

			if (slot < 0)
			{
				return false;
			}

			ShownPicture const &picture = h->pictures[(size_t)slot];

			out->slot = slot;
			out->cornerCount = polygonCorners;

			for (int k = 0; k < polygonCorners; k++)
			{
				out->u[k] = list.corners[k].u / (float)picture.width;
				out->v[k] = list.corners[k].v / (float)picture.height;
			}

			return true;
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
		void AddPolygon(std::vector<model::ShapePoint> const &points, model::ShapePolygon const &polygon, int32_t const place[3], Held const &about, uint8_t const tint[3], std::vector<LevelViewTriangle> *out,
			PolyLook const *look = nullptr, bool lit = false)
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
			bool const textured = look && look->slot >= 0 && polygon.cornerCount <= 4 && look->cornerCount >= polygon.cornerCount;
			// a textured face is lit by the shade alone (the picture's colours times it); a plain one is its tint times it
			uint8_t const white[3] = { 255, 255, 255 }, warm[3] = { 255, 232, 120 };
			uint8_t const *const base = textured ? (lit ? warm : white) : tint;
			uint32_t const colour = 0xff000000u | ((uint32_t)(base[0] * shade) << 16) | ((uint32_t)(base[1] * shade) << 8) | (uint32_t)(base[2] * shade);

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

				if (textured)
				{
					int const corners[3] = { 0, c, c + 1 };

					triangle.picture = look->slot;

					for (int k = 0; k < 3; k++)
					{
						triangle.u[k] = look->u[corners[k]];
						triangle.v[k] = look->v[corners[k]];
					}
				}

				out->push_back(triangle);
			}
		}

		// FNV-1a over the numbers
		void Mix(uint64_t *hash, int64_t value)
		{
			for (int b = 0; b < 8; b++)
			{
				*hash ^= (uint64_t)((value >> (b * 8)) & 0xff);
				*hash *= 1099511628211ull;
			}
		}

		// THE STACK VIEW's numbers (step A): how many pieces, at how many places, how many together at one place, how many different, whether the file holds one set of them over again in order
		// (one set of 19 five times over: Sulaco's missile3), which are the same as an earlier one (same points, faces and place), and where each goes when the pieces that share a place are
		// drawn side by side. A piece at place 0, 0, 0 is not "at the origin" in the game: it starts at a random spot in the shape's box (said in the words)
		void AnalysePieces(Held *what)
		{
			what->places = what->mostAtPlace = what->different = what->setSize = what->atOrigin = 0;
			what->setRepeats = 1;
			what->piecesMissTheShape = false;

			std::map<std::vector<int32_t>, std::vector<size_t> > byPlace;
			std::set<uint64_t> meshes;

			for (size_t k = 0; k < what->pieces.size(); k++)
			{
				HeldPiece &piece = what->pieces[k];
				uint64_t hash = 1469598103934665603ull;

				Mix(&hash, (int64_t)piece.shape.points.size());

				for (model::ShapePoint const &point : piece.shape.points)
				{
					Mix(&hash, point.x);
					Mix(&hash, point.y);
					Mix(&hash, point.z);
				}

				for (model::ShapePolygon const &polygon : piece.shape.polygons)
				{
					Mix(&hash, polygon.cornerCount);
					Mix(&hash, polygon.engineType);
					Mix(&hash, polygon.flags);
					Mix(&hash, polygon.colour);

					for (int c = 0; c < polygon.cornerCount && c < 5; c++)
					{
						Mix(&hash, polygon.corners[c]);
					}
				}

				piece.meshHash = hash;
				meshes.insert(hash);
				piece.sameAs = -1;

				for (size_t j = 0; j < k && piece.sameAs < 0; j++)
				{
					HeldPiece const &other = what->pieces[j];

					if (other.meshHash == hash && other.place[0] == piece.place[0] && other.place[1] == piece.place[1] && other.place[2] == piece.place[2])
					{
						piece.sameAs = (int)j;
					}
				}

				byPlace[std::vector<int32_t>(piece.place, piece.place + 3)].push_back(k);
				what->atOrigin += (piece.place[0] == 0 && piece.place[1] == 0 && piece.place[2] == 0) ? 1 : 0;
			}

			what->places = byPlace.size();
			what->different = meshes.size();

			for (auto &group : byPlace)
			{
				if (group.second.size() > what->mostAtPlace) { what->mostAtPlace = group.second.size(); }

				// side by side along x, centred on their place, a little more than the widest of them apart
				int32_t widest = 1;

				for (size_t index : group.second)
				{
					HeldPiece const &piece = what->pieces[index];
					int32_t low = INT32_MAX, high = INT32_MIN;

					for (model::ShapePoint const &point : piece.shape.points)
					{
						low = point.x < low ? point.x : low;
						high = point.x > high ? point.x : high;
					}

					widest = (high > low && high - low > widest) ? high - low : widest;
				}

				for (size_t i = 0; i < group.second.size(); i++)
				{
					HeldPiece &piece = what->pieces[group.second[i]];

					piece.atPlace = (int)group.second.size();
					piece.spread[0] = group.second.size() > 1 ? (int32_t)(((double)i - ((double)group.second.size() - 1.0) / 2.0) * (double)widest * 1.25) : 0;
					piece.spread[1] = piece.spread[2] = 0;
				}
			}

			// one set of k pieces over again in order: piece i is piece i mod k, with its place
			size_t const n = what->pieces.size();

			for (size_t k = 1; k < n; k++)
			{
				if (n % k != 0)
				{
					continue;
				}

				bool again = true;

				for (size_t i = k; again && i < n; i++)
				{
					HeldPiece const &a = what->pieces[i], &b = what->pieces[i % k];

					again = a.meshHash == b.meshHash && a.place[0] == b.place[0] && a.place[1] == b.place[1] && a.place[2] == b.place[2];
				}

				if (again)
				{
					what->setSize = k;
					what->setRepeats = n / k;
					break;
				}
			}

			// the pieces and the shape in the file: their boxes overlap, or the file puts the pieces somewhere else (said, so it is not taken for a bug)
			if (n > 0 && !what->shape.points.empty())
			{
				double pieceLow[3] = { 1e300, 1e300, 1e300 }, pieceHigh[3] = { -1e300, -1e300, -1e300 }, shapeLow[3] = { 1e300, 1e300, 1e300 }, shapeHigh[3] = { -1e300, -1e300, -1e300 };

				for (HeldPiece const &piece : what->pieces)
				{
					for (model::ShapePoint const &point : piece.shape.points)
					{
						double const at[3] = { (double)point.x + piece.place[0], (double)point.y + piece.place[1], (double)point.z + piece.place[2] };

						for (int axis = 0; axis < 3; axis++)
						{
							pieceLow[axis] = at[axis] < pieceLow[axis] ? at[axis] : pieceLow[axis];
							pieceHigh[axis] = at[axis] > pieceHigh[axis] ? at[axis] : pieceHigh[axis];
						}
					}
				}

				for (model::ShapePoint const &point : what->shape.points)
				{
					double const at[3] = { (double)point.x, (double)point.y, (double)point.z };

					for (int axis = 0; axis < 3; axis++)
					{
						shapeLow[axis] = at[axis] < shapeLow[axis] ? at[axis] : shapeLow[axis];
						shapeHigh[axis] = at[axis] > shapeHigh[axis] ? at[axis] : shapeHigh[axis];
					}
				}

				for (int axis = 0; axis < 3; axis++)
				{
					what->piecesMissTheShape = what->piecesMissTheShape || pieceHigh[axis] < shapeLow[axis] || pieceLow[axis] > shapeHigh[axis];
				}
			}
		}

		void MakeTriangles(Held *what)
		{
			static int32_t const none[3] = { 0, 0, 0 };

			what->shapeTriangles.clear();
			what->pieceTriangles.clear();
			what->flatFaces = 0;
			what->pieceFacesTextured = what->pieceFacesOfTexturedKind = what->pieceLists = 0;

			for (size_t p = 0; p < what->shape.polygons.size(); p++)
			{
				model::ShapePolygon const &polygon = what->shape.polygons[p];
				bool const textured = p < what->uvs.size() ? what->uvs[p].textured : model::EngineTypeIsTextured(polygon.engineType);
				uint8_t const *const tint = textured ? kPictureTints[(size_t)(model::PolygonPictureNumber(polygon.colour) & 0x7fff) % 6] : kPlain;

				PolyLook look;
				bool const looks = textured && p < what->uvs.size() && LookOf(what, polygon.colour, what->uvs[p].uv, polygon.cornerCount, &look);

				if (what->textures && textured && !looks)
				{
					what->flatFaces++;
				}

				AddPolygon(what->shape.points, polygon, none, *what, tint, &what->shapeTriangles, looks ? &look : nullptr);
			}

			for (size_t k = 0; k < what->pieces.size(); k++)
			{
				HeldPiece const &piece = what->pieces[k];

				what->pieceLists += piece.lists.size();

				for (model::ShapePolygon const &polygon : piece.shape.polygons)
				{
					PolyLook look;
					int32_t const list = model::PolygonUvListNumber(polygon.colour);
					bool const looks = model::EngineTypeIsTextured(polygon.engineType) && list >= 0 && (size_t)list < piece.lists.size() &&
						LookOf(what, polygon.colour, piece.lists[(size_t)list], polygon.cornerCount, &look);

					what->pieceFacesTextured += looks ? 1 : 0;
					what->pieceFacesOfTexturedKind += model::EngineTypeIsTextured(polygon.engineType) ? 1 : 0;

					static uint8_t const lit[3] = { 255, 238, 70 };
					int32_t const placed[3] = { piece.place[0] + (what->spread ? piece.spread[0] : 0), piece.place[1] + (what->spread ? piece.spread[1] : 0), piece.place[2] + (what->spread ? piece.spread[2] : 0) };

					AddPolygon(piece.shape.points, polygon, placed, *what, (int)k == what->lit ? lit : kPieceTints[k % 8], &what->pieceTriangles, (int)k == what->lit ? nullptr : (looks ? &look : nullptr));
				}
			}
		}

		// How far the new pieces are pulled apart to be seen, as a part of their distance from the shape's ORIGIN (the game throws a piece along its place counted from there, bh_debris.cpp)
		double const kPullApart = 0.35;

		// The slicer's pieces as triangles: each in its own colour, pulled apart a little from the shape's middle (their places, FRAGLOCN, stay as the slicer gave them), a cap (a face
		// the cut made) lighter, so a cut can be told from the shape's own faces
		void MakeNewPieceTriangles(Held *what)
		{
			what->newPieceTriangles.clear();
			what->newPieceOwner.clear();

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
					place[axis] = RoundedTo((double)here[axis] * (1.0 + (what->editing ? 0.0 : kPullApart)));   // along its place counted from the shape's ORIGIN, as the game throws a piece; in place when editing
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

					PolyLook look;
					model::UvList list = {};

					list.cornerCount = polygon.cornerCount;

					for (int u = 0; u < polygon.cornerCount && u < 4; u++)
					{
						list.corners[u].u = polygon.corners[u].u;
						list.corners[u].v = polygon.corners[u].v;
					}

					bool const looks = polygon.picture >= 0 && LookOf(what, polygon.picture, list, polygon.cornerCount, &look);
					bool const picked = what->editing && (int)k == what->selectedPiece;
					static uint8_t const pickedTint[3] = { 255, 238, 70 };
					size_t const before = what->newPieceTriangles.size();

					AddPolygon(points, shaped, place, *what, picked ? pickedTint : (polygon.fromCut ? light : tint), &what->newPieceTriangles, looks ? &look : nullptr, picked);

					for (size_t made = before; made < what->newPieceTriangles.size(); made++)
					{
						what->newPieceOwner.push_back((int)k);
					}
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

				// its texture places, if it has them: the game gives a sub-shape the parent's picture names, so only the places are its own
				{
					Chunk *const uvChunk = sub->lookup_single_child("SHPUVCRD");
					Bytes uvBytes;

					if (uvChunk && store->PayloadOf(uvChunk, &uvBytes) && !uvBytes.empty())
					{
						model::ReadUvLists(uvBytes.data(), uvBytes.size(), &piece.lists);
					}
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

			if (tooMany > 0)
			{
				into->pieceNote = "the screen reads the first 1000 of its pieces; " + std::to_string((unsigned long long)tooMany) + " more are left out";
			}
			else if (refused > 0)
			{
				into->pieceNote = std::to_string((unsigned long long)refused) + " of its pieces could not be read and are left out";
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
		next.radius = radius;
		memcpy(next.id, id, 8);

		std::string uvWhy;

		if (UvEdit_ReadAllPolygons(store, level, id, &next.uvs, &uvWhy) != UvEditResult::Done)
		{
			next.uvs.clear();   // drawn by the polygons' own kind alone
		}

		// the picture names by number: the shape's SHPTEXFN
		{
			Object_Chunk *const object = ObjectKey_FindOrFirst(level, id);
			Shape_Chunk *const owned = object ? object->get_assoc_shape() : nullptr;
			Chunk *const namesChunk = owned ? owned->lookup_single_child("SHPTEXFN") : nullptr;

			next.outsideShape = owned && owned->lookup_single_child("SHPEXTFL") != nullptr;

			// AN OUTSIDE SHAPE'S PICTURES (chunk_load.cpp setup_tex_conv_array): the shape that came from its own file holds that file's picture list (BMPLSTST) and its name (RIFFNAME) in its
			// SHPEXTFL; a polygon's picture number is an entry of THAT list, and the picture is "<file name>/<picture>" (or the picture alone when the entry is flagged IFF). The pieces take the
			// parent's numbers, so this list serves them too
			if (next.outsideShape)
			{
				Chunk_With_Children *const outside = dynamic_cast<Chunk_With_Children *>(owned->lookup_single_child("SHPEXTFL"));
				Chunk_With_BMPs *const list = outside ? dynamic_cast<Chunk_With_BMPs *>(outside->lookup_single_child("BMPLSTST")) : nullptr;
				RIF_Name_Chunk *const riffName = outside ? dynamic_cast<RIF_Name_Chunk *>(outside->lookup_single_child("RIFFNAME")) : nullptr;
				std::string const folder = riffName && riffName->rif_name ? riffName->rif_name : "";

				if (list)
				{
					for (LIF<BMP_Name> each(&list->bmps); !each.done(); each.next())
					{
						int const index = each().index;

						if (index < 0 || index >= 32768 || !each().filename || !*each().filename || (each().flags & ChunkBMPFlag_NotInPC))
						{
							continue;
						}

						if ((size_t)index >= next.names.size())
						{
							next.names.resize((size_t)index + 1);
						}

						next.names[(size_t)index] = ((each().flags & ChunkBMPFlag_IFF) || folder.empty()) ? std::string(each().filename) : folder + "/" + each().filename;
						next.outsideList = true;
					}
				}
			}
			Bytes namesBytes;

			// the shape's own list of picture names (SHPTEXFN) fills the numbers the outside list did not name
			std::vector<std::string> texfn;

			if (namesChunk && store->PayloadOf(namesChunk, &namesBytes) && !namesBytes.empty() && model::ReadTextureNames(namesBytes.data(), namesBytes.size(), &texfn) == model::UvModelResult::Ok)
			{
				if (texfn.size() > next.names.size())
				{
					next.names.resize(texfn.size());
				}

				for (size_t number = 0; number < texfn.size(); number++)
				{
					if (next.names[number].empty())
					{
						next.names[number] = texfn[number];
					}
				}
			}

			// a shape with no names of its own (or a number past them) is drawn by the level's list of pictures, BMPNAMES, by the number each picture was given there: the game takes a polygon's
			// picture number by that list too (chunk_load.cpp load_rif_bitmaps: tex_index_nos[bns().index])
			std::vector<Chunk *> lists;

			FindEnvironmentChildren(level, "BMPNAMES", &lists);

			for (Chunk *list : lists)
			{
				Chunk_With_BMPs *const bmps = dynamic_cast<Chunk_With_BMPs *>(list);

				if (!bmps)
				{
					continue;
				}

				for (LIF<BMP_Name> each(&bmps->bmps); !each.done(); each.next())
				{
					int const index = each().index;

					if (index >= 0 && index < 32768 && each().filename && *each().filename && !(each().flags & ChunkBMPFlag_NotInPC))
					{
						if ((size_t)index >= next.names.size())
						{
							next.names.resize((size_t)index + 1);
						}

						if (next.names[(size_t)index].empty() && !next.outsideList)
						{
							next.names[(size_t)index] = each().filename;
						}
					}
				}
			}
		}

		ReadPieces(level, store, id, &next);
		next.breaks = BreaksWords(level, id);
		AnalysePieces(&next);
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

		held = std::move(next);

		*words = ShapeMode_Words();
		return true;
	}

	bool ShapeMode_Has()
	{
		return held.has;
	}

	std::string ShapeMode_PiecesSummary()
	{
		if (!held.has || held.pieces.empty())
		{
			return std::string();
		}

		std::string words = std::to_string((unsigned long long)held.pieces.size()) + " pieces";

		if (held.setRepeats > 1)
		{
			words += ": one set of " + std::to_string((unsigned long long)held.setSize) + ", " + std::to_string((unsigned long long)held.setRepeats) + " times over";
		}

		words += "; " + std::to_string((unsigned long long)held.places) + " places, " + (held.mostAtPlace > 1 ? "up to " + std::to_string((unsigned long long)held.mostAtPlace) + " in one" : std::string("one at each")) + "; " +
			std::to_string((unsigned long long)held.different) + " different";

		if (held.atOrigin > 0)
		{
			words += "; " + std::to_string((unsigned long long)held.atOrigin) + " at place 0, 0, 0 (the game throws those from a random spot in the shape's box)";
		}

		if (held.piecesMissTheShape)
		{
			words += "; the pieces' box and the shape's do not overlap: the file puts the pieces elsewhere";
		}

		return words;
	}

	std::vector<std::string> ShapeMode_PieceRows()
	{
		std::vector<std::string> rows;

		if (!held.has)
		{
			return rows;
		}

		rows.push_back("(none lit)");

		for (size_t k = 0; k < held.pieces.size() && k < 1000; k++)
		{
			HeldPiece const &piece = held.pieces[k];
			std::string row = std::to_string((unsigned long long)(k + 1)) + ": " + std::to_string((unsigned long long)piece.shape.polygons.size()) + " faces, at " + std::to_string((long long)piece.place[0]) + " " +
				std::to_string((long long)piece.place[1]) + " " + std::to_string((long long)piece.place[2]);

			if (piece.atPlace > 1)
			{
				row += ", " + std::to_string((long long)piece.atPlace) + " here";
			}

			if (piece.sameAs >= 0)
			{
				row += ", same as " + std::to_string((long long)piece.sameAs + 1);
			}

			if (piece.count > 1)
			{
				row += ", " + std::to_string((long long)piece.count) + " thrown";
			}

			rows.push_back(row);
		}

		return rows;
	}

	void ShapeMode_LightPiece(int index)
	{
		int const now = (index >= 0 && (size_t)index < held.pieces.size()) ? index : -1;

		if (held.has && now != held.lit)
		{
			held.lit = now;
			MakeTriangles(&held);
			held.picturesGiven = false;
		}
	}

	bool ShapeMode_PullApartIsOn()
	{
		return held.has && held.spread;
	}

	std::string ShapeMode_TogglePullApart()
	{
		if (!held.has || held.pieces.empty())
		{
			return held.has ? std::string("Shape Mode: this shape has no pieces of its own to pull apart") : ShapeMode_Words();
		}

		held.spread = !held.spread;
		MakeTriangles(&held);
		held.picturesGiven = false;

		if (held.spread)
		{
			held.showing = Held::Showing::OwnPieces;
			return "Shape Mode: the pieces that share a place are drawn side by side (only drawn: nothing in the shape changes); " + ShapeMode_PiecesSummary();
		}

		return "Shape Mode: the pieces are back at their places";
	}

	std::string ShapeMode_Words()
	{
		if (held.has && held.editing)
		{
			return EditWords();
		}

		if (!held.has)
		{
			return "Shape Mode: no shape yet; in Object Placement, select a placed object and right-click, Shape Mode";
		}

		std::string words = "Shape Mode: " + std::to_string((unsigned long long)held.shape.polygons.size()) + " polygons";

		words += held.users > 1 ? ", " + std::to_string((unsigned long long)held.users) + " objects use it" : ", this object only";
		words += "; " + held.breaks;

		if (!held.pieces.empty())
		{
			words += "; " + ShapeMode_PiecesSummary();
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

		if (!held.pictureNote.empty())
		{
			words += "; " + held.pictureNote + " (flat tint)";
		}

		if (held.flatFaces > 0)
		{
			words += "; " + std::to_string((unsigned long long)held.flatFaces) + " faces drawn flat: " + (held.outsideShape ? "the shape's own file lists no picture for them" : "the level's list has no picture for them");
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
			" edit=" + (held.editing ? "1" : "0") + " sel=" + std::to_string((long long)held.selectedPiece) + " edited=" + (held.editedByHand ? "1" : "0") + " drag=" + (dragging ? "1" : "0") + " hot=" + Gizmo_HandleName(hotHandle) + " gizmo=" + (gizmoPixels.empty() ? std::string("-") : gizmoPixels) + " rings=" + (ringPixels.empty() ? std::string("-") : ringPixels) +
			" selplace=" + (held.selectedPiece >= 0 && (size_t)held.selectedPiece < held.result.pieces.size() ? std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].place.x) + "," + std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].place.y) + "," + std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].place.z) : std::string("-")) +
			" selpoint=" + (held.selectedPiece >= 0 && (size_t)held.selectedPiece < held.result.pieces.size() && !held.result.pieces[(size_t)held.selectedPiece].mesh.points.empty() ? std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].mesh.points[0].x) + "," + std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].mesh.points[0].y) + "," + std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].mesh.points[0].z) : std::string("-")) + " play=" + (playing ? "on" : "off") + " playframes=" + std::to_string((long long)playFrames) + " playend=" + (playEnd.empty() ? std::string("-") : playEnd) + " stack=" + std::to_string((unsigned long long)held.places) + "/" + std::to_string((unsigned long long)held.mostAtPlace) + "/" + std::to_string((unsigned long long)held.different) + "/" + std::to_string((unsigned long long)held.setSize) + "x" + std::to_string((unsigned long long)held.setRepeats) + " lit=" + std::to_string((long long)held.lit) + " spread=" + (held.spread ? "1" : "0") + " atorigin=" + std::to_string((unsigned long long)held.atOrigin) + " miss=" + (held.piecesMissTheShape ? "1" : "0") + " piecefaces=" + std::to_string((unsigned long long)held.pieceFacesTextured) + "/" + std::to_string((unsigned long long)held.pieceFacesOfTexturedKind) + "/" + std::to_string((unsigned long long)held.pieceLists) + " flat=" + std::to_string((unsigned long long)held.flatFaces) + " outside=" + (held.outsideShape ? "1" : "0") + " lost=" + std::to_string((unsigned long long)held.lost.size()) + (held.lost.empty() ? std::string() : "(" + std::to_string((long long)held.lost.begin()->first) + ":" + held.lost.begin()->second + ")") + " names=" + std::to_string((unsigned long long)held.names.size()) + " pictures=" + std::to_string((unsigned long long)held.pictures.size()) + " textures=" + (held.textures ? "1" : "0") +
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
			if (playing || trialHeld)
			{
				LevelView_BreakStop();   // the game's state a play changed is given back by the reload below
				playing = false;
				EndTrial();              // the trial pieces out of the level, then the view loaded as it was (an Exit's own reload leaves an unedited level alone)
			}

			if (camera && cameraKept)
			{
				*camera = cameraBefore;
			}

			cameraKept = false;
			held = Held();
			fromPlacement = false;
			appliedHeld = false;   // the way back is for this visit: after it, the level is the mapper's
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
			*why = "no shape is taken: in Object Placement, select a placed object and right-click, Shape Mode";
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

		// a new slice throws the pieces away, hand edits with them: it asks first (the same press again says yes)
		if (held.editedByHand && !held.discardAsked)
		{
			held.discardAsked = true;
			*words = "Shape Mode: nothing cut yet: a new slice throws away your hand edits of the pieces; press Slice again to throw them away";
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
		held.editedByHand = false;
		held.discardAsked = false;
		held.fromOwnPieces = false;
		held.selectedPiece = -1;
		dragging = false;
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

		if (settings.solidIsTheHull)
		{
			*words += "; the solid is the hull (the shape's convex hull is what is cut), standing out up to " + std::to_string((long long)(made.hullDip + 0.5)) + " mm past the shape where it dips in";
		}

		// the slicer's warning: pieces with more polygons than stock's, or a hull that dips under the shape. The pieces are good: a warning is shown, never a refusal
		if (!made.warning.empty())
		{
			*words += "; WARNING: " + made.warning;
		}

		held.sliceWords = *words;
		return true;
	}

	std::string ShapeMode_SliceWords()
	{
		return held.sliceWords;
	}

	std::string ShapeMode_ToggleTextures()
	{
		if (!held.has)
		{
			return ShapeMode_Words();
		}

		held.textures = !held.textures;
		MakeTriangles(&held);

		if (held.sliced)
		{
			MakeNewPieceTriangles(&held);
		}

		// a picture read now (Textures went on) is given at the next frame
		held.picturesGiven = false;

		return held.textures ? "Shape Mode: textures on" + (held.pictureNote.empty() ? std::string() : "; " + held.pictureNote + " (flat tint)") : std::string("Shape Mode: textures off, flat tints");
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

	bool ShapeMode_Playing()
	{
		return playing;
	}

	namespace
	{
		// The slicer's pieces taken out of the level again, and the view loaded as it was. Said in words: what could not be undone is never shown as undone
		std::string EndTrial()
		{
			std::string said;

			if (trialHeld)
			{
				OpenLevelFile *const open = LevelObjects_OpenForEdit();
				std::string why;

				if (open && ShapePieces_PutBack(open, trialBack, &why))
				{
					trialHeld = false;
					LevelMark_FollowAfterPutBack(trialWasChanged, trialSavedAt);   // a level that was not changed reads unchanged again
				}
				else
				{
					said = "; the trial pieces could NOT be taken out of the level: " + (open ? why : std::string("no level is open")) + " (the level shows them until they are)";
				}
			}

			ShowTheWorkingBytesAgain();
			return said;
		}

		// The break itself: the game's own, on the object the screen took, with the camera round it. False, with why
		bool BeginPlayNow(std::string *words)
		{
			std::string why;

			if (!LevelView_BreakStart(held.id, playSeed, &why))
			{
				*words = why;
				return false;
			}

			int32_t world[3];

			if (!LevelView_ObjectBlockAt(held.id, world))
			{
				LevelView_BreakStop();
				*words = "the view holds no block for the object";
				return false;
			}

		double const scale = local_scale > 0.0 ? local_scale : 1.0;
		double const reach = (held.radius * scale > 400.0 ? held.radius * scale : 400.0);   // in the game's units
		// the camera looks at the middle of the shape's box where the object stands (its origin is often its foot), not turned with the object: near enough to frame it
		double const centre[3] = { (double)world[0] + held.centre[0] * scale, (double)world[1] + held.centre[1] * scale, (double)world[2] + held.centre[2] * scale };

		playOrbit = OrbitCameraState();
		playOrbit.distance = 2.6 * reach;
		playOrbit.around = 0.7;
		playOrbit.up = 0.5;
		playOrbit.nearest = 0.6 * reach;
		playOrbit.farthest = 60.0 * reach;
		OrbitCamera_Aim(&playOrbit, centre, false);

			playing = true;
			playFrames = 0;
			playMostPieces = 0;
			playEnd.clear();
			*words = "playing the break as the game does it (seed " + std::to_string((unsigned long long)playSeed++) + "), in the object's room; the view is loaded again after, so nothing stays changed";
			return true;
		}
	}

	// ---- THE PIECE GIZMO (Shape > Edit the pieces) ----
	namespace
	{
		int32_t &Coordinate(model::PiecePoint &point, int axis)
		{
			return axis == 0 ? point.x : (axis == 1 ? point.y : point.z);
		}

		int32_t Held32(double value)
		{
			double const most = (double)model::kFarthestPiecePlace - 1.0;

			return (int32_t)(value > most ? most : (value < -most ? -most : floor(value + 0.5)));
		}

		// Möller-Trumbore, both sides of the face: how far along the line (1 long) the triangle is hit, false when it is not
		bool RayHitsTriangle(double const origin[3], double const direction[3], LevelViewTriangle const &t, double *distance)
		{
			double const a[3] = { (double)t.a[0], (double)t.a[1], (double)t.a[2] }, b[3] = { (double)t.b[0], (double)t.b[1], (double)t.b[2] }, c[3] = { (double)t.c[0], (double)t.c[1], (double)t.c[2] };
			double const e1[3] = { b[0] - a[0], b[1] - a[1], b[2] - a[2] }, e2[3] = { c[0] - a[0], c[1] - a[1], c[2] - a[2] };
			double const p[3] = { direction[1] * e2[2] - direction[2] * e2[1], direction[2] * e2[0] - direction[0] * e2[2], direction[0] * e2[1] - direction[1] * e2[0] };
			double const det = e1[0] * p[0] + e1[1] * p[1] + e1[2] * p[2];

			if (fabs(det) < 1e-9)
			{
				return false;
			}

			double const inv = 1.0 / det;
			double const tv[3] = { origin[0] - a[0], origin[1] - a[1], origin[2] - a[2] };
			double const u = (tv[0] * p[0] + tv[1] * p[1] + tv[2] * p[2]) * inv;

			if (u < 0.0 || u > 1.0)
			{
				return false;
			}

			double const q[3] = { tv[1] * e1[2] - tv[2] * e1[1], tv[2] * e1[0] - tv[0] * e1[2], tv[0] * e1[1] - tv[1] * e1[0] };
			double const v = (direction[0] * q[0] + direction[1] * q[1] + direction[2] * q[2]) * inv;

			if (v < 0.0 || u + v > 1.0)
			{
				return false;
			}

			double const along = (e2[0] * q[0] + e2[1] * q[1] + e2[2] * q[2]) * inv;

			if (along <= 0.0)
			{
				return false;
			}

			*distance = along;
			return true;
		}

		// The piece under the pointer (view pixels): the nearest of the drawn triangles the line through it meets, or -1
		int PiecePickedAt(double x, double y)
		{
			PickRay ray;

			if (!gizmoCameraKnown || PickRay_FromClick(gizmoCamera, (int32_t)x, (int32_t)y, &ray) != PickRayMade::Made)
			{
				return -1;
			}

			double const length = sqrt((double)ray.direction[0] * ray.direction[0] + (double)ray.direction[1] * ray.direction[1] + (double)ray.direction[2] * ray.direction[2]);

			if (!(length > 0.0))
			{
				return -1;
			}

			double const origin[3] = { (double)ray.from[0], (double)ray.from[1], (double)ray.from[2] };
			double const direction[3] = { ray.direction[0] / length, ray.direction[1] / length, ray.direction[2] / length };
			double best = 1e300;
			int found = -1;

			for (size_t t = 0; t < held.newPieceTriangles.size() && t < held.newPieceOwner.size(); t++)
			{
				double distance = 0.0;

				if (RayHitsTriangle(origin, direction, held.newPieceTriangles[t], &distance) && distance < best)
				{
					best = distance;
					found = held.newPieceOwner[t];
				}
			}

			return found;
		}

		std::string EditWords()
		{
			std::string words = "Shape Mode: editing the " + std::to_string((unsigned long long)held.result.pieces.size()) + (held.fromOwnPieces ? " pieces of its own (a copy)" : " new pieces") + ": click a piece to pick it, drag an arrow to move it (its place, FRAGLOCN), a ring to turn it (a turn is baked into the piece's own points when applied), Esc gives a drag up";

			if (held.selectedPiece >= 0 && (size_t)held.selectedPiece < held.result.pieces.size())
			{
				model::ShapePiece const &piece = held.result.pieces[(size_t)held.selectedPiece];

				words += "; piece " + std::to_string((long long)held.selectedPiece + 1) + " at " + std::to_string((long long)piece.place.x) + " " + std::to_string((long long)piece.place.y) + " " + std::to_string((long long)piece.place.z);

				if (piece.place.x == 0 && piece.place.y == 0 && piece.place.z == 0)
				{
					words += " (the game throws a piece at 0 0 0 from a random spot in the shape's box)";
				}
			}

			words += held.editedByHand ? "; edited by hand: Shape > Apply the new pieces... writes them, a new slice asks first" : std::string("; Shape > Apply the new pieces... writes them");
			return words;
		}

		// The shape's own pieces taken as a copy for editing, in the slicer's form (each mesh read through the slicer's own reader, so a face it cannot take refuses the edit, in words)
		bool TakeOwnPiecesForEditing(std::string *why)
		{
			model::SliceResult taken;

			for (HeldPiece const &own : held.pieces)
			{
				model::ShapePiece piece;
				std::string reason;

				if (!model::PieceMeshFromShape(own.shape, own.lists, &piece.mesh, &reason))
				{
					*why = "a piece of its own can't be edited: " + reason;
					return false;
				}

				piece.place.x = own.place[0];
				piece.place.y = own.place[1];
				piece.place.z = own.place[2];
				piece.count = own.count > 0 ? own.count : 1;
				taken.pieces.push_back(piece);
			}

			held.result = taken;
			held.sliced = true;
			held.fromOwnPieces = true;
			held.cutLines.clear();
			return true;
		}
	}

	std::string ShapeMode_ToggleEdit()
	{
		if (!held.has)
		{
			return ShapeMode_Words();
		}

		if (playing || trialHeld)
		{
			return "Shape Mode: a play is running: wait for it to end";
		}

		if (held.editing)
		{
			held.editing = false;
			held.selectedPiece = -1;
			dragging = false;
			held.showing = Held::Showing::Shape;
			MakeNewPieceTriangles(&held);
			return "Shape Mode: editing ended; the pieces keep their changes (Shape > Show the new pieces, P and Apply use them)";
		}

		if (!held.sliced && !held.pieces.empty())
		{
			std::string why;

			if (!TakeOwnPiecesForEditing(&why))
			{
				return "Shape Mode: " + why;
			}
		}

		if (!held.sliced || held.result.pieces.empty())
		{
			return "Shape Mode: no pieces to edit: Shape > Slice the shape... makes some, or the shape has pieces of its own";
		}

		held.editing = true;
		held.selectedPiece = -1;
		held.showing = Held::Showing::NewPieces;
		MakeNewPieceTriangles(&held);
		return EditWords();
	}

	void ShapeMode_EditFrame(int32_t viewX, int32_t viewY, int32_t viewWidth, int32_t viewHeight)
	{
		gizmoViewX = viewX;
		gizmoViewY = viewY;
		gizmoViewW = viewWidth;
		gizmoViewH = viewHeight;

		bool shown = false;

		if (held.has && held.editing && !playing && viewWidth > 0 && viewHeight > 0)
		{
			PickCamera camera;

			if (PickGame_Camera(viewWidth, viewHeight, &camera))
			{
				gizmoCamera = camera;   // the camera the frame is drawn from: a click picks a piece by it, with or without one picked
				gizmoCameraKnown = true;
			}
			else
			{
				gizmoCameraKnown = false;
			}
		}

		if (gizmoCameraKnown && held.has && held.editing && !playing && held.selectedPiece >= 0 && (size_t)held.selectedPiece < held.result.pieces.size())
		{
			PickCamera const &camera = gizmoCamera;

			if (true)
			{
				model::ShapePiece const &piece = held.result.pieces[(size_t)held.selectedPiece];
				int32_t const placeDraw[3] = { RoundedTo(((double)piece.place.x - held.centre[0]) * held.scale), RoundedTo(((double)piece.place.y - held.centre[1]) * held.scale), RoundedTo(((double)piece.place.z - held.centre[2]) * held.scale) };
				int32_t const identity[9] = { kPickOne, 0, 0, 0, kPickOne, 0, 0, 0, kPickOne };

				if (Gizmo_Frame(camera, placeDraw, identity, false, &gizmoFrame))
				{
					hotHandle = dragging ? dragHandle : (pointerX >= 0 ? Gizmo_Hit(camera, gizmoFrame, GizmoRings::All, pointerX - viewX, pointerY - viewY) : GizmoHandle::None);

					std::vector<TrackLine> lines;

					Gizmo_Lines(camera, gizmoFrame, GizmoRings::All, hotHandle, &lines);
					WorldOverlay_Extra(lines);
					gizmoSent = true;
					shown = true;

					// where the centre and the arrow tips are on the view, in its pixels (the state line: a scene presses there)
					gizmoPixels.clear();
					ringPixels.clear();

					// a point on each ring too (r x, r y, r z: where a press takes the ring, for the harness)
					for (int ring = 0; ring < 3; ring++)
					{
						int32_t at[3];
						double px = 0.0, py = 0.0, ahead = 0.0;

						for (int axis = 0; axis < 3; axis++)
						{
							at[axis] = placeDraw[axis] + RoundedTo(gizmoFrame.axis[(ring + 1) % 3][axis] * gizmoFrame.radius);
						}

						if (PickRay_Project(camera, at, &px, &py, &ahead))
						{
							ringPixels += (ring == 0 ? "rx" : (ring == 1 ? "ry" : "rz")) + std::to_string((long long)(px + 0.5)) + "," + std::to_string((long long)(py + 0.5)) + ";";
						}
					}

					for (int part = 0; part < 4; part++)
					{
						int32_t at[3];
						double px = 0.0, py = 0.0, ahead = 0.0;

						for (int axis = 0; axis < 3; axis++)
						{
							at[axis] = placeDraw[axis] + (part > 0 && axis == part - 1 ? RoundedTo(gizmoFrame.length) : 0);
						}

						if (PickRay_Project(camera, at, &px, &py, &ahead))
						{
							gizmoPixels += (part == 0 ? "c" : (part == 1 ? "x" : (part == 2 ? "y" : "z"))) + std::to_string((long long)(px + 0.5)) + "," + std::to_string((long long)(py + 0.5)) + (part < 3 ? ";" : "");
						}
					}
				}
			}
		}

		gizmoShown = shown;

		if (!shown)
		{
			hotHandle = GizmoHandle::None;
			gizmoPixels.clear();
			ringPixels.clear();

			if (gizmoSent)
			{
				WorldOverlay_Extra(std::vector<TrackLine>());
				gizmoSent = false;
			}
		}
	}

	void ShapeMode_EditAfterEyes()
	{
		ShapeMode_EditFrame(gizmoViewX, gizmoViewY, gizmoViewW, gizmoViewH);
	}

	bool ShapeMode_EditPress(int32_t x, int32_t y)
	{
		if (!held.has || !held.editing || playing || trialHeld || !gizmoCameraKnown)
		{
			return false;
		}

		if (dragging)
		{
			return true;
		}

		double const px = (double)(x - gizmoViewX), py = (double)(y - gizmoViewY);

		// a handle of the gizmo on the picked piece takes the press: an arrow starts a move, a ring a turn
		if (gizmoShown && held.selectedPiece >= 0 && (size_t)held.selectedPiece < held.result.pieces.size())
		{
			GizmoHandle const hit = Gizmo_Hit(gizmoCamera, gizmoFrame, GizmoRings::All, px, py);
			int const axis = Gizmo_AxisOf(hit);

			if (axis >= 0)
			{
				bool const started = Gizmo_IsTurn(hit) ? Gizmo_OnRingPlane(gizmoCamera, gizmoFrame, axis, (int32_t)px, (int32_t)py, dragStartOnRing) : Gizmo_AlongAxis(gizmoCamera, gizmoFrame, axis, (int32_t)px, (int32_t)py, &dragStartAlong);

				if (started)
				{
					model::ShapePiece const &piece = held.result.pieces[(size_t)held.selectedPiece];

					dragHandle = hit;
					dragging = true;
					dragStartPlace[0] = piece.place.x;
					dragStartPlace[1] = piece.place.y;
					dragStartPlace[2] = piece.place.z;
					dragStartMesh = piece.mesh;
					return true;
				}
			}
		}

		// else a click picks the piece under it (none: nothing is picked)
		int const picked = PiecePickedAt(px, py);

		if (picked != held.selectedPiece)
		{
			held.selectedPiece = picked;
			MakeNewPieceTriangles(&held);
		}

		return true;
	}

	bool ShapeMode_EditPointer(int32_t x, int32_t y, bool shift)
	{
		pointerX = x;
		pointerY = y;

		if (!dragging || !held.has || held.selectedPiece < 0 || (size_t)held.selectedPiece >= held.result.pieces.size())
		{
			return false;
		}

		model::ShapePiece &piece = held.result.pieces[(size_t)held.selectedPiece];
		int const axis = Gizmo_AxisOf(dragHandle);
		int32_t const px = x - gizmoViewX, py = y - gizmoViewY;

		if (!Gizmo_IsTurn(dragHandle))
		{
			double along = 0.0;

			if (Gizmo_AlongAxis(gizmoCamera, gizmoFrame, axis, px, py, &along) && held.scale > 0.0)
			{
				// along the shape's own axis: the drawing is the shape, scaled and moved, never turned
				piece.place.x = dragStartPlace[0];
				piece.place.y = dragStartPlace[1];
				piece.place.z = dragStartPlace[2];
				Coordinate(piece.place, axis) = Held32((double)dragStartPlace[axis] + (along - dragStartAlong) / held.scale);
			}
		}
		else
		{
			double now[3];

			if (Gizmo_OnRingPlane(gizmoCamera, gizmoFrame, axis, px, py, now))
			{
				double angle = Gizmo_AngleAbout(gizmoFrame.axis[axis], dragStartOnRing, now);

				if (shift)
				{
					angle = Gizmo_Snap(angle, kGizmoSnapRadians);
				}

				double const k[3] = { gizmoFrame.axis[axis][0], gizmoFrame.axis[axis][1], gizmoFrame.axis[axis][2] };
				double const cs = cos(angle), sn = sin(angle);

				// every point of the piece, as it was at the press, turned about its own middle (Rodrigues' sum): the turn lives in the points
				for (size_t p = 0; p < piece.mesh.points.size() && p < dragStartMesh.points.size(); p++)
				{
					double const v[3] = { (double)dragStartMesh.points[p].x, (double)dragStartMesh.points[p].y, (double)dragStartMesh.points[p].z };
					double const cross[3] = { k[1] * v[2] - k[2] * v[1], k[2] * v[0] - k[0] * v[2], k[0] * v[1] - k[1] * v[0] };
					double const dot = k[0] * v[0] + k[1] * v[1] + k[2] * v[2];

					piece.mesh.points[p].x = Held32(v[0] * cs + cross[0] * sn + k[0] * dot * (1.0 - cs));
					piece.mesh.points[p].y = Held32(v[1] * cs + cross[1] * sn + k[1] * dot * (1.0 - cs));
					piece.mesh.points[p].z = Held32(v[2] * cs + cross[2] * sn + k[2] * dot * (1.0 - cs));
				}
			}
		}

		MakeNewPieceTriangles(&held);
		return true;
	}

	bool ShapeMode_EditRelease()
	{
		if (!dragging)
		{
			return false;
		}

		dragging = false;
		held.editedByHand = true;
		held.discardAsked = false;
		return true;
	}

	bool ShapeMode_EditEscape()
	{
		if (!dragging || !held.has || held.selectedPiece < 0 || (size_t)held.selectedPiece >= held.result.pieces.size())
		{
			return false;
		}

		model::ShapePiece &piece = held.result.pieces[(size_t)held.selectedPiece];

		piece.place.x = dragStartPlace[0];
		piece.place.y = dragStartPlace[1];
		piece.place.z = dragStartPlace[2];
		piece.mesh = dragStartMesh;
		dragging = false;
		MakeNewPieceTriangles(&held);
		return true;
	}

	bool ShapeMode_ApplyAsk(std::string *question, bool *replaces, std::string *why)
	{
		std::string never;

		why = why ? why : &never;
		*replaces = false;

		if (!held.has || !held.sliced || held.result.pieces.empty())
		{
			*why = "nothing is cut yet: Shape > Slice the shape... first";
			return false;
		}

		if (playing || trialHeld)
		{
			*why = "a play is running: wait for it to end";
			return false;
		}

		if (PlacementGravityOn())
		{
			*why = "turn Gravity off first (Object Placement's Misc > Toggle Gravity): its reload writes the objects it moved, and the applied pieces could not be put back";
			return false;
		}

		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		host::ShapePiecesNow now;
		std::string nowWhy;

		if (!open || !ShapePieces_Now(open, held.shape.number, &now, &nowWhy))
		{
			*why = open ? "the level can't say what the shape holds: " + nowWhy : std::string("no level is open");
			return false;
		}

		*replaces = now.ownPieces > 0 || now.fragmentType;

		std::string words = "Put the " + std::to_string((unsigned long long)held.result.pieces.size()) + " new pieces into this shape? ";

		words += held.users > 1 ? "This changes every one of the " + std::to_string((unsigned long long)held.users) + " objects that use the shape. " : std::string("Only this object uses the shape. ");

		if (now.ownPieces > 0)
		{
			words += "It has " + std::to_string((long long)now.ownPieces) + " pieces of its own; they are REPLACED. ";
		}

		if (now.fragmentType)
		{
			words += "It breaks into a level-wide fragment type now; the new pieces take its place. ";
		}

		if (now.breakSound)
		{
			words += "Its break sound is kept. ";
		}

		if (now.outsideShape)
		{
			words += "It is an outside shape: the editor's next open copies the pieces from the shape's own file over these, when it finds that file in the shape folder. ";
		}

		words += "Shape > Put the applied pieces back undoes it until anything else is changed.";
		*question = words;
		return true;
	}

	bool ShapeMode_Apply(bool replaceExisting, std::string *words)
	{
		std::string never;

		words = words ? words : &never;

		std::string question, why;
		bool replaces = false;

		if (!ShapeMode_ApplyAsk(&question, &replaces, &why))
		{
			*words = "Shape Mode: nothing applied: " + why;
			return false;
		}

		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		host::ShapePiecesWayBack back;
		std::string applied;

		if (!open || !ShapePieces_Apply(open, held.shape.number, held.result, replaceExisting, &back, &applied))
		{
			*words = "Shape Mode: nothing applied: " + applied;
			return false;
		}

		appliedBack = back;
		appliedHeld = true;

		// every chunk held before is gone (the writer's rule): the shape is taken again from the level, so the screen shows what it holds now
		uint8_t id[8];
		std::string again;

		memcpy(id, held.id, 8);
		appliedHeld = true;

		ShowTheWorkingBytesAgain();   // the game holds the new pieces now

		if (open->Level() && ShapeMode_Take(open->Level(), open, id, &again))
		{
			appliedHeld = true;
		}

		*words = "Shape Mode: " + applied;
		return true;
	}

	std::string ShapeMode_PutBackApplied()
	{
		if (!appliedHeld)
		{
			return "Shape Mode: nothing applied to put back";
		}

		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		std::string why;

		if (!open || !ShapePieces_PutBack(open, appliedBack, &why))
		{
			return "Shape Mode: the applied pieces were NOT put back: " + (open ? why : std::string("no level is open"));
		}

		appliedHeld = false;

		uint8_t id[8];
		std::string again;

		memcpy(id, held.id, 8);
		ShowTheWorkingBytesAgain();

		if (open->Level())
		{
			ShapeMode_Take(open->Level(), open, id, &again);
		}

		return "Shape Mode: the applied pieces are put back: the level is as it was before them";
	}

	std::string ShapeMode_PlayStart()
	{
		if (!held.has)
		{
			return ShapeMode_Words();
		}

		if (playing)
		{
			return "Shape Mode: Play is running";
		}

		// THE SLICER'S PIECES (once cut) are what P plays: they are put into the level for a look, as a TRIAL (the writer's own: never the mapper's yes), the view loads them, the break is the game's,
		// and they are taken out again after; the level is never left with them
		if (held.sliced && !held.result.pieces.empty())
		{
			if (PlacementGravityOn())
			{
				return "Shape Mode: Play: turn Gravity off first (Object Placement's Misc > Toggle Gravity): its reload writes the objects it moved, and the trial pieces could not be taken out again";
			}

			OpenLevelFile *const open = LevelObjects_OpenForEdit();
			std::string tw;

			LevelMark_Keep(&trialWasChanged, &trialSavedAt);

			if (!open || !ShapePieces_Try(open, held.shape.number, held.result, &trialBack, &tw))
			{
				return "Shape Mode: Play: the new pieces could not be put in for a look: " + (open ? tw : std::string("no level is open"));
			}

			trialHeld = true;
			ShowTheWorkingBytesAgain();   // the game loads the level with the trial pieces
			playing = true;
			playWait = 4;
			playFrames = 0;
			playEnd.clear();
			return "Shape Mode: trial: the " + std::to_string((unsigned long long)held.result.pieces.size()) + " new pieces are in the level for a look, taken out again after; the game is loading them";
		}

		std::string said;

		if (!BeginPlayNow(&said))
		{
			playEnd = "not played: " + said;
			return "Shape Mode: Play: " + said;
		}

		return "Shape Mode: " + said;
	}

	std::string ShapeMode_PlayFrame(double seconds)
	{
		if (!playing)
		{
			return std::string();
		}

		// after a trial's reload: a few frames for the view to show the object, then the break
		if (playWait > 0)
		{
			playWait--;

			if (playWait > 0)
			{
				return "Shape Mode: trial: loading the new pieces into the game...";
			}

			std::string started;

			if (!BeginPlayNow(&started))
			{
				playing = false;
				playEnd = "not played: " + started;

				return "Shape Mode: Play: " + started + EndTrial() + "; the trial pieces are out again and the level is loaded as it was";
			}

			return "Shape Mode: trial: " + started;
		}

		std::string words;
		bool const going = LevelView_BreakStep((int)(seconds * 65536.0), &words);

		playFrames++;

		if (going)
		{
			return "Shape Mode: Play: " + words;
		}

		// it ended: the game's changes are let go and the level is loaded again from what the editor holds, so the object and what its explosion hurt are back
		playing = false;
		LevelView_BreakStop();
		std::string const trialSaid = EndTrial();   // the trial pieces out of the level (if any), and the view loaded again either way
		playEnd = words;

		int32_t where[3];

		if (!LevelView_ObjectBlockAt(held.id, where))
		{
			// the reload was refused (no game folder, the chooser up, ...): said, never shown as done
			return "Shape Mode: Play ended: " + words + trialSaid + "; the view could NOT be loaded again, so the object stays broken in it until the level is opened again";
		}

		return "Shape Mode: Play ended: " + words + trialSaid + "; the level is loaded again, everything as it was";
	}

	bool ShapeMode_CameraFrame(FlyCamera *camera, int zoom, double seconds, int turn4096, int look4096)
	{
		if (!camera || !held.has)
		{
			return false;
		}

		double centreNow[3], eye[3];
		int turn = 0, look = 0;

		if (playing)
		{
			// in the room, at true size, round where the object stands
			OrbitCamera_Step(&playOrbit, zoom, seconds, turn4096, look4096);
			OrbitCamera_Seen(playOrbit, centreNow, eye, &turn, &look);

			camera->x = RoundedTo(eye[0]);
			camera->y = RoundedTo(eye[1]);
			camera->z = RoundedTo(eye[2]);
			camera->turn = turn;
			camera->look = look;
			camera->roll = 0;
			FlyCamera_Hold(camera);
			return true;
		}

		static double const middle[3] = { 0.0, 0.0, 0.0 };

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

			for (int slot = 0; slot < pictureSlotsGiven; slot++)
			{
				LevelView_SetPicture(slot, nullptr, 0, 0);   // the renderer lets the screen's pictures go
			}

			pictureSlotsGiven = 0;
			return;
		}

		if (playing)
		{
			// Play shows the room and the real object: nothing hidden, nothing of ours drawn
			if (hidden)
			{
				LevelView_HideModules(nullptr, 0, false);
				LevelView_HideObjects(nullptr, 0, false);
				hidden = false;
			}

			LevelView_WorldTriangles(nullptr, 0);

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

		if (!held.picturesGiven)
		{
			for (size_t slot = 0; slot < held.pictures.size(); slot++)
			{
				ShownPicture const &picture = held.pictures[slot];

				LevelView_SetPicture((int32_t)slot, picture.argb.data(), picture.width, picture.height);
			}

			pictureSlotsGiven = (int)held.pictures.size();
			held.picturesGiven = true;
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
