// pick_game.h: what a click on the level's view hits, found by the game's own line of sight. Written 2026-11-14 by Melanikus (Frost)
// for AVP_OpenInteng (click-picking). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// After the game has drawn a frame (LevelView_Draw), its camera and its list of what was on screen are still the frame's. A click then
// makes a line from that camera through the clicked pixel (pick_ray.h), and the game's own line of sight, the one its guns use
// (FindPolygonInLineOfSight, los.cpp:272), finds the first thing on screen the line meets. So a click picks exactly what the game
// itself sees there. The player's own body, whose eyes the camera is, is never hit.
//
// What's hit is turned into a PickReport (selection.h), checked before anything in it is used:
// - an object whose strategy has an 8-byte ID (SBname) that isn't all 0: an Object, by that ID. This comes first, because a door or a
//   lift is a module with a strategy, and it's the strategy that has the fields to edit;
// - otherwise a module, whose number must be one the game's module list has, 0 to ModuleArraySize - 1: a Module, or NumberRefused;
// - anything else is NotInTheFile; nothing hit is Nothing; and no frame, or a click no line can be made from, is NoLine.

#pragma once

#include <stdint.h>

#include "pick_ray.h"
#include "selection.h"

// What a click at (clickX, clickY), counted from the view's top left in the view's own pixels, hits in the frame the game drew last.
// viewWidth and viewHeight are the view's size in those same pixels.
// The line from the camera through that click, as the game drew the frame (pick_ray.h): false when there's no frame or no line can be made
// The camera the frame was drawn from, for the sums that work from it (pick_centre.h): false when there is none
bool PickGame_Camera(int32_t viewWidth, int32_t viewHeight, host::PickCamera *camera);

bool PickGame_RayAtClick(int32_t clickX, int32_t clickY, int32_t viewWidth, int32_t viewHeight, host::PickRay *ray);

host::PickReport PickGame_AtClick(int32_t clickX, int32_t clickY, int32_t viewWidth, int32_t viewHeight);

// The same, the display block leaveOut (one LevelView gave: LevelView_FlyCopyBlock) left out of the line of sight (taken out of the frame's on-screen list for that one search): what
// lies behind it is hit instead. inteng's Snap To Vertex leaves the moving block out of its pick the same way (FUN_004f7000 0x4f7020: block +0x64 bit 0x10000000). Null: the same as PickGame_AtClick.
host::PickReport PickGame_AtClickLeavingOut(int32_t clickX, int32_t clickY, int32_t viewWidth, int32_t viewHeight, void const *leaveOut);

// The same with a second block left out too (placement mode, P3: the flying copy AND the real block, which is not drawn while its copy flies but is still on the frame's list:
// LevelView_FlyOriginalBlock). Either may be null. (Added 2026-11-18 by Vasquez.)
host::PickReport PickGame_AtClickLeavingOutTwo(int32_t clickX, int32_t clickY, int32_t viewWidth, int32_t viewHeight, void const *leaveOut, void const *leaveOutToo);

// THE LINE STRAIGHT DOWN (added 2026-12-05 for the AvP port, for Water Surface's Create): what the game's line of sight meets first going straight down
// from point (the game's world: y grows downwards) within most units, over every block the game has active, not only those drawn last frame. True with
// the point it meets, that face's normal (either way round, as the game gives it) and whether the face is the level's own (a module's block); false, with
// the three untouched, when nothing is met that near
bool PickGame_Down(int32_t const point[3], int32_t most, bool *moduleHit, int32_t hitPoint[3], int32_t hitNormal[3]);

// THE LINE BETWEEN TWO POINTS, BOTH FACES COUNTED (added 2026-12-20 for the AvP port, for the orbit's wall check): what the game's own line of sight meets first going from one point
// of the game's world to another, over every block the game has active (not only those drawn last frame, and a face is met from either side: a wall whose back faces the camera is
// met too, which a click's pick, made over the drawn polygons only, passes through). False when the points are the same, or past the game's range. Else true, with what the first
// face is: hit false when the line meets nothing; the distance to it in the game's units; the module it belongs to (-1 when it is no module's); the 8-byte ID of the object whose block it
// is (hasId, when the object has one); and the polygon's number.
struct PickLineHit
{
	bool hit = false;
	double distance = 0.0;
	int32_t moduleIndex = -1;
	bool hasId = false;
	uint8_t objectId[host::kSelectionIdBytes] = {};
	int32_t polygon = -1;
};

bool PickGame_Line(int32_t const from[3], int32_t const to[3], PickLineHit *out);
