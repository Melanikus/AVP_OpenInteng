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
#include "chunk.hpp"
#include "mishchnk.hpp"       // File_Chunk
#include "level_file.h"       // OpenLevelFile::PayloadOf
#include "level_view.h"       // FlyCamera, LevelViewTriangle, LevelView_WorldTriangles, the hiding calls
#include "orbit_camera.h"     // the camera round a point
#include "gizmo.h"            // the gizmo's maths
#include "pick_game.h"        // PickGame_Camera
#include "pick_ray.h"         // PickRay_FromClick
#include "shape_mode_read.h"  // what is read from the level for one object (the reading half of this screen)
#include "shape_model.h"      // model::ShapeModel, model::ReadShapeModel
#include "shape_pieces_write.h" // ShapePieces_Try / PutBack: the new pieces in the level for a look
#include "logstring.h"           // LogString: the editor's log (settings\avp_log.txt)
#include "shape_search.h"        // ShapeSearch_RefreshOrder / Find: where the editor looks for an outside shape's file
#include "shape_update.h"        // ShapeUpdate_FileName: the file an outside shape comes from
#include "level_objects.h"     // LevelObjects_OpenForEdit
#include "avpx_parents.h"      // Parents_ChildrenOf: the objects that follow a track object Play breaks
#include "shape_slicer.h"     // model::PieceMeshFromShape, model::SliceShape
#include "play_hold.h"        // the half second the object stands whole before Play breaks it
#include "world_overlay.h"     // the cut lines
#include "uv_model.h"         // model::PolygonUv
#include "textured_types.h"   // model::TexturedType: which polygons name a picture

extern std::string shapeFolderSetting;   // [Editor] ShapeFolder= as the ini writes it (editor_shared.h)
extern char theGameFolder[260];          // the game's folder (editor_shared.h)
void ShowTheWorkingBytesAgain();   // editor_screen_keys.cpp: the view loaded again from what the editor holds, edited or not (editor_shared.h)
extern double local_scale;     // the level's scale: the game's units are the file's times it
bool PlacementGravityOn();     // editor_main.cpp: Object Placement's Gravity (editor_shared.h)
void LevelMark_Keep(bool *wasChanged, unsigned *savedAt);
void LevelMark_FollowAfterPutBack(bool wasChanged, unsigned savedAt);
void HiddenModules_ShowAgain();   // strategy_data_screen.cpp (editor_shared.h): the modules Module Linking hid are handed to the view again

namespace host
{
	namespace
	{
		typedef std::vector<unsigned char> Bytes;

		// A piece the shape already has (shape_mode_read.h)
		typedef ShapeModePiece HeldPiece;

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

		struct Held : ShapeModeRead   // what was read from the level for the object (shape_mode_read.h), and what the screen holds besides
		{
			bool has = false;
			double scale = 1.0;                      // the drawing's units to the shape's: a point drawn at (point - centre) x scale
			uint8_t id[8] = { 0, 0, 0, 0, 0, 0, 0, 0 };   // the object it was taken from (Play finds the game's block by it)
			int lit = -1;                            // the piece the list lights (-1 none)
			bool spread = false;                     // pieces that share a place are drawn side by side
			std::vector<LevelViewTriangle> shapeTriangles;
			std::vector<LevelViewTriangle> pieceTriangles;
			// the pictures (steps 1 and 2: the shape's own, as the level draws it; flat tints when Textures is off or a picture can't be read)
			std::vector<ShownPicture> pictures;      // each slot as LevelView_SetPicture takes it
			std::map<std::string, int> slotOf;       // a picture's name, folded, to its slot (-1: it could not be read)
			uint64_t pictureBytes = 0;
			std::string pictureNote;                 // what could not be read, in words
			std::map<int32_t, std::string> lost;     // picture numbers a face asked for and no picture came of: why
			bool textures = true;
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
			model::SliceSettings settings;
			model::SliceResult result;
			bool sliced = false;                     // result holds pieces
			std::string sliceWords;
			std::vector<LevelViewTriangle> newPieceTriangles;
			std::vector<TrackLine> cutLines;         // result's cut lines in the drawing's units
		};

		Held held;
		LevelIdentity heldOn;   // the open of a level the held shape was taken on (shape_mode.h ShapeMode_LetGoOfAnotherOpens)
		bool letGoUntold = false;   // it was let go for another open, and the editor has not been told yet

		// THE LOG's WORDS for what Shape Mode did: which shape (its number) and which objects use it (the first few names)
		std::string WhoWords()
		{
			std::string words = "shape " + std::to_string((long long)held.shape.number) + ", object" + (held.users == 1 ? " " : "s ");

			for (size_t k = 0; k < held.userNames.size(); k++)
			{
				words += (k ? ", " : "") + held.userNames[k];
			}

			if (held.userNames.empty())
			{
				words += "(none named)";
			}
			else if (held.users > held.userNames.size())
			{
				words += " and " + std::to_string((unsigned long long)(held.users - held.userNames.size())) + " more";
			}

			return words;
		}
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
		bool appliedWasChanged = false;   // the level's "changed since save" mark before the last Apply or Remove, and the last save's count then: the way back must leave the mark as it was
		unsigned appliedSavedAt = 0;
		PlayHold playHold;            // Play shows the object whole for about half a second before the break (play_hold.h); it also waits for the view's first drawing of the object after a trial's reload
		bool playAimed = false;       // the camera round the object in its room is set (playOrbit): from the start of the hold, never the origin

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
		std::string playNotesForWindow; // the same, when it is too long for the status line: the window takes it once (ShapeMode_PlayNotesForWindow)
		std::string playNotes;        // what the game would also do with the object Play broke (a track object's: its destruct target, what follows it), said again when the play ends, where it stays on the status line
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

	}

	bool ShapeMode_Take(File_Chunk *level, OpenLevelFile const *store, uint8_t const *id, std::string *words)
	{
		std::string never;

		if (!words)
		{
			words = &never;
		}

		// everything read from the level is in shape_mode_read.cpp (so a unit test can run it under the address sanitizer); here it is only taken up for the screen
		ShapeModeRead read;

		if (!ShapeMode_ReadShape(level, store, id, &read, words))
		{
			return false;
		}

		Held next;

		static_cast<ShapeModeRead &>(next) = std::move(read);
		next.scale = kShapeModeDrawRadius / next.radius;
		memcpy(next.id, id, 8);
		MakeTriangles(&next);
		next.has = true;
		next.showing = Held::Showing::Shape;
		FreshOrbit(&next);

		held = std::move(next);
		heldOn = store ? store->Identity() : LevelIdentity();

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
			return held.has ? std::string("Shape Mode: this shape has no pieces of its own, so no shapes overlap to display") : ShapeMode_Words();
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

		// A PICTURE NUMBERED 0 (engine/files/picture_zero.h): this screen changes no picture number, and new pieces name what the shape names. The words say it of the
		// shape's OWN polygons (the open's words count its pieces and animations too): those that name picture 0, and those that name a number past 4095 whose low
		// twelve bits are 0, which the original editor reads as 0
		size_t namingZero = 0, pastTwelveBits = 0;

		for (model::ShapePolygon const &polygon : held.shape.polygons)
		{
			bool const names = model::TexturedType(polygon.engineType) && !(polygon.colour & 0x8000);

			namingZero += names && (polygon.colour & 0x7fff) == 0 ? 1 : 0;
			pastTwelveBits += names && (polygon.colour & 0x7fff) != 0 && (polygon.colour & 0xfff) == 0 ? 1 : 0;
		}

		if (namingZero > 0)
		{
			words += "; " + std::to_string((unsigned long long)namingZero) + (namingZero == 1 ? " polygon names" : " polygons name") +
				" a picture numbered 0, which is not changed here: -repair-picture-zero mends a copy of the file";
		}

		if (pastTwelveBits > 0)
		{
			words += "; " + std::to_string((unsigned long long)pastTwelveBits) + (pastTwelveBits == 1 ? " polygon names" : " polygons name") +
				" a picture numbered past 4095, which the original editor reads as picture 0: not changed";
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
			" selpoint=" + (held.selectedPiece >= 0 && (size_t)held.selectedPiece < held.result.pieces.size() && !held.result.pieces[(size_t)held.selectedPiece].mesh.points.empty() ? std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].mesh.points[0].x) + "," + std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].mesh.points[0].y) + "," + std::to_string((long long)held.result.pieces[(size_t)held.selectedPiece].mesh.points[0].z) : std::string("-")) + " play=" + (playing ? "on" : "off") + " playhold=" + std::to_string((long long)(playing && !playHold.begun && playHold.left > 0.0 ? playHold.left * 1000.0 : 0.0)) + " playframes=" + std::to_string((long long)playFrames) + " playend=" + (playEnd.empty() ? std::string("-") : playEnd) + " stack=" + std::to_string((unsigned long long)held.places) + "/" + std::to_string((unsigned long long)held.mostAtPlace) + "/" + std::to_string((unsigned long long)held.different) + "/" + std::to_string((unsigned long long)held.setSize) + "x" + std::to_string((unsigned long long)held.setRepeats) + " lit=" + std::to_string((long long)held.lit) + " spread=" + (held.spread ? "1" : "0") + " atorigin=" + std::to_string((unsigned long long)held.atOrigin) + " miss=" + (held.piecesMissTheShape ? "1" : "0") + " piecefaces=" + std::to_string((unsigned long long)held.pieceFacesTextured) + "/" + std::to_string((unsigned long long)held.pieceFacesOfTexturedKind) + "/" + std::to_string((unsigned long long)held.pieceLists) + " flat=" + std::to_string((unsigned long long)held.flatFaces) + " outside=" + (held.outsideShape ? "1" : "0") + " lost=" + std::to_string((unsigned long long)held.lost.size()) + (held.lost.empty() ? std::string() : "(" + std::to_string((long long)held.lost.begin()->first) + ":" + held.lost.begin()->second + ")") + " names=" + std::to_string((unsigned long long)held.names.size()) + " pictures=" + std::to_string((unsigned long long)held.pictures.size()) + " textures=" + (held.textures ? "1" : "0") +
			" meshok=" + (held.meshOk ? "1" : "0") + " sliced=" + std::to_string((unsigned long long)(held.sliced ? held.result.pieces.size() : 0)) + " cutlines=" + std::to_string((unsigned long long)held.cutLines.size()) +
			" newtriangles=" + std::to_string((unsigned long long)held.newPieceTriangles.size()) + " openshell=" + (held.sliced && held.result.openShell ? "1" : "0");
	}

	namespace
	{
		// (shape_mode.h ShapeMode_LetGoOfAnotherOpens) The level at hand is not the open the shape was taken on: all that is held is dropped. No put-back and no reload is run:
		// the trial's pieces and the applied pieces were in the other open's level, and the play ran in its view
		bool AnotherOpensShapeLetGo()
		{
			if (!held.has && !trialHeld && !appliedHeld && !playing)
			{
				return false;
			}

			OpenLevelFile const *const open = LevelObjects_OpenForEdit();

			if (open && SameOpen(heldOn, open->Identity()))
			{
				return false;
			}

			playing = false;
			trialHeld = false;
			trialBack = host::ShapePiecesWayBack();
			appliedHeld = false;
			appliedBack = host::ShapePiecesWayBack();
			dragging = false;
			held = Held();
			heldOn = LevelIdentity();
			letGoUntold = true;
			LogString("Shape Mode: the level was opened again under the screen: the shape held is let go, nothing of it is written");
			return true;
		}
	}

	bool ShapeMode_LetGoOfAnotherOpens(std::string *words)
	{
		AnotherOpensShapeLetGo();

		if (!letGoUntold)
		{
			return false;
		}

		letGoUntold = false;

		if (words)
		{
			*words = "Shape Mode: the level was opened again; the shape you were working on is let go, and nothing of it is written";
		}

		return true;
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
			AnotherOpensShapeLetGo();   // (the level opened again under the screen: nothing is held any more, and what follows says so)
			ShapeMode_EndPlay(nullptr);   // a play and its trial end first (an Exit's own reload leaves an unedited level alone)

			if (camera && cameraKept)
			{
				*camera = cameraBefore;
			}

			cameraKept = false;
			held = Held();
			dragging = false;   // and a piece's drag on the gizmo with it: a screen changed while the button was down takes the release elsewhere, and a drag left on would carry its old start place into the next shape's piece (SM-4)
			ShapeMode_SetFromPlacement(false);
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

		if (made.openShell && settings.closeCuts && settings.capOpenShapes && !settings.solidIsTheHull)
		{
			*words += "; the shape has an open edge: " + std::to_string((long long)(made.openShapeCuts - made.openShapeCutsLeftOpen)) + " of its " +
				std::to_string((long long)made.openShapeCuts) + " cuts closed where it has material (" + std::to_string((long long)made.capPolygons) + " cap polygons)";
		}
		else if (made.openShell)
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
		LogString("Shape Mode: slice: " + WhoWords() + ", " + std::to_string((unsigned long long)made.pieces.size()) + " pieces, seed " + std::to_string((unsigned long long)settings.seed) + ", " + (settings.solidIsTheHull ? "the solid is the hull" : "no hull") + ", " +
			std::to_string((unsigned long long)made.cutLines.size()) + " cut lines" + (made.openShell ? ", open shell" : ""));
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

	std::string ShapeMode_PlayNotesForWindow()
	{
		std::string const notes = playNotesForWindow;

		playNotesForWindow.clear();
		return notes;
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
	}

	bool ShapeMode_EndPlay(std::string *failed)
	{
		std::string said;

		if (playing || trialHeld)
		{
			LevelView_BreakStop();   // the game's state a play changed is given back by the reload EndTrial asks for
			playing = false;
			said = EndTrial();       // the trial pieces out of the level, then the view loaded as it was
		}

		if (failed)
		{
			*failed = said;
		}

		return !trialHeld;   // false: the trial pieces are in the level still, and said says why
	}

	namespace
	{
		// What the game would do with a TRACK OBJECT that Play cannot show alone, in words (LevelView_BreakNotes: its integrity, the destruct target it would tell, where its track puts it), and, from the level's
		// AvPx record, the objects that follow it: when it breaks the game lets go of each link (AvPxParent_Gone) and they stay where it last put them. Empty for an inanimate object
		std::string BreakNotesNow()
		{
			std::string words = LevelView_BreakNotes();

			if (words.empty())
			{
				return words;
			}

			OpenLevelFile *const open = LevelObjects_OpenForEdit();
			std::vector<std::string> const children = open ? Parents_ChildrenOf(open, held.id) : std::vector<std::string>();

			if (!children.empty())
			{
				words += "; in AvPx " + std::to_string((unsigned long long)children.size()) + (children.size() == 1 ? " object follows it: " : " objects follow it: ");

				for (size_t i = 0; i < children.size() && i < 6; i++)
				{
					std::string name;

					for (size_t k = 0; k < children[i].size() && k < 40; k++)
					{
						name += (children[i][k] >= ' ' && children[i][k] <= '~' && children[i][k] != '"') ? children[i][k] : '?';
					}

					words += (i ? ", '" : "'") + name + "'";
				}

				words += children.size() > 6 ? " and " + std::to_string((unsigned long long)(children.size() - 6)) + " more" : std::string();
				words += "; as it breaks the game lets go of each link and they stay where it last put them (Play does not show that, and stock AvP has no such links)";
			}

			return words;
		}

		char const kPlayAboutToBreak[] = "Shape Mode: Play: the object stands whole in its room, about to break";

		// The camera for Play: round the middle of the shape's box where the object stands in its room, at true size, the game's units. False when the view holds no block for the object yet
		// (the view shows an object only after its first drawing). Set as the hold begins, so the person sees the object whole, never the room from its origin
		bool AimPlayCamera()
		{
			int32_t world[3];

			if (!LevelView_ObjectBlockAt(held.id, world))
			{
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
			playAimed = true;
			return true;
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

			if (!playAimed && !AimPlayCamera())
			{
				LevelView_BreakStop();
				*words = "the view holds no block for the object";
				return false;
			}

			playing = true;
			playFrames = 0;
			playMostPieces = 0;
			playEnd.clear();
			std::string const notes = BreakNotesNow();

			playNotes = notes;

			*words = "playing the break as the game does it (seed " + std::to_string((unsigned long long)playSeed++) + "), in the object's room; " + (notes.empty() ? std::string() : notes + "; ") + "the view is loaded again after, so nothing stays changed";

			if (!notes.empty())
			{
				LogString("Shape Mode: play: " + WhoWords() + ": " + notes);
			}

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

		// Moller-Trumbore, both sides of the face: how far along the line (1 long) the triangle is hit, false when it is not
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
			std::string words = "Shape Mode: editing the " + std::to_string((unsigned long long)held.result.pieces.size()) + (held.fromOwnPieces ? " pieces of its own (a copy)" : " new pieces") + ": click a piece to pick it, drag an arrow to move it (its place, FRAGLOCN), a ring to turn it (a turn is baked into the piece's points, each rounded to a whole file unit, about a millimetre), Esc gives a drag up";

			if (held.selectedPiece >= 0 && (size_t)held.selectedPiece < held.result.pieces.size())
			{
				model::ShapePiece const &piece = held.result.pieces[(size_t)held.selectedPiece];

				words += "; Delete takes the picked piece out; piece " + std::to_string((long long)held.selectedPiece + 1) + " at " + std::to_string((long long)piece.place.x) + " " + std::to_string((long long)piece.place.y) + " " + std::to_string((long long)piece.place.z);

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

	// Whether the piece the drag is on stands anywhere but where the press found it (model::PieceMovedFrom): a drag that ends where it began, or a press with no move, has changed nothing (SM-2)
	static bool DragPieceMoved()
	{
		if (!held.has || held.selectedPiece < 0 || (size_t)held.selectedPiece >= held.result.pieces.size())
		{
			return false;
		}

		return model::PieceMovedFrom(held.result.pieces[(size_t)held.selectedPiece], dragStartPlace, dragStartMesh);
	}

	bool ShapeMode_EditRelease()
	{
		if (!dragging)
		{
			return false;
		}

		dragging = false;

		// only a drag that moved the piece is a hand edit: a press and release on a handle with no move leaves the pieces as they were, so the next Slice asks nothing (SM-2)
		if (DragPieceMoved())
		{
			held.editedByHand = true;
			held.discardAsked = false;
		}

		return true;
	}

	bool ShapeMode_HasUnapplied()
	{
		return held.has && held.sliced && !held.result.pieces.empty() && (!held.fromOwnPieces || held.editedByHand);
	}

	size_t ShapeMode_UnappliedCount()
	{
		return ShapeMode_HasUnapplied() ? held.result.pieces.size() : 0;
	}

	std::string ShapeMode_UnappliedNote()
	{
		if (!ShapeMode_HasUnapplied())
		{
			return std::string();
		}

		return std::to_string((unsigned long long)ShapeMode_UnappliedCount()) + " cut pieces on the Shape Mode screen are not in the level (not applied)";
	}

	void ShapeMode_LogAnswer(char const *when, char const *answer)
	{
		LogString("Shape Mode: " + std::to_string((unsigned long long)ShapeMode_UnappliedCount()) + " cut pieces not applied when " + when + ": " + WhoWords() + ": answer " + answer);
	}

	bool ShapeMode_HasApplied()
	{
		return appliedHeld;
	}

	std::string ShapeMode_ExitWords()
	{
		if (ShapeMode_HasUnapplied())
		{
			return "Shape Mode left: " + std::to_string((unsigned long long)ShapeMode_UnappliedCount()) + " cut pieces were left out (not applied, and gone); the level was not changed by them";
		}

		return appliedHeld ? "Shape Mode left: the applied pieces are in the level (saved with Mode > Save or Mode > Exit)" : "Shape Mode left, nothing was changed";
	}

	std::string ShapeMode_DeletePicked()
	{
		if (!held.has || !held.editing)
		{
			return "Shape Mode: nothing deleted: Shape > Edit the pieces (gizmo) first, and click the piece to delete";
		}

		if (playing || trialHeld)
		{
			return "Shape Mode: nothing deleted: a play is running: wait for it to end";
		}

		if (dragging)
		{
			return "Shape Mode: nothing deleted: a drag is going (Esc gives it up)";
		}

		if (held.selectedPiece < 0 || (size_t)held.selectedPiece >= held.result.pieces.size())
		{
			return "Shape Mode: nothing deleted: no piece is picked: click one first";
		}

		if (held.result.pieces.size() <= 1)
		{
			return "Shape Mode: nothing deleted: it is the last piece, and Apply needs one: Shape > Remove the pieces... takes all of them out of the shape";
		}

		size_t const at = (size_t)held.selectedPiece;
		model::ShapePiece const gone = held.result.pieces[at];

		held.result.pieces.erase(held.result.pieces.begin() + (std::ptrdiff_t)at);
		held.selectedPiece = -1;
		held.editedByHand = true;
		held.discardAsked = false;
		MakeNewPieceTriangles(&held);
		LogString("Shape Mode: delete a piece: " + WhoWords() + ": piece " + std::to_string((unsigned long long)at + 1) + " (at " + std::to_string((long long)gone.place.x) + " " + std::to_string((long long)gone.place.y) + " " + std::to_string((long long)gone.place.z) + ") deleted, " +
			std::to_string((unsigned long long)held.result.pieces.size()) + " left, not applied");

		return "Shape Mode: piece " + std::to_string((unsigned long long)at + 1) + " (at " + std::to_string((long long)gone.place.x) + " " + std::to_string((long long)gone.place.y) + " " + std::to_string((long long)gone.place.z) +
			") deleted: " + std::to_string((unsigned long long)held.result.pieces.size()) + " pieces left; nothing is written before Apply, and leaving Shape Mode without applying brings it back";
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

	bool ShapeMode_GizmoShown(GizmoShown *shown)
	{
		// the same tests ShapeMode_EditPress makes before a handle can take a press
		if (!shown || !gizmoShown || dragging || !held.has || !held.editing || playing || trialHeld || !gizmoCameraKnown || held.selectedPiece < 0 ||
			(size_t)held.selectedPiece >= held.result.pieces.size())
		{
			return false;
		}

		shown->camera = gizmoCamera;
		shown->frame = gizmoFrame;
		shown->rings = GizmoRings::All;
		shown->viewX = gizmoViewX;
		shown->viewY = gizmoViewY;
		return true;
	}

	std::string ShapeMode_PickedPieceWords()
	{
		if (!held.has || held.selectedPiece < 0 || (size_t)held.selectedPiece >= held.result.pieces.size())
		{
			return std::string();
		}

		model::ShapePiece const &piece = held.result.pieces[(size_t)held.selectedPiece];
		std::string words = "piece " + std::to_string((long long)held.selectedPiece + 1) + " at " + std::to_string((long long)piece.place.x) + " " + std::to_string((long long)piece.place.y) + " " +
			std::to_string((long long)piece.place.z);

		if (!piece.mesh.points.empty())
		{
			words += ", first point " + std::to_string((long long)piece.mesh.points[0].x) + " " + std::to_string((long long)piece.mesh.points[0].y) + " " + std::to_string((long long)piece.mesh.points[0].z);
		}

		return words;
	}

	namespace
	{
		// WHAT THE EDITOR DOES TO AN OUTSIDE SHAPE'S PIECES AT EVERY OPEN (shape_update.h, inteng's own rule, FUN_00512fc0): it looks for the shape's file in the shape folder (ShapeFolder=, then the game's
		// Tools\shape_rifs, never the game's own shape_rifs: editor_prompts.cpp OutsideShapesUpdate) and, when it finds it, drops the level shape's pieces and copies the file shape's in (none, if the file's
		// shape has none). So for THIS shape the words say whether its file is in the shape folder right now: if it is not, what is written here stays; if it is, it is undone at the next open.
		// applying: true for Apply (the new pieces are replaced), false for Remove (the removal is undone)
		std::string OutsideFileWords(OpenLevelFile *open, int32_t shapeNumber, host::ShapePiecesNow const &now, bool applying)
		{
			if (!now.outsideShape)
			{
				return std::string();
			}

			std::vector<char> chunk;
			std::string name, why;

			if (!ShapePieces_ShapeChunk(open, shapeNumber, &chunk, &why) || !ShapeUpdate_FileName(chunk, &name))
			{
				return "It is an outside shape, but the editor can't tell which file it comes from, so no open brings pieces from a file into it. ";
			}

			std::vector<host::ShapeSearchFolder> const order = host::ShapeSearch_RefreshOrder(shapeFolderSetting, theGameFolder);
			host::ShapeSearchFolder found;
			std::string searchWhy;
			host::ShapeSearchResult const searched = host::ShapeSearch_Find(order, name, &found, &searchWhy);

			std::string const mine = applying ? "these pieces" : "the removal";
			std::string const kept = "the level remembers " + mine + " (in its AvPx block, which the stock game ignores), so at every open they stay and the rest of the shape is brought up to date from the file (if the file's scale ever differs from the shape's, the shape is left as it is and the log says so). No shape file is written. ";

			if (searched == host::ShapeSearchResult::Found)
			{
				return "It is an outside shape and its file " + name + ".rif IS in the shape folder (" + found.label + "): " + kept;
			}

			if (searched == host::ShapeSearchResult::NotFound || searched == host::ShapeSearchResult::NothingToLook)
			{
				return "It is an outside shape; its file " + name + ".rif is not in the shape folder now (ShapeFolder= or the game's Tools\\shape_rifs). If it turns up there, " + kept;
			}

			return "It is an outside shape; its file " + name + ".rif can't be looked for (" + searchWhy + "). Whenever it is found, " + kept;
		}
	}

	bool ShapeMode_ApplyAsk(std::string *question, bool *replaces, std::string *why)
	{
		AnotherOpensShapeLetGo();   // (the level opened again under the screen: nothing is held any more, and what follows says so)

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

		words += OutsideFileWords(open, held.shape.number, now, true);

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
		std::string const who = WhoWords();

		LevelMark_Keep(&appliedWasChanged, &appliedSavedAt);

		if (!open || !ShapePieces_Apply(open, held.shape.number, held.result, replaceExisting, &back, &applied, true))
		{
			*words = "Shape Mode: nothing applied: " + applied;
			LogString("Shape Mode: apply refused: " + who + ": " + applied);
			return false;
		}

		LogString("Shape Mode: apply: " + who + ": " + applied);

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

	bool ShapeMode_RemoveAsk(std::string *question, std::string *why)
	{
		AnotherOpensShapeLetGo();   // (the level opened again under the screen: nothing is held any more, and what follows says so)

		std::string never;

		why = why ? why : &never;

		if (!held.has)
		{
			*why = "no shape is taken";
			return false;
		}

		// the screen's own cut pieces (or hand edits of them) are not in the level: taking the shape up again afterwards would lose them unsaid, so it asks to apply them first. The shape's own
		// pieces shown for editing, with no hand edit, are only a copy of what the level holds
		if (held.sliced && (!held.fromOwnPieces || held.editedByHand))
		{
			*why = "pieces are cut here and not applied: Shape > Apply the new pieces... first (it replaces the shape's own pieces), or leave Shape Mode (they are thrown away)";
			return false;
		}

		if (playing || trialHeld)
		{
			*why = "a play is running: wait for it to end";
			return false;
		}

		if (PlacementGravityOn())
		{
			*why = "turn Gravity off first (Object Placement's Misc > Toggle Gravity): its reload writes the objects it moved, and the removal could not be put back";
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

		if (now.ownPieces == 0 && !now.fragmentType)
		{
			*why = "the shape has no pieces of its own and no fragment type";
			return false;
		}

		std::string words = "Take the pieces out of this shape? ";

		if (now.fragmentType)
		{
			words += "It breaks into the pieces of a level-wide fragment type now; this cuts the shape's link to it (the type stays in the level, for the other shapes that use it). ";
		}
		else
		{
			words += "It has " + std::to_string((long long)now.ownPieces) + " pieces of its own";

			if (now.setRepeats > 1)
			{
				words += " (one set of " + std::to_string((long long)(now.ownPieces / now.setRepeats)) + ", " + std::to_string((long long)now.setRepeats) + " times over)";
			}

			words += "; one break throws " + std::to_string(now.thrownPerBreak) + ". They are taken out. ";
		}

		if (held.users > 1)
		{
			words += "This changes every one of the " + std::to_string((unsigned long long)held.users) + " objects that use the shape: ";

			for (size_t k = 0; k < held.userNames.size(); k++)
			{
				words += (k ? ", " : "") + held.userNames[k];
			}

			words += held.users > held.userNames.size() ? ", and others. " : ". ";
		}
		else
		{
			words += "Only this object uses the shape" + (held.userNames.empty() ? std::string() : " (" + held.userNames[0] + ")") + ". ";
		}

		words += "In the game the object then breaks with no pieces: its explosion and its sound happen and nothing flies. ";

		if (now.breakSound)
		{
			words += "Its break sound is kept. ";
		}

		words += OutsideFileWords(open, held.shape.number, now, false);

		words += "Shape > Put the applied pieces back undoes it until anything else is changed.";
		*question = words;
		return true;
	}

	bool ShapeMode_Remove(std::string *words)
	{
		std::string never;

		words = words ? words : &never;

		std::string question, why;

		if (!ShapeMode_RemoveAsk(&question, &why))
		{
			*words = "Shape Mode: nothing to remove: " + why;
			return false;
		}

		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		host::ShapePiecesWayBack back;
		std::string removed;
		std::string const who = WhoWords();

		LevelMark_Keep(&appliedWasChanged, &appliedSavedAt);

		if (!open || !ShapePieces_Remove(open, held.shape.number, &back, &removed, true))
		{
			*words = "Shape Mode: nothing removed: " + removed;
			LogString("Shape Mode: remove refused: " + who + ": " + removed);
			return false;
		}

		LogString("Shape Mode: remove: " + who + ": " + removed);

		appliedBack = back;
		appliedHeld = true;

		// every chunk held before is gone (the writer's rule): the shape is taken again from the level, so the screen shows what it holds now
		uint8_t id[8];
		std::string again;

		memcpy(id, held.id, 8);
		ShowTheWorkingBytesAgain();

		if (open->Level())
		{
			ShapeMode_Take(open->Level(), open, id, &again);
		}

		appliedHeld = true;
		*words = "Shape Mode: " + removed + ". Shape > Put the applied pieces back undoes it until anything else is changed";
		return true;
	}

	std::string ShapeMode_PutBackApplied()
	{
		AnotherOpensShapeLetGo();   // (the level opened again under the screen: nothing is held any more, and what follows says so)

		if (!appliedHeld)
		{
			return "Shape Mode: nothing applied to put back";
		}

		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		std::string why;

		if (!open || !ShapePieces_PutBack(open, appliedBack, &why))
		{
			LogString("Shape Mode: put back refused: " + WhoWords() + ": " + (open ? why : std::string("no level is open")));
			return "Shape Mode: the applied pieces were NOT put back: " + (open ? why : std::string("no level is open"));
		}

		LogString("Shape Mode: put back: " + WhoWords() + ": the level is as it was before the last Apply or Remove");
		appliedHeld = false;
		LevelMark_FollowAfterPutBack(appliedWasChanged, appliedSavedAt);   // the level as it was is not a change when it was none before (the same rule as the trial's)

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
		AnotherOpensShapeLetGo();   // (the level opened again under the screen: nothing is held any more, and what follows says so)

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
			playAimed = false;
			AimPlayCamera();   // before the reload: the object's place is known now, and the camera is round it from the first frame

			if (!open || !ShapePieces_Try(open, held.shape.number, held.result, &trialBack, &tw))
			{
				return "Shape Mode: Play: the new pieces could not be put in for a look: " + (open ? tw : std::string("no level is open"));
			}

			trialHeld = true;
			LogString("Shape Mode: play: " + WhoWords() + ", a trial of the " + std::to_string((unsigned long long)held.result.pieces.size()) + " cut pieces (in the level for a look, taken out again after)");
			ShowTheWorkingBytesAgain();   // the game loads the level with the trial pieces
			playing = true;
			PlayHold_Start(&playHold);
			playFrames = 0;
			playEnd.clear();
			return "Shape Mode: trial: the " + std::to_string((unsigned long long)held.result.pieces.size()) + " new pieces are in the level for a look, taken out again after; the game is loading them";
		}

		playAimed = false;

		if (!AimPlayCamera())
		{
			playEnd = "not played: the view holds no block for the object";
			return "Shape Mode: Play: the view holds no block for the object";
		}

		// the object stands whole for about half a second (play_hold.h), then the break begins in ShapeMode_PlayFrame
		LogString("Shape Mode: play: " + WhoWords() + ", the " + std::to_string((unsigned long long)held.pieces.size()) + " pieces the level holds");
		playing = true;
		PlayHold_Start(&playHold);
		playFrames = 0;
		playEnd.clear();
		return kPlayAboutToBreak;
	}

	std::string ShapeMode_PlayFrame(double seconds)
	{
		AnotherOpensShapeLetGo();   // (the level opened again under the screen: nothing is held any more, and what follows says so)

		if (!playing)
		{
			return std::string();
		}

		// the object stands whole in its room for about half a second (play_hold.h), the camera round it from the first frame; after a trial's reload the hold also waits for the view's first drawing of the object
		if (!playHold.begun)
		{
			int32_t where[3];

			if (!playAimed)
			{
				AimPlayCamera();
			}

			if (PlayHold_Step(&playHold, seconds, LevelView_ObjectBlockAt(held.id, where)) == PlayHoldStep::Hold)
			{
				return kPlayAboutToBreak;
			}

			std::string started;

			if (!BeginPlayNow(&started))
			{
				playing = false;
				playEnd = "not played: " + started;

				if (!trialHeld)
				{
					return "Shape Mode: Play: " + started;
				}

				return "Shape Mode: Play: " + started + EndTrial() + "; the trial pieces are out again and the level is loaded as it was";
			}

			return "Shape Mode: " + (trialHeld ? "trial: " : std::string()) + started;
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

		// what the game would also do: on the status line when it fits (the status cuts what is wider than its room, about 380 letters of it, with the words before), else in a window
		size_t const kNotesInTheStatus = 230;
		std::string tail;

		if (!playNotes.empty() && playNotes.size() <= kNotesInTheStatus)
		{
			tail = ". What the game would also do: " + playNotes;
		}
		else if (!playNotes.empty())
		{
			tail = ". What the game would also do is in the window";
			playNotesForWindow = playNotes;
		}

		return "Shape Mode: Play ended: " + words + trialSaid + "; the level is loaded again, everything as it was" + tail;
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
				HiddenModules_ShowAgain();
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
				HiddenModules_ShowAgain();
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
