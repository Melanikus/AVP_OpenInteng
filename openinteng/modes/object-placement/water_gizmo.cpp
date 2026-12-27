// water_gizmo.cpp: see water_gizmo.h. Written 2026-11-29 by Melanikus (Dietrich) for AVP_OpenInteng, after Frost's waypoint_gizmo.cpp. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". The includes are waypoint_gizmo.cpp's (editor_shared.h needs them).

#include <windows.h>

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <functional>
#include <set>
#include <string>
#include <vector>

#include "click_mode.h"
#include "editor_shared.h"
#include "gizmo.h"
#include "inteng_menus.h"      // kIntengScreens: which screen is shown
#include "level_file.h"
#include "level_chunks.h"       // FindEnvironmentChildren
#include "level_objects.h"
#include "level_view.h"         // LevelView_LevelBox: the level's box, as AvPx works it out
#include "menu_bar.h"
#include "panel_paint.h"        // PanelPaint_SafeText: a texture's name is the level's, hostile text
#include "pick_game.h"
#include "selection.h"
#include "shape_picker_screen.h"
#include "special_mode.h"
#include "state_line.h"
#include "text_scale.h"
#include "water_gizmo.h"
#include "texture_add.h"       // TextureAdd_GamePicture: a picture of the game's added to the level's list, picked from the grid
#include "water_picture_grid.h"   // the pictures themselves, to pick by (the owner, 12-01)
#include "water_tap_gizmo.h"
#include "waterfall_gizmo.h"    // WaterfallGizmo_Forget: a water surface made current, no waterfall is
#include "avpx_water.h"
#include "bitmap_names.hpp"     // Chunk_With_BMPs: BMPNAMES, the level's own pictures
#include "dialogs.h"            // Dialogs_Form: the surface's own window
#include "water_surface_gizmo.h"
#include "water_look_game.h"    // WaterLookGame_Held: the water as AvPx holds and draws it (added 2026-12-04 for the AvP port)
#include "water_look.h"         // WaterLook_Shown: the water shown, for the selected surface's wire (added 2026-12-05 for the AvP port)
#include "avpx_switch.h"       // AvPx=0: no gizmo, and no trim written into the level (added 2026-12-18)
#include "water_options.h"      // WaterOptions_TypedFloor: the floor plane follows the Floor box as it is typed (added 2026-12-05 for the AvP port)
#include "avpx_data_rules.h"    // the game's floor depth, its default and bounds, as AvPx holds it (added 2026-12-05 for the AvP port)
#include "world_overlay.h"
#include "editor_keys.h"   // the editor's own key and message names
#include "editor_window.h"   // EditorWindow_DoubleClickRule

namespace
{
	// THE LEVEL'S SURFACES as last read (again on every change of the level: Changes() and Generation(), as the special markers are)
	std::vector<host::WaterSurface> surfaces;
	host::WaterRead lastRead;
	host::WaterResult lastReadResult = host::WaterResult::NothingOpen;
	OpenLevelFile *readFor = nullptr;
	unsigned readChanges = ~0u, readGeneration = 0;

	int32_t current = -1;    // the current surface's number in the list, -1 for none
	bool ownWrite = false;   // the level was swapped by this file's own write (WriteAll): the current surface stays current through it

	// what the last frame drew: the hits and the drags use exactly that
	bool shown = false;
	bool haveCamera = false;          // the last frame on Object Placement had a camera (Create makes the surface ahead of it)
	host::PickCamera camera = {};
	host::GizmoFrame frame;
	host::WaterSurface surface = {};  // the current surface as shown (during a drag: as dragged)
	host::WaterHandle hover = host::WaterHandle::None;
	int32_t pointerX = -1, pointerY = -1;

	// the drag
	bool dragging = false;
	host::WaterHandle handle = host::WaterHandle::None;
	host::PickCamera dragCamera = {};
	host::GizmoFrame dragFrame;
	host::WaterSurface start = {}, now = {};
	int32_t dragIndex = -1;
	double startAlong = 0.0;
	double startPlane[3] = { 0.0, 0.0, 0.0 };   // where the mouse's line met the surface's plane at the press (the ball, a corner)

	// one step of undo: the surface before the last written edit, and after it (taken back only while the surface is still as it was written)
	bool undoReady = false;
	int32_t undoIndex = -1;
	host::WaterSurface undoBefore = {}, undoAfter = {};
	// or EVERY surface, when the last edit was Water Options' write to all of them (undoIndex kUndoEvery; added 2026-12-04 for the AvP port): every surface
	// before it and after it, and the level as that write left it (its file, its change count and its swap), so Ctrl+Z takes it back only while it is
	// still the level's last edit, whatever is selected then
	int32_t const kUndoEvery = -2;
	std::vector<host::WaterSurface> undoEveryBefore, undoEveryAfter;
	OpenLevelFile *undoEveryFor = nullptr;
	unsigned undoEveryChanges = 0, undoEveryGeneration = 0;

	std::vector<host::TrackLine> sent;   // the gizmo's lines as the frame last sent them (waterdrawn: whether the overlay still holds them)
	int32_t frameWidth = 0, frameHeight = 0;   // what the last WaterGizmo_Frame was given, for WaterGizmo_AfterEyes
	bool frameCalled = false;
	// THE LEVEL'S BOX (the owner, 11-29: "have the check in Open Inteng too"; "So I can open and save map and it'll fix it/auto-resize/auto trim"): AvPx cuts a
	// surface's x and z to the box round every module (Drake's trim, AvPx), so the editor keeps every surface inside it: Create trims a new one, a side's drag stops
	// at the edge, a move that would cross it stays where it was, every surface is drawn as AvPx draws it, and a level read with one past the edge has it trimmed IN
	// THE RECORD (a Save keeps it). trimmedFor: the level and its swap last checked for that
	OpenLevelFile *trimmedFor = nullptr;
	unsigned trimmedGeneration = 0;
	std::string words;            // the status line's words (statusWords copies them)
	std::string last = "none";    // waterlast: the last edit written
	// THE GRID WHILE WATER OPTIONS IS OPEN (WaterGizmo_ShowGrid; added 2026-12-04 for the AvP port): asked for or not. What a frame drew of it, the state
	// line's watergrid, is said by WaterGizmo_AddOutlines, where it is drawn
	bool gridAsked = false;
	// THE SELECTED SURFACE'S WIRE with the window closed (added 2026-12-05 for the AvP port): asked for by WaterGizmo_AddOutlines this frame, so that leaving
	// Object Placement takes it back (WaterGizmo_Frame)
	bool wireForSelection = false;
	// A DOUBLE CLICK ON THE WATER (WaterGizmo_ViewPress, WaterGizmo_PickPressed, WaterGizmo_DoubleClickTakesWater; added 2026-12-05 for the AvP port). The
	// left button's last press on the editor's window: where (the window's own pixels) and when (Windows' message time, in milliseconds), so the next press
	// can tell whether it is the second of a double click; lastWasDouble says whether the latest press was; pickIsDouble whether the press that asked the
	// editor's pick was, until that pick's frame has looked at the water. clickWords is the state line's waterclick: what the last click on Object
	// Placement did about the water.
	bool havePress = false;
	int32_t pressX = 0, pressY = 0;
	uint32_t pressTime = 0;
	bool lastWasDouble = false;
	bool pickIsDouble = false;
	std::string clickWords = "none";

	// A water surface's numbers are the WORLD's millimetres, not the file's units (Frost's AVPXWATR table, design-frost-ghost-chunk.md :73-74: "world units", as the
	// game's own water has them), so they are drawn and dragged as they are, whatever the level's scale (local_scale): the sums' scale is 1
	double Scale()
	{
		return 1.0;
	}

	void Say(std::string const &text)
	{
		words = text;
		statusWords = words.c_str();
	}

	// How far above a floor the centre ball's snap puts the water, in words from kWaterSnapAbove itself, so the status line can never say another height:
	// metres, and a tenth when there is one ("1 m", "0.5 m")
	std::string SnapWords()
	{
		int32_t const tenths = host::kWaterSnapAbove / 100;

		return std::to_string((long long)(tenths / 10)) + (tenths % 10 ? "." + std::to_string((long long)(tenths % 10)) : std::string()) + " m";
	}

	bool Same(host::WaterSurface const &a, host::WaterSurface const &b)
	{
		return a.xMin == b.xMin && a.zMin == b.zMin && a.xMax == b.xMax && a.zMax == b.zMax && a.y == b.y && a.textureRepeat == b.textureRepeat && a.stockWater == b.stockWater && a.texture == b.texture &&
			a.quadSize == b.quadSize && a.rippleSpread == b.rippleSpread && a.rippleFade == b.rippleFade && a.swellSpeed == b.swellSpeed && a.version2 == b.version2 &&
			a.height == b.height && a.version3 == b.version3 && a.floorDepth == b.floorDepth && a.version4 == b.version4 && a.sharpness == b.sharpness &&
			a.ringEdge == b.ringEdge && a.version5 == b.version5 &&
			a.windDirection == b.windDirection && a.windStrength == b.windStrength && a.windSize == b.windSize && a.colourFlags == b.colourFlags &&   // layout 6's
			a.tintColour == b.tintColour && a.tintAmount == b.tintAmount && a.viewDistance == b.viewDistance && a.version6 == b.version6;   // (added 2026-12-05)
	}

	// THE NUMBERS' PLACES (water_gizmo.h kWaterNumbers; added 2026-12-05 for the AvP port): each of a surface's numbers, in the window's order, so every
	// reader and writer of them goes through this one list
	void NumberFields(host::WaterSurface &s, int32_t *fields[kWaterNumbers])
	{
		int32_t *const all[kWaterNumbers] = { &s.quadSize, &s.rippleSpread, &s.rippleFade, &s.swellSpeed, &s.height, &s.floorDepth, &s.sharpness, &s.ringEdge,
			&s.windDirection, &s.windStrength, &s.windSize, &s.colourFlags, &s.tintColour, &s.tintAmount, &s.viewDistance };

		for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
		{
			fields[k] = all[k];
		}
	}

	// What a surface shows: AvPx's stock water picture by its number (Frost's table, Drake's avpx_water.h), or the level's own texture by its name (hostile
	// text: PanelPaint_SafeText)
	std::string Look(host::WaterSurface const &s)
	{
		char const *const stock[] = { "", "the fall's stream", "Invasion's pool", "Invasion's shaft", "Derelict's", "Colony's" };

		if (s.stockWater >= 1 && s.stockWater <= host::kWaterStockPictures && s.stockWater < (int32_t)(sizeof(stock) / sizeof(stock[0])))
		{
			return "stock water " + std::to_string((long long)s.stockWater) + " (" + stock[s.stockWater] + ")";
		}

		return "texture " + host::PanelPaint_SafeText(s.texture);
	}

	// A repeat in metres, as the window shows it and takes it: 16000 is "16", 4500 "4.5", 64 "0.064"
	std::string Metres(int32_t mm)
	{
		std::string whole = std::to_string((long long)(mm / 1000));
		int32_t const part = mm % 1000;

		if (part == 0)
		{
			return whole;
		}

		char three[8];

		_snprintf_s(three, sizeof(three), _TRUNCATE, "%03d", (int)part);

		std::string decimals = three;

		while (!decimals.empty() && decimals.back() == '0')
		{
			decimals.pop_back();
		}

		return whole + "." + decimals;
	}

	// The look and its repeat, for the status line: "stock water 4 (Derelict's), every 16 m", "texture <name>, stretched once"
	std::string LookWords(host::WaterSurface const &s)
	{
		return Look(s) + ", " + (s.textureRepeat == 0 ? std::string("stretched once") : "every " + Metres(s.textureRepeat) + " m");
	}

	// Layout 6's colour in words, as AvPx takes it (avpx_water.h WaterColour_InUse; added 2026-12-05 for the AvP port): "stock's" for the defaults, else
	// "the light + its picture + the tint 120 170 255 at 15%"
	std::string ColourWords(host::WaterSurface const &s)
	{
		host::WaterColour const c = host::WaterColour_InUse(s.colourFlags, s.tintColour, s.tintAmount);

		if (host::WaterColour_Same(c, host::WaterColour()))
		{
			return "stock's";
		}

		return std::string("the light") + (c.picture ? " + its picture" : "") + (c.behind ? " + what is behind it" : "") + (c.tint ? " + the tint" : "") + ", tint " +
			std::to_string((long long)c.red) + " " + std::to_string((long long)c.green) + " " + std::to_string((long long)c.blue) + " at " + std::to_string((long long)c.amount) + "%";
	}

	// AVPXWATR version 2's four in words, as the status line says them (added 2026-12-04 for the AvP port): 0 is stock water's own
	std::string FourWords(host::WaterSurface const &s)
	{
		auto const one = [](char const *name, int32_t value, char const *unit)
		{
			return std::string(name) + " " + (value == 0 ? std::string("stock's") : std::to_string((long long)value) + unit);
		};

		return one("quad size", s.quadSize, " units") + ", " + one("ripple spread", s.rippleSpread, "%") + ", " + one("ripple fade", s.rippleFade, "%") + ", " +
			one("swell speed", s.swellSpeed, "%") + ", " + one("height", s.height, "%") +   // and version 3's height (added 2026-12-04 for the AvP port)
			", " + one("floor", s.floorDepth, " mm below") +                               // and layout 4's floor (added 2026-12-05 for the AvP port)
			", " + one("sharpness", s.sharpness, "%") + ", " + one("ring edge", s.ringEdge, "%") +   // and layout 5's shape (added 2026-12-05 for the AvP port)
			// and layout 6's wind, colour and view, as AvPx takes them (added 2026-12-05 for the AvP port)
			", wind " + (s.windStrength == 0 ? std::string("the game's") : "toward " + std::to_string((long long)s.windDirection) + " at " +
				std::to_string((long long)s.windStrength) + ", sea size " + std::to_string((long long)s.windSize)) +
			", colour " + ColourWords(s) + ", " + one("view", s.viewDistance, " mm");
	}

	// The record's version flags as the level reads them back once written (avpx_water.h WaterSurface_WrittenVersion): version 3 when the height isn't 0;
	// else version 2 when any of the four isn't 0; else version 1, the record an AvPx from before version 2 draws. Kept the same as that read, so Ctrl+Z's
	// check that a surface is still as an edit left it (Same) holds (added 2026-12-04 for the AvP port)
	void VersionAsReadBack(host::WaterSurface *s)
	{
		// layout 6 when any of its wind, colour and view numbers isn't 0 (added 2026-12-05 for the AvP port)
		s->version6 = s->windDirection != 0 || s->windStrength != 0 || s->windSize != 0 || s->colourFlags != 0 || s->tintColour != 0 || s->tintAmount != 0 ||
			s->viewDistance != 0;
		s->version5 = !s->version6 && (s->sharpness != 0 || s->ringEdge != 0);   // layout 5 when either shape number isn't 0 (added 2026-12-05 for the AvP port)
		s->version4 = !s->version6 && !s->version5 && s->floorDepth != 0;    // layout 4 when the floor isn't 0 (added 2026-12-05 for the AvP port)
		s->version3 = !s->version6 && !s->version5 && !s->version4 && s->height != 0;
		s->version2 = !s->version6 && !s->version5 && !s->version4 && !s->version3 &&
			(s->quadSize != 0 || s->rippleSpread != 0 || s->rippleFade != 0 || s->swellSpeed != 0);
	}

	std::string Words(host::WaterSurface const &s)
	{
		return "x " + std::to_string((long long)s.xMin) + " to " + std::to_string((long long)s.xMax) + ", z " + std::to_string((long long)s.zMin) + " to " +
			std::to_string((long long)s.zMax) + ", height " + std::to_string((long long)s.y);
	}

	std::string Name(int32_t index)
	{
		return "Water surface " + std::to_string((long long)index + 1);
	}

	// The level's surfaces again when it has changed since they were read
	void Refresh()
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || !open->Level())
		{
			surfaces.clear();
			lastRead = host::WaterRead();
			lastReadResult = host::WaterResult::NothingOpen;
			readFor = nullptr;
			current = -1;
			return;
		}

		if (readFor == open && readChanges == open->Changes() && readGeneration == open->Generation())
		{
			return;
		}

		// another level, or a level swapped by any edit but this file's own (Vasquez's NIT 1 on 5c1b5865): the number would name another surface, so none is current
		if (!ownWrite && (readFor != open || readGeneration != open->Generation()))
		{
			current = -1;
			undoReady = false;
		}

		lastRead = host::WaterRead();
		lastReadResult = host::WaterSurfaces_Read(open, &lastRead);
		surfaces = lastRead.surfaces;
		readFor = open;
		readChanges = open->Changes();
		readGeneration = open->Generation();

		if (current >= (int32_t)surfaces.size())
		{
			current = -1;
		}
	}

	// The surface as AvPx draws it: its x and z cut to the level's box. Itself when the game holds no box yet, or when nothing of it lies inside (AvPx then leaves it
	// out; the editor leaves it as it is). true in *cut when it was cut
	host::WaterSurface Trimmed(host::WaterSurface const &s, bool *cut = nullptr)
	{
		int32_t lo[3], hi[3];
		host::WaterSurface t = s;

		if (cut)
		{
			*cut = false;
		}

		if (!LevelView_LevelBox(lo, hi))
		{
			return s;
		}

		t.xMin = s.xMin < lo[0] ? lo[0] : s.xMin;
		t.xMax = s.xMax > hi[0] ? hi[0] : s.xMax;
		t.zMin = s.zMin < lo[2] ? lo[2] : s.zMin;
		t.zMax = s.zMax > hi[2] ? hi[2] : s.zMax;

		if (!(t.xMin < t.xMax && t.zMin < t.zMax))
		{
			return s;
		}

		if (cut)
		{
			*cut = t.xMin != s.xMin || t.xMax != s.xMax || t.zMin != s.zMin || t.zMax != s.zMax;
		}

		return t;
	}

	// The surface at index AS AvPx DRAWS IT (added 2026-12-04 for the AvP port): what AvPx holds with the box and height of the level's record once trimmed.
	// AvPx leaves out a surface its rules refuse, so its list and the level's can differ in length and order: it is found by its place, not its number.
	// False when AvPx holds none there. at: AvPx's own index of it, when asked (its wire, WaterLookGame_Wire; added 2026-12-05 for the AvP port)
	bool HeldFor(int32_t index, host::WaterLookGameSurface *out, int32_t *at = nullptr)
	{
		if (index < 0 || index >= (int32_t)surfaces.size())
		{
			return false;
		}

		host::WaterSurface const t = Trimmed(surfaces[(size_t)index]);
		std::vector<host::WaterLookGameSurface> held;
		int32_t falls = 0;

		host::WaterLookGame_Held(&held, &falls);

		for (size_t i = 0; i < held.size(); i++)
		{
			host::WaterLookGameSurface const &h = held[i];

			if (h.xMin == t.xMin && h.zMin == t.zMin && h.xMax == t.xMax && h.zMax == t.zMax && h.y == t.y)
			{
				*out = h;

				if (at)
				{
					*at = (int32_t)i;   // AvPx holds at most 64 (kAvPxWaterMostSurfaces)
				}

				return true;
			}
		}

		return false;
	}

	bool OnPlacement()
	{
		return barScreen < host::kIntengScreenCount && strcmp(host::kIntengScreens[barScreen].name, "Object Placement") == 0;
	}

	// Object Placement, its 3D view alone, and none of the modal states Drake's gizmo hides in (gizmo_screen.cpp Usable)
	bool Usable()
	{
		// a window open hides it, but for one whose view stays live (Water Options: its surface's handles are dragged while its numbers are watched; added
		// 2026-12-04 for the AvP port)
		return OnPlacement() && !placementSplit && !ShapePickerScreen_IsOpen() && !PlacementFlyHoldsTheCopy() && !ThreeViewsOn() && !ADialogHoldsTheView() &&
			promptFor == kPromptNone && !AMenuIsOpen() && !popupBar.IsOpen() && zoomStage == 0 && !rotationPickWaiting && !moveRelWaiting && !setParentPicking &&
			!host::ClickMode_Waiting();   // nor while Set Parent's Pick or a click-mode's wait waits for its click (added 2026-12-12; gizmo_screen.cpp Usable)
	}

	// Anything else made current since (a special object, a placed hierarchy, a picked object or module): then no surface is
	bool SomethingElseIsCurrent()
	{
		return specialMode.haveCurrent || placedHierarchyCurrent >= 0 || host::Selection_Get().kind != host::SelectedKind::Nothing;
	}

	// The surface made the current one: nothing else is (the special object, the placed hierarchy, the selection), as a special object made current clears them
	void MakeCurrent(int32_t index)
	{
		current = index;
		specialMode.haveCurrent = false;
		placedHierarchyCurrent = -1;
		host::Selection_Clear();
		WaterTapGizmo_Forget();   // and no tap (water_tap_gizmo.h)
		WaterfallGizmo_Forget();   // and no waterfall (waterfall_gizmo.h: a water surface and a waterfall are never current together)
	}

	void GiveUp()
	{
		dragging = false;
	}

	// Every surface, in words: "All 2 water surfaces", or "The one water surface"
	std::string EveryWords(size_t count)
	{
		return count == 1 ? std::string("The one water surface") : "All " + std::to_string((long long)count) + " water surfaces";
	}

	// The level's surfaces with one changed (or taken away, or added): written through the game's loader. False, with the words said, when it wasn't.
	bool WriteAll(std::vector<host::WaterSurface> const &made, std::string const &what)
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		std::string why;
		host::WaterResult const result = host::WaterSurfaces_Write(open, made, &why);

		if (result != host::WaterResult::Done)
		{
			Say(what + ": not done: " + host::WaterWords(result) + (why.empty() ? "" : " (" + why + ")"));
			return false;
		}

		LoadTheObjectListAgain();
		ownWrite = true;
		Refresh();
		ownWrite = false;
		return true;
	}

	// The edit's words, from the surface before and after it
	std::string WhatWasDone(host::WaterHandle h, host::WaterSurface const &before, host::WaterSurface const &after)
	{
		int const edge = host::WaterGizmo_EdgeOf(h), corner = host::WaterGizmo_CornerOf(h), axis = host::WaterGizmo_ArrowAxis(h);

		if (edge >= 0 || corner >= 0)
		{
			return "sized to " + Words(after) + " (" + std::to_string((long long)after.xMax - after.xMin) + " by " + std::to_string((long long)after.zMax - after.zMin) + ")";
		}

		if (axis == 1)
		{
			return "its height moved " + std::to_string((long long)after.y - before.y) + " to " + std::to_string((long long)after.y);
		}

		return "moved to " + Words(after);
	}

	// The window's pixel (for the harness) of a world place; false when it is not ahead of the camera, or off the view
	bool WindowPixel(double const point[3], int32_t *x, int32_t *y, double *viewX, double *viewY)
	{
		int32_t world[3];
		double ahead = 0.0;

		for (int i = 0; i < 3; i++)
		{
			if (!(fabs(point[i]) < (double)host::kPickMostPlace))
			{
				return false;
			}

			if (!host::PickRay_Whole(point[i] + 0.5, &world[i]))
			{
				return false;
			}
		}

		if (!host::PickRay_Project(camera, world, viewX, viewY, &ahead) || !(ahead > 0.0) || *viewX < 0.0 || *viewY < 0.0 || *viewX >= (double)camera.viewWidth ||
			*viewY >= (double)camera.viewHeight)
		{
			return false;
		}

		int32_t wholeX = 0, wholeY = 0;

		if (!host::PickRay_Whole(*viewX, &wholeX) || !host::PickRay_Whole(*viewY, &wholeY))   // the one rule (Tao 1)
		{
			return false;
		}

		*x = host::TextScale_ToWindow(wholeX);
		*y = host::TextScale_ToWindow(wholeY);
		return true;
	}

	// A pixel the hit test gives this handle for, as "name x y" in the window's pixels; empty when none is found
	std::string GrabPoint(host::WaterHandle wanted)
	{
		int const edge = host::WaterGizmo_EdgeOf(wanted), corner = host::WaterGizmo_CornerOf(wanted), axis = host::WaterGizmo_ArrowAxis(wanted);
		std::vector<std::vector<double> > tries;

		if (wanted == host::WaterHandle::Ball)
		{
			tries.push_back({ frame.centre[0], frame.centre[1], frame.centre[2] });
		}
		else if (edge >= 0 || corner >= 0)
		{
			double point[3];

			if (edge >= 0)
			{
				host::WaterGizmo_EdgePoint(surface, Scale(), edge, point);
			}
			else
			{
				host::WaterGizmo_CornerPoint(surface, Scale(), corner, point);
			}

			tries.push_back({ point[0], point[1], point[2] });
		}
		else if (axis >= 0)
		{
			for (int k = 0; k < 24; k++)
			{
				double const along = 0.5 + 0.4 * (double)(k % 2 == 0 ? k / 2 : -(k + 1) / 2) / 24.0;   // the arrow's middle, then either side of it

				tries.push_back({ frame.centre[0] + frame.axis[axis][0] * frame.length * along, frame.centre[1] + frame.axis[axis][1] * frame.length * along,
					frame.centre[2] + frame.axis[axis][2] * frame.length * along });
			}
		}

		for (std::vector<double> const &p : tries)
		{
			double const point[3] = { p[0], p[1], p[2] };
			int32_t wx = 0, wy = 0;
			double px = 0.0, py = 0.0;

			if (WindowPixel(point, &wx, &wy, &px, &py) && host::WaterGizmo_Hit(camera, frame, surface, Scale(), floor(px), floor(py)) == wanted)
			{
				return std::string(host::WaterGizmo_HandleName(wanted)) + " " + std::to_string((long long)wx) + " " + std::to_string((long long)wy);
			}
		}

		return std::string();
	}
}

namespace
{
	void OpenPicturePick(int32_t index, std::function<void()> const &after);   // the surface's picture, by the pictures themselves (below, beside the Edit window)
}

void WaterGizmo_Forget()
{
	GiveUp();
	current = -1;
}

void WaterGizmo_Create()
{
	Refresh();

	char const *const what = "Water Surface (AvPx)";

	if (!OnPlacement() || !haveCamera)
	{
		Say(std::string(what) + ": open a level on Object Placement first");
		return;
	}

	if (surfaces.size() >= host::kWaterMostSurfaces)
	{
		Say(std::string(what) + ": not made: " + host::WaterWords(host::WaterResult::TooMany));
		return;
	}

	// ahead of the view: 4 m along the view's middle line, laid flat; 4 m by 4 m. Its height: a crouched marine's eye over the floor there, as the centre
	// ball drops it (water_surface_gizmo.h WaterGizmo_SnapHeight: kWaterSnapAbove over a floor of the level's own, held in the level's box), the floor being
	// the first thing a line straight down from the view's height at that place meets within 20 m; so he sees under it when he ducks there and over it when
	// he stands (asked 2026-12-05: "make it eye level from placement", "When ducking right"; added that day for the AvP port). With no floor there, a
	// metre below the eye, as before (y is down)
	host::PickRay ray;
	double ahead[2] = { 0.0, 0.0 };

	if (host::PickRay_FromClick(camera, camera.viewWidth / 2, camera.viewHeight / 2, &ray) == host::PickRayMade::Made)
	{
		double const flat = sqrt((double)ray.direction[0] * ray.direction[0] + (double)ray.direction[2] * ray.direction[2]);

		if (flat > 655.36)   // more than a hundredth of the line lies flat: it points somewhere across the floor
		{
			ahead[0] = (double)ray.direction[0] / flat;
			ahead[1] = (double)ray.direction[2] / flat;
		}
	}

	double middle[3] = { (double)camera.place[0] + ahead[0] * 4000.0, (double)camera.place[1] + 1000.0, (double)camera.place[2] + ahead[1] * 4000.0 };
	int32_t lookFrom[3] = { 0, 0, 0 };

	// where a line straight down looks for the floor, made whole through the one rule (Tao 1, water_surface_gizmo.h WaterGizmo_LookDownFrom): a view so far
	// out that 4 m ahead of it is past what a whole number holds is refused here, before anything is made whole
	if (!host::WaterGizmo_LookDownFrom(middle, camera.place[1], lookFrom))
	{
		Say(std::string(what) + ": not made: " + host::WaterWords(host::WaterResult::NotUsable) + " (the view is too far out)");
		return;
	}

	double const lookFromAt[3] = { (double)lookFrom[0], (double)lookFrom[1], (double)lookFrom[2] };
	bool moduleHit = false;
	int32_t floorPoint[3] = { 0, 0, 0 }, floorNormal[3] = { 0, 0, 0 }, lo[3] = { 0, 0, 0 }, hi[3] = { 0, 0, 0 }, overFloor = 0;
	bool const haveBox = LevelView_LevelBox(lo, hi);
	bool const onAFloor = PickGame_Down(lookFrom, 20000, &moduleHit, floorPoint, floorNormal)
		&& host::WaterGizmo_SnapHeight(moduleHit, floorPoint, floorNormal, lookFromAt, haveBox, lo[1], hi[1], &overFloor, nullptr);

	if (onAFloor)
	{
		middle[1] = (double)overFloor;
	}

	int32_t const half = host::WaterGizmo_FileStep(2000.0, Scale());
	int32_t const x = host::WaterGizmo_FileStep(middle[0], Scale()), y = host::WaterGizmo_FileStep(middle[1], Scale()), z = host::WaterGizmo_FileStep(middle[2], Scale());
	host::WaterSurface made;

	made.xMin = x - half;
	made.xMax = x + half;
	made.zMin = z - half;
	made.zMax = z + half;
	made.y = y;
	// what the owner played and liked (11-29: "Just awesome"; Bishop's order for alpha.10, "default 16 m, Derelict's scale"): AvPx's own stock water 4, Derelict's,
	// every 16 m. A stock picture draws on any level, with no texture of the level's needed; Object > Edit picks another
	made.textureRepeat = 16000;
	made.stockWater = 4;
	made.texture.clear();
	// its floor: its troughs may go 600 below its surface, not AvPx's 800 (added 2026-12-05 for the AvP port: a metre at first that day, "1meter of
	// 'bootom' as the default", then 600 asked the same evening). Its surfaces read from a file keep their own
	made.floorDepth = 600;
	made = Trimmed(made);   // inside the level's box, as AvPx draws it

	// never on another one, 100 under one it would lie on, and never above or below the whole level (water_surface_gizmo.h WaterGizmo_UnderTheOthers): the
	// others as AvPx draws them, inside the level's box, in the file's order, so an index of them is an index of surfaces
	std::vector<host::WaterSurface> others;

	for (host::WaterSurface const &s : surfaces)
	{
		others.push_back(Trimmed(s));
	}

	int32_t const madeAt = made.y;
	int32_t madeY = made.y, under = -1;
	host::WaterUnder const placed = host::WaterGizmo_UnderTheOthers(made, others, host::WaterGizmo_FileStep(100.0, Scale()), haveBox, lo[1], hi[1], &madeY, &under);

	if (placed == host::WaterUnder::PastTheFarthest)
	{
		Say(std::string(what) + ": not made: 100 under " + Name(under) + ", which it would overlap, is past the farthest place AvPx holds");
		return;
	}

	if (placed == host::WaterUnder::OutsideTheLevel)
	{
		Say(std::string(what) + ": not made: at y " + std::to_string(madeY) + (under >= 0 ? ", 100 under " + Name(under) + ", which it would overlap," : std::string()) +
			" it is above or below the whole level (y " + std::to_string(lo[1]) + " to " + std::to_string(hi[1]) + "), where AvPx draws no surface");
		return;
	}

	made.y = madeY;

	if (!host::WaterSurface_Usable(made))
	{
		Say(std::string(what) + ": not made: " + host::WaterWords(host::WaterResult::NotUsable) + " (the view is too far out)");
		return;
	}

	std::vector<host::WaterSurface> all = surfaces;

	all.push_back(made);

	if (!WriteAll(all, what))
	{
		return;
	}

	MakeCurrent((int32_t)all.size() - 1);
	undoReady = false;
	last = "made";
	Say(Name(current) + " made ahead of the view" + (onAFloor ? std::string(", a crouched eye's height over the floor there") : std::string())
		+ (under >= 0 ? ", " + std::to_string((int64_t)madeY - madeAt) + " under " + Name(under) + ", which it overlaps," : std::string()) + " (" + Words(made) + ", "
		+ LookWords(made) + ") and selected: drag its corners and sides to size it, its arrows to move it (the up one sets its "
		"height), its centre ball to slide it; Object > Edit picks its look; Object > Delete takes it away. AvPx only: Steam's AvP ignores it");
	OpenPicturePick(current, nullptr);   // and its picture, picked at once by seeing the pictures (the owner, 2026-11-30 and 2026-12-01)
}

namespace
{
	char const *const kStockWords[] = { "the fall's stream", "Invasion's pool", "Invasion's shaft", "Derelict's", "Colony's" };   // stock_water 1 to 5 (Frost's table)
	int32_t const kStockRows = (int32_t)(sizeof(kStockWords) / sizeof(kStockWords[0]));
	static_assert(sizeof(kStockWords) / sizeof(kStockWords[0]) == (size_t)host::kWaterStockPictures, "a name for each of AvPx's stock water pictures");

	// The level's own pictures for the window: every name of REBENVDT > BMPNAMES that AVPXWATR can hold (AvPx's rule, avpx_water.h: 1 to 127 printable
	// letters), once each (any capitals), in the level's order, as Export map lists them. AvPx checks the name again at load.
	std::vector<std::string> LevelPictures(File_Chunk *level)
	{
		std::vector<std::string> names;
		std::set<std::string> seen;
		std::vector<Chunk *> lists;

		if (!level)
		{
			return names;
		}

		host::FindEnvironmentChildren(level, "BMPNAMES", &lists);

		for (Chunk *c : lists)
		{
			Chunk_With_BMPs *const list = dynamic_cast<Chunk_With_BMPs *>(c);

			if (!list)
			{
				continue;
			}

			for (LIF<BMP_Name> i(&list->bmps); !i.done(); i.next())
			{
				char const *const name = i().filename;
				host::WaterSurface probe;

				probe.xMax = probe.zMax = 1;
				probe.texture = name ? std::string(name, strnlen(name, host::kWaterTextureBytes)) : std::string();

				std::string lower = probe.texture;

				for (char &ch : lower)
				{
					ch = (char)tolower((unsigned char)ch);
				}

				if (host::WaterSurface_Usable(probe) && seen.insert(lower).second)
				{
					names.push_back(probe.texture);
				}
			}
		}

		return names;
	}

	// The repeat typed in metres (a comma taken as the decimal point, as this PC writes numbers): false when it is no number, or no repeat AVPXWATR holds (0, or
	// kWaterShortestRepeat to kWaterMostPlace millimetres: Drake's avpx_water.h)
	bool ReadRepeat(std::string typed, int32_t *mm)
	{
		for (char &ch : typed)
		{
			ch = ch == ',' ? '.' : ch;
		}

		size_t a = 0, b = typed.size();

		while (a < b && isspace((unsigned char)typed[a]))
		{
			a++;
		}

		while (b > a && isspace((unsigned char)typed[b - 1]))
		{
			b--;
		}

		std::string const text = typed.substr(a, b - a);

		if (text.empty() || text.size() > 20)
		{
			return false;
		}

		char *end = nullptr;
		double const metres = strtod(text.c_str(), &end);

		// a number, whole, not below 0 and not past the bound (judged before the multiplication, so nothing overflows; /fp:fast: NaN fails every compare here too)
		if (!end || *end != 0 || !(metres >= 0.0 && metres <= (double)host::kWaterMostPlace / 1000.0))
		{
			return false;
		}

		int32_t const made = (int32_t)floor(metres * 1000.0 + 0.5);

		// a repeat typed above 0 that rounds to 0 millimetres (below 0.0005 m) is no "stretched once": it is refused, as any other too short (Vasquez's NIT A on 80dd443e)
		if ((metres > 0.0 && made == 0) || (made != 0 && (made < host::kWaterShortestRepeat || made > host::kWaterMostPlace)))
		{
			return false;
		}

		*mm = made;
		return true;
	}

	// THE SURFACE'S OWN WINDOW (Object > Edit; Bishop's order for alpha.10): its picture in words, with Pick picture..., and its repeat in metres (0: stretched
	// once). PICK PICTURE... opens the one grid, as Create's and Water Options' do (plan step 4, AvP-docs director/plan-texture-pickers-every-texture-vasquez.md:
	// "so there's one way to pick a water's picture"): a pick is written at once, as every pick from the grid is (one step of Ctrl+Z), and the window opens
	// again with it and the repeat as it was typed. OK writes the repeat (the game's loader checking it), with one step of Ctrl+Z; a repeat AVPXWATR can't hold
	// is refused in words and the window opens again as it was typed; Cancel changes nothing more. typed: the repeat as typed, when the window opens again
	// (nullptr: the surface's own)
	int32_t const kAnswerPickPicture = 4;   // the window's answer for Pick picture... (dialog_box.h's own are 1 to 3)

	void OpenLook(int32_t index, std::string const *typed)
	{
		Refresh();

		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || index < 0 || index >= (int32_t)surfaces.size())
		{
			return;
		}

		host::WaterSurface const before = surfaces[(size_t)index];
		host::DialogWidget pictureLabel, picture, pick, repeatLabel, repeat, ok, cancel;
		host::DialogFormSpec spec;

		pictureLabel.type = host::DialogWidgetType::Label;
		pictureLabel.text = "Water picture";
		pictureLabel.box = { 12, 12, 150, 18 };
		picture.type = host::DialogWidgetType::Label;
		picture.text = Look(before);   // its name is the level's (hostile text): Look makes it safe
		picture.box = { 170, 12, 420, 18 };   // a long name has the whole line
		pick.type = host::DialogWidgetType::Button;
		pick.text = "Pick picture...";
		pick.answer = kAnswerPickPicture;
		pick.box = { 170, 38, 120, 22 };   // a row of its own, under the name
		repeatLabel.type = host::DialogWidgetType::Label;
		repeatLabel.text = "Repeat every (m, 0: stretched once)";
		repeatLabel.box = { 12, 72, 250, 18 };
		repeat.type = host::DialogWidgetType::Edit;
		repeat.text = typed ? *typed : Metres(before.textureRepeat);
		repeat.most = 20;
		repeat.box = { 270, 72, 100, 18 };
		ok.type = host::DialogWidgetType::Button;
		ok.text = "OK";
		ok.answer = host::kDialogOk;
		ok.box = { 150, 108, 100, 22 };
		cancel.type = host::DialogWidgetType::Button;
		cancel.text = "Cancel";
		cancel.answer = host::kDialogEscape;
		cancel.box = { 270, 108, 100, 22 };
		spec.title = Name(index);
		spec.width = 600;
		spec.height = 148;
		spec.widgets = { pictureLabel, picture, pick, repeatLabel, repeat, ok, cancel };

		host::Dialogs_Form(spec, [index, before](int32_t answer, std::vector<host::DialogWidget> const &widgets)
		{
			std::string typedNow;

			for (host::DialogWidget const &w : widgets)
			{
				typedNow = w.type == host::DialogWidgetType::Edit ? w.text : typedNow;
			}

			if (answer == kAnswerPickPicture)
			{
				OpenPicturePick(index, [index, typedNow]()
				{
					OpenLook(index, &typedNow);   // the window again, the picture as it is now and the repeat as typed
				});
				return;
			}

			if (answer != host::kDialogOk)
			{
				Say(Name(index) + ": not changed");
				return;
			}

			Refresh();

			if (index >= (int32_t)surfaces.size() || !Same(surfaces[(size_t)index], before))
			{
				Say(Name(index) + ": not changed: the level's water changed while its window was open");
				return;
			}

			int32_t mm = 0;

			if (!ReadRepeat(typedNow, &mm))
			{
				Say(Name(index) + ": not changed: the repeat is 0 (stretched once) or from 0.064 to 16777.216 m");
				OpenLook(index, &typedNow);
				return;
			}

			host::WaterSurface made = before;

			made.textureRepeat = mm;

			if (Same(made, before))
			{
				Say(Name(index) + ": not changed (" + LookWords(made) + ")");
				return;
			}

			std::vector<host::WaterSurface> all = surfaces;

			all[(size_t)index] = made;

			if (WriteAll(all, Name(index)))
			{
				undoReady = true;
				undoIndex = index;
				undoBefore = before;
				undoAfter = made;
				last = "look";
				Say(Name(index) + ": " + LookWords(made) + " (Ctrl+Z takes it back)");
			}
		});
	}

	// The grid's answer for surface index (OpenPicturePick, below): row is its choice, AvPx's stock pictures first and then the level's own names; -1 for Esc. A
	// pick is written as the old window's OK wrote it, with one step of Ctrl+Z back to the picture before
	bool TakePicture(int32_t index, host::WaterSurface const &before, int32_t row, WaterPictureChoice const &choice)
	{
		if (row < 0)
		{
			Say(Name(index) + ": kept " + Look(before) + " (Water Options (AvPx) picks another)");
			return false;
		}

		Refresh();

		if (index >= (int32_t)surfaces.size() || !Same(surfaces[(size_t)index], before))
		{
			Say(Name(index) + ": its picture not changed: the level's water changed while the pictures were shown");
			return false;
		}

		host::WaterSurface made = before;
		bool kept = false;   // a picture of the game's added to the level's list: the grid's texture is the level's now

		if (choice.picture.group == model::GamePictureGroup::Water && choice.picture.stock >= 1 && choice.picture.stock <= kStockRows)
		{
			made.stockWater = choice.picture.stock;
			made.texture.clear();
		}
		else if (choice.picture.group == model::GamePictureGroup::ThisLevel)
		{
			made.stockWater = 0;
			made.texture = choice.picture.name;
		}
		else if (choice.picture.group == model::GamePictureGroup::Game)
		{
			// ONE OF THE GAME'S PICTURES, not in the level's list yet: added to it first (texture_add.h), as AvPx's rule asks, then taken (the owner, 2026-12-01:
			// "Every texture picker on open inteng should show every texture we have availible")
			std::string why;
			host::TextureAddResult const added = host::TextureAdd_GamePicture(LevelObjects_OpenForEdit(), choice.picture.name, choice.width, choice.height,
				choice.texture, &why);

			if (added != host::TextureAddResult::Added && added != host::TextureAddResult::InListAlready)
			{
				Say(Name(index) + ": kept " + Look(before) + " (" + host::PanelPaint_SafeText(choice.picture.name) + " couldn't be added to the level's list: " + why + ")");
				return false;
			}

			kept = added == host::TextureAddResult::Added;
			ownWrite = true;   // the level was swapped by this pick's own add: the current one stays current
			Refresh();
			ownWrite = false;

			if (index >= (int32_t)surfaces.size() || !Same(surfaces[(size_t)index], before))
			{
				Say(Name(index) + ": its picture not changed: the level changed while the picture was added");
				return kept;
			}

			made.stockWater = 0;
			made.texture = choice.picture.name;
		}
		else
		{
			Say(Name(index) + ": kept " + Look(before) + " (no picture was picked)");
			return false;
		}

		if (Same(made, before))
		{
			Say(Name(index) + ": kept " + Look(before));
			return kept;
		}

		std::vector<host::WaterSurface> all = surfaces;

		all[(size_t)index] = made;

		if (WriteAll(all, Name(index)))
		{
			undoReady = true;
			undoIndex = index;
			undoBefore = before;
			undoAfter = made;
			last = "picked";
			Say(Name(index) + ": " + Look(made) + " (Ctrl+Z takes it back to " + Look(before) + ")");
		}

		// a picture added to the level's list stays the level's, written or not, so the grid keeps it (this end gave back no answer at all until
		// 2026-12-04: the grid then kept or let go of a picture at random)
		return kept;
	}

	// THE PICTURE, RIGHT AFTER CREATE (the owner, 2026-11-30, through Bishop: "Be able to pick the texture for waterfall and water, when placing it down a small
	// window should popup to select texture"), and from Water Options (AvPx): THE PICTURES THEMSELVES (the owner, 2026-12-01: "I want to see the textures"),
	// AvPx's five stock waters and then the level's own pictures, in water_picture_grid.h's grid, the picture the surface has now framed. A click writes the pick
	// (TakePicture, above); Esc keeps the picture, and the surface stays where it was placed either way. after, when given, runs once the grid is done
	void OpenPicturePick(int32_t index, std::function<void()> const &after)
	{
		Refresh();

		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		if (!open || index < 0 || index >= (int32_t)surfaces.size())
		{
			return;
		}

		host::WaterSurface const before = surfaces[(size_t)index];
		std::vector<WaterPictureChoice> const choices = WaterPictureGrid_Choices(kStockWords, kStockRows, LevelPictures(open->Level()));
		int32_t picked = -1;

		// the picture it has now, framed: its stock number, or its texture's name among the level's own
		for (size_t k = 0; picked < 0 && k < choices.size(); k++)
		{
			model::GamePicture const &p = choices[k].picture;
			bool const same = before.stockWater ? (p.group == model::GamePictureGroup::Water && p.stock == before.stockWater) :
				(p.group == model::GamePictureGroup::ThisLevel && _stricmp(p.name.c_str(), before.texture.c_str()) == 0);

			picked = same ? (int32_t)k : -1;
		}

		// the answer's choice written const-first: Snyk Code skipped this whole file with "WaterPictureChoice const &choice" here (bisected 2026-12-01)
		WaterPictureGrid_Open(Name(index) + "'s picture", choices, picked, [index, before, after](int32_t row, const WaterPictureChoice &choice)
		{
			bool const kept = TakePicture(index, before, row, choice);

			if (after)
			{
				after();
			}

			return kept;
		});
	}
}

bool WaterGizmo_PickPicture(std::function<void()> const &after)
{
	Refresh();

	if (!OnPlacement() || current < 0 || current >= (int32_t)surfaces.size() || SomethingElseIsCurrent())
	{
		return false;
	}

	GiveUp();
	OpenPicturePick(current, after);
	return true;
}

namespace
{
	// EVERY SURFACE'S PICTURE (added 2026-12-05 for the AvP port; asked for as "we want to be able to pick the texture (and apply to all water volumes on
	// map)"). The picture they all show, in words (Look), or "mixed" where any differs; "" with no surface
	std::string EveryLook(std::vector<host::WaterSurface> const &all)
	{
		if (all.empty())
		{
			return std::string();
		}

		for (size_t i = 1; i < all.size(); i++)
		{
			if (all[i].stockWater != all[0].stockWater || all[i].texture != all[0].texture)
			{
				return "mixed";
			}
		}

		return Look(all[0]);
	}

	// The grid's answer for every surface (WaterGizmo_PickEveryPicture, below): the picked picture written to every surface at once, one step of Ctrl+Z
	// back to each one's own, as Water Options' Apply to all writes its numbers (WaterGizmo_SetEveryNumbers). before: the surfaces as the grid opened; a
	// change to the level's water since writes nothing. *written: whether it was written. The answer is the grid's: true when a picture of the game's was
	// added to the level's list (it stays the level's, written or not), as TakePicture's
	bool TakeEveryPicture(std::vector<host::WaterSurface> const &before, int32_t row, WaterPictureChoice const &choice, bool *written)
	{
		std::string const all = EveryWords(before.size());
		auto const unchanged = [&before]()
		{
			bool same = surfaces.size() == before.size();

			for (size_t i = 0; same && i < before.size(); i++)
			{
				same = Same(surfaces[i], before[i]);
			}

			return same;
		};

		*written = false;

		if (row < 0)
		{
			Say(all + ": kept their pictures (" + EveryLook(before) + ")");
			return false;
		}

		Refresh();

		if (!unchanged())
		{
			Say(all + ": the pictures not changed: the level's water changed while the pictures were shown");
			return false;
		}

		int32_t stock = 0;
		std::string texture;
		bool kept = false;

		if (choice.picture.group == model::GamePictureGroup::Water && choice.picture.stock >= 1 && choice.picture.stock <= kStockRows)
		{
			stock = choice.picture.stock;
		}
		else if (choice.picture.group == model::GamePictureGroup::ThisLevel)
		{
			texture = choice.picture.name;
		}
		else if (choice.picture.group == model::GamePictureGroup::Game)
		{
			// one of the game's pictures, not in the level's list yet: added to it first, as TakePicture does (texture_add.h)
			std::string why;
			host::TextureAddResult const added = host::TextureAdd_GamePicture(LevelObjects_OpenForEdit(), choice.picture.name, choice.width, choice.height,
				choice.texture, &why);

			if (added != host::TextureAddResult::Added && added != host::TextureAddResult::InListAlready)
			{
				Say(all + ": kept their pictures (" + host::PanelPaint_SafeText(choice.picture.name) + " couldn't be added to the level's list: " + why + ")");
				return false;
			}

			kept = added == host::TextureAddResult::Added;
			ownWrite = true;   // the level was swapped by this pick's own add
			Refresh();
			ownWrite = false;

			if (!unchanged())
			{
				Say(all + ": the pictures not changed: the level changed while the picture was added");
				return kept;
			}

			texture = choice.picture.name;
		}
		else
		{
			Say(all + ": kept their pictures (no picture was picked)");
			return false;
		}

		std::vector<host::WaterSurface> made = before;
		bool changed = false;

		for (host::WaterSurface &s : made)
		{
			if (s.stockWater != stock || s.texture != texture)
			{
				s.stockWater = stock;
				s.texture = texture;
				changed = true;
			}
		}

		if (!changed)
		{
			Say(all + ": not changed (each has " + Look(made[0]) + " already)");
			return kept;
		}

		if (!WriteAll(made, all))
		{
			return kept;
		}

		OpenLevelFile *const open = LevelObjects_OpenForEdit();

		undoReady = open != nullptr;
		undoIndex = kUndoEvery;
		undoEveryBefore = before;
		undoEveryAfter = made;
		undoEveryFor = open;
		undoEveryChanges = open ? open->Changes() : 0;
		undoEveryGeneration = open ? open->Generation() : 0;
		last = "every picture";
		*written = true;
		Say(all + ": " + Look(made[0]) + " (Ctrl+Z takes it back to each one's own)");
		return kept;
	}
}

bool WaterGizmo_PickEveryPicture(std::function<void(bool written)> const &after)
{
	Refresh();

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	if (!OnPlacement() || !open || surfaces.empty() || dragging)
	{
		return false;
	}

	std::vector<host::WaterSurface> const before = surfaces;
	std::vector<WaterPictureChoice> const choices = WaterPictureGrid_Choices(kStockWords, kStockRows, LevelPictures(open->Level()));
	int32_t picked = -1;

	// the picture they all have, framed (as OpenPicturePick frames one surface's); none when they differ
	for (size_t k = 0; EveryLook(before) != "mixed" && picked < 0 && k < choices.size(); k++)
	{
		model::GamePicture const &p = choices[k].picture;
		bool const same = before[0].stockWater ? (p.group == model::GamePictureGroup::Water && p.stock == before[0].stockWater) :
			(p.group == model::GamePictureGroup::ThisLevel && _stricmp(p.name.c_str(), before[0].texture.c_str()) == 0);

		picked = same ? (int32_t)k : -1;
	}

	std::string const title = before.size() == 1 ? std::string("The one water surface's picture") : EveryWords(before.size()) + "' picture";

	// the answer's choice written const-first, as OpenPicturePick's (Snyk Code skipped a whole file with "WaterPictureChoice const &choice" there)
	WaterPictureGrid_Open(title, choices, picked, [before, after](int32_t row, const WaterPictureChoice &choice)
	{
		bool written = false;
		bool const kept = TakeEveryPicture(before, row, choice, &written);

		if (after)
		{
			after(written);
		}

		return kept;
	});
	return true;
}

std::string WaterGizmo_EveryLook()
{
	Refresh();
	return OnPlacement() ? EveryLook(surfaces) : std::string();
}

std::string WaterGizmo_CurrentWords()
{
	Refresh();

	if (!OnPlacement() || current < 0 || current >= (int32_t)surfaces.size() || SomethingElseIsCurrent())
	{
		return std::string();
	}

	return Name(current) + ": " + Look(surfaces[(size_t)current]);
}

bool WaterGizmo_CurrentNumbers(int32_t numbers[kWaterNumbers])
{
	Refresh();

	if (!OnPlacement() || current < 0 || current >= (int32_t)surfaces.size() || SomethingElseIsCurrent())
	{
		return false;
	}

	host::WaterSurface s = surfaces[(size_t)current];   // a copy, read through the one list of places (modified 2026-12-05 for the AvP port)
	int32_t *fields[kWaterNumbers];

	NumberFields(s, fields);

	for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
	{
		numbers[k] = *fields[k];
	}

	return true;
}

bool WaterGizmo_SetNumbers(int32_t const numbers[kWaterNumbers])
{
	Refresh();

	if (!OnPlacement() || current < 0 || current >= (int32_t)surfaces.size() || SomethingElseIsCurrent())
	{
		return false;
	}

	int32_t const index = current;
	host::WaterSurface const before = surfaces[(size_t)index];

	// each number set through the one list of places (modified 2026-12-05 for the AvP port)
	host::WaterSurface made = before;
	int32_t *fields[kWaterNumbers];
	bool changed = false;

	NumberFields(made, fields);

	for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
	{
		changed = changed || *fields[k] != numbers[k];
		*fields[k] = numbers[k];
	}

	if (!changed)
	{
		Say(Name(index) + ": not changed (" + FourWords(before) + ")");
		return false;
	}

	VersionAsReadBack(&made);

	std::vector<host::WaterSurface> all = surfaces;

	all[(size_t)index] = made;

	if (!WriteAll(all, Name(index)))
	{
		return false;
	}

	undoReady = true;
	undoIndex = index;
	undoBefore = before;
	undoAfter = made;
	last = "four";
	Say(Name(index) + ": " + FourWords(made) + " (Ctrl+Z takes it back)");
	return true;
}

bool WaterGizmo_EveryNumbers(std::vector<int32_t> *numbers)
{
	Refresh();
	numbers->clear();

	if (!OnPlacement() || !LevelObjects_OpenForEdit())
	{
		return false;
	}

	for (host::WaterSurface s : surfaces)   // a copy, read through the one list of places (modified 2026-12-05 for the AvP port)
	{
		int32_t *fields[kWaterNumbers];

		NumberFields(s, fields);

		for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
		{
			numbers->push_back(*fields[k]);
		}
	}

	return true;
}

bool WaterGizmo_SetEveryNumbers(int32_t const numbers[kWaterNumbers], bool const write[kWaterNumbers])
{
	Refresh();

	if (!OnPlacement() || surfaces.empty() || dragging)
	{
		return false;
	}

	std::string const all = EveryWords(surfaces.size());
	std::vector<host::WaterSurface> made = surfaces;
	bool changed = false;

	for (host::WaterSurface &s : made)
	{
		int32_t *fields[kWaterNumbers];

		NumberFields(s, fields);   // the one list of places (modified 2026-12-05 for the AvP port)

		for (size_t k = 0; k < (size_t)kWaterNumbers; k++)
		{
			if (write[k] && *fields[k] != numbers[k])
			{
				*fields[k] = numbers[k];
				changed = true;
			}
		}

		VersionAsReadBack(&s);   // as the level reads it back once written
	}

	if (!changed)
	{
		Say(all + ": not changed (each has those numbers already)");
		return false;
	}

	std::vector<host::WaterSurface> const before = surfaces;

	if (!WriteAll(made, all))
	{
		return false;
	}

	OpenLevelFile *const open = LevelObjects_OpenForEdit();

	undoReady = open != nullptr;
	undoIndex = kUndoEvery;
	undoEveryBefore = before;
	undoEveryAfter = made;
	undoEveryFor = open;
	undoEveryChanges = open ? open->Changes() : 0;
	undoEveryGeneration = open ? open->Generation() : 0;
	last = "every four";
	return true;
}

std::string WaterGizmo_CurrentName()
{
	Refresh();
	return OnPlacement() && current >= 0 && current < (int32_t)surfaces.size() && !SomethingElseIsCurrent() ? Name(current) : std::string();
}

bool WaterGizmo_CurrentDrawn(int32_t *square, int32_t *tilesX, int32_t *tilesZ, int32_t *swell, int32_t *spread, int32_t *fade)
{
	Refresh();

	host::WaterLookGameSurface held = {};

	if (!OnPlacement() || SomethingElseIsCurrent() || !HeldFor(current, &held))
	{
		return false;
	}

	*square = held.square;
	*tilesX = held.tilesX;
	*tilesZ = held.tilesZ;
	*swell = held.swellSpeed;
	*spread = held.rippleSpread;
	*fade = held.rippleFade;
	return true;
}

void WaterGizmo_ShowGrid(bool on)
{
	gridAsked = on;

	if (!on)
	{
		host::WaterLookGame_Wire(host::kWaterWireNone);   // at once: the next frame may not plan the outlines (WaterGizmo_AddOutlines)
	}
}

bool WaterGizmo_CurrentGridLines(int32_t *across, int32_t *along)
{
	Refresh();

	host::WaterLookGameSurface held = {};

	if (!OnPlacement() || SomethingElseIsCurrent() || !HeldFor(current, &held))
	{
		return false;
	}

	*across = host::WaterGizmo_GridLineCount(held.xMin, held.xMax, held.square);
	*along = host::WaterGizmo_GridLineCount(held.zMin, held.zMax, held.square);
	return true;
}

bool WaterGizmo_Edit()
{
	Refresh();

	if (!OnPlacement() || current < 0 || current >= (int32_t)surfaces.size() || SomethingElseIsCurrent())
	{
		return false;
	}

	GiveUp();
	OpenLook(current, nullptr);
	return true;
}

bool WaterGizmo_Delete()
{
	Refresh();

	if (!OnPlacement() || current < 0 || current >= (int32_t)surfaces.size() || SomethingElseIsCurrent())
	{
		return false;
	}

	GiveUp();

	int32_t const gone = current;
	std::vector<host::WaterSurface> all = surfaces;

	all.erase(all.begin() + gone);

	if (WriteAll(all, "Delete " + Name(gone)))
	{
		current = -1;
		undoReady = false;
		last = "deleted";
		Say(Name(gone) + " taken away");
	}

	return true;
}

namespace
{
	// THE FLOOR PLANE (added 2026-12-05 for the AvP port; asked for as "a plane bellow the water one (not selectable) showing the water max depth for
	// waves"): the surface's rectangle as AvPx draws it, its floor depth below it (y is down), where AvPx stops a trough. Drawn as its outline and
	// kFloorPlaneCells - 1 lines each way across it, in kWaterColourFloor: lines only, like the outlines, so it is never picked, and the game never draws
	// it. floor is the record's way (0: AvPx's 800), held as AvPx holds it (1 to 2^24)
	int32_t const kFloorPlaneCells = 8;

	// The depth it is drawn at (the floor as AvPx holds it), or 0 when it isn't drawn
	long long AddFloorPlane(host::WaterSurface const &drawnAs, int32_t floor, std::vector<host::TrackLine> *lines)
	{
		long long const depth = floor == 0 ? AvPxRules::kWaterFloorDepth :
			(floor < AvPxRules::kWaterLeastFloor ? AvPxRules::kWaterLeastFloor : (floor > AvPxRules::kWaterMostFloor ? AvPxRules::kWaterMostFloor : floor));
		long long const y = (long long)drawnAs.y + depth;
		long long const x0 = drawnAs.xMin, x1 = drawnAs.xMax, z0 = drawnAs.zMin, z1 = drawnAs.zMax;

		// a line's ends are whole numbers of 32 bits: a plane that would reach past them isn't drawn (a surface's own numbers are held within 2^24)
		if (y > 2147483647LL || y < -2147483647LL - 1 || x1 <= x0 || z1 <= z0)
		{
			return 0;
		}

		for (int32_t k = 0; k <= kFloorPlaneCells; k++)
		{
			int32_t const x = (int32_t)(x0 + (x1 - x0) * k / kFloorPlaneCells);
			int32_t const z = (int32_t)(z0 + (z1 - z0) * k / kFloorPlaneCells);
			host::TrackLine const across = { { (int32_t)x0, (int32_t)y, z }, { (int32_t)x1, (int32_t)y, z }, host::kWaterColourFloor };
			host::TrackLine const along = { { x, (int32_t)y, (int32_t)z0 }, { x, (int32_t)y, (int32_t)z1 }, host::kWaterColourFloor };

			lines->push_back(across);
			lines->push_back(along);
		}

		return depth;
	}
}

void WaterGizmo_AddOutlines(host::PickCamera const &view, std::vector<host::TrackLine> *lines)
{
	Refresh();

	for (size_t i = 0; i < surfaces.size(); i++)
	{
		bool const isCurrent = (int32_t)i == current;
		host::WaterSurface const s = dragging && (int32_t)i == dragIndex ? now : Trimmed(surfaces[i]);   // as AvPx draws it

		host::WaterGizmo_Outline(view, s, Scale(), isCurrent ? host::kWaterColourCurrent : host::kWaterColour, lines);
	}

	// THE CURRENT SURFACE'S GRID while Water Options is open (WaterGizmo_ShowGrid, and its window still the one open): AvPx draws the water's own squares
	// again as lines over it (its editor's wire, WaterLookGame_Wire; changed 2026-12-05 for the AvP port, from flat lines drawn here: "I meant the water
	// geometry textured with wireframe lines, not just a grid drawn on top of the water"), in the squares AvPx holds for it (bigger than the record's quad
	// size where the level's water together needed fewer tiles), so its lines move with the waves and rings. Asked for here, each frame the outlines are
	// planned, and taken back here, or at once when the window closes (WaterGizmo_ShowGrid).
	// watergrid (added 2026-12-04 for the AvP port): "square S lines X by Z" (the squares AvPx draws it in: its lines at x places and at z places, where the
	// water is flat), "off" when it isn't asked for or there is no surface, or why there is none ("none: ..."). The state line's waterwire says what AvPx's
	// wire drew (water_look.cpp). It is said here, not with the other fields (WaterGizmo_StateLine), because the editor plans these outlines with its panels
	// BEFORE WaterGizmo_Frame in each frame: a word kept for later would be the frame's before. A frame that doesn't come here (another screen) has no
	// watergrid.
	// With NO surface selected (Water Options then sets every surface: added 2026-12-04 for the AvP port), EVERY surface's wire is drawn, and watergrid says
	// each: "all: 1 square S lines X by Z | 2 ...".
	// THE SELECTED SURFACE'S WIRE with the window closed too (added 2026-12-05 for the AvP port; asked for as "clicking the water surface selects it and
	// displays the wireframe"): a surface selected on Object Placement, with the water shown, has AvPx's wire drawn on it, however it was selected (a
	// click on its water, its outline or its cross). Leaving Object Placement takes it back (WaterGizmo_Frame)
	bool const windowGrid = gridAsked && host::Dialogs_IsOpen();
	bool const oneCurrent = current >= 0 && current < (int32_t)surfaces.size() && !SomethingElseIsCurrent();
	bool const selectionWire = !windowGrid && oneCurrent && host::WaterLook_Shown() && OnPlacement();

	wireForSelection = selectionWire;

	if ((!windowGrid && !selectionWire) || surfaces.empty())
	{
		host::WaterLookGame_Wire(host::kWaterWireNone);
		StateLine_Add("watergrid", "off");
		StateLine_Add("waterfloorplane", "off");
		return;
	}

	// THE FLOOR PLANE under each surface whose wire is drawn (AddFloorPlane): its floor as the level holds it, or, while Water Options is open, as its Floor
	// box holds it (WaterOptions_TypedFloor: the plane follows the number as it is typed, before Apply). Added 2026-12-05 for the AvP port.
	// waterfloorplane: each plane drawn, "<surface from 1>@<depth> mm" ("typed " first while it follows the box), "|" between; "off" with none
	int32_t typedFloor = 0;
	bool const typed = windowGrid && WaterOptions_TypedFloor(&typedFloor);
	std::string planes;
	auto const floorOf = [&](size_t i)
	{
		host::WaterSurface const drawnAs = dragging && (int32_t)i == dragIndex ? now : Trimmed(surfaces[i]);   // as AvPx draws it, as its outline is
		long long const depth = AddFloorPlane(drawnAs, typed ? typedFloor : surfaces[i].floorDepth, lines);

		if (depth != 0)
		{
			planes += (planes.empty() ? "" : "|") + std::to_string((long long)i + 1) + "@" + std::to_string(depth) + " mm";
		}
	};
	auto const sayPlanes = [&]()
	{
		StateLine_Add("waterfloorplane", planes.empty() ? std::string("off") : (typed ? "typed " : "") + planes);
	};

	// one surface's grid, in words; at: AvPx's own index of it, or kWaterWireNone when it doesn't draw it
	auto const grid = [&](int32_t index, int32_t *at)
	{
		host::WaterLookGameSurface held = {};

		*at = host::kWaterWireNone;

		if (!HeldFor(index, &held, at))
		{
			return std::string("none: AvPx doesn't draw it");
		}

		int32_t const across = host::WaterGizmo_GridLineCount(held.xMin, held.xMax, held.square);
		int32_t const along = host::WaterGizmo_GridLineCount(held.zMin, held.zMax, held.square);

		if (across == 0 || along == 0 || (int64_t)across + along > (int64_t)host::kWaterGridMostLines)
		{
			return "none: squares of " + std::to_string((long long)held.square) + " give no line, or more than " +
				std::to_string((long long)host::kWaterGridMostLines) + " lines";
		}

		return "square " + std::to_string((long long)held.square) + " lines " + std::to_string((long long)across) + " by " + std::to_string((long long)along);
	};

	if (oneCurrent)
	{
		int32_t at = host::kWaterWireNone;
		std::string const words = grid(current, &at);

		host::WaterLookGame_Wire(at);   // AvPx's wire on it alone (none when AvPx doesn't draw it)
		StateLine_Add("watergrid", words);
		floorOf((size_t)current);
		sayPlanes();
		return;
	}

	host::WaterLookGame_Wire(host::kWaterWireEvery);

	for (size_t i = 0; i < surfaces.size(); i++)
	{
		floorOf(i);
	}

	sayPlanes();

	std::string every = "all:";

	for (size_t i = 0; i < surfaces.size(); i++)
	{
		int32_t at = host::kWaterWireNone;

		every += (i == 0 ? " " : " | ") + std::to_string((long long)i + 1) + " " + grid((int32_t)i, &at);
	}

	StateLine_Add("watergrid", every);
}

void WaterGizmo_Frame(int32_t viewWidth, int32_t viewHeight)
{
	frameWidth = viewWidth;
	frameHeight = viewHeight;
	frameCalled = true;
	shown = false;
	Refresh();

	// a level read with a surface past its box: trimmed IN THE RECORD, as AvPx cuts it (the owner: "open and save map and it'll fix it"), once for each read, on
	// EVERY screen (he may open it and Save from the hub); a Save then keeps it
	OpenLevelFile *const level = LevelObjects_OpenForEdit();

	// AvPx=0 (avpx_switch.h): nothing is trimmed, so a save keeps the level's AVPXDATA byte for byte (AvPx cuts the surface itself as it loads)
	if (host::AvPx_Shown() && !dragging && level && level->Level() && (trimmedFor != level || trimmedGeneration != level->Generation()) && !surfaces.empty())
	{
		int32_t lo[3], hi[3];

		if (LevelView_LevelBox(lo, hi))
		{
			trimmedFor = level;
			trimmedGeneration = level->Generation();

			std::vector<host::WaterSurface> all = surfaces;
			std::string which;

			for (size_t i = 0; i < all.size(); i++)
			{
				bool cut = false;

				all[i] = Trimmed(all[i], &cut);
				which += cut ? (which.empty() ? "" : ", ") + std::to_string((long long)i + 1) : std::string();
			}

			if (!which.empty() && WriteAll(all, "Trimming the water to the level's edge"))
			{
				trimmedGeneration = level->Generation();   // its own swap: checked already
				last = "trimmed";
				Say("Water surface " + which + " trimmed to the level's edge (x " + std::to_string((long long)lo[0]) + ".." + std::to_string((long long)hi[0]) + ", z " +
					std::to_string((long long)lo[2]) + ".." + std::to_string((long long)hi[2]) + "), as AvPx draws it: Save keeps it");
			}
		}
	}

	if (!OnPlacement() || !host::AvPx_Shown())   // AvPx=0: no gizmo anywhere (avpx_switch.h)
	{
		GiveUp();
		haveCamera = false;
		hover = host::WaterHandle::None;

		// the selected surface's wire is Object Placement's (WaterGizmo_AddOutlines): taken back on any other screen (added 2026-12-05 for the AvP port)
		if (wireForSelection)
		{
			host::WaterLookGame_Wire(host::kWaterWireNone);
			wireForSelection = false;
		}

		return;   // Drake's frame, before this one, has set the overlay's lines
	}

	Refresh();
	haveCamera = PickGame_Camera(viewWidth, viewHeight, &camera);

	if (current >= 0 && SomethingElseIsCurrent())
	{
		GiveUp();
		current = -1;   // a pick of something else, or a special object made current: no surface is
	}

	if (!Usable() || !haveCamera || current < 0 || current >= (int32_t)surfaces.size())
	{
		if (!Usable())
		{
			GiveUp();
		}

		hover = host::WaterHandle::None;
		return;
	}

	surface = dragging ? now : Trimmed(surfaces[(size_t)current]);

	double middle[3];

	// at its middle, or, for a surface too big to see whole, where the view's centre line meets it (water_surface_gizmo.h WaterGizmo_Anchor)
	if (!host::WaterGizmo_Anchor(camera, surface, Scale(), middle))
	{
		host::WaterGizmo_Middle(surface, Scale(), middle);
	}

	int32_t place[3] = { 0, 0, 0 };
	bool const placed = host::PickRay_Whole(middle[0] + 0.5, &place[0]) && host::PickRay_Whole(middle[1] + 0.5, &place[1]) && host::PickRay_Whole(middle[2] + 0.5, &place[2]);   // the one rule (Tao 1)

	shown = placed && host::Gizmo_Frame(camera, place, nullptr, false, &frame);

	if (!shown)
	{
		hover = host::WaterHandle::None;
		return;
	}

	hover = dragging ? handle : (pointerX >= 0 ? host::WaterGizmo_Hit(camera, frame, surface, Scale(), pointerX, pointerY) : host::WaterHandle::None);

	std::vector<host::TrackLine> lines;

	host::WaterGizmo_Lines(camera, frame, surface, Scale(), hover, &lines);
	host::WorldOverlay_Extra(lines);
	sent = lines;
}

void WaterGizmo_AfterEyes()
{
	// the frame's camera is in now (level_view.h LevelView_SetAfterEyes): Drake's gizmo has just been made again from it (GizmoScreen_AfterEyes), and with
	// nothing of its own current it sent no lines, which took this gizmo's away (the owner on Derelict, 11-29: "the corner diamonds don't show"). So this one is
	// made again after it, from the same camera, as Drake's is (and so drawn with the camera the frame is drawn from)
	if (frameCalled)
	{
		WaterGizmo_Frame(frameWidth, frameHeight);
	}
}

namespace
{
	// The surface at index made the current one by a click, and the status line says so (a click on its cross or outline, PickSurface; or a double click
	// on the water itself, WaterGizmo_DoubleClickTakesWater). Its wire then shows (WaterGizmo_AddOutlines). (Made one place 2026-12-05 for the AvP port.)
	void Select(int32_t index)
	{
		MakeCurrent(index);
		Say(Name(index) + " selected (" + Words(surfaces[(size_t)index]) + "): drag its corners and sides to size it, its arrows to move it; AvPx only");
	}

	// The surface a click at (x, y) makes current: the nearest within kWaterPickPixels of its cross (outline false), or within kWaterEdgePickPixels of any part of
	// its OUTLINE, its four sides
	// and corners (outline true: the owner, "selecting a large water volume is impossible, I can't even see the center"), each as AvPx draws it. Made current, with
	// its words, and true; false when no surface is that near
	bool PickSurface(int32_t x, int32_t y, bool outline)
	{
		int32_t best = -1;
		double bestPixels = (outline ? host::kWaterEdgePickPixels : host::kWaterPickPixels) + 1e-9;   // the owner's 2 px for an edge; the cross's 10

		for (size_t i = 0; i < surfaces.size(); i++)
		{
			double px = 0.0, py = 0.0;
			host::WaterSurface const drawnAs = Trimmed(surfaces[i]);   // as AvPx draws it
			double const pixels = outline ? host::WaterGizmo_OutlineDistance(camera, drawnAs, Scale(), x, y) :
				(host::WaterGizmo_MiddlePixel(camera, drawnAs, Scale(), &px, &py) ? sqrt((px - x) * (px - x) + (py - y) * (py - y)) : 1e30);

			if (pixels < bestPixels)
			{
				bestPixels = pixels;
				best = (int32_t)i;
			}
		}

		if (best < 0)
		{
			return false;
		}

		Select(best);
		return true;
	}

	// The water a click at (x, y) meets (added 2026-12-05 for the AvP port): of the surfaces AvPx draws, the one whose flat plane the line from the eye
	// through that pixel meets nearest, inside its box as AvPx draws it (Trimmed). Its number, with *away its distance from the eye in millimetres; -1 when
	// the line meets none (WaterGizmo_OnPlane says when a line meets no plane: nearly flat to it, behind the eye, or past the level's reach).
	int32_t WaterUnder(host::PickCamera const &view, int32_t x, int32_t y, double *away)
	{
		int32_t best = -1;

		for (size_t i = 0; i < surfaces.size(); i++)
		{
			host::WaterLookGameSurface held = {};
			host::WaterSurface const t = Trimmed(surfaces[i]);
			double at[3] = { 0.0, 0.0, 0.0 };

			if (!HeldFor((int32_t)i, &held) || !host::WaterGizmo_OnPlane(view, (double)t.y * Scale(), x, y, at) ||
				!(at[0] >= (double)t.xMin * Scale() && at[0] <= (double)t.xMax * Scale() && at[2] >= (double)t.zMin * Scale() && at[2] <= (double)t.zMax * Scale()))
			{
				continue;
			}

			double const dx = at[0] - (double)view.place[0], dy = at[1] - (double)view.place[1], dz = at[2] - (double)view.place[2];
			double const d = sqrt(dx * dx + dy * dy + dz * dz);

			if (best < 0 || d < *away)
			{
				best = (int32_t)i;
				*away = d;
			}
		}

		return best;
	}
}

bool WaterGizmo_Press(int32_t x, int32_t y)
{
	if (!OnPlacement() || !Usable() || !haveCamera || dragging)
	{
		return false;
	}

	if (shown)
	{
		host::WaterHandle const hit = host::WaterGizmo_Hit(camera, frame, surface, Scale(), x, y);

		if (hit != host::WaterHandle::None)
		{
			int const edge = host::WaterGizmo_EdgeOf(hit), corner = host::WaterGizmo_CornerOf(hit), axis = host::WaterGizmo_ArrowAxis(hit);
			host::GizmoFrame along = frame;
			bool started = false;

			if (hit == host::WaterHandle::Ball || corner >= 0)
			{
				started = host::WaterGizmo_OnPlane(camera, (double)surface.y * Scale(), x, y, startPlane);   // across the plane
			}
			else
			{
				int const on = edge >= 0 ? (edge < 2 ? 0 : 2) : axis;

				if (edge >= 0)
				{
					host::WaterGizmo_EdgePoint(surface, Scale(), edge, along.centre);   // an edge is dragged along its axis through its own middle
				}

				started = on >= 0 && host::Gizmo_AlongAxis(camera, along, on, x, y, &startAlong);
			}

			if (!started)
			{
				return false;   // the mouse's line meets that axis or plane at no usable place: the press goes on as a pick
			}

			handle = hit;
			dragCamera = camera;
			dragFrame = along;
			start = now = surface;
			dragIndex = current;
			dragging = true;
			Say(Name(dragIndex) + ": dragging its " + host::WaterGizmo_HandleName(handle) + " (let go to keep it, Esc puts it back, Shift snaps to 100)");
			return true;
		}
	}

	// a click on a surface's cross makes it the current one (its outline is WaterGizmo_PressOutline's, after every gizmo); never while a window is open over
	// the view (Water Options writes the surface it was opened for: a pick would change which one)
	return !ADialogIsOpen() && PickSurface(x, y, false);
}

bool WaterGizmo_PressOutline(int32_t x, int32_t y)
{
	// AFTER the gizmos (Vasquez's MUST on b4cdb20f): a handle of what is selected always wins over a water line that passes within reach of it
	// (and no pick while a window is open over the view: WaterGizmo_Press says why)
	if (!OnPlacement() || !Usable() || !haveCamera || dragging || ADialogIsOpen())
	{
		return false;
	}

	return PickSurface(x, y, true);
}

bool WaterGizmo_Pointer(int32_t x, int32_t y, bool shift)
{
	pointerX = x;
	pointerY = y;

	if (!dragging)
	{
		return false;
	}

	int const edge = host::WaterGizmo_EdgeOf(handle), corner = host::WaterGizmo_CornerOf(handle), axis = host::WaterGizmo_ArrowAxis(handle);
	host::WaterSurface made;
	bool usable = false;

	// THE CENTRE BALL OVER THE LEVEL (the owner, 2026-12-01; water_surface_gizmo.h WaterGizmo_SnapHeight): over a module's floor the surface takes that floor's
	// height under the mouse + kWaterSnapAbove (1 m, a crouched marine's eye), its middle over the spot the mouse is on (that spot's x and z, the grab's own offset kept); over anything else it keeps the
	// height it has now (the last one snapped), moving flat, following the mouse on the plane at that height. (Over a floor the plane isn't used: with the eye
	// less than kWaterSnapAbove above the floor the plane is above the eye, which the mouse's line meets behind it, and the drag moved nothing: acceptance-water-look's
	// first run on this change, on his Stranded)
	int32_t height = now.y;
	bool snapped = false, heldInLevel = false;
	double spot[3] = { 0.0, 0.0, 0.0 };

	if (handle == host::WaterHandle::Ball)
	{
		host::PickReport const under = PickGame_AtClick(x, y, frameWidth, frameHeight);
		int32_t lo[3] = { 0, 0, 0 }, hi[3] = { 0, 0, 0 };
		bool const haveBox = LevelView_LevelBox(lo, hi);
		double const eye[3] = { (double)dragCamera.place[0], (double)dragCamera.place[1], (double)dragCamera.place[2] };

		snapped = under.hasHit && host::WaterGizmo_SnapHeight(under.found == host::PickFound::Module, under.hitPoint, under.hitNormal, eye, haveBox, lo[1], hi[1],
			&height, &heldInLevel);

		for (int i = 0; i < 3; i++)
		{
			spot[i] = (double)under.hitPoint[i];
		}
	}

	if (handle == host::WaterHandle::Ball || corner >= 0)
	{
		double point[3] = { spot[0], spot[1], spot[2] };
		double const planeY = (double)(handle == host::WaterHandle::Ball ? height : start.y) * Scale();

		if (!snapped && !host::WaterGizmo_OnPlane(dragCamera, planeY, x, y, point))
		{
			return true;   // nowhere on the plane: the surface stays as it is
		}

		int32_t const byX = host::WaterGizmo_FileStep(point[0] - startPlane[0], Scale()), byZ = host::WaterGizmo_FileStep(point[2] - startPlane[2], Scale());

		if (corner >= 0)
		{
			usable = host::WaterSurface_CornerMoved(start, corner, byX, byZ, shift, &made);
		}
		else
		{
			host::WaterSurface across;

			usable = host::WaterSurface_Moved(start, 0, byX, shift, &across) && host::WaterSurface_Moved(across, 2, byZ, shift, &made);

			if (usable)
			{
				made.y = height;   // the floor's + kWaterSnapAbove, or the height it had
			}
		}
	}
	else
	{
		int const on = edge >= 0 ? (edge < 2 ? 0 : 2) : axis;
		double along = 0.0;

		if (on < 0 || !host::Gizmo_AlongAxis(dragCamera, dragFrame, on, x, y, &along))
		{
			return true;   // nowhere on the axis: the surface stays as it is
		}

		int32_t const by = host::WaterGizmo_FileStep(along - startAlong, Scale());

		usable = edge >= 0 ? host::WaterSurface_EdgeMoved(start, edge, by, shift, &made) : host::WaterSurface_Moved(start, axis, by, shift, &made);
	}

	bool atEdge = false;

	if (usable)
	{
		bool cut = false;
		host::WaterSurface const inside = Trimmed(made, &cut);

		// a side or a corner stops at the level's edge; a whole move that would cross it stays where it last was inside (its size kept)
		if (!cut || edge >= 0 || corner >= 0)
		{
			now = inside;   // the 3D view draws it as it goes (WaterGizmo_AddOutlines, the gizmo's frame): nothing written yet
		}

		atEdge = cut;
	}

	Say(Name(dragIndex) + ": " + WhatWasDone(handle, start, now) + (atEdge ? ", stopped at the level's edge" : "") +
		(snapped ? ", on the floor under the mouse + " + SnapWords() + (heldInLevel ? ", held inside the level" : "") : std::string()) +
		" (let go to keep it, Esc puts it back)");
	return true;
}

bool WaterGizmo_Release()
{
	if (!dragging)
	{
		return false;
	}

	dragging = false;

	if (Same(start, now))
	{
		Say(Name(dragIndex) + ": not changed");
		return true;
	}

	Refresh();

	if (dragIndex < 0 || dragIndex >= (int32_t)surfaces.size() || !Same(surfaces[(size_t)dragIndex], start))
	{
		Say(Name(dragIndex) + ": not written: the level's water changed during the drag");
		return true;
	}

	std::vector<host::WaterSurface> all = surfaces;
	std::string const what = WhatWasDone(handle, start, now);

	all[(size_t)dragIndex] = now;

	if (WriteAll(all, Name(dragIndex)))
	{
		undoReady = true;
		undoIndex = dragIndex;
		undoBefore = start;
		undoAfter = now;
		last = host::WaterGizmo_HandleName(handle);
		Say(Name(dragIndex) + ": " + what + " (Ctrl+Z takes it back)");
	}

	return true;
}

void WaterGizmo_ButtonUp()
{
	if (dragging)
	{
		WaterGizmo_Release();   // as a release: written where it was last shown
	}
}

void WaterGizmo_ViewPress(int32_t x, int32_t y, uint32_t time)
{
	// Windows' own double click: the second press within its double-click time of the first, and inside its double-click box (that size, centred on the
	// first press), in the editor's own pixels as the presses are. A third press starts again, as in Windows
	uint32_t rule = 0;
	int ruleWidth = 0, ruleHeight = 0;

	EditorWindow_DoubleClickRule(&rule, &ruleWidth, &ruleHeight);

	int32_t const boxX = host::TextScale_ToOwn((int32_t)ruleWidth) / 2;
	int32_t const boxY = host::TextScale_ToOwn((int32_t)ruleHeight) / 2;

	lastWasDouble = havePress && (uint32_t)(time - pressTime) <= rule && abs(x - pressX) <= boxX && abs(y - pressY) <= boxY;
	havePress = !lastWasDouble;
	pressX = x;
	pressY = y;
	pressTime = time;
}

void WaterGizmo_PickPressed()
{
	pickIsDouble = lastWasDouble;
}

bool WaterGizmo_DoubleClickTakesWater(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight, bool pickMet, int32_t const pickHit[3], bool haveObject,
	int32_t const objectCentre[3], double objectPixels)
{
	host::PickCamera view = {};
	double waterAway = -1.0;
	bool const isDouble = pickIsDouble;

	pickIsDouble = false;

	// a single click is the pick's, as it always was (and the water's dip, water_look.h)
	if (!isDouble)
	{
		clickWords = "single click: the pick's";
		return false;
	}

	// Object Placement's own 3D view, in none of its modal states, with no window open over it, and the water shown: with it hidden, nothing changes
	if (!OnPlacement() || !Usable() || ADialogIsOpen() || !host::WaterLook_Shown() || !PickGame_Camera(viewWidth, viewHeight, &view))
	{
		clickWords = "double click: the pick's: the water can't be selected here now";
		return false;
	}

	Refresh();

	int32_t const water = WaterUnder(view, x, y, &waterAway);

	if (water < 0)
	{
		clickWords = "double click: the pick's: no water under it";
		return false;
	}

	// how far a place is from the eye, in millimetres
	auto const away = [&view](int32_t const p[3])
	{
		double const dx = (double)p[0] - (double)view.place[0], dy = (double)p[1] - (double)view.place[1], dz = (double)p[2] - (double)view.place[2];

		return sqrt(dx * dx + dy * dy + dz * dz);
	};

	if (!host::WaterGizmo_ClickIsTheWaters(waterAway, pickMet, pickMet ? away(pickHit) : 0.0, haveObject, objectPixels, haveObject ? away(objectCentre) : 0.0))
	{
		clickWords = "double click: the pick's: something is nearer than water " + std::to_string((long long)water + 1);
		return false;
	}

	Select(water);
	clickWords = "double click: selected " + std::to_string((long long)water + 1);
	return true;
}

bool WaterGizmo_Key(unsigned key, bool shift, bool ctrl)
{
	(void)shift;

	if (key == kKeyEscape && dragging)
	{
		GiveUp();
		Say(Name(dragIndex) + ": the drag was given up; the surface is where it was");
		return true;
	}

	// Ctrl+Z after Water Options' write to every surface: taken back whole while it is still the level's last edit (another edit since has its own Ctrl+Z:
	// the key goes on to it)
	if (key == 'Z' && ctrl && undoReady && undoIndex == kUndoEvery && !dragging && Usable())
	{
		OpenLevelFile *const open = LevelObjects_OpenForEdit();
		std::string const all = EveryWords(undoEveryBefore.size());

		if (!open || open != undoEveryFor || open->Changes() != undoEveryChanges || open->Generation() != undoEveryGeneration)
		{
			undoReady = false;
			return false;
		}

		Refresh();

		bool still = surfaces.size() == undoEveryAfter.size();

		for (size_t i = 0; still && i < surfaces.size(); i++)
		{
			still = Same(surfaces[i], undoEveryAfter[i]);
		}

		if (!still)
		{
			undoReady = false;
			Say(all + ": the last edit was not taken back: the water has changed since");
			return true;
		}

		if (WriteAll(undoEveryBefore, all + ": taking the last edit back"))
		{
			undoReady = false;
			last = "undone";
			Say(all + ": the last edit taken back");
		}

		return true;
	}

	if (key == 'Z' && ctrl && undoReady && shown && !dragging && current == undoIndex)
	{
		Refresh();

		if (undoIndex < 0 || undoIndex >= (int32_t)surfaces.size() || !Same(surfaces[(size_t)undoIndex], undoAfter))
		{
			undoReady = false;
			Say(Name(undoIndex) + ": the last edit was not taken back: the surface has changed since");
			return true;
		}

		std::vector<host::WaterSurface> all = surfaces;

		all[(size_t)undoIndex] = undoBefore;

		if (WriteAll(all, Name(undoIndex) + ": taking the last edit back"))
		{
			undoReady = false;
			last = "undone";
			Say(Name(undoIndex) + ": the last edit taken back (" + Words(undoBefore) + ")");
		}

		return true;
	}

	return false;
}

void WaterGizmo_StateLine()
{
	Refresh();

	// water: how many surfaces and each one's numbers as the level holds them ("2 | x0 z0 x1 z1 y | ..."), then the words of the read (each record kept as it is, or why
	// the water can't be changed): a scenario remembers it before a save and finds it the same after the level is opened again
	auto const numbers = [](host::WaterSurface const &s)
	{
		return std::to_string((long long)s.xMin) + " " + std::to_string((long long)s.zMin) + " " + std::to_string((long long)s.xMax) + " " + std::to_string((long long)s.zMax) +
			" " + std::to_string((long long)s.y);
	};
	std::string read = std::to_string((long long)surfaces.size());

	for (host::WaterSurface const &s : surfaces)
	{
		read += " | " + numbers(s);
	}

	if (lastReadResult != host::WaterResult::Done && lastReadResult != host::WaterResult::NothingOpen)
	{
		read += " (" + std::string(host::WaterWords(lastReadResult)) + (lastRead.damage.empty() ? "" : ": " + lastRead.damage) + ")";
	}

	for (std::string const &kept : lastRead.kept)
	{
		read += "; " + kept;
	}

	StateLine_Add("water", read);
	StateLine_Add("watercurrent", current >= 0 && current < (int32_t)surfaces.size() ? std::to_string((long long)current + 1) + ": " + numbers(surfaces[(size_t)current]) :
		std::string());
	StateLine_Add("watergizmo", !shown ? "off" : (dragging ? std::string("dragging ") + host::WaterGizmo_HandleName(handle) : std::string(host::WaterGizmo_HandleName(hover))));
	StateLine_Add("waterlast", last);
	StateLine_Add("waterclick", clickWords);   // what the last click on Object Placement did about the water (added 2026-12-05 for the AvP port)
	// waterfours (added 2026-12-04 for the AvP port): EVERY surface's four as the level holds them, in its order, "|" between surfaces ("" for none)
	{
		std::string fours;

		for (size_t i = 0; i < surfaces.size(); i++)
		{
			fours += (i == 0 ? "" : "|") + std::to_string((long long)surfaces[i].quadSize) + " " + std::to_string((long long)surfaces[i].rippleSpread) + " " +
				std::to_string((long long)surfaces[i].rippleFade) + " " + std::to_string((long long)surfaces[i].swellSpeed);
		}

		StateLine_Add("waterfours", fours);
	}
	// waterheights (added 2026-12-04 for the AvP port): EVERY surface's height (AVPXWATR version 3's) as the level holds it, 0 for stock's, "|" between
	{
		std::string heights;

		for (size_t i = 0; i < surfaces.size(); i++)
		{
			heights += (i == 0 ? "" : "|") + std::to_string((long long)surfaces[i].height);
		}

		StateLine_Add("waterheights", heights);
	}
	// waterfloors (added 2026-12-05 for the AvP port): EVERY surface's floor depth (AVPXWATR layout 4's) as the level holds it, 0 for AvPx's 800, "|" between
	{
		std::string floors;

		for (size_t i = 0; i < surfaces.size(); i++)
		{
			floors += (i == 0 ? "" : "|") + std::to_string((long long)surfaces[i].floorDepth);
		}

		StateLine_Add("waterfloors", floors);
	}
	// watershapes (added 2026-12-05 for the AvP port): EVERY surface's sharpness and ring edge (AVPXWATR layout 5's) as the level holds them, "S/E" (0 for
	// 100% and none), "|" between
	{
		std::string shapes;

		for (size_t i = 0; i < surfaces.size(); i++)
		{
			shapes += (i == 0 ? "" : "|") + std::to_string((long long)surfaces[i].sharpness) + "/" + std::to_string((long long)surfaces[i].ringEdge);
		}

		StateLine_Add("watershapes", shapes);
	}
	// waterfour (added 2026-12-04 for the AvP port): the current surface's four as the level holds them, and the version its record is written as
	StateLine_Add("waterfour", current >= 0 && current < (int32_t)surfaces.size() ? std::to_string((long long)surfaces[(size_t)current].quadSize) + " " +
		std::to_string((long long)surfaces[(size_t)current].rippleSpread) + " " + std::to_string((long long)surfaces[(size_t)current].rippleFade) + " " +
		std::to_string((long long)surfaces[(size_t)current].swellSpeed) + " version " + std::to_string((long long)host::WaterSurface_WrittenVersion(surfaces[(size_t)current])) :
		std::string());
	{
		int32_t lo[3], hi[3];

		StateLine_Add("waterbox", LevelView_LevelBox(lo, hi) ? "x " + std::to_string((long long)lo[0]) + ".." + std::to_string((long long)hi[0]) + " z " +
			std::to_string((long long)lo[2]) + ".." + std::to_string((long long)hi[2]) : std::string("none"));   // the level's box, as AvPx works it out
	}
	// waterdrawn: what the 3D view really holds of the gizmo, not what this file thinks it sent: "yes" while the overlay's extra lines are the gizmo's, "no" when
	// something sent other lines after them, "off" while no gizmo shows
	StateLine_Add("waterdrawn", !shown ? "off" : (!sent.empty() && host::WorldOverlay_ExtraIs(sent) ? "yes" : "no"));

	std::string points;

	if (shown && !dragging)
	{
		host::WaterHandle const handles[12] = { host::WaterHandle::Ball, host::WaterHandle::MoveX, host::WaterHandle::MoveY, host::WaterHandle::MoveZ, host::WaterHandle::MinX,
			host::WaterHandle::MaxX, host::WaterHandle::MinZ, host::WaterHandle::MaxZ, host::WaterHandle::CornerLowXLowZ, host::WaterHandle::CornerHighXLowZ,
			host::WaterHandle::CornerLowXHighZ, host::WaterHandle::CornerHighXHighZ };

		for (host::WaterHandle const h : handles)
		{
			std::string const one = GrabPoint(h);

			if (!one.empty())
			{
				points += (points.empty() ? "" : "|") + one;
			}
		}
	}

	// and each OTHER surface's cross, where a click makes it current: "pick <n> x y" in the window's pixels (Vasquez's SHOULD 2: drag-gizmo pick <n> 0 0 presses it)
	if (haveCamera && OnPlacement() && !dragging)
	{
		for (size_t i = 0; i < surfaces.size(); i++)
		{
			double middle[3], px = 0.0, py = 0.0;
			int32_t wx = 0, wy = 0;

			host::WaterGizmo_Middle(Trimmed(surfaces[i]), Scale(), middle);

			double ex = 0.0, ey = 0.0, dx = 1.0, dy = 0.0;

			// the outline too, where a click makes it current: "edge <n> x y" (a big surface's middle is often off the view), and the points 1 and 5 pixels off it,
			// across the side ("edge1 <n>", "edge5 <n>": the owner's 2 px band, one inside it and one past it)
			if ((int32_t)i != current && host::WaterGizmo_OutlinePixel(camera, Trimmed(surfaces[i]), Scale(), &ex, &ey, &dx, &dy))
			{
				char const *const names[3] = { "edge ", "edge1 ", "edge5 " };
				double const off[3] = { 0.0, 1.0, 5.0 };

				for (int k = 0; k < 3; k++)
				{
					// the view's pixel off the side, as a whole pixel the press is given (floor), turned into the window's
					int32_t ox = 0, oy = 0;

					if (!host::PickRay_Whole(ex - dy * off[k] + 0.5, &ox) || !host::PickRay_Whole(ey + dx * off[k] + 0.5, &oy))   // the one rule (Tao 1)
					{
						continue;
					}

					points += (points.empty() ? "" : "|") + std::string(names[k]) + std::to_string((long long)i + 1) + " " +
						std::to_string((long long)host::TextScale_ToWindow(ox)) + " " + std::to_string((long long)host::TextScale_ToWindow(oy));
				}
			}

			if ((int32_t)i != current && WindowPixel(middle, &wx, &wy, &px, &py))
			{
				points += (points.empty() ? "" : "|") + std::string("pick ") + std::to_string((long long)i + 1) + " " + std::to_string((long long)wx) + " " +
					std::to_string((long long)wy);
			}
		}
	}

	StateLine_Add("waterpoints", points);

}
