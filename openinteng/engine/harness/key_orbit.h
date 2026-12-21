// key_orbit.h: -keys' orbit step: the camera DRIVEN round a subject with the editor's own movement keys, one shot at each stop. Written 2026-12-19 for AVP_OpenInteng.
//
// WHAT IT IS FOR. A test looks at its subject from 45 degrees up and from all round it, as a person checking a piece would: "look at a module from 45 degrees up and
// rotating 45 degrees around the part in like an orbit motion", and the camera "moving into" the orbit "using the keyboard translate and rotate in relation to what's
// being tested" (asked 2026-12-19). So the camera is never put anywhere: each frame this works out which of the camera's keys to hold, and the editor moves the camera
// with them exactly as it does for a person, so the travel is seen in the window and the keys themselves are tested on every build.
//
// THE STOPS. The subject's box gives its centre and a distance (camera_orbit.h: 2.5 times the box's half diagonal, 1 to 4 metres, unless given). The stops are spaced
// `step` degrees round it (8 for 45), each `up` degrees above the centre (CameraOrbit_Place). The first stop is the one nearest to where the camera is when the step
// starts; the camera then goes round with the turn growing.
//
// THE KEYS, AT EACH STOP, in this order (each phase ends when it is reached, or after kKeyOrbitMostPhaseFrames):
//   1. LEVEL   the keypad's * held a frame, which levels the view and takes any roll off (turning while looking down would tilt the camera onto its side: a turn
//              key turns about the camera's own up, which leans when it looks down); where * does not level it, the look keys and then the roll keys; the moves
//              below already start meanwhile
//   2. TRAVEL  the turn keys until the camera faces the stop's way round, and the move keys (forward/back, left/right, up/down, along the camera's own axes) until it is at
//              the stop; ] and [ raise the speed for a long way and bring it back for a short one
//   3. PITCH   look down until the subject's centre is straight ahead up and down, as the camera really faces (at a quarter turn the editor's look keys move its roll)
//   4. CENTRE  [ down to the slowest speed, then left/right and up/down a step at a time until the centre is within half a step (and a millimetre for the
//              editor's whole-millimetre place) of the middle of the view
//   5. SHOT    every key let go; the next frame drawn is the stop's shot
// FAST FRAMES. Level, travel and pitch go in fast frames (the camera counts kKeyOrbitFastSeconds for each: three times a -keys frame's way and turn) while the phase
// is farther off than half a fast frame's step; the last of it, the centring and the shot go in -keys frames, for the finest place and angle. So a stop takes about
// 30 frames, and 8 stops fit in a minute on a machine that draws 10 frames a second. The editor counts the frame's time from KeyOrbitDo::fast.
// A key's effect is seen one frame later (the editor reads a key at the next frame's message pump), so each frame's choice is made from where the camera is now.
// Which way each turn key turns the numbers is learned from the first frame it is held (a wrong guess costs a frame), so nothing here depends on a sign convention.
//
// WHAT COMES IN. The step's words were checked by key_script.cpp; the box comes from the level (orbit_command.cpp). The box and the distance are checked again by
// CameraOrbit_Place, which refuses a place past the camera's limits.

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "camera_orbit.h"
#include "key_script.h"   // kKeyScriptOrbitFrames

namespace host
{
	int const kKeyOrbitMostFrames = kKeyScriptOrbitFrames;   // the most frames one orbit step may take: then it ends where it is, and says so
	int const kKeyOrbitMostPhaseFrames = 240;  // the most frames one phase of one stop may take: then the next phase starts, and the stop's line says so
	int const kKeyOrbitMostStops = 36;         // a step of 10 degrees: 36 stops
	double const kKeyOrbitFastSeconds = 0.1;   // the camera's time for a frame while the orbit levels, travels and pitches: three -keys frames, the most the editor takes for one
	                                           // (BeginTheFrameStep holds a frame to 0.1 s), so a stop takes about 30 frames; the centring counts 1/30 s, for the finest step
	int const kKeyOrbitMostSpeed = 60;         // the fastest speed it presses ] up to (inteng's units: 3 a press; 60 is about 9.8 m a second)

	// The camera's keys the orbit holds
	enum class KeyOrbitKey
	{
		Forward,
		Back,
		Left,
		Right,
		Up,
		Down,
		TurnLeft,
		TurnRight,
		LookUp,
		LookDown,
		RollLeft,
		RollRight,
		Level,       // the keypad's * held a frame: the editor levels the view (its forward made level, the heading kept, no roll)
		Count
	};

	// What the editor has this frame
	struct KeyOrbitSeen
	{
		int32_t place[3];      // the camera's place, millimetres (the game's x across, y down, z forward)
		int turn;              // 4096ths of a turn
		int look;              // 4096ths, positive looking down
		int roll;              // 4096ths
		int32_t forward[3];    // the camera's own axes as the next frame's keys move it along (LevelView_CameraAxes), 65536 long
		int32_t right[3];
		int32_t down[3];
		bool axes;             // false: no axes (no level drawn yet): no move key is held
		double stepMm;         // how far a move key carries the camera in one frame at the speed now (a -keys frame, 1/30 s)
		double fastStepMm;     // and in a fast frame (kKeyOrbitFastSeconds)
		int speed;             // the speed now, inteng's units
		int speedLeast;        // the slowest speed ([ goes no lower)
	};

	// What to do this frame
	struct KeyOrbitDo
	{
		bool hold[(size_t)KeyOrbitKey::Count];   // the keys held through the next frame; every other one let go
		int speedPress;        // +1: press ] once; -1: press [ once; 0: neither
		bool shot;             // ask for a shot: the next frame drawn is saved (every key is let go this frame)
		bool done;             // the orbit has ended
		bool fast;             // the next frame counts kKeyOrbitFastSeconds for the camera (else a -keys frame)
		std::string said;      // a line for the output, or empty
	};

	// One orbit, from the step's start to its end
	struct KeyOrbit
	{
		std::string name;
		double centre[3] = {};
		std::vector<OrbitCamera> stops;
		double around0 = 0.0;            // the degrees round of stop 0 (FROM): stop n is around0 + n x step
		double step = 45.0;
		double up = 45.0;
		double distance = 0.0;           // as taken
		int first = 0;                   // the stop nearest the camera at the start
		int at = 0;                      // stops done
		int phase = 0;                   // 0 level, 1 travel, 2 pitch, 3 centre, 4 shot asked
		int phaseFrames = 0;
		int frames = 0;
		int startSpeed = 0;
		bool started = false;
		std::string late;                // the phases that ran out of frames at this stop
		// the keys' ways, learned: +1 when TurnLeft makes the turn bigger, LookDown the look, RollLeft the roll
		int turnWay = 1;
		int lookWay = 1;
		int rollWay = 1;
		// and how far one frame of each turns (4096ths: turn, look, roll; [0] a -keys frame, about 23, [1] a fast frame, about 68), learned the same way
		int steps[2][3] = { { 16, 16, 16 }, { 48, 48, 48 } };
		KeyOrbitDo last = {};            // last frame's choice (its keys acted on this frame's camera)
		int lastTurn = 0, lastRoll = 0;
		int lastFacingLook = 0;          // the look it really faced (key_orbit.cpp FacingLook: at a quarter turn the editor's look keys move its roll)
		int32_t lastPlace[3] = {};
		int lastSpeed = 0;
		int still = 0;                   // frames in a row a key was held and the camera did not move: a screen that does not move the camera by keys
		bool speedDead = false;          // ] or [ was pressed and the speed did not change: never pressed again
		int levelPresses = 0;            // frames the keypad's * was held at this stop
		bool levelDead = false;          // * was held twice and the view did not come level: the look and roll keys level it instead
		// THE WALL CHECK's state (KeyOrbit_NotClear): the box, the first stop's own round, and how far the search for a clear stop has gone
		int32_t mins[3] = {}, maxs[3] = {};
		double askedAround = 0.0;        // the round the step asked for (a one-stop orbit turns away from it and says so)
		double askedDistance = 0.0;      // the distance as first worked out
		int turned = 0;                  // a one-stop orbit: the 45-degree turns to the right tried so far, 0 to 7
		bool movedIn = false;            // a one-stop orbit: the distance has been taken in by a quarter
		int skipped = 0;                 // stops left out for a wall, no picture taken
		int good = 0;                    // stops that were clear and had their shot
		bool failed = false;             // no clear stop was found
	};

	// The orbit made ready: the stops round the box (mins, maxs, millimetres), `up` degrees above its centre, `step` degrees apart (360 / step stops, rounded;
	// a step of 360 is one stop), stop 0 at `from` degrees round (0 to under 360), `distance` millimetres from the centre (0: from the box's size), the first stop
	// done the one nearest the camera seen now. False, with the reason, when no stop can be made.
	bool KeyOrbit_Start(KeyOrbit *orbit, std::string const &name, int32_t const mins[3], int32_t const maxs[3], double up, double step, double distance, double from,
		KeyOrbitSeen const &seen, std::string *why);

	// What to do with a stop the wall check said is NOT clear (orbit_command.h: OrbitCommand_WallCheck), called in the frame the stop's shot was asked, in place of the shot:
	//   Skipped  an orbit of several stops: that stop gets no picture and the orbit goes on to the next one
	//   Retry    a one-stop orbit (a step of 360): the camera goes to the stop 45 degrees further round to the right (the round counts up as the camera goes to its own right) and
	//            the stop is made again; after the eight turns have been tried it is made again at three quarters of the distance, once; *said names the place taken
	//   Failed   no clear stop: the orbit ends with its line in *said, and orbit->failed is set
	enum class KeyOrbitReject
	{
		Skipped,
		Retry,
		Failed,
	};

	KeyOrbitReject KeyOrbit_NotClear(KeyOrbit *orbit, std::string *said);

	// One frame: what to hold, press or ask for, from where the camera is now
	void KeyOrbit_Frame(KeyOrbit *orbit, KeyOrbitSeen const &seen, KeyOrbitDo *out);

	// The stop's degrees round for the n-th stop done (0 for the first)
	double KeyOrbit_AroundOf(KeyOrbit const &orbit, int n);

	// THE SUBJECT "-selected" (added 2026-12-21 for the AvP port): an orbit step named kKeyOrbitSelected (orbit:-selected:45:360:3000:135) goes round the ONE object selected when
	// the step starts, by its name in the level. So a tour can look at whatever a step before it chose (Find Small Modules' module, Find Object's row), and cannot go stale when the
	// level's lists change: the Construction tour named the storage cube AVPXCAGE in its orbit after Find Small Modules, and when the storage cube was taken out of every list, Find
	// Small Modules went to another module while the orbit still flew to the cube. A level name starting with '-' is not likely; this word is read as the selection first, always.
	char const kKeyOrbitSelected[] = "-selected";

	// One of the level's objects, as KeyOrbit_SelectedName reads it: its name (null: none) and its 8-byte key (LevelObjects_Read's rows, level_objects.h)
	struct KeyOrbitObject
	{
		char const *name;
		uint8_t id[8];
	};

	// The name to orbit for "-selected": the object of the level whose key is selectedId, when exactly one object is selected (selectedObjects: the count of objects selected, 0 when
	// what is selected is not an object). "" with *why when nothing or more than one is selected, no object of the level has that key, its name is empty, longer than
	// kKeyScriptMostOrbitName or not printable (the names are the level file's: hostile), or another object has the same name (the orbit finds its subject by its name, so it could
	// go round the other one).
	std::string KeyOrbit_SelectedName(size_t selectedObjects, uint8_t const selectedId[8], std::vector<KeyOrbitObject> const &objects, std::string *why);
}
