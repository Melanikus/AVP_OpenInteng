// waterfall_sheet_gizmo.h: THE WATERFALL'S GIZMO, its sums with no window (the owner, 2026-11-29, through Bishop: "placed and sized with mouse handles like Water
// Surface: the lip (start, end, height), the side it pours to, the bottom"). Written 2026-11-29 by Melanikus (Dietrich) for AVP_OpenInteng, after his own
// water_surface_gizmo.h of the same day. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A waterfall (avpx_waterfall.h) is a flat SHEET hanging straight down: its lip a line along x or z at the height top y, its foot the same line at bottom y. The
// current one gets Drake's gizmo (gizmo.h: three arrows and the centre ball, no rings: a waterfall is never turned, only its lip swapped between x and z in its
// window) at the sheet's middle, and FIVE HANDLES of its own:
//   - the ARROWS move the whole waterfall along x, y (up and down, both heights at once) or z; the CENTRE BALL slides it across the flat plane at its own height;
//   - the two LIP ENDS (diamonds in the lip's axis colour) move one end along the lip;
//   - TOP (a green diamond at the lip's middle) moves the lip's height, BOTTOM (one at the foot's middle) the foot's;
//   - POURS (a white square at the tip of the arrow from the lip's middle, toward the side it pours over): a press turns it to pour the other way. The lip ends
//     and heights win over it where they meet on the screen (a sheet seen face-on from far off): its window turns it too.
// The lip is never shorter than kFallSmallest, nor the sheet lower; every place stays within kWaterfallMostPlace. SHIFT snaps a moved end or height to a whole
// kFallSnap, a moved waterfall by whole kFallSnaps. The numbers are the world's millimetres, as AVPXFALL holds them.
// HOSTILE NUMBERS: a waterfall comes from a level anyone can make, the pointer from the window. Every sum is done in 64 bits on numbers held within
// kWaterfallMostPlace; an edit that would make no usable waterfall is refused.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <vector>

#include "gizmo.h"
#include "pick_ray.h"
#include "track_view.h"
#include "avpx_waterfall.h"

namespace host
{
	enum class FallHandle : uint8_t
	{
		None,
		MoveX,
		MoveY,
		MoveZ,
		Ball,
		LipFrom,   // the lip's end at lipFrom
		LipTo,     // at lipTo
		Top,       // the lip's height
		Bottom,    // the foot's
		Pours,     // the side it pours to (a press turns it)
	};

	int32_t const kFallSmallest = 100;          // the shortest lip, and the lowest sheet, the mouse leaves (millimetres): the handles' own rule
	int32_t const kFallSnap = 100;              // Shift's step
	int32_t const kFallPoursArrow = 1000;       // the pours arrow's length, out from the lip's middle
	double const kFallEndPixels = 7.0;          // a lip end's or a height's diamond on the screen, and how near the pointer must be to its middle
	double const kFallPoursPixels = 8.0;        // the pours square, the same
	double const kFallPickPixels = 10.0;        // how near a click must be to a waterfall's middle cross to make it the current one
	double const kFallEdgePickPixels = 2.0;     // and to its outline (the owner's 2 px for an edge, as the water's: water_surface_gizmo.h kWaterEdgePickPixels)
	int const kFallOutlineSteps = 64;           // each of the outline's four sides followed in this many steps (a side running past the view still counts)
	uint32_t const kFallColour = 0xFF60A0FFu;           // a waterfall's outline (ours: a deeper blue than the water's)
	uint32_t const kFallColourCurrent = 0xFFB0D0FFu;    // the current one's, brighter
	uint32_t const kFallColourPours = 0xFFFFFFFFu;      // the pours square

	// "none", "move x", "move y", "move z", "centre ball", "lip from", "lip to", "lip height", "foot height", "pours side": two words each, for the state line and
	// the harness's drag-gizmo
	char const *Fall_HandleName(FallHandle handle);

	// the axis of an arrow (0 x, 1 y, 2 z), -1 for the others
	int Fall_ArrowAxis(FallHandle handle);

	// In the world (millimetres, y down): a corner of the sheet (bit 0: the lip's end at lipTo, else lipFrom; bit 1: the foot, else the lip), the sheet's middle,
	// the lip's middle (top), the foot's middle (bottom), the pours arrow's tip (kFallPoursArrow out from the lip's middle)
	void Fall_Corner(Waterfall const &fall, int corner, double out[3]);
	void Fall_Middle(Waterfall const &fall, double out[3]);
	void Fall_TopPoint(Waterfall const &fall, double out[3]);
	void Fall_BottomPoint(Waterfall const &fall, double out[3]);
	void Fall_PoursTip(Waterfall const &fall, double out[3]);
	void Fall_EndPoint(Waterfall const &fall, int end, double out[3]);   // end 0 the lip at lipFrom, 1 at lipTo

	// The lip's own world axis (0 x, 2 z) and the other one
	int Fall_LipAxis(Waterfall const &fall);
	int Fall_AtAxis(Waterfall const &fall);

	// The handle under the pointer (the view's pixels): the nearest lip end, top or bottom within kFallEndPixels first, then the pours square within
	// kFallPoursPixels, then the centre ball, then an arrow (Gizmo_Hit's). frame is Drake's (Gizmo_Frame at the sheet's middle, the world's axes).
	FallHandle Fall_Hit(PickCamera const &camera, GizmoFrame const &frame, Waterfall const &fall, double x, double y);

	// The lines: the gizmo's arrows and centre ball (no rings), then the lip ends, top, bottom and the pours square, pulled toward the camera as Gizmo_Lines pulls
	// its own (nearer than any wall); the hot handle yellow
	void Fall_Lines(PickCamera const &camera, GizmoFrame const &frame, Waterfall const &fall, FallHandle hot, std::vector<TrackLine> *lines);

	// A waterfall as the 3D view shows it: its four sides (depth-tested, as the water's are), the pours arrow from the lip, and a cross at its middle about
	// kFallPickPixels across, where a click makes it the current one
	void Fall_Outline(PickCamera const &camera, Waterfall const &fall, uint32_t colour, std::vector<TrackLine> *lines);

	// The view's pixel of the sheet's middle; false when it is not ahead of the camera
	bool Fall_MiddlePixel(PickCamera const &camera, Waterfall const &fall, double *x, double *y);

	// THE OUTLINE, for a click: the view's pixels from (x, y) to the nearest seen part of its four sides; a huge number when no part of it is seen
	double Fall_OutlineDistance(PickCamera const &camera, Waterfall const &fall, double x, double y);

	// A pixel of the view on the outline, for the harness: the middle of the longest stretch of a side seen inside the view, and (dx, dy) the side's way across the
	// view there, 1 long (a pixel k off the side is x - dy * k, y + dx * k); false when none is
	bool Fall_OutlinePixel(PickCamera const &camera, Waterfall const &fall, double *x, double *y, double *dx, double *dy);

	// WHERE THE GIZMO STANDS: the sheet's middle while that is on the view; else the point of a 9 by 9 grid over the sheet nearest the view's middle that is on
	// it. False when none is (then the gizmo stands at the middle, and shows only if that is ahead)
	bool Fall_Anchor(PickCamera const &camera, Waterfall const &fall, double out[3]);

	// Where the mouse's line at (x, y) meets the flat plane at the world's height planeY (the water's sums: water_surface_gizmo.h WaterGizmo_OnPlane)
	bool Fall_OnPlane(PickCamera const &camera, double planeY, int32_t x, int32_t y, double out[3]);

	// THE EDITS, each from the waterfall as it was when the drag began, by `by` millimetres; false (and *out untouched) when the waterfall made would not be usable.
	// The whole waterfall along a world axis (0 x, 1 y, 2 z), its size kept
	bool Fall_Moved(Waterfall const &start, int axis, int32_t by, bool snap, Waterfall *out);
	// One lip end (0 lipFrom, 1 lipTo) along the lip, never nearer the other than kFallSmallest
	bool Fall_EndMoved(Waterfall const &start, int end, int32_t by, bool snap, Waterfall *out);
	// The lip's height (top true) or the foot's, never nearer the other than kFallSmallest
	bool Fall_HeightMoved(Waterfall const &start, bool top, int32_t by, bool snap, Waterfall *out);
	// Pouring the other way
	bool Fall_Turned(Waterfall const &start, Waterfall *out);
	// The lip swapped to the other axis about the sheet's middle (its length, heights and side kept): the window's "lip along"
	bool Fall_AlongSwapped(Waterfall const &start, Waterfall *out);

	// A drag of worldMm millimetres as a whole number, held within kWaterfallMostPlace; 0 for a number that is no use
	int32_t Fall_Step(double worldMm);

	// THE CENTRE BALL OVER THE LEVEL (the owner, 2026-12-01: "the middle waterfall diamond should work like the water but instead of fixed 1m from floor it should
	// take the bottom diamond/lenght of the waterfall"; added by Melanikus (Vasquez)): the heights a dragged fall takes from what the mouse is over. A MODULE's
	// FLOOR, by the water's own rule (water_surface_gizmo.h WaterGizmo_IsFloor: level geometry, its normal turned toward the camera within 45 degrees of up), puts
	// the fall's FOOT (its bottom diamond) at the height of the point under the mouse on it, and its lip the fall's own height above it: the fall keeps its length.
	// Both are held inside the level's box in y (levelTop..levelBottom, when haveBox: the reader leaves out a fall outside the level), its height kept, and
	// *held says so. False (*newTop, *newBottom untouched) when nothing gives a height, or the box has none (levelTop not above levelBottom): the fall keeps
	// its heights. topY, bottomY: the fall's now (y is down)
	bool Fall_SnapToFloor(bool moduleHit, int32_t const hitPoint[3], int32_t const hitNormal[3], double const cameraPlace[3], bool haveBox, int32_t levelTop,
		int32_t levelBottom, int32_t topY, int32_t bottomY, int32_t *newTop, int32_t *newBottom, bool *held);
}
