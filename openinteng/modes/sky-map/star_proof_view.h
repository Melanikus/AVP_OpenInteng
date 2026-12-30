// star_proof_view.h (written 2026-12-08 for the AvP port): the open level's star system (its AVPXSYST record) drawn as Sky Map's
// main view, so it can be looked at before the Star System editing is built. On Sky Map the main view shows the ORBITS (the default): the level is
// hidden and the system drawn in its place (star_proof_view.cpp says how). W swaps it with THE LEVEL (textured and lit), and
// back; the Sky menu's "Show the orbits" goes back too. Off Sky Map the level is shown again.
// SELECTING A BODY (the ask of 2026-12-08: "We don't need show level if we have the little right window, I want to be able to select the planets"): on
// the orbits a click takes the body drawn under it, which is then Sky Map's selected body, the one the ground inset looks at and follows (ground_proof_view.h
// GroundInset_AimAt): marked with a white box here, named in the status line.

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace StarSystem
{
	struct System;
}

struct FlyCamera;   // level_view.h: the editor's camera, which the orbit camera puts (StarProof_CameraFrame)

namespace host
{
	// Sky Map's main view: the orbits (true, the default) or the level (false); the level shown again at once when it is the level
	void StarProof_ShowOrbits(bool orbits);
	bool StarProof_OrbitsShown();

	// Each frame, just before LevelView_Draw: onSkyMap, the screen is Sky Map. With the orbits shown there, hides the level and hands the system's lines
	// and solids to the view; else shows the level again once
	void StarProof_Frame(bool onSkyMap);

	// THE CLOCK'S KEYS (2026-12-08, his words that day: "F8 time skip, should be continous faster instead of a jump", "F8 should start at 1h, then 2, 3,
	// 4, 5 then scale to 10, 100, etc", then "Also, P, not F8", and "O stops, like in hierarchy mode", as Hierarchy's P plays and O stops). The game's
	// own system clock (ONE CLOCK, star_proof_view.cpp) runs at its own pace when a level opens. P plays it forward, smooth, each frame by that frame's
	// real time at the chosen speed; O plays it backward; Home puts it back at the system's own start, stopped. P AND O (his words 2026-12-14:
	// "repeatedly pressing p speeds up, 1 sec is 1 sec, then 1 sec is 1 minute, then 1 sec is 1h and then move on, O stops and pressing O again
	// starts the reverse and every additional O speeds up in reverse, conversely, if P is pressed when backwards stops etc etc, let's remove the
	// shift and alt stuff and make it simpler"): a key pressed while the clock plays its way is one speed faster, while it plays the other way
	// stops it (held), and while it is stopped plays its way at the slowest speed (StarProof_ClockPress). Shift and Alt change nothing. Ctrl+P and
	// Ctrl+O are not the clock's (2026-12-12). THE SPEEDS, a real second: 1 second (real time), 1 minute, then 1, 2, 3, 4, 5, 10, 100, 1,000,
	// 10,000 and 100,000 hours (about 11.4 years), stopping at the fastest. Until that day the slowest was 1 hour a second, P went back with
	// Alt held, and Shift+P was one speed slower. Played back, it stops at the clock's very beginning (0: it
	// never goes below, Tao 3), saying so. The window losing the keyboard stops it (StarProof_StopOffTheWindow gives back the log's words, "" when it
	// wasn't playing). Each other one gives back the status line's words; StarProof_ClockSpeed says the speed in words, "100 hours a second (4.2 days)"
	char const *StarProof_ClockPlay(bool forward);
	// P (forward) or O (back) as the key does it: one speed faster when the clock already plays that way, stopped when it plays the other way,
	// else StarProof_ClockPlay at 1 second a second (his words 2026-12-14: "O stops and pressing O again starts the reverse and every additional O
	// speeds up in reverse, conversely, if P is pressed when backwards stops", "let's remove the shift and alt stuff and make it simpler")
	char const *StarProof_ClockPress(bool forward);
	char const *StarProof_ClockStop();
	char const *StarProof_ClockToStart();
	std::string StarProof_StopOffTheWindow();

	// The clock as it reads now, in whole hundredths of a system hour (the clock's steps over the record's pace, the part of a hundredth left out): the
	// one the status line says, for Sky > Start the level's clock here (added 2026-12-12; star_home.h StarClock_SetStart). False when the level has no
	// star system the game reads (a draft isn't in the level yet)
	bool StarProof_ClockHundredths(int64_t *hundredths);

	// What the clock did by itself since it was last asked (played back to its very beginning, and stopped there), once, for the status line; nullptr when
	// nothing. Asked each frame after StarProof_Frame
	char const *StarProof_ClockNews();

	// FOR A HIDDEN TEST RUN ONLY (the scene's sky-clock-eighths, editor_main.cpp kHarnessSkyClock): the clock put at the system's start and eighths of its
	// first body's turn on (StarOrbit_Clock, held under 2^53), stopped there, so a scene's bodies stand in the same places every run, as F8's eighths
	// put them before P played the clock. Gives back the words for the harness's line
	char const *StarProof_ClockToEighths(int eighthsOn);

	// FOR A HIDDEN TEST RUN ONLY (the scene's sky-clock-hundredths, kHarnessSkyClock with lParam 1; added 2026-12-14 for the stars' proof, where an
	// eclipse's last crescent lasts far less than an eighth of a turn): the clock put at the system's start and that many hundredths of a system hour
	// on, or back for a number under 0 (never before the clock's 0), and held. Gives back the words for the harness's line
	char const *StarProof_ClockToHundredths(int hundredthsOn);
	std::string StarProof_ClockSpeed();

	// THE SIM OUTSIDE SKY MAP (the ask of 2026-12-14: "On the other modes I want an AvPx Sky Map entry, it just opens a modal with a play button and speed (how
	// many seconds per real second) and reset"). The same clock, the game's own (SunLight_SystemClockNow), moved by the same frame step (PlayTheClock) as P and
	// O move it on Sky Map; StarProof_Frame, called once a frame on every screen, steps it in all of them, so the clock plays wherever the sky is shown.
	// Whether the level's star system is read (a clock to play)
	bool StarProof_ClockKnown();

	// Whether the clock is being played, and how fast it is: in sim seconds a real second (1 is the real pace), as the speed's keys or StarProof_ClockPlayAt set it
	bool StarProof_ClockPlaying();
	double StarProof_ClockSecondsASecond();

	// Played forward at the speed typed, in sim seconds a real second (HOSTILE INPUT: a number under 1 or over the fastest speed, 100,000 hours a second, is
	// refused in words and nothing changes). Gives back the status line's words
	char const *StarProof_ClockPlayAt(double secondsASecond);


	// HOME's words on the screen beside its body ("HOME: <name>", and ", behind <name>" when a nearer ball covers it there), and where (x, y in the
	// view's pixels); "" when it isn't drawn
	std::string StarProof_HomeLabel(int32_t viewWidth, int32_t viewHeight, int *x, int *y);


	// The lines Sky Map's text shows: with the orbits, which scale, the clock and the keys; with the level, the key back
	std::vector<std::string> StarProof_Lines();

	// A click in Sky Map's 3D view (x, y in the view's pixels; the view's size). With the orbits shown it is this view's (true): each body's middle, as the last
	// frame drew it, is put on the screen with that frame's own camera (pick_ray.h PickRay_Project), and the click takes the nearest body whose middle is no
	// farther from it than the body's drawn half-width on the screen plus kStarProofClickSlack pixels, leaving out one a nearer ball covers at the click (a
	// click on a planet's face is the planet's, never a moon's behind it); that body becomes the selected one. A click near none
	// keeps the selection (a click on the ground inset's box is the inset's, ground_proof_view.h GroundInset_Click, and never comes here). *words: the status line's. With the level shown (rain's room picking) it is not this view's (false)
	// WHAT A CLICK DOES (changed 2026-12-14 (the ask of 2026-12-14: "Single click used to aim home planet sky at the target, I want that back", "Double click selects next element", "the viewport always show your view from the sky regardless from where you double click")):
	// select false (a single click): the ground view, standing where the map stands on its home, turns to look at that body (GroundInset_AimAt); the
	// selection, the camera and the grips stay as they were. select true (a double click, or the right button's click that opens the pop-up on it):
	// that body is selected (StarProof_Select): the camera goes round it and its grips show, and the ground view stays as it was. In a draft (the
	// game's sky has no system yet, so the ground view has nothing to turn to) either click selects
	bool StarProof_ClickBody(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight, bool select, std::string *words);

	// THE HANDLES (sky_map_handles.h says what each one does; added 2026-12-12, the Sky Map redesign). The selected planet or moon shows its grips on its
	// orbit; a left press on one of them, or on a planet or a moon itself (selected then, as a click selects it), starts a drag, and nothing else picks.
	// While the button is held the pointer drives it (StarProof_HandlePointer, x and y in the view's pixels; *words, if given: the status line's, the
	// number as the drag makes it), the orbit drawn as the drag makes it and its number beside the grip (StarProof_HandleLabel); let go, it is kept once, read first by the game's own reader as every Sky Map change is
	// (star_edit.h StarEdit_Keep); Esc gives it up and nothing changes. A press that only selected a body changes nothing. Press: true when it took the
	// press (*words: the status line's); false when it is a star's, nothing's or the ground inset's, which go on as a click
	// (changed 2026-12-14: a press on a planet or a moon that isn't the selected one is a click's, as a star's is: a single click aims the ground view,
	// a double click selects; only the selected body itself is dragged. twice: this press is a double click's second)
	bool StarProof_HandlePress(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight, bool twice, std::string *words);
	bool StarProof_HandlePointer(int32_t x, int32_t y, std::string *words = nullptr);
	bool StarProof_HandleDragging();
	// THE HANDLE UNDER THE POINTER (added 2026-12-14, the place's two circles): the pointer moved with no button held (x, y in the view's pixels; x
	// -1: off the view, or on the ground inset): the handle a press there would take is drawn lit, as the move gizmo lights its own (sky_map_handles.h
	// SkyHandle_Lines); the harness's skyhover names it
	void StarProof_HandleHover(int32_t x, int32_t y, int32_t viewWidth, int32_t viewHeight);
	bool StarProof_HandleRelease(std::string *words);
	bool StarProof_HandleEscape(std::string *words);
	std::string StarProof_HandleLabel(int32_t viewWidth, int32_t viewHeight, int *x, int *y);
	// THE NODES' LABELS (added 2026-12-14, the node ask: sky_map_handles.h THE DESCENDING NODE): "AN" beside the selected orbit's ascending node's
	// grip (descending false), "DN" beside its descending node's (true), *x *y their top left in the view's pixels; "" when that grip isn't on the
	// view, or while it is the one dragged (the drag's own words name it there)
	std::string StarProof_NodeLabel(bool descending, int32_t viewWidth, int32_t viewHeight, int *x, int *y);

	// THE GREY MARKS' LABELS (added 2026-12-14): "Pe" beside each orbit's closest-point mark and "Ap" beside its farthest, each with its body's
	// number and its top left in the view's pixels, kept off the selected orbit's grips
	struct StarApsisLabel
	{
		int body;
		std::string words;
		int x, y;
	};
	std::vector<StarApsisLabel> StarProof_ApsisLabels(int32_t viewWidth, int32_t viewHeight);

	// The harness's fields: starproof ("level" while the level is shown, "none" when the level has no record, "not read: <why>", or "<name>: <n> bodies,
	// clock <c>, <scale>, home <n>[, held]"), and starmarks: each body as the last frame drew it on the orbits, "<number> <x> <y> <half>" in the view's pixels (its half-width
	// on the screen), joined by "; " ("" off the orbits or behind the camera)
	void StarProof_StateLine(int32_t viewWidth, int32_t viewHeight);

	// THE DRAFT (star_edit.h, A STAR ALONE IS A DRAFT; added 2026-12-08): a system the editor holds for a level with none, drawn in the
	// record's place until the level has one (then the record wins): its bodies and orbits as a read system's, at its own start (P plays it), with no
	// HOME (it has none yet). The view keeps no copy of it: it asks the editor for the draft of the level open now (star_edit.h StarEdit_Draft) each time
	// it reads the level. This says the draft was set, changed or let go, so the view reads again and its selection in the draft starts afresh
	void StarProof_DraftChanged();

	// A CHANGE NOT KEPT YET, SHOWN (added 2026-12-30: a planet's ring while its form is open): the system put on the game's sky, which is the ground view's too,
	// quietly and with its clock kept, as a grip's drag puts its own on. The level isn't touched. Giving it up, or keeping it, puts the kept one back on the
	// same way: the caller calls this again with it
	void StarProof_ShowOnTheSky(StarSystem::System const &system);

	// Sky Map's selected body: its own since 2026-12-14 (it was the ground inset's aim; now a double click selects and a single click only turns the
	// ground view, ground_proof_view.h GroundInset_AimAt), or, while a draft is drawn, the draft's own, which a click on it chooses and
	// StarProof_SelectInDraft sets; -1 none (a level opened again starts with none: the camera on the middle). StarProof_Select: that body selected
	// (a double click, the right button's click, a change that makes a body); the camera follows it from then on
	int StarProof_Selected();
	void StarProof_Select(int body);
	void StarProof_SelectInDraft(int body);

	// THE ORBIT CAMERA (added 2026-12-14, the ask via the lead: an orbit camera, A and Z for the distance, and a start view with the sun in the
	// middle seen from 45 degrees above): on the orbits, Sky Map's camera goes round the selected body (the system's middle when none is), with
	// orbit_camera.h's sums in kilometres. The eye stays kStarProofEyeWorld millimetres from the world's middle and the system is drawn nearer or
	// farther instead (the drawing's scale is that over the distance, its middle the body looked at), so the camera goes from the whole system to
	// just above a small moon at its true size with no number past what the level's whole numbers hold. A drag of a grip holds the camera still.
	double const kStarProofEyeWorld = 80000.0;

	// The next camera frame puts the start view: the camera round the middle, 45 degrees above the system's flat, startKm away, or farther when
	// the whole system needs more to be seen (each entry to Sky Map: star_edit.cpp StarEdit_EnteredSkyMap)
	void StarProof_CameraStart(double startKm);

	// Each frame on Sky Map's orbits, in place of the fly camera's keys: zoom -1 nearer, +1 farther, 0 neither; the seconds since the last frame;
	// the mouse's turn and look since then (4096ths). Puts the editor's camera where the orbit camera's eye is. False when there is no system to go
	// round (a record the game refuses): the fly camera moves as before
	bool StarProof_CameraFrame(FlyCamera *camera, int zoom, double seconds, int turn4096, int look4096);

	// A TEST SCENE'S OWN CAMERA (the harness's "camera" and "camera-look", kHarnessCamera; a person never reaches it): from then on the orbit camera
	// stops driving, and Sky Map is drawn as it was before the orbit camera came: at the system's true scale round its middle, seen from where the
	// scene put the fly camera. So a scene placed that way sees what it was placed on. The next entry to Sky Map gives the camera back to the orbit
	void StarProof_HarnessCameraHold();

	// A TEST SCENE'S OWN ZOOM (the harness's "sky-distance", kHarnessSkyDistance): the orbit camera that many kilometres from what it goes round, held to its
	// limits. Gives back the distance it now has, 0 when the orbit camera isn't driving
	double StarProof_HarnessCameraDistance(double km);
}
