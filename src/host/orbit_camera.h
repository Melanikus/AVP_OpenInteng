// orbit_camera.h: A CAMERA THAT GOES ROUND A POINT. It looks at its centre from a distance, from an angle round the up axis and an angle above the
// centre's flat; keys bring it nearer or take it farther, the mouse swings it round, and a new centre is glided to rather than jumped to. Only the
// sums: no screen, no level, no system of stars. Whoever uses it says what the centre is, in its own units (Sky Map: kilometres), and gives the
// keys and the mouse each frame; it gets back where the eye is and which way it looks. Written 2026-12-14 for AVP_OpenInteng (Sky Map's camera,
// asked for that day: "a floating spherical camera, center is whatever bydo ys selected, a and Z gets you further and closer (zoom)").
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE AXES are the level's (level_view.h FlyCamera): x across, y DOWN, z ahead. "Around" is 0 on the centre's -z side looking along +z, and a
// quarter turn on its +x side looking along -x (as the fly camera's turn 1024 looks); "up" is above the centre's flat, so a positive up looks down
// at it. camera_orbit.h (the scenes' camera round an object's box) uses the same sums; this one keeps its state from frame to frame.
//
// EVERY NUMBER IS HELD: a distance between the nearest and the farthest the user of it allows, up short of straight up or down (a camera exactly
// above its centre has no "around"), around within one turn, and anything that is not a finite number taken back to a safe one, so no key held
// for hours and no bad centre can carry a sum anywhere undefined.

#pragma once

namespace host
{
	double const kOrbitCameraMostUp = 89.0 * 3.14159265358979323846 / 180.0;   // radians: up and down held short of straight above and below
	double const kOrbitCameraZoomASecond = 4.0;   // a zoom key held: the distance 4 times nearer or farther each second (picked: whole system to a moon in about 8 s)
	double const kOrbitCameraGlideASecond = 8.0;  // a new centre: what's left of the move shrinks e^8 times a second (picked: there in about half a second)
	double const kOrbitCameraTurnUnit = 2.0 * 3.14159265358979323846 / 4096.0;   // the mouse's turn and look come in the game's 4096ths of a turn

	struct OrbitCameraState
	{
		double centre[3] = { 0.0, 0.0, 0.0 };   // the point it looks at, in the user's units
		double glide[3] = { 0.0, 0.0, 0.0 };    // what is left of a glide to a new centre: the view is at centre + glide, and glide shrinks to 0
		double distance = 1.0;                  // from the centre (with its glide) to the eye
		double around = 0.0;                    // radians round the up axis
		double up = 0.0;                        // radians above the centre's flat
		double nearest = 1.0;                   // the distance's limits, the user's: the nearest keeps the eye outside what it looks at
		double farthest = 1.0e12;
	};

	// Every number held as the header says. A nearest above the farthest is taken as the farthest (the far limit wins: the eye is never held
	// inside nothing); a nearest or a farthest that isn't a finite number above 0 is 1 and 1e12
	void OrbitCamera_Hold(OrbitCameraState *camera);

	// ONE FRAME: zoom -1 nearer, +1 farther, 0 neither, for `seconds` (held to 0 .. 0.1, as the fly camera's steps are); the mouse's turn and look
	// since the last frame, in 4096ths (positive turn: around goes down; positive look: up goes down, as the fly camera's look -= mouseLook); then
	// the glide shrinks and every number is held
	void OrbitCamera_Step(OrbitCameraState *camera, int zoom, double seconds, int turn4096, int look4096);

	// THE CENTRE: where it is now. glide true: a new thing looked at, the view slides there from where it looked before; false: the same thing,
	// moved (a planet going round), the view follows it at once
	void OrbitCamera_Aim(OrbitCameraState *camera, double const centre[3], bool glide);

	// WHAT IT SEES: the centre the view is on now (centre + glide), the eye, and the fly camera's turn (0 .. 4095) and look (-1024 .. 1024, positive
	// down) that look from the eye at that centre
	void OrbitCamera_Seen(OrbitCameraState const &camera, double centreNow[3], double eye[3], int *turn, int *look);
}
