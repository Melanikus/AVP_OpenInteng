// key_orbit.cpp: -keys' orbit step, the camera driven round a subject by its own keys (key_orbit.h says what and why). Written 2026-12-19 for AVP_OpenInteng.

#include "key_orbit.h"

#include <math.h>
#include <stdio.h>
#include <string.h>   // memcmp: the selected key against each object's

namespace host
{
	namespace
	{
		double const kPi = 3.14159265358979323846;
		double const kUnitsPerRadian = 4096.0 / (2.0 * kPi);
		int const kFramesForTheWay = 40;   // the speed is raised until the way left takes about this many frames
		// The editor keeps the camera's place in whole millimetres, so a place is seen up to about 0.9 mm off where it is (half a millimetre on each axis).
		// "Within half a step" allows this much more: with no margin a place just past half a step stepped across and was seen just past it the other way,
		// and the keys went back and forth for the phase's 240 frames (the orbit's unit test, a camera starting at turn 0, 2026-12-19)
		double const kPlaceRoundingMm = 1.0;

		// A difference of turns held to -2048..2047 (the shorter way round)
		int Wrapped(int difference)
		{
			int d = difference % 4096;

			if (d < -2048)
			{
				d += 4096;
			}
			else if (d >= 2048)
			{
				d -= 4096;
			}

			return d;
		}

		// How far a difference of places lies along one of the camera's axes (65536 long), in millimetres
		double Along(double const off[3], int32_t const axis[3])
		{
			return (off[0] * axis[0] + off[1] * axis[1] + off[2] * axis[2]) / 65536.0;
		}

		void Hold(KeyOrbitDo *out, KeyOrbitKey key)
		{
			out->hold[(size_t)key] = true;
		}

		// The move keys toward a place: along each of the camera's own axes, the key for that way while the place is more than half a step and kPlaceRoundingMm off
		// along it (one step then lands within that; stepMm: what a move key carries the camera in the next frame). True when it is within that along all three.
		bool MoveToward(KeyOrbitSeen const &seen, double const target[3], double stepMm, KeyOrbitDo *out)
		{
			if (!seen.axes)
			{
				return false;
			}

			double const off[3] = { target[0] - seen.place[0], target[1] - seen.place[1], target[2] - seen.place[2] };
			double const along[3] = { Along(off, seen.forward), Along(off, seen.right), Along(off, seen.down) };
			KeyOrbitKey const more[3] = { KeyOrbitKey::Forward, KeyOrbitKey::Right, KeyOrbitKey::Down };
			KeyOrbitKey const less[3] = { KeyOrbitKey::Back, KeyOrbitKey::Left, KeyOrbitKey::Up };
			double const half = stepMm / 2.0 + kPlaceRoundingMm;
			bool there = true;

			for (int k = 0; k < 3; k++)
			{
				if (along[k] > half)
				{
					Hold(out, more[k]);
					there = false;
				}
				else if (along[k] < -half)
				{
					Hold(out, less[k]);
					there = false;
				}
			}

			return there;
		}

		// One of the angle keys toward a number: `way` is +1 when `bigger` makes the number bigger; within `near` of it, nothing is held. True when within.
		bool AngleToward(int difference, int near, int way, KeyOrbitKey bigger, KeyOrbitKey smaller, KeyOrbitDo *out)
		{
			if (difference <= near && difference >= -near)
			{
				return true;
			}

			bool const wantBigger = difference > 0;

			Hold(out, wantBigger == (way > 0) ? bigger : smaller);
			return false;
		}

		// Half of what one frame of an angle key turns (seen as the keys were held), at least 2 4096ths
		int Near(int seenStep)
		{
			return seenStep / 2 + 1 > 2 ? seenStep / 2 + 1 : 2;
		}

		// ] or [ toward a speed that covers the way left in about kFramesForTheWay frames, never below the speed the orbit began at nor above kKeyOrbitMostSpeed
		void SpeedFor(KeyOrbit const &orbit, KeyOrbitSeen const &seen, double const target[3], double stepMm, KeyOrbitDo *out)
		{
			if (orbit.speedDead || seen.speed <= 0 || stepMm <= 0.0)
			{
				return;
			}

			double const off[3] = { target[0] - seen.place[0], target[1] - seen.place[1], target[2] - seen.place[2] };
			double const way = sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]);
			double const perUnit = stepMm / seen.speed;   // millimetres a frame for each unit of speed
			int want = (int)ceil(way / (kFramesForTheWay * perUnit) / 3.0) * 3;

			want = want < orbit.startSpeed ? orbit.startSpeed : (want > kKeyOrbitMostSpeed ? kKeyOrbitMostSpeed : want);

			if (seen.speed < want)
			{
				out->speedPress = 1;
			}
			else if (seen.speed > want + 3)
			{
				out->speedPress = -1;
			}
		}

		// The look that puts the centre straight ahead up and down, from where the camera is (positive down; the game's y points down)
		int LookAtTheCentre(KeyOrbit const &orbit, KeyOrbitSeen const &seen)
		{
			double const dx = orbit.centre[0] - seen.place[0], dy = orbit.centre[1] - seen.place[1], dz = orbit.centre[2] - seen.place[2];

			return (int)floor(atan2(dy, sqrt(dx * dx + dz * dz)) * kUnitsPerRadian + 0.5);
		}

		// The look the camera really faces (positive down), from its turn, look and roll. The editor keeps the camera as those three numbers, taken back from its
		// matrix each frame a key turns it (LevelView_AnglesOfMatrix), and at a turn of a quarter (1024 or 3072) the look and the roll turn about the same axis:
		// there a look key moves the roll and leaves the look at 0, while the view looks down all the same. This is the facing's own up or down: its look, and
		// at a turn near a quarter its roll too. Measured 2026-12-19: Waypoint's stop 7 stood at turn 3072, look 0, roll 3549 and faced 547 down, the drop to
		// the waypoint's centre over its distance across; base2a's stop 7, turn 3070 look 510 roll 4073, faced 533 down where its centre lay 534 down
		int FacingLook(KeyOrbitSeen const &seen)
		{
			double const turn = seen.turn / kUnitsPerRadian, look = seen.look / kUnitsPerRadian, roll = seen.roll / kUnitsPerRadian;
			double const down = sin(look) * cos(roll) + cos(look) * sin(turn) * sin(roll);

			return (int)floor(asin(down > 1.0 ? 1.0 : (down < -1.0 ? -1.0 : down)) * kUnitsPerRadian + 0.5);
		}

		// What last frame's keys did to the angles: which way each turns, and how far a frame of its kind (a -keys frame or a fast one)
		void Learn(KeyOrbit *orbit, KeyOrbitSeen const &seen)
		{
			KeyOrbitDo const &was = orbit->last;
			int *const learned = orbit->steps[was.fast ? 1 : 0];
			int const turned = Wrapped(seen.turn - orbit->lastTurn);
			int const looked = FacingLook(seen) - orbit->lastFacingLook;   // the way it faces, not its look: at a quarter turn a look key moves the roll
			int const rolled = Wrapped(seen.roll - orbit->lastRoll);
			bool const turnKey = was.hold[(size_t)KeyOrbitKey::TurnLeft] != was.hold[(size_t)KeyOrbitKey::TurnRight];
			bool const lookKey = was.hold[(size_t)KeyOrbitKey::LookDown] != was.hold[(size_t)KeyOrbitKey::LookUp];
			bool const rollKey = was.hold[(size_t)KeyOrbitKey::RollLeft] != was.hold[(size_t)KeyOrbitKey::RollRight];

			if (orbit->started && turnKey && turned != 0)
			{
				orbit->turnWay = (turned > 0) == was.hold[(size_t)KeyOrbitKey::TurnLeft] ? 1 : -1;
				learned[0] = turned < 0 ? -turned : turned;
			}

			if (orbit->started && lookKey && looked != 0)
			{
				orbit->lookWay = (looked > 0) == was.hold[(size_t)KeyOrbitKey::LookDown] ? 1 : -1;
				learned[1] = looked < 0 ? -looked : looked;
			}

			if (orbit->started && rollKey && rolled != 0)
			{
				orbit->rollWay = (rolled > 0) == was.hold[(size_t)KeyOrbitKey::RollLeft] ? 1 : -1;
				learned[2] = rolled < 0 ? -rolled : rolled;
			}

			bool anyKey = false;

			for (bool const held : was.hold)
			{
				anyKey = anyKey || held;
			}

			bool const moved = turned != 0 || looked != 0 || rolled != 0 || seen.place[0] != orbit->lastPlace[0] || seen.place[1] != orbit->lastPlace[1] ||
				seen.place[2] != orbit->lastPlace[2];

			orbit->still = orbit->started && anyKey && !moved ? orbit->still + 1 : 0;

			if (orbit->started && was.speedPress != 0 && seen.speed == orbit->lastSpeed)
			{
				orbit->speedDead = true;
			}
		}

		// The keys of the level, travel or pitch phase toward this stop, at one kind of frame: `steps` what a frame of each angle key turns (turn, look, roll), `stepMm`
		// what a move key carries the camera. True when the phase is reached as finely as that kind of frame goes.
		bool PhaseKeys(KeyOrbit const &orbit, KeyOrbitSeen const &seen, OrbitCamera const &stop, double const place[3], int const steps[3], double stepMm, KeyOrbitDo *out)
		{
			if (orbit.phase == 0)
			{
				// LEVEL, the moves and the speed already under way (the keypad's * is held by the caller); where * does not level the view, the look keys, then the
				// roll keys (never both at once: rolling while looking down turns the view too)
				bool level = seen.look <= Near(steps[1]) && seen.look >= -Near(steps[1]);
				bool upright = Wrapped(seen.roll) <= Near(steps[2]) && Wrapped(seen.roll) >= -Near(steps[2]);

				if (!(level && upright) && orbit.levelDead)
				{
					level = AngleToward(-seen.look, Near(steps[1]), orbit.lookWay, KeyOrbitKey::LookDown, KeyOrbitKey::LookUp, out);
					upright = level && AngleToward(Wrapped(-seen.roll), Near(steps[2]), orbit.rollWay, KeyOrbitKey::RollLeft, KeyOrbitKey::RollRight, out);
				}

				MoveToward(seen, place, stepMm, out);
				SpeedFor(orbit, seen, place, stepMm, out);
				return level && upright;
			}

			if (orbit.phase == 1)
			{
				// TRAVEL: turned to the stop's way round, and there
				bool const turned = AngleToward(Wrapped(stop.turn - seen.turn), Near(steps[0]), orbit.turnWay, KeyOrbitKey::TurnLeft, KeyOrbitKey::TurnRight, out);
				bool const there = MoveToward(seen, place, stepMm, out);

				SpeedFor(orbit, seen, place, stepMm, out);
				return turned && there;
			}

			// PITCH: the centre straight ahead up and down, as the camera really faces (FacingLook: at a quarter turn its look never moves)
			return AngleToward(LookAtTheCentre(orbit, seen) - FacingLook(seen), Near(steps[1]), orbit.lookWay, KeyOrbitKey::LookDown, KeyOrbitKey::LookUp, out);
		}

		std::string CameraWords(KeyOrbitSeen const &seen)
		{
			char line[128];

			snprintf(line, sizeof(line), "camera %d %d %d turn %d look %d roll %d", (int)seen.place[0], (int)seen.place[1], (int)seen.place[2], seen.turn, seen.look, seen.roll);
			return line;
		}
	}

	double KeyOrbit_AroundOf(KeyOrbit const &orbit, int n)
	{
		int const count = (int)orbit.stops.size();

		return count > 0 ? fmod(orbit.around0 + (double)((orbit.first + n) % count) * orbit.step, 360.0) : 0.0;
	}

	bool KeyOrbit_Start(KeyOrbit *orbit, std::string const &name, int32_t const mins[3], int32_t const maxs[3], double up, double step, double distance, double from,
		KeyOrbitSeen const &seen, std::string *why)
	{
		*orbit = KeyOrbit();
		orbit->name = name;
		orbit->up = up;
		orbit->step = step;
		orbit->around0 = from;

		int const count = (int)floor(360.0 / step + 0.5);

		// a step of 360 is one stop: a single view (the tours' pictures are taken from one place between the map's axes, 45 degrees up)
		if (!(step >= 360.0 / kKeyOrbitMostStops && step <= 360.0) || count < 1 || count > kKeyOrbitMostStops || !(from >= 0.0 && from < 360.0))
		{
			*why = "the step round is not 10 to 360 degrees, or the first stop not 0 to 359";
			return false;
		}

		for (int k = 0; k < 3; k++)
		{
			orbit->centre[k] = ((double)mins[k] + (double)maxs[k]) / 2.0;
		}

		for (int n = 0; n < count; n++)
		{
			OrbitCamera spot = {};
			double used = 0.0;

			if (!CameraOrbit_Place(mins, maxs, fmod(from + n * step, 360.0), up, distance, &spot, &used))
			{
				*why = "its box gives no place for the camera inside the camera's limits";
				return false;
			}

			orbit->stops.push_back(spot);
			orbit->distance = used;
		}

		// the first stop: the nearest round to where the camera is (CameraOrbit_Place puts the camera at the centre + (sin a, ., -cos a) across). A camera
		// on the centre's upright line (straight above or below it, within a millimetre) has no bearing round it: atan2 of two zeros, whose answer
		// hangs on the zeros' signs, and those differ between compilers (the same run started at stop 0 on Windows and at 180 on Linux, 2026-12-19).
		// That camera starts at stop 0 on every build.
		double const across = (double)seen.place[0] - orbit->centre[0];
		double const along = (double)seen.place[2] - orbit->centre[2];
		double const around = fabs(across) < 1.0 && fabs(along) < 1.0 ? 0.0 : atan2(across, -along) * 180.0 / kPi;

		orbit->first = ((int)floor(fmod(around - from + 720.0, 360.0) / step + 0.5)) % count;   // counted from stop 0, at `from`
		orbit->startSpeed = seen.speed;
		for (int k = 0; k < 3; k++)
		{
			orbit->mins[k] = mins[k];
			orbit->maxs[k] = maxs[k];
		}
		orbit->askedAround = from;
		orbit->askedDistance = distance;
		return true;
	}

	KeyOrbitReject KeyOrbit_NotClear(KeyOrbit *orbit, std::string *said)
	{
		int const count = (int)orbit->stops.size();
		char line[240];

		if (count > 1)
		{
			orbit->skipped++;
			orbit->phase = 4;   // the stop is over: the next frame goes on to the next one, with no shot taken
			snprintf(line, sizeof(line), "keys: orbit %s: stop %d of %d (%.0f round) left out: no picture is taken there", orbit->name.c_str(), orbit->at + 1, count, KeyOrbit_AroundOf(*orbit, orbit->at));
			*said = line;
			return KeyOrbitReject::Skipped;
		}

		// a one-stop orbit: the next place. The place is worked out from the box again (the same call as the start's), 45 degrees further round
		double distance = orbit->askedDistance;

		if (orbit->turned < 7)
		{
			orbit->turned++;
		}
		else if (!orbit->movedIn)
		{
			orbit->movedIn = true;
			orbit->turned = 0;
			distance = (orbit->distance > 0.0 ? orbit->distance : distance) * 0.75;
			orbit->askedDistance = distance;   // the new distance holds from here
		}
		else
		{
			orbit->failed = true;
			snprintf(line, sizeof(line), "keys: orbit %s: no stop is clear: not at any of the 8 places round it, nor at three quarters of the distance: the step fails", orbit->name.c_str());
			*said = line;
			return KeyOrbitReject::Failed;
		}

		double const around = fmod(orbit->askedAround + 45.0 * orbit->turned, 360.0);
		OrbitCamera spot = {};
		double used = 0.0;

		if (!CameraOrbit_Place(orbit->mins, orbit->maxs, around, orbit->up, orbit->movedIn ? distance : orbit->askedDistance, &spot, &used))
		{
			orbit->failed = true;
			snprintf(line, sizeof(line), "keys: orbit %s: no stop is clear: the next place is past the camera's limits: the step fails", orbit->name.c_str());
			*said = line;
			return KeyOrbitReject::Failed;
		}

		orbit->stops[0] = spot;
		orbit->distance = used;
		orbit->around0 = around;
		orbit->first = 0;
		orbit->at = 0;
		orbit->phase = 0;
		orbit->phaseFrames = 1;
		orbit->late.clear();
		orbit->levelPresses = 0;
		orbit->still = 0;
		snprintf(line, sizeof(line), "keys: orbit %s: stop 1 is not clear: trying %.0f round (%d turns of 45 to the right from the %.0f asked)%s, %.0f mm from its centre", orbit->name.c_str(), around,
			orbit->turned, orbit->askedAround, orbit->movedIn ? ", at three quarters of the distance" : "", orbit->distance);
		*said = line;
		return KeyOrbitReject::Retry;
	}

	void KeyOrbit_Frame(KeyOrbit *orbit, KeyOrbitSeen const &seen, KeyOrbitDo *out)
	{
		*out = KeyOrbitDo();

		Learn(orbit, seen);

		int const count = (int)orbit->stops.size();

		orbit->frames++;
		orbit->phaseFrames++;

		if (count == 0 || orbit->at >= count)
		{
			out->done = true;
		}
		else if (orbit->frames > kKeyOrbitMostFrames)
		{
			char line[200];

			snprintf(line, sizeof(line), "keys: orbit %s: ended after %d frames, %d of %d stops done; ", orbit->name.c_str(), kKeyOrbitMostFrames, orbit->at, count);
			out->said = line + CameraWords(seen);
			out->done = true;
		}
		else
		{
			// the shot asked last frame has been drawn: on to the next stop (its keys act from the frame after the shot's)
			if (orbit->phase == 4)
			{
				orbit->at++;
				orbit->phase = 0;
				orbit->phaseFrames = 1;
				orbit->late.clear();
				orbit->levelPresses = 0;

				if (orbit->at >= count)
				{
					out->done = true;
				}
			}

			OrbitCamera const &stop = orbit->stops[(size_t)((orbit->first + (orbit->at < count ? orbit->at : 0)) % count)];
			double const place[3] = { (double)stop.place[0], (double)stop.place[1], (double)stop.place[2] };
			bool const stuck = orbit->still >= 5;   // five frames of keys that moved nothing: this phase can't be done here
			bool const late = orbit->phaseFrames > kKeyOrbitMostPhaseFrames || stuck;
			static char const *const kPhaseNames[4] = { "level", "travel", "pitch", "centre" };

			if (!out->done && late && orbit->phase < 4)
			{
				orbit->late += std::string(orbit->late.empty() ? "" : ", ") + kPhaseNames[orbit->phase] + (stuck ? " (the keys moved nothing)" : "");
				orbit->still = 0;
			}

			if (!out->done && orbit->phase <= 2)
			{
				// LEVEL, TRAVEL, PITCH (PhaseKeys). In fast frames while the phase is farther off than a fast frame goes finely; the last of it in -keys frames
				int const *const slow = orbit->steps[0];
				bool pressLevel = false;

				if (orbit->phase == 0)
				{
					// the keypad's * (one frame levels the view and takes any roll off), at most twice a stop: when it does not level the view, PhaseKeys' look and roll keys do
					bool const levelNow = seen.look <= Near(slow[1]) && seen.look >= -Near(slow[1]) && Wrapped(seen.roll) <= Near(slow[2]) && Wrapped(seen.roll) >= -Near(slow[2]);

					if (!levelNow && !orbit->levelDead && orbit->levelPresses >= 2)
					{
						orbit->levelDead = true;
					}
					else if (!levelNow && !orbit->levelDead)
					{
						pressLevel = true;
						orbit->levelPresses++;
					}
				}

				bool reached = seen.fastStepMm > 0.0 && PhaseKeys(*orbit, seen, stop, place, orbit->steps[1], seen.fastStepMm, out);

				out->fast = seen.fastStepMm > 0.0 && !reached;

				if (!out->fast)
				{
					*out = KeyOrbitDo();
					reached = PhaseKeys(*orbit, seen, stop, place, slow, seen.stepMm, out);
				}

				if (pressLevel)
				{
					Hold(out, KeyOrbitKey::Level);
					reached = false;
				}

				if (reached || late)
				{
					if (orbit->phase == 2)
					{
						*out = KeyOrbitDo();   // the centring starts from a still camera
					}

					orbit->phase++;
					orbit->phaseFrames = 0;
				}
			}
			else if (!out->done && orbit->phase == 3)
			{
				// CENTRE: at the slowest speed, a step at a time across and up or down until the centre is within half a step (and kPlaceRoundingMm) of the middle
				if (seen.speed > seen.speedLeast && !late && !orbit->speedDead)
				{
					out->speedPress = -1;
				}
				else
				{
					double const off[3] = { orbit->centre[0] - seen.place[0], orbit->centre[1] - seen.place[1], orbit->centre[2] - seen.place[2] };
					double const across = seen.axes ? Along(off, seen.right) : 0.0;
					double const downward = seen.axes ? Along(off, seen.down) : 0.0;
					double const half = seen.stepMm / 2.0 + kPlaceRoundingMm;
					bool centred = true;

					if (!late && across > half)
					{
						Hold(out, KeyOrbitKey::Right);
						centred = false;
					}
					else if (!late && across < -half)
					{
						Hold(out, KeyOrbitKey::Left);
						centred = false;
					}

					if (!late && downward > half)
					{
						Hold(out, KeyOrbitKey::Down);
						centred = false;
					}
					else if (!late && downward < -half)
					{
						Hold(out, KeyOrbitKey::Up);
						centred = false;
					}

					if (centred)
					{
						char line[240];

						snprintf(line, sizeof(line), "keys: orbit %s: stop %d of %d, %.0f round, %.0f up, %.0f mm from its centre: ", orbit->name.c_str(), orbit->at + 1, count,
							KeyOrbit_AroundOf(*orbit, orbit->at), orbit->up, orbit->distance);
						out->said = line + CameraWords(seen) + (orbit->late.empty() ? std::string() : "; ran out of frames in: " + orbit->late);
						out->shot = true;
						orbit->phase = 4;
					}
				}
			}
		}

		orbit->last = *out;
		orbit->lastTurn = seen.turn;
		orbit->lastRoll = seen.roll;
		orbit->lastFacingLook = FacingLook(seen);
		orbit->lastSpeed = seen.speed;

		for (int k = 0; k < 3; k++)
		{
			orbit->lastPlace[k] = seen.place[k];
		}

		orbit->started = true;
	}

	std::string KeyOrbit_SelectedName(size_t selectedObjects, uint8_t const selectedId[8], std::vector<KeyOrbitObject> const &objects, std::string *why)
	{
		if (selectedObjects == 0)
		{
			*why = "nothing is selected, or what is selected is not an object";
			return std::string();
		}

		if (selectedObjects > 1)
		{
			*why = std::to_string((unsigned long long)selectedObjects) + " objects are selected: it goes round one";
			return std::string();
		}

		KeyOrbitObject const *found = nullptr;

		for (KeyOrbitObject const &one : objects)
		{
			if (memcmp(one.id, selectedId, sizeof(one.id)) == 0)
			{
				found = &one;
				break;
			}
		}

		if (!found)
		{
			*why = "the one selected is not among the level's objects";
			return std::string();
		}

		// the name is the level file's: hostile. It must be one the orbit itself takes (orbit_command.cpp: 1 to 64 printable letters)
		std::string const name = found->name ? found->name : "";
		bool printable = !name.empty() && name.size() <= kKeyScriptMostOrbitName;

		for (char const letter : name)
		{
			printable = printable && (unsigned char)letter >= 32 && (unsigned char)letter <= 126;
		}

		if (!printable)
		{
			*why = "the one selected has no name an orbit takes (none, empty, longer than " + std::to_string((unsigned long long)kKeyScriptMostOrbitName) + " letters, or not printable)";
			return std::string();
		}

		for (KeyOrbitObject const &other : objects)
		{
			if (&other != found && other.name && name == other.name)
			{
				*why = "the one selected, " + name + ", has the name of another object too: the orbit finds its subject by its name, so it could go round the other one";
				return std::string();
			}
		}

		why->clear();
		return name;
	}
}
