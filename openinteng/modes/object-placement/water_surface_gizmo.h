// water_surface_gizmo.h: THE WATER SURFACE'S GIZMO, its sums with no window (the owner, 2026-11-29: "editable with mouse/easy to resize so people can place them in
// pools ... as big as I want"; "world-aligned only"). Written 2026-11-29 by Melanikus (Dietrich) for AVP_OpenInteng, after Frost's waypoint-box gizmo
// (waypoint_box_gizmo.h). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The current surface (avpx_water.h: a flat rectangle in x and z at a height y) gets Drake's gizmo (gizmo.h: its three arrows and its centre ball, no rings: a
// surface is never turned) and EIGHT HANDLES on its own plane:
//   - the ARROWS move the whole surface along x or z, and along y (its height);
//   - the CENTRE BALL, dragged, slides the whole surface across its own plane (x and z at once), following the mouse where its line meets that plane;
//   - an EDGE HANDLE (the middle of a side, a diamond in its axis's colour) moves that side along its axis;
//   - a CORNER HANDLE (a white square) moves its two sides at once, following the mouse on the surface's plane.
// A side never comes nearer the other than kWaterSmallestSide, and every number stays within kWaterMostPlace (as far as a level reaches, the only limit on its
// size). SHIFT snaps: a moved side to a whole kWaterSnap of the surface's units, a moved surface by whole kWaterSnaps.
// THE NUMBERS: the sums take a scale, the world's millimetres in one of the surface's units: a drag is measured in the world and turned into the surface's units
// (WaterGizmo_FileStep). AVPXWATR holds the world's millimetres themselves, so water_gizmo.cpp gives 1.
// HOSTILE NUMBERS: a surface comes from a level anyone can make, the pointer from the window. Every sum is done in 64 bits on numbers held within kWaterMostPlace; a
// mouse line nearly flat to the plane, or meeting it behind the camera, makes no drag (no division by about 0); an edit that would make no usable surface is refused.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "gizmo.h"
#include "pick_ray.h"
#include "track_view.h"
#include "avpx_water.h"     // WaterSurface (AVPXWATR v1: Drake's AvPx data, 815b7255)

namespace host
{
	enum class WaterHandle : uint8_t
	{
		None,
		MoveX,
		MoveY,
		MoveZ,
		Ball,          // dragged: across the plane
		MinX,          // the edges: the side at the lowest x, the highest x, the lowest z, the highest z
		MaxX,
		MinZ,
		MaxZ,
		CornerLowXLowZ,    // the corners: bit 0 of (handle - CornerLowXLowZ) is the highest x, bit 1 the highest z
		CornerHighXLowZ,
		CornerLowXHighZ,
		CornerHighXHighZ,
	};

	int32_t const kWaterSmallestSide = 100;  // the shortest side the mouse leaves a surface (millimetres): the handles' own rule, not AvPx's (min below max)
	double const kWaterEdgePixels = 7.0;      // an edge handle's diamond on the screen, and how near the pointer must be to its middle
	double const kWaterCornerPixels = 8.0;    // a corner handle's square, the same
	double const kWaterPickPixels = 10.0;     // how near a click must be to a surface's middle to make it the current one
	double const kWaterEdgePickPixels = 2.0;  // how near to its OUTLINE (the owner, 11-29, of a click on an object and a water edge both: "within 2 pixels"; farther,
	                                          // the click is the normal picks')
	int32_t const kWaterSnap = 100;           // Shift's step (the surface's units)
	uint32_t const kWaterColour = 0xFF40C0FFu;           // a surface's outline (ours: light blue)
	uint32_t const kWaterColourCurrent = 0xFFA0F0FFu;    // the current surface's, brighter
	uint32_t const kWaterColourFloor = 0xFFE09040u;      // a surface's FLOOR plane under it (ours: amber, apart from the water's blues and AvPx's black wire;
	                                                     // added 2026-12-05 for the AvP port)
	uint32_t const kWaterColourCorner = 0xFFFFFFFFu;     // a corner handle

	// "none", "move x", "move y", "move z", "centre ball", "min x", "max x", "min z", "max z", "corner lowx-lowz", "corner highx-lowz", "corner lowx-highz",
	// "corner highx-highz": two words each, for the state line and the harness's drag-gizmo
	char const *WaterGizmo_HandleName(WaterHandle handle);

	// The edge of a handle (0 min x, 1 max x, 2 min z, 3 max z), -1 for the others; the corner (0 to 3, bit 0 the highest x, bit 1 the highest z), -1 for the others;
	// the axis of an arrow (0 x, 1 y, 2 z), -1 for the others
	int WaterGizmo_EdgeOf(WaterHandle handle);
	int WaterGizmo_CornerOf(WaterHandle handle);
	int WaterGizmo_ArrowAxis(WaterHandle handle);

	// In the world (millimetres, y down): the middle of the surface, the middle of one edge, one corner
	void WaterGizmo_Middle(WaterSurface const &surface, double scale, double out[3]);
	void WaterGizmo_EdgePoint(WaterSurface const &surface, double scale, int edge, double out[3]);
	void WaterGizmo_CornerPoint(WaterSurface const &surface, double scale, int corner, double out[3]);

	// The handle under the pointer (the view's pixels): a corner nearest within kWaterCornerPixels first, then an edge within kWaterEdgePixels, then the centre ball,
	// then an arrow (Gizmo_Hit's). frame is Drake's (Gizmo_Frame at the surface's middle, the world's axes).
	WaterHandle WaterGizmo_Hit(PickCamera const &camera, GizmoFrame const &frame, WaterSurface const &surface, double scale, double x, double y);

	// The lines: the gizmo's arrows and centre ball (Gizmo_Lines, no rings), then the four edge diamonds and the four corner squares, each pulled toward the camera
	// along its own line of sight to kGizmoNear ahead (nearer than any wall, as Gizmo_Lines pulls its own); the hot handle yellow
	void WaterGizmo_Lines(PickCamera const &camera, GizmoFrame const &frame, WaterSurface const &surface, double scale, WaterHandle hot, std::vector<TrackLine> *lines);

	// A surface as the 3D view shows it: its four sides at its height (depth-tested, as the special objects' boxes are), and a cross at its middle, about
	// kWaterPickPixels across on the screen, where a click makes it the current one
	void WaterGizmo_Outline(PickCamera const &camera, WaterSurface const &surface, double scale, uint32_t colour, std::vector<TrackLine> *lines);

	// THE GRID AvPx DRAWS A SURFACE IN (added 2026-12-04 for the AvP port, asked for as: "When the window for water config is up I would like to see wireframe
	// water (with textures)"): the card's corners stand one square apart from the surface's low x and low z edges, and the last ones at its far edges
	// (avpx_water_card.h TileAt: each tile starts 127 squares further on, and reaches no further than the surface). So a side from low to high has a line at
	// low, low + square, ... below high, and one at high: GridLineCount says how many, 0 when the square isn't above 0 or the side is empty (at most
	// kWaterGridMostLines + 1). The grid itself is drawn by AvPx: the water's own squares drawn again as lines (the editor's wire, water_look_game.h
	// WaterLookGame_Wire; changed 2026-12-05 for the AvP port, from flat lines over the water: "I meant the water geometry textured with wireframe lines, not
	// just a grid drawn on top of the water")
	int32_t const kWaterGridMostLines = 20000;             // more is no grid anyone reads: the state line says none (water_gizmo.cpp watergrid)
	int32_t WaterGizmo_GridLineCount(int32_t low, int32_t high, int32_t square);

	// The view's pixel of a surface's middle; false when it is not ahead of the camera
	bool WaterGizmo_MiddlePixel(PickCamera const &camera, WaterSurface const &surface, double scale, double *x, double *y);

	// THE OUTLINE, for a click (the owner, 11-29: "selecting a large water volume is impossible, I can't even see the center, make it so selecting an edge or vertex
	// selects it"): each of the four sides is followed in the world in kWaterOutlineSteps steps, so a side that runs past the view or behind the camera still counts
	// where it is seen. The view's pixels from (x, y) to the nearest seen part of it (corners included); a huge number when no part of it is seen
	int const kWaterOutlineSteps = 64;
	double WaterGizmo_OutlineDistance(PickCamera const &camera, WaterSurface const &surface, double scale, double x, double y);

	// A pixel of the view on the outline, for the harness: the middle of the longest stretch of a side seen inside the view, and (dx, dy) the side's way across the
	// view there, 1 long (so a pixel k off the side is x - dy * k, y + dx * k); false when none is
	bool WaterGizmo_OutlinePixel(PickCamera const &camera, WaterSurface const &surface, double scale, double *x, double *y, double *dx = nullptr, double *dy = nullptr);

	// WHERE THE GIZMO STANDS (its arrows and centre ball), in the world: the surface's middle while that is on the view; else, for a surface too big to see whole
	// (its middle off the view or behind the camera), the first line down the view's middle column (from its centre out) that meets the surface's plane, held inside the rectangle, when that is
	// ahead of the camera. False when neither is (then the gizmo stands at the middle, and shows only if that is ahead)
	bool WaterGizmo_Anchor(PickCamera const &camera, WaterSurface const &surface, double scale, double out[3]);

	// Where the mouse's line at (x, y) meets the flat plane at the world's height planeY; false when there is no line, it is nearly flat to the plane, or it
	// meets it behind the camera or past kWaterMostPlace
	bool WaterGizmo_OnPlane(PickCamera const &camera, double planeY, int32_t x, int32_t y, double out[3]);

	// A CLICK ON THE WATER (added 2026-12-05 for the AvP port, asked for as "clicking the water surface selects it and displays the wireframe"). A click
	// on Object Placement (no drag) selects the water surface its line meets only when that water is the nearest thing on the line. So true when the water
	// is no farther from the eye than either of these:
	//   - what the editor's own pick met along the line (the level, or a placed shape). pickMet is false when it met nothing; pickAway is its distance.
	//   - the object Object Placement's click would take (placed and special objects and placed hierarchies, by their centres on the screen), when
	//     that centre is within kWaterPickPixels of the click. A special object's marker isn't on the pick's line, so its centre stands for it here.
	//     haveObject is false when the click would take none; objectPixels is its centre's distance from the click on the screen; objectAway is its
	//     distance from the eye.
	// So something under the water, or behind it, never wins over it. Every distance is in the world's millimetres from the eye: waterAway the water's,
	// below 0 (or not a number) when the line meets none. A distance that isn't a number never lets the water win.
	bool WaterGizmo_ClickIsTheWaters(double waterAway, bool pickMet, double pickAway, bool haveObject, double objectPixels, double objectAway);

	// THE EDITS, each from the surface as it was when the drag began, by `by` of the surface's units; false (and *out untouched) when the surface made would not be
	// usable. snap: Shift's step (see the top).
	// The whole surface along an axis (0 x, 1 y, 2 z): held so that every number stays within kWaterMostPlace
	bool WaterSurface_Moved(WaterSurface const &start, int axis, int32_t by, bool snap, WaterSurface *out);

	// One edge (0 to 3) along its axis: held so it never comes nearer the other side than kWaterSmallestSide, nor past kWaterMostPlace
	bool WaterSurface_EdgeMoved(WaterSurface const &start, int edge, int32_t by, bool snap, WaterSurface *out);

	// One corner (0 to 3): its x side by byX and its z side by byZ, each as WaterSurface_EdgeMoved holds it
	bool WaterSurface_CornerMoved(WaterSurface const &start, int corner, int32_t byX, int32_t byZ, bool snap, WaterSurface *out);

	// A drag of worldMm millimetres in the surface's units (over the scale, to the nearest), held within kWaterMostPlace; 0 for a scale or a number that is no use
	int32_t WaterGizmo_FileStep(double worldMm, double scale);

	// WHERE A NEW SURFACE LOOKS DOWN FOR ITS FLOOR (Create; added 2026-12-06 for the AvP port, Tao 1). middle is the new surface's middle, 4 m ahead of the
	// view; lookFrom is where a line straight down starts from: middle's x and z made whole numbers, at the view's own height eyeY. The view can stand
	// anywhere a whole number holds (where a level starts the view is hostile input), and 4 m on from that can be past it, where making the number whole
	// is undefined. So both go through the one rule (PickRay_Held), and a middle the rule had to hold back, out past the world's own range
	// (kPickMostPlace), or no number at all, gives false and writes nothing: no surface is made out there
	bool WaterGizmo_LookDownFrom(double const middle[3], int32_t eyeY, int32_t lookFrom[3]);

	// NEVER ON ANOTHER ONE (Create; added 2026-12-05 for the AvP port, a sum of its own since 2026-12-06 so a test can reach it). Two surfaces made from one view
	// came out the same, and two over one floor at one height, one on the other, so a click couldn't tell them apart and the game drew both in one place. So
	// while a surface whose box overlaps the new one's lies within apart of its height, the new one goes apart under it (y is down). Each move only takes it
	// lower, and never twice under the same one, so it ends within as many rounds as there are surfaces. Worked in 64 bits: a surface read from a file may
	// hold any height, and apart under it must not wrap round. made and others are as AvPx draws them, inside the level's box; *under is an index of others.
	// With haveLevel, levelTop and levelBottom are the whole level's highest and lowest y: AvPx draws no surface above or below them (its own rule for a
	// record), so a height there isn't made either
	enum class WaterUnder : uint8_t
	{
		Made,               // *y is its height, and *under the last surface it went under, or -1 for none
		PastTheFarthest,    // apart under *under is past the farthest place AvPx holds (kWaterMostPlace): *y is left as made's
		OutsideTheLevel,    // its height *y is above or below the whole level; *under as for Made
	};

	WaterUnder WaterGizmo_UnderTheOthers(WaterSurface const &made, std::vector<WaterSurface> const &others, int32_t apart, bool haveLevel, int32_t levelTop,
		int32_t levelBottom, int32_t *y, int32_t *under);

	// THE CENTRE BALL OVER THE LEVEL (the owner, 2026-12-01: "the middle diamond drag should snap to the polygon's height+0.5m when dragged over geometry, right now
	// the diamond only moves the plane horizontally never vertically"; 1 m above it since his look, below). The height a dragged surface takes from what the mouse is over, in the world's millimetres:
	// a MODULE's face (level geometry: moduleHit; an object or nothing gives none) that is a FLOOR, its normal turned toward the camera and within 45 degrees of up
	// (y grows downwards; the editor's own floor rule, Waypoint mode's waypoint_pick.cpp WaypointPick_IsFloor), gives the height of the point under the mouse on it,
	// kWaterSnapAbove above it. A wall's or a steep slope's point slides up and down it as the mouse moves, and a ceiling is no place for water: those give none.
	// The height is held inside the level's box in y (levelTop..levelBottom, when haveBox: the reader leaves out a surface whose height is outside the level), and
	// *held says so. False (*y untouched) when nothing gives a height: the surface keeps the height it has. Every sum in 64 bits or doubles
	// 1 m: a crouched marine's eye, so a surface dropped on a floor is at his eye when he ducks there and below it when he stands, with no tuning (the
	// game puts the eye 200 below the top of his shape, view.cpp: CE_MARINE's crouched 1200 less 200 is 1000 above his feet, standing 1750). It was 0.5 m
	// before 2026-12-01, and 1.2 m for a few minutes on 2026-12-05, from a wrong reading of the eye's height (asked that day: "duck and see the effect
	// without tunning the water, just draggin and dropping and ducking in game")
	int32_t const kWaterSnapAbove = 1000;

	// The floor test above, on its own (the waterfall's centre ball takes it too: waterfall_sheet_gizmo.h Fall_SnapToFloor): a MODULE's face whose normal, turned
	// toward the camera, is within 45 degrees of up. Moved out of WaterGizmo_SnapHeight unchanged, 2026-12-01, by Melanikus (Vasquez)
	bool WaterGizmo_IsFloor(bool moduleHit, int32_t const hitPoint[3], int32_t const hitNormal[3], double const cameraPlace[3]);

	bool WaterGizmo_SnapHeight(bool moduleHit, int32_t const hitPoint[3], int32_t const hitNormal[3], double const cameraPlace[3], bool haveBox, int32_t levelTop,
		int32_t levelBottom, int32_t *y, bool *held);
}
