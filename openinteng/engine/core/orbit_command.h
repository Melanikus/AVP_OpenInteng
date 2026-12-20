// orbit_command.h: the harness's camera-orbit and camera-corner in the editor (the owner, 11-18: a test's camera "up/to side like 45 in all axis from subject", "like orbiting the subject",
// "that's how the click algorithms for humans works"):
//   "orbit|<name>[|<around>[|<up>[|<distance>]]]"   the camera round that object's box (camera_orbit.h; 45 round, 45 up and a distance from the box's size when not given), looking at its centre
//   "corner|<name>"                                 the four upper diagonal spots, 45, 135, 225 and 315 round and 45 up, tried in turn: the FIRST from which a click in the middle of the view
//                                                   picks the subject (the editor's own pick, PickGame_AtClick, on a frame drawn from that spot: a wall or another object in the way, or a
//                                                   spot inside another object, means the next spot); none: the first spot, and the words say so
// The text comes from the harness as kMsgCopyData in a -picture run (editor_main.cpp's hook); corner's trial goes on in the frames (OrbitCommand_Frame). Written 2026-11-18 by Melanikus
// (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE TEXT IS HOSTILE: at most 256 bytes of printable ASCII, the name 1 to 64 bytes, each number a plain decimal within its bound: around -3600 to 3600 degrees, up -89 to 89, distance 0 (the
// default) to a kilometre. The subject by its name: a placed object in play (its box: LevelView_ObjectBox), else a module (LevelView_ModuleBox), else "module <name>": the module even when
// an object has its name, else "light <n>": the level's light n,
// counted from 1, its marker's box (LightMarkerBox); camera-corner keeps the spot from which the middle of the view meets that marker with nothing nearer (Light Sourcing's pick).

#pragma once

#include <stdint.h>

#include <string>

// Puts the editor's camera as the text says; *words say what was done or why not (for the status line and the log). For orbit, a line "AVP_OpenInteng: camera: x y z turn look L roll 0" is
// printed at once (the harness's camera verbs are answered so); for corner, when the trial ends (OrbitCommand_Frame). False when nothing was put.
bool OrbitCommand_Run(std::string const &text, std::string *words);

// Every frame, after it is drawn (the view's size in its own pixels): camera-corner's trial, one spot a frame or two; *words are set when the trial ends (the camera line is then printed)
void OrbitCommand_Frame(int32_t viewWidth, int32_t viewHeight, std::string *words);

// -keys' orbit step (key_orbit.h): the box of the subject of that name, found as camera-orbit finds it (a placed object, else a module, else "module <name>", else "light <n>"), and
// what it is in words ("the object", "the module", ...). False when there is no such subject.
bool OrbitCommand_SubjectBox(std::string const &name, int32_t mins[3], int32_t maxs[3], std::string *what);

// And whether the click in the middle of the frame last drawn picks that subject, as camera-corner tests a spot: *words say what the middle picks
bool OrbitCommand_MiddleSees(std::string const &name, int32_t viewWidth, int32_t viewHeight, std::string *words);

// THE WALL CHECK (added 2026-12-20): whether a camera at `camera` (the game's millimetres) sees the subject of that name with nothing solid between, as a person standing there would not
// be behind a wall. The camera's point must be inside a module of the level; then lines are cast from it to the subject's centre and to the 8 corners of its box with the game's own line of
// sight, BOTH faces counted (a click's pick passes through a wall whose back faces the camera; this does not). Not clear when the line to the centre meets another thing first, or all
// 8 corner lines do (a corner of a box that stands on a floor lies a little under it, so one corner is not held against it); a hit within kOrbitWallMargin of the target does not count.
// *words say it in one line: "clear", "behind a wall (module 12 SHED06, polygon 7, 1830 mm from the camera)", "behind an object (...)" or "outside the level".
enum class OrbitWall
{
	Clear,
	Behind,
	Outside,
	NoSubject,
};

OrbitWall OrbitCommand_WallCheck(std::string const &name, int32_t const camera[3], std::string *words);

// Some of the level's names, for the words of a refused orbit step: its first `most` objects' and modules' names (printable, up to 24 letters each)
std::string OrbitCommand_SomeNames(size_t most);

// The kMsgCopyData tag the harness's camera-orbit and camera-corner send their text with ('ORBT')
unsigned long const kOrbitCommandTag = 0x4f524254ul;
