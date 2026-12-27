// tap_places.h: WHERE A NEW TAP MAY STAND, so the game takes its water: the rules of Create's places, as pure maths with no level and no window. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
//
// - A DRAIN is made only on a FLOOR: the face the view's middle meets must point up (the world's y grows DOWN, so up is -y: the up part of its normal is under -0.7). Its height is that floor's y, exactly.
//   A drain raised afterwards by the gizmo or Edit is not refused (an overflow is a wanted thing).
// - A SOURCE stands where some room lies under it: a real module's world box (m_world plus m_min..m_max, the same modules the game's PutOnTheLevelsTaps in projload.cpp takes, walked as LevelView_LevelBox walks them)
//   overlaps the tap's footprint (the square round its radius) in x and z, and reaches down to its height (the box's largest y is at least the tap's y less 100). Above a room's top is a place; outside every room is not.
//   THIS RULE IS THE EDITOR'S OWN. The game refuses a tap only outside the level's WHOLE box (all those boxes as one), and whether a source pours is the flood's to say: the first ground at or under it
//   in its cells. So a source may pass here and still pour nothing: over a hole inside a room's box, or on a level too wide for the flood's map. The game's log says so when the level loads.
// - THE NAMED LIMIT, not an editor rule: the flood carries water on two floors a cell; a source or drain on a floor under two others does nothing yet.
// Every number is in the game's world units (millimetres), as the world holds it: the tap's place and size times the level's scale.

#pragma once

#include <stdint.h>

namespace TapPlaces
{
	int32_t const kOne = 65536;              // the game's ONE_FIXED: a normal's length 1 (PickReport::hitNormal)
	double const kFloorUpPart = 0.7;         // a floor's normal points up by more than this part of its length
	double const kReach = 100.0;             // a source may stand up to this far below a room's lowest side and still count (the box's largest y at least the tap's y less this)

	char const *const kNoFloorWords = "the view's middle meets no floor";
	char const *const kNoRoomWords = "no room lies under it, and the game pours nothing for it";
	char const *const kNoRoomLineWords = "no room under it";   // on the tap's line in the state field taps
	char const *const kNamedLimit = "the flood carries water on two floors a cell; a source or drain on a floor under two others does nothing yet";

	// Whether a face with this normal (the game's fixed point, 65536 = length 1; y down) is a floor: its y part is under -0.7 of the length 1 (it points up)
	inline bool IsFloor(int32_t const normal[3])
	{
		return (double)normal[1] < -kFloorUpPart * (double)kOne;
	}

	// Whether a room whose box is low..high (the world's millimetres: its m_world plus its m_min and m_max; y grows down, so high[1] is its lowest side) lies under a source standing at x, y, z with the
	// footprint's half sides halfX and halfZ: the box and the footprint's square overlap in x and in z (touching counts), and the box's largest y is at least the tap's y less kReach
	inline bool RoomUnder(long long const low[3], long long const high[3], double x, double y, double z, double halfX, double halfZ)
	{
		return (double)low[0] <= x + halfX && (double)high[0] >= x - halfX && (double)low[2] <= z + halfZ && (double)high[2] >= z - halfZ && (double)high[1] >= y - kReach;
	}
}
