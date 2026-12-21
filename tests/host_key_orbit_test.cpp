// The test for -keys' orbit (key_orbit.h): on a camera that moves as the editor's does when its keys are held (a frame late, a step a frame along its
// own axes, the turn keys a few 4096ths a frame, three times that in a fast frame), the orbit drives the camera to every stop round a box and asks a shot
// there, from a -keys frame, with the box's centre within half a step of the middle of the view. And the orbit step's words are read as written, or refused. Written 2026-12-19 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// It runs none of the editor. Each check's words say what it proves. The program gives back a non-zero result if any check failed.

#include <math.h>
#include <stdio.h>

#include <string>
#include <vector>

#include "key_orbit.h"
#include "key_script.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

namespace
{
	double const kPi = 3.14159265358979323846;

	// A camera moved as the editor moves its own: turn keys turn ~16 a frame, a move key carries it a step along its axes, ] and [ change the speed by 3;
	// a fast frame (KeyOrbitDo::fast) counts three -keys frames' time, so its turns and steps are three times as far
	struct Camera
	{
		double place[3];
		int turn, look, roll;
		int speed;
		int turnStep;   // how far a turn key turns it in a frame; a negative one turns the other way, to prove the orbit learns the way
	};

	// The look the camera really faces, down positive: its look, and at a turn near a quarter (1024 or 3072) its roll too, which turns about the same axis
	// there. The editor's own sum, as measured: Waypoint's stop 7 (2026-12-19) stood at turn 3072, look 0, roll 3549 and faced 547 down, the drop to the
	// waypoint's centre (2972 mm) over its distance across (2661 mm)
	double FacingLook(Camera const &c)
	{
		double const t = c.turn * 2.0 * kPi / 4096.0, l = c.look * 2.0 * kPi / 4096.0, r = c.roll * 2.0 * kPi / 4096.0;

		return asin(fmax(-1.0, fmin(1.0, sin(l) * cos(r) + cos(l) * sin(t) * sin(r))));
	}

	void Axes(Camera const &c, int32_t forward[3], int32_t right[3], int32_t down[3])
	{
		double const a = c.turn * 2.0 * kPi / 4096.0, l = FacingLook(c);
		double const f[3] = { -sin(a) * cos(l), sin(l), cos(a) * cos(l) };
		double const r[3] = { cos(a), 0.0, sin(a) };
		double const d[3] = { sin(a) * sin(l), cos(l), -cos(a) * sin(l) };

		for (int k = 0; k < 3; k++)
		{
			forward[k] = (int32_t)floor(f[k] * 65536.0 + 0.5);
			right[k] = (int32_t)floor(r[k] * 65536.0 + 0.5);
			down[k] = (int32_t)floor(d[k] * 65536.0 + 0.5);
		}
	}

	double StepOf(int speed)
	{
		return speed * 16384.0 / 100.0 / 30.0;
	}

	KeyOrbitSeen Seen(Camera const &c)
	{
		KeyOrbitSeen seen = {};

		for (int k = 0; k < 3; k++)
		{
			seen.place[k] = (int32_t)floor(c.place[k] + 0.5);
		}

		seen.turn = c.turn;
		seen.look = c.look;
		seen.roll = c.roll;
		Axes(c, seen.forward, seen.right, seen.down);
		seen.axes = true;
		seen.stepMm = StepOf(c.speed);
		seen.fastStepMm = StepOf(c.speed) * 3.0;
		seen.speed = c.speed;
		seen.speedLeast = 3;
		return seen;
	}

	bool Held(KeyOrbitDo const &d, KeyOrbitKey key)
	{
		return d.hold[(size_t)key];
	}

	// The keys chosen last frame, acting on the camera this frame (the editor reads them at the next frame's pump)
	void Move(Camera *c, KeyOrbitDo const &d)
	{
		int32_t forward[3], right[3], down[3];

		Axes(*c, forward, right, down);   // the axes as drawn last: before this frame's turn

		int const times = d.fast ? 3 : 1;
		int const t = (Held(d, KeyOrbitKey::TurnLeft) ? times : 0) - (Held(d, KeyOrbitKey::TurnRight) ? times : 0);
		int const l = (Held(d, KeyOrbitKey::LookDown) ? times : 0) - (Held(d, KeyOrbitKey::LookUp) ? times : 0);
		int const r = (Held(d, KeyOrbitKey::RollLeft) ? times : 0) - (Held(d, KeyOrbitKey::RollRight) ? times : 0);

		// at a turn of exactly a quarter the editor's numbers put a look key's turn in the roll (LevelView_AnglesOfMatrix: the look and the roll turn about the
		// same axis there), while the view looks down or up all the same (FacingLook)
		bool const quarter = c->turn % 2048 == 1024;

		c->look += quarter ? 0 : l * 16;
		c->look = c->look > 1024 ? 1024 : (c->look < -1024 ? -1024 : c->look);
		c->roll += r * 16 + (quarter ? l * 16 * (c->turn == 1024 ? 1 : -1) : 0);
		c->roll = (c->roll % 4096 + 4096) % 4096;
		c->turn = ((c->turn + t * c->turnStep) % 4096 + 4096) % 4096;

		if (Held(d, KeyOrbitKey::Level))   // the keypad's *: level, no roll, the heading kept
		{
			c->look = 0;
			c->roll = 0;
		}

		double const step = StepOf(c->speed) * times;
		double const f = ((Held(d, KeyOrbitKey::Forward) ? 1 : 0) - (Held(d, KeyOrbitKey::Back) ? 1 : 0)) * step;
		double const s = ((Held(d, KeyOrbitKey::Right) ? 1 : 0) - (Held(d, KeyOrbitKey::Left) ? 1 : 0)) * step;
		double const w = ((Held(d, KeyOrbitKey::Down) ? 1 : 0) - (Held(d, KeyOrbitKey::Up) ? 1 : 0)) * step;

		for (int k = 0; k < 3; k++)
		{
			c->place[k] += (f * forward[k] + s * right[k] + w * down[k]) / 65536.0;
		}

		c->speed += d.speedPress * 3;
		c->speed = c->speed < 3 ? 3 : c->speed;
	}

	struct Run
	{
		int shots = 0;
		int worstAcross = 0;   // the centre's farthest off the middle at a shot, in millimetres across and up/down, over the half step allowed
		bool done = false;
		int frames = 0;
		int fastFrames = 0;           // frames the orbit asked to count as fast
		bool fastShot = false;        // a shot asked in a fast frame (never: a shot's frame is a -keys frame on every build)
		std::vector<double> rounds;   // each shot's degrees round the centre, as the camera stands
		std::vector<std::string> said;
		std::vector<int> saidAt;      // the frame each line was said at
	};

	Run Drive(Camera camera, int32_t const mins[3], int32_t const maxs[3], double step = 45.0, double from = 0.0)
	{
		Run run;
		KeyOrbit orbit;
		std::string why;
		KeyOrbitDo d = {};
		double const centre[3] = { (mins[0] + maxs[0]) / 2.0, (mins[1] + maxs[1]) / 2.0, (mins[2] + maxs[2]) / 2.0 };

		if (!KeyOrbit_Start(&orbit, "box", mins, maxs, 45.0, step, 0.0, from, Seen(camera), &why))
		{
			run.said.push_back("not started: " + why);
			return run;
		}

		for (run.frames = 0; run.frames < 3000 && !run.done; run.frames++)
		{
			Move(&camera, d);

			KeyOrbitSeen const seen = Seen(camera);

			KeyOrbit_Frame(&orbit, seen, &d);

			run.fastFrames += d.fast ? 1 : 0;
			run.fastShot = run.fastShot || (d.shot && d.fast);

			if (!d.said.empty())
			{
				run.said.push_back(d.said);
				run.saidAt.push_back(run.frames);
			}

			if (d.shot)
			{
				double const off[3] = { centre[0] - seen.place[0], centre[1] - seen.place[1], centre[2] - seen.place[2] };
				double const across = (off[0] * seen.right[0] + off[1] * seen.right[1] + off[2] * seen.right[2]) / 65536.0;
				double const downward = (off[0] * seen.down[0] + off[1] * seen.down[1] + off[2] * seen.down[2]) / 65536.0;
				double const over = fmax(fabs(across), fabs(downward)) - seen.stepMm / 2.0;
				bool anyKey = false;

				for (bool const h : d.hold)
				{
					anyKey = anyKey || h;
				}

				run.shots++;
				run.worstAcross = over > run.worstAcross ? (int)ceil(over) : run.worstAcross;
				run.worstAcross = anyKey ? 99999 : run.worstAcross;   // a shot with a key held would move during it
				run.rounds.push_back(fmod(atan2(seen.place[0] - centre[0], -(seen.place[2] - centre[2])) * 180.0 / kPi + 360.0, 360.0));
			}

			run.done = d.done;
		}

		return run;
	}

	// Each shot's round, in order, is about `step` past the one before
	bool GoesRound(std::vector<double> const &rounds, double step)
	{
		for (size_t i = 1; i < rounds.size(); i++)
		{
			double const gone = fmod(rounds[i] - rounds[i - 1] + 360.0, 360.0);

			if (fabs(gone - step) > 3.0)
			{
				return false;
			}
		}

		return !rounds.empty();
	}
}

int main()
{
	int32_t const mins[3] = { 1000, -1500, 4000 };
	int32_t const maxs[3] = { 1600, -500, 4800 };

	// the camera a few metres off, looking anywhere, at the editor's starting speed
	Camera const start = { { -2000.0, -800.0, 1000.0 }, 300, 100, 0, 6, 16 };
	Run const run = Drive(start, mins, maxs);

	Check(run.done && run.shots == 8, "the orbit ends with 8 shots round the box (" + std::to_string(run.shots) + " shots, " + std::to_string(run.frames) + " frames)");
	Check(run.worstAcross <= 1, "at every shot no key is held and the box's centre is within half a step of the middle (worst " + std::to_string(run.worstAcross) + " mm over)");
	Check(GoesRound(run.rounds, 45.0), "the shots go round 45 degrees at a time");

	// ONE STOP BETWEEN THE MAP'S AXES (added 2026-12-20: the tours' pictures are taken 45 degrees up and 45 degrees round from an axis, never along one):
	// a step of 360 is a single stop, and FROM puts it where asked
	Run const one = Drive(start, mins, maxs, 360.0, 45.0);

	Check(one.done && one.shots == 1 && one.rounds.size() == 1 && fabs(one.rounds[0] - 45.0) < 3.0 && one.worstAcross <= 1,
		"orbit step 360 from 45: one shot, 45 degrees round (" + std::to_string(one.shots) + " shots, at " + (one.rounds.empty() ? std::string("none") : std::to_string(one.rounds[0])) + ")");

	Run const offset = Drive(start, mins, maxs, 90.0, 45.0);
	bool offAxes = offset.rounds.size() == 4;

	for (double const r : offset.rounds)
	{
		offAxes = offAxes && fabs(fmod(r, 90.0) - 45.0) < 3.0;
	}

	Check(offset.done && offAxes && GoesRound(offset.rounds, 90.0), "orbit step 90 from 45: four shots, at 45, 135, 225 and 315 round, none on an axis");

	KeyOrbit pastRound;
	std::string pastRoundWhy;

	bool const pastRoundMade = KeyOrbit_Start(&pastRound, "box", mins, maxs, 45.0, 45.0, 0.0, 360.0, Seen(start), &pastRoundWhy);   // first, so the words are its own

	Check(!pastRoundMade && pastRoundWhy.find("first stop") != std::string::npos, "a first stop of 360 degrees is refused (" + pastRoundWhy + ")");
	Check(run.frames < 400 && run.fastFrames > run.frames / 4 && !run.fastShot, "it takes under 400 frames, the way mostly in fast frames, no shot from one (" + std::to_string(run.frames) + " frames, " +
		std::to_string(run.fastFrames) + " fast)");
	Check(run.said.size() == 8 && run.said[0].find("stop 1 of 8") != std::string::npos && run.said[0].find("ran out") == std::string::npos,
		"each stop says its line, none ran out of frames (" + (run.said.empty() ? std::string("none") : run.said[0]) + ")");

	for (std::string const &line : run.said)
	{
		printf("     %s\n", line.c_str());
	}

	// the turn keys the other way round from the orbit's first guess: it learns, and still goes round
	Camera backwards = start;

	backwards.turnStep = -16;

	Run const learned = Drive(backwards, mins, maxs);

	Check(learned.done && learned.shots == 8 && learned.worstAcross <= 1 && GoesRound(learned.rounds, 45.0), "with the turn keys turning the other way, it learns and goes round the same");

	// far away (40 metres): ] raises the speed for the way, and it still ends in time
	Camera far = start;

	far.place[0] = -40000.0;

	Run const farRun = Drive(far, mins, maxs);

	Check(farRun.done && farRun.shots == 8 && farRun.worstAcross <= 1 && GoesRound(farRun.rounds, 45.0) && farRun.frames < 600, "from 40 metres away it gets there faster and goes round (" + std::to_string(farRun.frames) + " frames)");

	// straight above the centre: no bearing round it (atan2 of two zeros, whose answer hung on the zeros' signs: stop 0 on Windows, 180 on
	// Linux), so it starts at stop 0 on every build, and still goes round
	std::string why;
	Camera above = start;

	above.place[0] = (mins[0] + maxs[0]) / 2.0;
	above.place[1] = mins[1] - 3000.0;
	above.place[2] = (mins[2] + maxs[2]) / 2.0;

	KeyOrbit aboveOrbit;

	Check(KeyOrbit_Start(&aboveOrbit, "box", mins, maxs, 45.0, 45.0, 0.0, 0.0, Seen(above), &why) && aboveOrbit.first == 0, "a camera straight above the centre starts at stop 0 (" +
		std::to_string(aboveOrbit.first) + ")");

	Run const aboveRun = Drive(above, mins, maxs);

	Check(aboveRun.done && aboveRun.shots == 8 && aboveRun.worstAcross <= 1 && GoesRound(aboveRun.rounds, 45.0), "from straight above it goes round the same (" +
		std::to_string(aboveRun.frames) + " frames)");

	// a stop at a turn of exactly a quarter: there the look keys move the editor's roll, not its look, and the view looks down all the same. The pitch reads the
	// way the camera faces, so it gets there as at any other stop (it read the look, saw it never move, and pressed for its whole 240 frames: Waypoint's stop 7,
	// 2026-12-19). From a turn of 0 the turn keys' steps of 16 land on 3072 exactly
	Camera quarter = start;

	quarter.turn = 0;

	Run const quarterRun = Drive(quarter, mins, maxs);
	bool atQuarter = false;
	bool ranOut = false;

	for (std::string const &line : quarterRun.said)
	{
		atQuarter = atQuarter || line.find("turn 1024 look") != std::string::npos || line.find("turn 3072 look") != std::string::npos;
		ranOut = ranOut || line.find("ran out") != std::string::npos;
	}

	Check(atQuarter, "from a turn of 0 a stop stands at a turn of exactly a quarter, 1024 or 3072 (the case below)");
	Check(quarterRun.done && quarterRun.shots == 8 && quarterRun.worstAcross <= 1 && GoesRound(quarterRun.rounds, 45.0) && !ranOut && quarterRun.frames < 400,
		"at a quarter turn, where the look keys move the roll, it still pitches to the centre, none ran out of frames (" + std::to_string(quarterRun.frames) + " frames)");

	for (size_t i = 0; i < quarterRun.said.size(); i++)
	{
		printf("     frame %d: %s\n", quarterRun.saidAt[i], quarterRun.said[i].c_str());
	}

	// the step's words
	std::vector<KeyStep> steps;

	Check(KeyScript_Parse("orbit:minigun0", &steps, &why) && steps.size() == 1 && steps[0].kind == KeyStepKind::Orbit && steps[0].text == "minigun0" && steps[0].up == 45 &&
		steps[0].around == 45 && steps[0].distance == 0 && KeyScript_StepFrames(steps[0]) == kKeyScriptOrbitFrames, "orbit:minigun0 is an orbit at 45 up, 45 round, the box's distance");
	Check(KeyScript_Parse("wait:5,orbit:light_3:30:90:2500,shot", &steps, &why) && steps.size() == 3 && steps[1].text == "light 3" && steps[1].up == 30 && steps[1].around == 90 &&
		steps[1].distance == 2500, "orbit:light_3:30:90:2500: the light named with its space, 30 up, 90 round, 2.5 m");

	char const *const refused[] = { "orbit:", "orbit:a:0", "orbit:a:90", "orbit:a:45:9", "orbit:a:45:361", "orbit:a:45:45:100001", "orbit:a:45:45:0:360", "orbit:a:45:45:0:1:2", "orbit:a!b", "orbit:a:-5" };

	for (char const *const script : refused)
	{
		bool const read = KeyScript_Parse(script, &steps, &why);   // first, so the words below are this script's

		Check(!read && steps.empty() && why.find("orbit") != std::string::npos, std::string("refused: ") + script + " (said: " + why + ")");
	}

	Check(!KeyScript_Parse(("orbit:" + std::string(65, 'a')).c_str(), &steps, &why), "refused: a name past 64 letters");

	// THE WALL CHECK's answers (KeyOrbit_NotClear): an orbit of four stops leaves a stop out and goes on; a one-stop orbit goes 45 degrees round to the right at a time, then in by a
	// quarter, once, and then fails
	{
		KeyOrbit four;
		std::string said;

		Check(KeyOrbit_Start(&four, "box", mins, maxs, 45.0, 90.0, 0.0, 45.0, Seen(start), &why), "a four-stop orbit from 45 starts");
		four.phase = 4;   // as when a stop's shot was asked
		Check(KeyOrbit_NotClear(&four, &said) == KeyOrbitReject::Skipped && four.skipped == 1 && four.phase == 4 && four.at == 0 && said.find("left out") != std::string::npos,
			"a stop that is not clear in an orbit of four is left out (" + said + ")");

		KeyOrbit one;
		double const asked = 45.0;
		double const firstDistance = [&]() { KeyOrbit probe; KeyOrbit_Start(&probe, "box", mins, maxs, 45.0, 360.0, 0.0, asked, Seen(start), &why); return probe.distance; }();

		Check(KeyOrbit_Start(&one, "box", mins, maxs, 45.0, 360.0, 0.0, asked, Seen(start), &why) && one.stops.size() == 1, "a one-stop orbit at 45 starts");

		bool turnsRight = true;

		for (int turn = 1; turn <= 7; turn++)
		{
			one.phase = 4;
			KeyOrbitReject const what = KeyOrbit_NotClear(&one, &said);

			turnsRight = turnsRight && what == KeyOrbitReject::Retry && fabs(KeyOrbit_AroundOf(one, 0) - fmod(asked + 45.0 * turn, 360.0)) < 1e-9 && one.phase == 0 && one.at == 0 &&
				fabs(one.distance - firstDistance) < 1e-6;
		}

		Check(turnsRight, "a one-stop orbit that is not clear goes 45 degrees further round to the right each time: 90, 135 ... 360 (said last: " + said + ")");

		one.phase = 4;
		Check(KeyOrbit_NotClear(&one, &said) == KeyOrbitReject::Retry && one.movedIn && fabs(KeyOrbit_AroundOf(one, 0) - asked) < 1e-9 && fabs(one.distance - firstDistance * 0.75) < 1e-6 &&
			said.find("three quarters") != std::string::npos, "after the eight places it is made again at three quarters of the distance, from the asked place (" + said + ")");

		bool secondRound = true;

		for (int turn = 1; turn <= 7; turn++)
		{
			one.phase = 4;
			secondRound = secondRound && KeyOrbit_NotClear(&one, &said) == KeyOrbitReject::Retry && fabs(one.distance - firstDistance * 0.75) < 1e-6;
		}

		one.phase = 4;
		Check(secondRound && KeyOrbit_NotClear(&one, &said) == KeyOrbitReject::Failed && one.failed && said.find("the step fails") != std::string::npos,
			"at three quarters it tries the 8 places once more and then fails with its line (" + said + ")");
	}

	// THE SUBJECT "-selected" (added 2026-12-21 for the AvP port): the orbit goes round the one object selected when its step starts, by that object's name, so a tour that orbits what
	// Find Small Modules chose follows the module it chose (the Construction tour orbited the storage cube by name, and went stale when the cube left every list)
	{
		KeyOrbitObject const cage = { "AVPXCAGE", { 1, 0, 0, 0, 0, 0, 0, 0 } };
		KeyOrbitObject const newbs1 = { "NEWBS1", { 2, 0, 0, 0, 0, 0, 0, 0 } };
		KeyOrbitObject const base1b = { "base1b", { 3, 0, 0, 0, 0, 0, 0, 0 } };
		std::vector<KeyOrbitObject> const level = { cage, newbs1, base1b };
		std::string said;

		Check(KeyScript_Parse("orbit:-selected:45:360:3000:135", &steps, &why) && steps.size() == 1 && steps[0].kind == KeyStepKind::Orbit && steps[0].text == kKeyOrbitSelected,
			"orbit:-selected:45:360:3000:135 is an orbit step whose subject is the word -selected");

		std::string const name = KeyOrbit_SelectedName(1, newbs1.id, level, &said);

		Check(name == "NEWBS1", "one object selected (NEWBS1, as Find Small Modules leaves it): the orbit's subject is its name (\"" + name + "\", said: " + said + ")");
		Check(KeyOrbit_SelectedName(1, cage.id, level, &said) == "AVPXCAGE", "the same word follows the selection: AVPXCAGE when that one is selected");

		Check(KeyOrbit_SelectedName(0, newbs1.id, level, &said).empty() && said.find("nothing") != std::string::npos, "refused: nothing selected, or not an object (" + said + ")");
		Check(KeyOrbit_SelectedName(2, newbs1.id, level, &said).empty() && said.find("2 objects") != std::string::npos, "refused: two objects selected (" + said + ")");

		uint8_t const stranger[8] = { 9, 9, 9, 9, 9, 9, 9, 9 };

		Check(KeyOrbit_SelectedName(1, stranger, level, &said).empty() && said.find("not among") != std::string::npos, "refused: a key no object of the level has (" + said + ")");

		// HOSTILE: the names are the level file's
		std::string const tooLong(kKeyScriptMostOrbitName + 1, 'a');
		KeyOrbitObject const unnamed = { nullptr, { 4, 0, 0, 0, 0, 0, 0, 0 } };
		KeyOrbitObject const empty = { "", { 5, 0, 0, 0, 0, 0, 0, 0 } };
		KeyOrbitObject const control = { "bad\nname", { 6, 0, 0, 0, 0, 0, 0, 0 } };
		KeyOrbitObject const longName = { tooLong.c_str(), { 7, 0, 0, 0, 0, 0, 0, 0 } };
		std::vector<KeyOrbitObject> const odd = { unnamed, empty, control, longName };
		bool allRefused = true;

		for (KeyOrbitObject const &one : odd)
		{
			allRefused = allRefused && KeyOrbit_SelectedName(1, one.id, odd, &said).empty() && said.find("name") != std::string::npos;
		}

		Check(allRefused, "refused: a selected object with no name, an empty one, a line break in it, or one past " + std::to_string(kKeyScriptMostOrbitName) + " letters (" + said + ")");

		// two objects with the selected one's name: the orbit finds its subject by name, so it could go round the other one
		KeyOrbitObject const twin = { "NEWBS1", { 8, 0, 0, 0, 0, 0, 0, 0 } };
		std::vector<KeyOrbitObject> const twins = { cage, newbs1, twin };

		Check(KeyOrbit_SelectedName(1, newbs1.id, twins, &said).empty() && said.find("another object") != std::string::npos, "refused: another object has the selected one's name (" + said + ")");
	}

	printf(checksFailed ? "key_orbit: %d checks FAILED\n" : "key_orbit: every check passed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
