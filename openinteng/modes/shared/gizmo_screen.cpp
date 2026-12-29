// gizmo_screen.cpp: see gizmo_screen.h. Written 2026-11-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include <windows.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <string>
#include <vector>

#include "click_mode.h"
#include "editor_shared.h"
#include "gizmo.h"
#include "gizmo_screen.h"
#include "level_file.h"
#include "level_objects.h"
#include "level_view.h"
#include "menu_bar.h"
#include "movable.h"
#include "movable_live.h"   // The P2 kinds drawn where the drag has them (agreed with Drake 11-19)
#include "movable_matrix.h"   // Movable_MatrixOfTurn, Movable_HeadingOfMatrix: the heading a turn writes (issue #171)
#include "pick_game.h"
#include "selection.h"
#include "special_objects_edit.h"
#include "state_line.h"
#include "strategy_lookup.h"   // host::ListGenerators: a bad guy's ID, the game's own (issue #171)
#include "text_scale.h"
#include "world_overlay.h"
#include "editor_keys.h"   // the editor's own key and message names

namespace
{
	bool onGizmoScreen = false;   // the last frame was a screen the gizmo shows on (Object Placement, or one with a source)
	bool local = false;           // G: the object's own axes, else the world's

	// the screens' own sources (GizmoScreen_UseRefSource), by the screen's name: a function's own static, so a registration made while the program starts finds it made
	struct SourceRow
	{
		std::string screen;
		GizmoRefSource source;
		bool first;   // the source before the selection
		bool only;    // the source ALONE: the selection is never read on this screen (GizmoScreen_UseOnlyRefSource)
	};

	std::vector<SourceRow> &Sources()
	{
		static std::vector<SourceRow> rows;

		return rows;
	}

	GizmoRefSource SourceOf(char const *screen)
	{
		if (!screen)
		{
			return nullptr;
		}

		for (SourceRow const &row : Sources())
		{
			if (row.screen == screen)
			{
				return row.source;
			}
		}

		return nullptr;
	}

	bool SourceFirst(char const *screen)
	{
		for (SourceRow const &row : Sources())
		{
			if (screen && row.screen == screen)
			{
				return row.first;
			}
		}

		return false;
	}

	// whether the screen's own thing is the gizmo's ALONE there: then nothing selected (on this screen or carried in from another) is the gizmo's on it
	bool SourceOnly(char const *screen)
	{
		for (SourceRow const &row : Sources())
		{
			if (screen && row.screen == screen)
			{
				return row.only;
			}
		}

		return false;
	}

	bool GizmoScreen(char const *screen)
	{
		return screen != nullptr && (strcmp(screen, "Object Placement") == 0 || SourceOf(screen) != nullptr);
	}

	// The rings the gizmo shows for the thing: none where its turn isn't shown (Movable_TurnShown: a kind with no turn, and an AVP generator or a bad guy whose heading the
	// game doesn't read, issue #171), the y ring alone for a heading (Movable_HeadingOnly: the turn about the vertical axis, y down in the game's world), else all three
	host::GizmoRings RingsOf(OpenLevelFile *open, host::MovableRef const &thing)
	{
		if (!host::Movable_TurnShown(open, thing))
		{
			return host::GizmoRings::None;
		}

		return host::Movable_HeadingOnly(thing.kind) ? host::GizmoRings::YOnly : host::GizmoRings::All;
	}

	// what the last frame drew: the drags and the hits use exactly that
	bool shown = false;
	host::PickCamera camera = {};
	host::GizmoFrame frame;
	host::MovableRef ref;
	host::MovablePose pose;
	int32_t matrix[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
	host::GizmoRings rings = host::GizmoRings::None;   // the rings shown for the thing (Movable_TurnShown, Movable_HeadingOnly)
	host::GizmoHandle hover = host::GizmoHandle::None;
	int32_t pointerX = -1, pointerY = -1;
	bool pointerMoved = false;           // the pointer moved since the last frame (GizmoScreen_Pointer)
	host::PickCamera hoverCamera = {};   // the camera the lit handle was found with

	// the pose read last, kept while the level and the selection are the same (the read walks the level's objects)
	LevelIdentity readOn;   // which open, and which swap of it (level_file.h), the pose was read from; none: read again
	host::MovableRef readRef;         // the selection's ref the read was made for
	host::MovableRef readScreenRef;   // and the screen's
	host::MovableRef readUsed;        // the one that read
	bool readDone = false;
	host::MovablePose readPose;
	host::GizmoRings readRings = host::GizmoRings::None;   // the rings for the one that read (RingsOf), found with the read: a bad guy's need the level read again

	// Frame's last arguments, for AfterEyes (the same frame made again with its own camera), and the arrow's worst measured error in the last 2 seconds (gizmolag)
	int32_t frameWidth = 0, frameHeight = 0;
	char const *frameScreen = nullptr;
	bool frameCalled = false;
	double lagMost = 0.0;
	DWORD lagMostAt = 0;                    // when lagMost was measured (GetTickCount)
	DWORD const kLagWindowMs = 2000;        // a worst older than this is forgotten

	// the drag
	bool dragging = false;
	bool flying = false;          // the live copy shows the object as it is dragged (LevelView_FlyBegin)
	bool badGuyLive = false;      // a bad guy's game model follows the drag (LevelView_BadGuyLiveBegin; issue #171)
	int32_t viewX = 0, viewY = 0;   // the 3D view's top left in the editor's own pixels: 0 0, or the split screen's bottom right quarter (GizmoScreen_ViewAt)
	host::GizmoHandle handle = host::GizmoHandle::None;
	host::PickCamera dragCamera = {};
	host::GizmoFrame dragFrame;
	host::MovableRef dragRef;
	host::MovablePose start, now;   // in the FILE's units, as movable.h has them
	int32_t startWorld[3] = { 0, 0, 0 }, nowWorld[3] = { 0, 0, 0 };   // the same places in the WORLD's (the file's times local_scale), as the camera and the live copy have them
	int32_t startMatrix[9] = {};
	double startAlong = 0.0;
	double startOnRing[3] = { 0.0, 0.0, 0.0 };
	double amount = 0.0;          // mm moved, or degrees turned, so far
	bool snapped = false;

	// one step of undo: the pose before the last drag that was written
	bool undoReady = false;
	host::MovableRef undoRef;
	host::MovablePose undoPose;
	bool undoOnSourceOnly = false;   // the drag was made on a screen whose own thing is the gizmo's alone (SourceOnly): taken back only on such a screen, and the others' only on theirs
	// WHEN THE TAKE-BACK IS GOOD: only while the level is the same open with the same swap (level_file.h SameLevel) and its count of changes is as it was right after the drag's own write (a thing named by a number
	// would otherwise be written over by whichever thing has that number later); a kind whose pose the editor holds, not the level (movable.h Movable_PoseInLevel), only while
	// it is still the gizmo's current thing on the same screen
	LevelIdentity undoFor;      // the level the drag wrote to, right after the write; none: no level
	unsigned undoChanges = 0;   // its count of changes then (Changes(): a same-size edit keeps the identity)
	std::string undoScreen;

	std::string words;            // the status line's words (statusWords copies them)
	std::string last = "none";    // gizmolast: the last drag written

	// The level's scale (local_scale: the global scale times its ENVSDSCL): the world's units are the file's times it, as the fly's live copy and the camera have them
	double Scale()
	{
		return local_scale > 0.0 ? local_scale : 1.0;
	}

	void ToWorld(int32_t const file[3], int32_t world[3])
	{
		for (int i = 0; i < 3; i++)
		{
			double const v = (double)file[i] * Scale();

			world[i] = (int32_t)floor((v > (double)host::kMovableMostPlace * 4.0 ? (double)host::kMovableMostPlace * 4.0 : (v < -(double)host::kMovableMostPlace * 4.0 ? -(double)host::kMovableMostPlace * 4.0 : v)) + 0.5);
		}
	}

	void ToFile(int32_t const world[3], int32_t file[3])
	{
		for (int i = 0; i < 3; i++)
		{
			file[i] = (int32_t)floor((double)world[i] / Scale() + 0.5);
		}
	}

	bool SameRef(host::MovableRef const &a, host::MovableRef const &b)
	{
		return a.kind == b.kind && memcmp(a.id, b.id, sizeof(a.id)) == 0 && a.number == b.number && a.module == b.module;
	}

	// the same camera: its place, its turn, its projection and its view
	bool SameCamera(host::PickCamera const &a, host::PickCamera const &b)
	{
		return memcmp(a.place, b.place, sizeof(a.place)) == 0 && memcmp(a.turn, b.turn, sizeof(a.turn)) == 0 && a.xScale == b.xScale && a.yScale == b.yScale &&
		       a.viewWidth == b.viewWidth && a.viewHeight == b.viewHeight;
	}

	void Say(std::string const &text)
	{
		words = text;
		statusWords = words.c_str();
	}

	std::string Amount()
	{
		char text[96];

		if (host::Gizmo_IsTurn(handle))
		{
			_snprintf_s(text, sizeof(text), _TRUNCATE, "turned %.0f degrees about %c", amount, "xyz"[host::Gizmo_AxisOf(handle)]);
		}
		else
		{
			_snprintf_s(text, sizeof(text), _TRUNCATE, "moved %.0f mm along %c", amount, "xyz"[host::Gizmo_AxisOf(handle)]);
		}

		return text;
	}

	// A placed object's real display block put at the pose the level now holds (the file's units in, the world's on the block): LevelView_PutObjectAt.
	// A bad guy's model (a sentry gun's gun, an alien) is made by the game from the level's bytes when the view loads them, so the view loads them
	// again (PutTheNewObjectInPlay, as when a bad guy is made). Added 2026-12-17 for issue #171: before, only the drawn icon moved or turned, and
	// the model stayed where the level was loaded until the next screen change.
	void PutTheRealObject(host::MovableRef const &which, host::MovablePose const &written)
	{
		if (which.kind == host::MovableKind::PlacedObject)
		{
			int32_t world[3];

			ToWorld(written.place, world);
			LevelView_PutObjectAt(which.id, world, written.turn);
		}
		else if (which.kind == host::MovableKind::BadGuy)
		{
			PutTheNewObjectInPlay();
		}
	}

	// A bad guy's game model made ready to follow the drag (added 2026-12-17 for issue #171): its block in the view, found by its generator's ID, the game's own
	// (host::ListGenerators: AVP_Generator_Chunk::CalculateID; the first of its name, as the game's lookups and the harness's viewbadguys take the first)
	bool BadGuyLiveBegin(int32_t number)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		std::vector<host::SpecialObject> all;

		if (!open || !open->Level() || number < 0 || host::SpecialObjects_Read(open, &all) != host::SpecialResult::Done)
		{
			return false;
		}

		for (host::SpecialObject const &one : all)
		{
			if (one.kind == host::SpecialKind::BadGuy && one.number == (size_t)number)
			{
				std::vector<host::GeneratorRef> generators;

				host::ListGenerators(open->Level(), &generators);

				for (host::GeneratorRef const &generator : generators)
				{
					if (generator.name == one.name)
					{
						return LevelView_BadGuyLiveBegin(generator.id);
					}
				}

				return false;
			}
		}

		return false;
	}

	// The bad guy's model put where the drag has it now: moved by the drag's distance, and turned to the heading a let-go would write (as movable_special.cpp works it out)
	void BadGuyLivePut()
	{
		int32_t matrix[9];
		int32_t heading = 0;

		host::Movable_MatrixOfTurn(now.turn, matrix);

		bool const turned = host::Gizmo_IsTurn(handle) && host::Movable_HeadingOfMatrix(matrix, &heading);

		LevelView_BadGuyLivePut(startWorld, nowWorld, turned, heading);
	}

	// Whether a pose is the one the press was made on: the same place, and the same turn to a millionth (a turn and its negative are one turn)
	bool SamePose(host::MovablePose const &a, host::MovablePose const &b)
	{
		if (a.place[0] != b.place[0] || a.place[1] != b.place[1] || a.place[2] != b.place[2])
		{
			return false;
		}

		double same = 0.0, opposite = 0.0;

		for (int i = 0; i < 4; i++)
		{
			same += fabs((double)a.turn[i] - (double)b.turn[i]);
			opposite += fabs((double)a.turn[i] + (double)b.turn[i]);
		}

		return same < 1e-6 || opposite < 1e-6;
	}

	void GiveUpTheDrag()
	{
		if (flying)
		{
			LevelView_FlyEnd();   // the real object shows again, as the level's own bytes have it
		}

		if (badGuyLive)
		{
			LevelView_BadGuyLiveEnd(true);   // the model put back as it was (a let-go that wrote ends it first and leaves it where the drag had it: GizmoScreen_Release)
		}

		badGuyLive = false;
		flying = false;
		dragging = false;
		host::MovableLive_Clear();   // The P2 kinds: drawn as the level holds them again (movable_live.h)
	}

	// Whether the gizmo may show at all on this frame. Not while a pick waits for its press (Scroll Lock's centre, Move relative's, Strategy's collectors: "Select targets for switch",
	// Copy Strategy's objects, a lift's positions, a mission's objectives): inteng has no gizmo, so that press is the pick's, never a drag's or the centre ball's (acceptance-op-chain-door:
	// the switch's target click landed on the gizmo, a placement started and the door was never picked). Nor while Set Parent's Pick or a click-mode's
	// wait (V's Snap To Vertex on a special object, Q's generator parent, click_mode.h) waits for its click (added 2026-12-12: a press on the gizmo slid or
	// moved the object, and the wait went on)
	// Nor while one of Strategy Data's own loops runs (the flag page, Stability, the volume editor, a collector, the object pick) or a kind's Edit view is up: inteng's loops read only their own input,
	// so the mouse and the gizmo's keys are theirs: the gizmo neither shows nor takes a press or a key there
	bool StrategyLoopHoldsTheMouse()
	{
		return OnStrategyScreen() && (StrategyInASubLoop() || strategyEditFan);
	}

	bool Usable(char const *screen)
	{
		return GizmoScreen(screen) && !StrategyLoopHoldsTheMouse() && !PlacementFlyHoldsTheCopy() && !ThreeViewsOn() && !ADialogIsOpen() && promptFor == kPromptNone &&
			!AMenuIsOpen() && !popupBar.IsOpen() && zoomStage == 0 && !rotationPickWaiting && !moveRelWaiting && !copyCollecting && !setParentPicking &&
			!host::ClickMode_Waiting();
	}

	// The window's pixel (for the harness) of a world place, the editor's own pixel scaled as the window has it (text_scale.h); false when it is not ahead of the camera
	bool WindowPixel(double const point[3], int32_t *x, int32_t *y)
	{
		int32_t world[3];
		double px = 0.0, py = 0.0, ahead = 0.0;
		bool ok = true;

		for (int i = 0; i < 3; i++)
		{
			if (!host::PickRay_Whole(point[i] + 0.5, &world[i]))   // the one rule (Tao 1)
			{
				world[i] = 0;
				ok = false;
			}
		}

		int32_t wholeX = 0, wholeY = 0;

		if (!ok || !PickRay_Project(camera, world, &px, &py, &ahead) || !(ahead > 0.0) || !host::PickRay_Whole(px, &wholeX) || !host::PickRay_Whole(py, &wholeY))
		{
			return false;
		}

		*x = host::TextScale_ToWindow(wholeX + viewX);   // +-2^24 and the view's place: no overflow
		*y = host::TextScale_ToWindow(wholeY + viewY);
		return true;
	}

	// A pixel the hit test gives this handle for (an arrow's middle, a point of its ring), as "name x y" in the window's pixels; empty when none is found
	std::string GrabPoint(host::GizmoHandle wanted)
	{
		int const axis = host::Gizmo_AxisOf(wanted);

		if (wanted == host::GizmoHandle::Centre)
		{
			int32_t wx = 0, wy = 0;

			return WindowPixel(frame.centre, &wx, &wy) ? std::string(host::Gizmo_HandleName(wanted)) + " " + std::to_string(wx) + " " + std::to_string(wy) : std::string();
		}

		for (int k = 0; k < host::kGizmoRingSegments; k++)
		{
			double point[3];

			if (host::Gizmo_IsTurn(wanted))
			{
				double u[3], v[3];
				double const *const a = frame.axis[axis];
				double const helper[3] = { fabs(a[0]) < 0.9 ? 1.0 : 0.0, fabs(a[0]) < 0.9 ? 0.0 : 1.0, 0.0 };

				u[0] = a[1] * helper[2] - a[2] * helper[1];
				u[1] = a[2] * helper[0] - a[0] * helper[2];
				u[2] = a[0] * helper[1] - a[1] * helper[0];

				double const lu = sqrt(u[0] * u[0] + u[1] * u[1] + u[2] * u[2]);

				u[0] /= lu;
				u[1] /= lu;
				u[2] /= lu;
				v[0] = a[1] * u[2] - a[2] * u[1];
				v[1] = a[2] * u[0] - a[0] * u[2];
				v[2] = a[0] * u[1] - a[1] * u[0];

				double const t = 2.0 * 3.14159265358979323846 * ((double)k + 0.5) / (double)host::kGizmoRingSegments;

				for (int i = 0; i < 3; i++)
				{
					point[i] = frame.centre[i] + frame.radius * (u[i] * cos(t) + v[i] * sin(t));
				}
			}
			else
			{
				double const along = 0.5 + 0.4 * (double)(k % 2 == 0 ? k / 2 : -(k + 1) / 2) / (double)host::kGizmoRingSegments;   // the middle, then either side of it

				for (int i = 0; i < 3; i++)
				{
					point[i] = frame.centre[i] + frame.axis[axis][i] * frame.length * along;
				}
			}

			int32_t wx = 0, wy = 0, ox = 0, oy = 0, world[3];
			double px = 0.0, py = 0.0, ahead = 0.0;
			bool ok = true;

			for (int i = 0; i < 3; i++)
			{
				if (!host::PickRay_Whole(point[i] + 0.5, &world[i]))   // the one rule (Tao 1)
				{
					world[i] = 0;
					ok = false;
				}
			}

			if (!ok || !WindowPixel(point, &wx, &wy) || !PickRay_Project(camera, world, &px, &py, &ahead) || !host::PickRay_Whole(px, &ox) || !host::PickRay_Whole(py, &oy))
			{
				continue;
			}

			if (host::Gizmo_Hit(camera, frame, rings, ox, oy) == wanted)
			{
				return std::string(host::Gizmo_HandleName(wanted)) + " " + std::to_string(wx) + " " + std::to_string(wy);
			}
		}

		return std::string();
	}
}

// (the one registration both ways below make: a later one for the same screen replaces it)
static void UseTheSource(char const *screen, GizmoRefSource source, bool sourceFirst, bool sourceOnly)
{
	if (!screen || !source)
	{
		return;
	}

	for (SourceRow &row : Sources())
	{
		if (row.screen == screen)
		{
			row.source = source;
			row.first = sourceFirst;
			row.only = sourceOnly;
			return;
		}
	}

	Sources().push_back(SourceRow{ screen, source, sourceFirst, sourceOnly });
}

void GizmoScreen_UseRefSource(char const *screen, GizmoRefSource source, bool sourceFirst)
{
	UseTheSource(screen, source, sourceFirst, false);
}

void GizmoScreen_UseOnlyRefSource(char const *screen, GizmoRefSource source)
{
	UseTheSource(screen, source, true, true);
}

void GizmoScreen_AfterEyes()
{
	// the frame's camera is in now (LevelView_SetAfterEyes): the gizmo made again from it, with what Frame was given this frame
	if (frameCalled)
	{
		GizmoScreen_Frame(frameWidth, frameHeight, frameScreen);
	}
}

void GizmoScreen_AfterDraw()
{
	// the camera the frame was drawn from: an arrow kGizmoArrowPixels long at the centre's distance, when the gizmo was made from it
	host::PickCamera drawn;
	int32_t centre[3];

	if (!shown || dragging || !PickGame_Camera(frameWidth, frameHeight, &drawn) || !(frame.length > 0.0))
	{
		return;
	}

	for (int i = 0; i < 3; i++)
	{
		if (!host::PickRay_Whole(frame.centre[i], &centre[i]))   // the one rule (Tao 1); the frame's centre is a whole place already
		{
			return;
		}
	}

	double x = 0.0, y = 0.0, ahead = 0.0;

	if (!PickRay_Project(drawn, centre, &x, &y, &ahead) || !(ahead > 1.0) || !host::PickRay_ScaleUsable(drawn.xScale) || drawn.viewWidth <= 0)
	{
		return;
	}

	double const perPixel = ahead / ((double)drawn.xScale * (double)drawn.viewWidth / 2.0);
	double const off = fabs(frame.length / perPixel - host::kGizmoArrowPixels);
	DWORD const now = GetTickCount();

	// the worst of the last 2 seconds, kept by TIME and not by state line: a held key's frames come before the hold's own state line, and a check after it asks for a new one
	if (now - lagMostAt > kLagWindowMs || off >= lagMost)
	{
		lagMost = off;
		lagMostAt = now;
	}
}

void GizmoScreen_Frame(int32_t viewWidth, int32_t viewHeight, char const *screen)
{
	static std::vector<host::TrackLine> const none;

	frameWidth = viewWidth;
	frameHeight = viewHeight;
	frameScreen = screen;
	frameCalled = true;
	onGizmoScreen = GizmoScreen(screen);

	if (!Usable(screen))
	{
		if (dragging)
		{
			GiveUpTheDrag();
		}

		shown = false;
		hover = host::GizmoHandle::None;
		host::WorldOverlay_Extra(none);
		return;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	GizmoRefSource const source = SourceOf(screen);
	// (on a screen whose own thing is the gizmo's alone, the selection is not read: an object selected there, or carried in from another screen, is not the gizmo's on it)
	host::MovableRef const fromSelection = dragging ? dragRef : (SourceOnly(screen) ? host::MovableRef() : host::Movable_FromSelection(host::Selection_Get()));
	host::MovableRef const fromScreen = !dragging && source ? source() : host::MovableRef();
	host::MovableRef selected = fromSelection;

	shown = false;

	if (open && dragging)
	{
		pose = now;
		shown = true;
	}
	else if (open && (fromSelection.kind != host::MovableKind::None || fromScreen.kind != host::MovableKind::None))
	{
		// the selection's placed object when it reads, else the screen's own thing (Movable_GetFirst); read again only when the level or either ref changed
		// (a pose the editor holds in memory, not the level, is read every frame: Movable_PoseInLevel)
		if (!SameLevel(readOn, open->Identity()) || !SameRef(fromSelection, readRef) || !SameRef(fromScreen, readScreenRef) ||
			(readDone && !host::Movable_PoseInLevel(readUsed.kind)))
		{
			readOn = open->Identity();
			readRef = fromSelection;
			readScreenRef = fromScreen;
			readDone = (SourceFirst(screen) ? host::Movable_GetFirst(open, fromScreen, fromSelection, &readUsed, &readPose) :
				host::Movable_GetFirst(open, fromSelection, fromScreen, &readUsed, &readPose)) == host::MovableResult::Done;
			readRings = readDone ? RingsOf(open, readUsed) : host::GizmoRings::None;
		}

		selected = readUsed;
		pose = readPose;
		shown = readDone;
	}

	if (shown)
	{
		ref = selected;
		if (!dragging)
		{
			rings = readRings;   // a drag keeps the rings it was pressed on
		}

		LevelView_MatrixOfTurn(pose.turn, matrix);
		int32_t worldPlace[3];

		if (dragging)
		{
			memcpy(worldPlace, nowWorld, sizeof(worldPlace));
		}
		else
		{
			ToWorld(pose.place, worldPlace);
		}

		shown = PickGame_Camera(viewWidth, viewHeight, &camera) && host::Gizmo_Frame(camera, worldPlace, matrix, local, &frame);
	}

	if (!shown)
	{
		hover = host::GizmoHandle::None;
		host::WorldOverlay_Extra(none);
		return;
	}

	// THE LIT HANDLE (2026-11-25, the owner: "when camera moves the gizmo flickers alot"): it is found from the POINTER's move. Found again every frame from the
	// pointer's last place, the handles sliding under a still pointer while the camera moved (keys held, the mouse resting where it had just clicked the object) lit up and
	// went out one after another. So it is found again when the pointer moved, or with the camera it was found with; the camera moved under a still pointer: none, until
	// the pointer moves. (A press finds its own handle where it is pressed: GizmoScreen_Press.)
	// NAMED, for the owner's veto: this runs TWICE a frame (here, then again from GizmoScreen_AfterEyes with the frame's own camera), and the first run clears pointerMoved,
	// so while the camera MOVES nothing lights at all, even with the pointer moving too (the second run finds the camera changed and the pointer's move already taken).
	// Pressing and dragging are not touched. Lighting a handle under a moving pointer during A / Z would have the handles light and go out as they slide (the NIT on 90543174).
	if (dragging)
	{
		hover = handle;
	}
	else if (pointerX < 0)
	{
		hover = host::GizmoHandle::None;
	}
	else if (pointerMoved || SameCamera(camera, hoverCamera))
	{
		hover = host::Gizmo_Hit(camera, frame, rings, pointerX, pointerY);
		hoverCamera = camera;
	}
	else
	{
		hover = host::GizmoHandle::None;
	}

	pointerMoved = false;

	std::vector<host::TrackLine> lines;

	host::Gizmo_Lines(camera, frame, rings, hover, &lines);
	host::WorldOverlay_Extra(lines);
}

bool GizmoScreen_HoldsTheCopy()
{
	return dragging && flying;
}

void GizmoScreen_ViewAt(int32_t x, int32_t y)
{
	viewX = x;
	viewY = y;
}

bool GizmoScreen_CentreAt(int32_t x, int32_t y)
{
	return shown && !dragging && host::Gizmo_Hit(camera, frame, rings, x - viewX, y - viewY) == host::GizmoHandle::Centre;
}

bool GizmoScreen_Press(int32_t x, int32_t y)
{
	if (!shown || dragging)
	{
		return false;
	}

	x -= viewX;   // from the 3D view's top left (the split screen's bottom right quarter), as the frame's camera counts its pixels
	y -= viewY;

	host::GizmoHandle const hit = host::Gizmo_Hit(camera, frame, rings, x, y);
	int const axis = host::Gizmo_AxisOf(hit);

	if (axis < 0)
	{
		return false;
	}

	bool const started = host::Gizmo_IsTurn(hit) ? host::Gizmo_OnRingPlane(camera, frame, axis, x, y, startOnRing) : host::Gizmo_AlongAxis(camera, frame, axis, x, y, &startAlong);

	if (!started)
	{
		return false;   // the mouse's line meets that handle at no usable place (along the arrow, in the ring's plane): the press goes on as a pick
	}

	handle = hit;
	dragCamera = camera;
	dragFrame = frame;
	dragRef = ref;
	start = now = pose;
	ToWorld(start.place, startWorld);
	memcpy(nowWorld, startWorld, sizeof(nowWorld));
	memcpy(startMatrix, matrix, sizeof(startMatrix));
	amount = 0.0;
	snapped = false;
	dragging = true;
	flying = ref.kind == host::MovableKind::PlacedObject && LevelView_FlyBegin(ref.id);
	badGuyLive = ref.kind == host::MovableKind::BadGuy && BadGuyLiveBegin(ref.number);
	Say(std::string("Gizmo: dragging the ") + host::Movable_KindName(ref.kind) + "'s " + host::Gizmo_HandleName(handle) + " (let go to keep it, Esc puts it back)");
	return true;
}

bool GizmoScreen_Pointer(int32_t x, int32_t y, bool shift)
{
	x -= viewX;   // as Press
	y -= viewY;
	pointerX = x;
	pointerY = y;
	pointerMoved = true;   // the lit handle is found again on the next frame (GizmoScreen_Frame)

	if (!dragging)
	{
		return false;
	}

	int const axis = host::Gizmo_AxisOf(handle);

	if (host::Gizmo_IsTurn(handle))
	{
		double onRing[3];

		if (!host::Gizmo_OnRingPlane(dragCamera, dragFrame, axis, x, y, onRing))
		{
			return true;   // nowhere on the ring's plane: the turn stays as it is
		}

		double angle = host::Gizmo_AngleAbout(dragFrame.axis[axis], startOnRing, onRing);

		snapped = shift;

		if (shift)
		{
			angle = host::Gizmo_Snap(angle, host::kGizmoSnapRadians);
		}

		int32_t turned[9];

		host::Gizmo_Turned(startMatrix, dragFrame.axis[axis], angle, turned);
		LevelView_TurnOfMatrix(turned, now.turn);
		amount = angle * 180.0 / 3.14159265358979323846;
	}
	else
	{
		double along = 0.0;

		if (!host::Gizmo_AlongAxis(dragCamera, dragFrame, axis, x, y, &along))
		{
			return true;
		}

		host::Gizmo_Moved(startWorld, dragFrame.axis[axis], along - startAlong, nowWorld);
		ToFile(nowWorld, now.place);
		amount = along - startAlong;
	}

	if (flying)
	{
		LevelView_FlyPut(nowWorld, now.turn);
	}
	else
	{
		host::MovableLive_Show(dragRef, now);   // The P2 kinds: their icon (or a placed hierarchy's model) drawn where the drag has it (movable_live.h)
	}

	if (badGuyLive)
	{
		BadGuyLivePut();   // and a bad guy's own model with its icon
	}

	Say(std::string("Gizmo: the ") + host::Movable_KindName(dragRef.kind) + " " + Amount() + (snapped ? " (15-degree steps)" : "") + " (let go to keep it, Esc puts it back)");
	return true;
}

bool GizmoScreen_Release()
{
	if (!dragging)
	{
		return false;
	}

	// A release on the pose the press was made on writes nothing: the drag is given up, no take-back is kept, and the last drag stays as it was
	if (SamePose(start, now))
	{
		GiveUpTheDrag();
		readOn = LevelIdentity();   // read again
		Say(std::string("Gizmo: the ") + host::Movable_KindName(dragRef.kind) + " is where it was (nothing was written)");
		return true;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();
	host::MovableResult const result = host::Movable_Set(open, dragRef, now);

	if (badGuyLive && result == host::MovableResult::Done)
	{
		LevelView_BadGuyLiveEnd(false);   // the model stays where the drag left it; PutTheRealObject below has the view load the level as written
		badGuyLive = false;
	}

	GiveUpTheDrag();   // the live copy away
	readOn = LevelIdentity();   // read again

	if (result == host::MovableResult::Done)
	{
		undoReady = true;
		undoRef = dragRef;
		undoPose = start;
		undoOnSourceOnly = SourceOnly(frameScreen);
		PutTheRealObject(dragRef, now);   // the real block where the level now has it (11-18: the level's bytes alone never move it)
		undoFor = open ? open->Identity() : LevelIdentity();
		undoChanges = open ? open->Changes() : 0;
		undoScreen = frameScreen ? frameScreen : "";
		last = std::string(host::Gizmo_HandleName(handle)) + " " + std::to_string((long long)floor(amount + 0.5)) + (snapped ? " snapped" : "");
		Say(std::string("Gizmo: the ") + host::Movable_KindName(dragRef.kind) + " " + Amount() + " (Ctrl+Z takes it back)");
	}
	else
	{
		// the kind's own reason when it gave one (a water source with no room under it), else the general words
		char const *const why = host::Movable_WhyNot();

		Say(std::string("Gizmo: not moved: ") + (why[0] != 0 ? why : host::Movable_ResultWords(result)));
	}

	return true;
}

bool GizmoScreen_Key(unsigned key, bool shift, bool ctrl)
{
	(void)shift;

	if (key == kKeyEscape && dragging)
	{
		GiveUpTheDrag();
		Say("Gizmo: the drag was given up; the object is where it was");
		return true;
	}

	if (!onGizmoScreen || dragging || StrategyLoopHoldsTheMouse())
	{
		return false;
	}

	if (key == 'G' && !ctrl)
	{
		local = !local;
		Say(local ? "Gizmo axes: the object's own (G: the world's)" : "Gizmo axes: the world's (G: the object's own)");
		return true;
	}

	// (a drag made on a screen whose own thing is the gizmo's alone is taken back only on such a screen, and another's only off them: Ctrl+Z on the Weather screen never moves an
	// object dragged on Object Placement)
	if (key == 'Z' && ctrl && undoReady && undoOnSourceOnly == SourceOnly(frameScreen))
	{
		OpenLevelFile *const now = LevelObjects_OpenForEdit();
		bool const good = host::Movable_PoseInLevel(undoRef.kind) ? (now != nullptr && SameLevel(undoFor, now->Identity()) && now->Changes() == undoChanges) :
			(shown && SameRef(ref, undoRef) && undoScreen == (frameScreen ? frameScreen : ""));

		if (!good)
		{
			undoReady = false;
			Say(host::Movable_PoseInLevel(undoRef.kind) ? "Gizmo: the level changed since that drag: nothing was taken back" : "Gizmo: that thing is no longer the one dragged: nothing was taken back");
			return true;
		}

		host::MovableResult const result = host::Movable_Set(LevelObjects_OpenForEdit(), undoRef, undoPose);

		undoReady = false;
		readOn = LevelIdentity();
		if (result == host::MovableResult::Done)
		{
			PutTheRealObject(undoRef, undoPose);
		}

		last = result == host::MovableResult::Done ? "undone" : last;
		Say(result == host::MovableResult::Done ? "Gizmo: the last drag was taken back" : std::string("Gizmo: the last drag was not taken back: ") + host::Movable_ResultWords(result));
		return true;
	}

	return false;
}

char const *GizmoScreen_LiveCopyWords()
{
	static std::string words;
	int32_t live[3] = { 0, 0, 0 };
	int32_t radius = 0;
	bool drawn = false;

	words = LevelView_FlyCopyState(live, &radius, &drawn) ? std::to_string(live[0]) + " " + std::to_string(live[1]) + " " + std::to_string(live[2]) + " drawn " + (drawn ? "1" : "0") :
		std::string();
	return words.c_str();
}

void GizmoScreen_ReadAgain()
{
	readOn = LevelIdentity();   // read again (a write in place, as a light's, keeps the level's identity)
}

void GizmoScreen_StateLine()
{
	StateLine_Add("gizmo", !shown ? "off" : (dragging ? std::string("dragging ") + host::Gizmo_HandleName(handle) : std::string(host::Gizmo_HandleName(hover))));
	StateLine_Add("gizmospace", local ? "local" : "world");
	StateLine_Add("gizmolast", last);

	// the pose the gizmo shows, as the level holds it (read back after a drag is written): the place, and the turn x y z w in ten-thousandths
	char pose10k[160] = "";

	if (shown)
	{
		_snprintf_s(pose10k, sizeof(pose10k), _TRUNCATE, "%d %d %d %d %d %d %d", (int)pose.place[0], (int)pose.place[1], (int)pose.place[2], (int)floor(pose.turn[0] * 10000.0f + 0.5f),
			(int)floor(pose.turn[1] * 10000.0f + 0.5f), (int)floor(pose.turn[2] * 10000.0f + 0.5f), (int)floor(pose.turn[3] * 10000.0f + 0.5f));
	}

	StateLine_Add("gizmopose", pose10k);

	// where the placed object's real display block is drawn (the world's units): after a written drag, its new place
	int32_t drawn[3];

	StateLine_Add("gizmodrawn", shown && ref.kind == host::MovableKind::PlacedObject && LevelView_ObjectBlockAt(ref.id, drawn) ? std::to_string(drawn[0]) + " " +
		std::to_string(drawn[1]) + " " + std::to_string(drawn[2]) : std::string());

	// DURING a drag (the owner 11-19: "the object doesn't move with it"): where the live copy that stands for the object is, and whether the game draws it; empty when no drag is
	// going; "none: <why>" when the object got no live copy (LevelView_FlyRefused), so the state line says why it is not drawn moving
	StateLine_Add("gizmolive", !dragging ? std::string() : (flying ? std::string(GizmoScreen_LiveCopyWords()) : std::string("none: ") + LevelView_FlyRefused()));

	std::string points;

	if (shown && !dragging)
	{
		host::GizmoHandle const handles[7] = { host::GizmoHandle::Centre, host::GizmoHandle::MoveX, host::GizmoHandle::MoveY, host::GizmoHandle::MoveZ, host::GizmoHandle::TurnX,
			host::GizmoHandle::TurnY, host::GizmoHandle::TurnZ };

		for (int h = 0; h < 7; h++)
		{
			if (host::Gizmo_IsTurn(handles[h]) && !host::Gizmo_RingShown(rings, host::Gizmo_AxisOf(handles[h])))
			{
				continue;
			}

			std::string const one = GrabPoint(handles[h]);

			if (!one.empty())
			{
				points += (points.empty() ? "" : "|") + one;
			}
		}
	}

	StateLine_Add("gizmopoints", points);

	// the most an arrow was off its kGizmoArrowPixels, in tenths of a pixel, in the last 2 seconds, measured with each frame's own camera (GizmoScreen_AfterDraw)
	double const lagShown = GetTickCount() - lagMostAt > kLagWindowMs ? 0.0 : lagMost;

	StateLine_Add("gizmolag", "tenths " + std::to_string((long long)floor(lagShown * 10.0 + 0.5)));
}

bool GizmoScreen_Shown(host::GizmoShown *out)
{
	if (!out || !shown || dragging)
	{
		return false;
	}

	out->camera = camera;   // the camera and frame a press is read with (GizmoScreen_Press), so the script's drag is read by the same sums
	out->frame = frame;
	out->rings = rings;
	out->viewX = viewX;
	out->viewY = viewY;
	return true;
}

std::string GizmoScreen_PoseWords()
{
	if (!shown)
	{
		return std::string();
	}

	char words[200] = "";

	_snprintf_s(words, sizeof(words), _TRUNCATE, "%s at %d %d %d, turn %d %d %d %d", host::Movable_KindName(ref.kind), (int)pose.place[0], (int)pose.place[1], (int)pose.place[2],
		(int)floor(pose.turn[0] * 10000.0f + 0.5f), (int)floor(pose.turn[1] * 10000.0f + 0.5f), (int)floor(pose.turn[2] * 10000.0f + 0.5f), (int)floor(pose.turn[3] * 10000.0f + 0.5f));
	return words;
}
