// waypoint_press.h: WHAT A PRESS ON A WAYPOINT'S BOX MAKES, once the frame's pick has taken it (Waypoint mode by mouse, waypoint_mouse.cpp). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// A left press asks the NEXT frame's pick, and the button may come up before that frame comes: a script's click does (press and release at one frame), and so does a quick hand at a low frame rate
// (a heavy level at 5 to 10 frames a second is 100 to 200 ms a frame). So three orders are told apart, by whether the release came first and where it was:
//   press, pick, release       the button is still down at the pick: the drag may come, and the release that follows ends it where it falls (the old way)
//   press, release, pick       far (kWaypointDragLeast or more) from the press: a DRAG that was already let go of: it ends at once, at the release's own place
//   press, release, pick       near the press: a CLICK that was already let go of: no drag is begun (a stale one would turn the next click's release, anywhere, into a drag's end and its link hint
//                              would cover what that click chose: Set Base's words)
// A release that never comes (the window lost the pointer) leaves the button down: the drag is armed, as it always was, and the next press begins afresh.
//
// TWO SPACES, ONE RULE: a press is picked in the PICK's space (the window's own pixels, or the 3D quarter's own pixels when the three views are shown), while the release the editor tells
// waypoint_mouse of is the window's own pixel. WaypointPress_Kind is given places in ONE space (both the window's own), and WaypointPress_Decide is the pair the wiring makes: the press's and the
// release's window places for the distance, and the press's own pick place moved by the pointer's movement for the pick of a drag's end, so the release's pick place is in the press's space.
#pragma once

#include <stdint.h>
#include <stdlib.h>

namespace host
{
	int32_t const kWaypointDragLeast = 6;   // pixels the pointer must move between the press and the release for a drag (less is a click)

	enum class WaypointPressKind
	{
		Arm,       // the button is still down: the drag may come
		DragEnd,   // let go of before the pick, far from the press: a drag, ended at the release's place
		Click,     // let go of before the pick, near the press: a click, no drag
	};

	inline WaypointPressKind WaypointPress_Kind(bool releasedBeforeThePick, int32_t pressX, int32_t pressY, int32_t releaseX, int32_t releaseY)
	{
		if (!releasedBeforeThePick)
		{
			return WaypointPressKind::Arm;
		}

		// the distance in 64 bits: a pixel far out of the range must not wrap round to a small number
		int64_t const moved = llabs((int64_t)releaseX - (int64_t)pressX) + llabs((int64_t)releaseY - (int64_t)pressY);

		return moved >= kWaypointDragLeast ? WaypointPressKind::DragEnd : WaypointPressKind::Click;
	}

	struct WaypointPressDecision
	{
		WaypointPressKind kind = WaypointPressKind::Arm;
		int32_t pickX = 0, pickY = 0;   // for a DragEnd: where the release is, in the SAME space the press's pick place is in
	};

	// The wiring's pair: the press and the release in the window's own pixels (pressAbs, releaseAbs), the press's pick place (pickAtPress: the window's own, or the quarter's own with the three views shown)
	inline WaypointPressDecision WaypointPress_Decide(bool releasedBeforeThePick, int32_t pressAbsX, int32_t pressAbsY, int32_t pickAtPressX, int32_t pickAtPressY, int32_t releaseAbsX, int32_t releaseAbsY)
	{
		WaypointPressDecision decision;

		decision.kind = WaypointPress_Kind(releasedBeforeThePick, pressAbsX, pressAbsY, releaseAbsX, releaseAbsY);

		// the release in the press's space: the press's pick place and the pointer's movement since the press, in 64 bits and held to 32
		int64_t const x = (int64_t)pickAtPressX + ((int64_t)releaseAbsX - (int64_t)pressAbsX);
		int64_t const y = (int64_t)pickAtPressY + ((int64_t)releaseAbsY - (int64_t)pressAbsY);

		decision.pickX = (int32_t)(x > INT32_MAX ? INT32_MAX : x < INT32_MIN ? INT32_MIN : x);
		decision.pickY = (int32_t)(y > INT32_MAX ? INT32_MAX : y < INT32_MIN ? INT32_MIN : y);
		return decision;
	}
}
