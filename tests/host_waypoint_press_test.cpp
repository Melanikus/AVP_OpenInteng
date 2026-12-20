// The test of what a press on a waypoint's box makes once the frame's pick has taken it (waypoint_press.h): a drag is told from a click by whether the button came up before the pick and where.
// Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// It runs none of the editor. Each check's words say what it proves. The program gives back a non-zero result if any check failed.

#include <stdio.h>

#include <string>

#include "waypoint_press.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("%s %s\n", good ? "  ok" : "FAIL", what.c_str());
	checksFailed += good ? 0 : 1;
}

int main()
{
	// press, pick, release: the button is down at the pick, so the drag is armed whatever the release will be (a lost release is this case too: it never comes)
	Check(WaypointPress_Kind(false, 100, 100, 0, 0) == WaypointPressKind::Arm, "press, pick, release: armed, the drag may come");
	Check(WaypointPress_Kind(false, 100, 100, 100, 100) == WaypointPressKind::Arm, "a release that never comes (the button still down at the pick): armed as it always was");

	// press, release, pick, at one place: a script's click, or a hand's, let go of before the pick: no drag is begun (Set Base's words are not covered by the next click's hint)
	Check(WaypointPress_Kind(true, 640, 360, 640, 360) == WaypointPressKind::Click, "press, release, pick at one place: a click, nothing armed");
	Check(WaypointPress_Kind(true, 640, 360, 643, 362) == WaypointPressKind::Click && WaypointPress_Kind(true, 640, 360, 637, 358) == WaypointPressKind::Click,
		"a release 5 pixels away (3 + 2) is still a click: a slip of the hand");

	// press, release, pick, far from the press: a quick drag at a low frame rate, already let go of at the pick: it ends at once (it was lost before: nothing was armed and nothing linked)
	Check(WaypointPress_Kind(true, 640, 360, 640, 366) == WaypointPressKind::DragEnd, "a release exactly 6 pixels away: a drag already let go of");
	Check(WaypointPress_Kind(true, 100, 100, 400, 300) == WaypointPressKind::DragEnd && WaypointPress_Kind(true, 400, 300, 100, 100) == WaypointPressKind::DragEnd,
		"a release from one box to another, either way: a drag already let go of");
	Check(WaypointPress_Kind(true, 0, 0, -6, 0) == WaypointPressKind::DragEnd && WaypointPress_Kind(true, 0, 0, 0, -6) == WaypointPressKind::DragEnd, "left and up count as far as right and down");

	// hostile numbers: pixels far out of the window, the extremes of the range, never an overflow
	Check(WaypointPress_Kind(true, 0, 0, 16383, 16383) == WaypointPressKind::DragEnd, "the far corner of the biggest window is a drag's end");
	Check(WaypointPress_Kind(true, INT32_MAX, INT32_MAX, INT32_MIN, INT32_MIN) == WaypointPressKind::DragEnd, "the extremes of the range make a drag's end, without a wrap that reads as a click");
	Check(WaypointPress_Kind(true, INT32_MIN, 0, INT32_MIN, 0) == WaypointPressKind::Click, "the same extreme place is a click");

	// THE TWO SPACES (the three views: the 3D quarter at (640, 360) makes the press's pick place quarter-relative while the release is the window's own pixel): the press and the release are compared in ONE space,
	// and a DragEnd's pick place is put in the press's space
	{
		int32_t const quarterX = 640, quarterY = 360;
		WaypointPressDecision const click = WaypointPress_Decide(true, 700, 400, 700 - quarterX, 400 - quarterY, 702, 401);
		WaypointPressDecision const drag = WaypointPress_Decide(true, 700, 400, 700 - quarterX, 400 - quarterY, 760, 460);

		Check(click.kind == WaypointPressKind::Click, "a press at (700, 400) with the quarter at (640, 360) (pick place (60, 40)) and a release at (702, 401): a click, not a drag's end");
		Check(drag.kind == WaypointPressKind::DragEnd && drag.pickX == 120 && drag.pickY == 100, "a release 60 pixels away: a drag's end, its pick place (120, 100) in the quarter's own pixels like the press's");
		Check(WaypointPress_Decide(true, 700, 400, 700, 400, 760, 460).pickX == 760, "with no quarter (the pick place is the window's own) the release's place is the window's own");
		Check(WaypointPress_Decide(false, 700, 400, 60, 40, 0, 0).kind == WaypointPressKind::Arm, "the button still down at the pick: armed, whatever the spaces");
	}

	printf("host_waypoint_press_test: %s\n", checksFailed == 0 ? "all ok" : "FAILED");
	return checksFailed == 0 ? 0 : 1;
}
