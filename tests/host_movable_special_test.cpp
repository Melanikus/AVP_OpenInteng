// host_movable_special_test.cpp: movable.h's SPECIAL OBJECTS adapter (openinteng/modes/object-placement/movable_special.cpp) on the stock levels: for each of the five kinds (player start, particle
// generator, sound, AVP generator, bad guy; one is made with SpecialObject_Create when the level has none) the place and turn read, a new pose written through
// SpecialObject_Write and read back, every other field kept, the other objects left where they were, a saved copy taken by the game's own loader with the new pose, and a
// number no object of the kind has refused. The player start's matrix is checked against the game's own QuatToMat (avpx/avpx/engine/maths/maths.cpp:2374) of the turn with x y z negated, as
// the game reads every other kind's turn (object_setup.cpp:899-902, 3992-3995). Written 2026-11-18 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// THE HEADING (added 2026-12-17 for issue #171): an AVP generator's and a bad guy's turn is their AVPGENER heading; every heading's matrix and the heading read back from
// it are checked against the game's own CreateEulerMatrix, TransposeMatrixCH and MatrixToEuler (maths.cpp, linked with tests/game_maths_stand_ins.cpp).
// Since 2026-12-18 only where the game reads it (a bad guy by its type, a generator that is a multiplayer start: office.rif's first one is); the others keep their heading
// as it is and a turn given is not used, which the first generator of the three other levels and Hangar's queen check.
//
// HOW IT RUNS: tests/host_movable_special_test.args builds it; host_movable_special_test <level file> [...]. A non-zero result means a check failed.

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "mishchnk.hpp"

#include "level_file.h"
#include "movable.h"
#include "movable_matrix.h"
#include "special_objects_edit.h"

#include "3dc.h"   // the game's CreateEulerMatrix, TransposeMatrixCH and MatrixToEuler, for the heading's checks
#include "given_paths.h"   // GivenScratchFolder: the scratch folder the runner gives, made whole and checked

static std::string scratchFolder;   // the runner's scratch folder ({OUT}): every file this test makes goes under it

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	if (access != GENERIC_READ || creation != OPEN_EXISTING)
	{
		return INVALID_HANDLE_VALUE;
	}

	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

using namespace host;

struct KindCase
{
	MovableKind movable;
	SpecialKind special;
	char const *name;
	bool turns;
};

static KindCase const kCases[] =
{
	{ MovableKind::PlayerStart, SpecialKind::PlayerStart, "player start", true },
	{ MovableKind::ParticleGenerator, SpecialKind::ParticleGenerator, "particle generator", true },
	{ MovableKind::Sound, SpecialKind::Sound, "sound", false },
	{ MovableKind::AvpGenerator, SpecialKind::Generator, "AVP generator", true },   // by its heading (issue #171)
	{ MovableKind::BadGuy, SpecialKind::BadGuy, "bad guy", true },
};

static bool SameTurn(float const a[4], float const b[4], double tolerance)
{
	// a turn and its negative are the same turn
	double same = 0.0, opposite = 0.0;

	for (int i = 0; i < 4; i++)
	{
		same += fabs((double)a[i] - (double)b[i]);
		opposite += fabs((double)a[i] + (double)b[i]);
	}

	return same < tolerance || opposite < tolerance;
}

static bool IsIdentity(float const t[4])
{
	return t[0] == 0.0f && t[1] == 0.0f && t[2] == 0.0f && t[3] == 1.0f;
}

static MovableRef RefOf(MovableKind kind, int32_t number)
{
	MovableRef ref;

	ref.kind = kind;
	ref.number = number;
	return ref;
}

// Every field but the place, the matrix and the quaternion turn (and an AVPGENER's heading, its turn)
static bool SameButPose(SpecialObject const &a, SpecialObject const &b)
{
	bool const headingIsPose = a.kind == SpecialKind::Generator || a.kind == SpecialKind::BadGuy;

	return a.kind == b.kind && a.number == b.number && a.name == b.name && (headingIsPose || a.heading == b.heading) && a.type == b.type && a.flags == b.flags && a.texture == b.texture &&
		a.subType == b.subType && a.extra1 == b.extra1 && a.extra2 == b.extra2 && memcmp(a.module, b.module, 8) == 0 && a.inner == b.inner && a.outer == b.outer &&
		a.volume == b.volume && a.pitch == b.pitch && a.soundFlags == b.soundFlags && a.probability == b.probability && a.wav == b.wav && a.particleType == b.particleType &&
		a.particleFlags == b.particleFlags && a.time == b.time && a.particleProbability == b.particleProbability && a.speed == b.speed && a.quantity == b.quantity &&
		memcmp(a.id, b.id, 8) == 0 && memcmp(a.parentId, b.parentId, 8) == 0 && a.hasSound == b.hasSound && a.particleSoundWav == b.particleSoundWav &&
		a.hasSettings == b.hasSettings && a.genRate == b.genRate && a.genIncrease == b.genIncrease && a.genLimit == b.genLimit && memcmp(a.weights, b.weights, sizeof(a.weights)) == 0;
}

static bool FindOne(std::vector<SpecialObject> const &all, SpecialKind kind, size_t number, SpecialObject *out)
{
	for (SpecialObject const &each : all)
	{
		if (each.kind == kind && each.number == number)
		{
			*out = each;
			return true;
		}
	}

	return false;
}

static size_t CountOf(std::vector<SpecialObject> const &all, SpecialKind kind)
{
	size_t n = 0;

	for (SpecialObject const &each : all)
	{
		n += each.kind == kind ? 1 : 0;
	}

	return n;
}

static void TestKind(OpenLevelFile *file, KindCase const &kc, std::string const &folder, std::string const &level)
{
	std::string const what = level + " " + kc.name;
	std::vector<SpecialObject> all;

	if (SpecialObjects_Read(file, &all) != SpecialResult::Done)
	{
		Check(false, what + ": the special objects are read");
		return;
	}

	if (CountOf(all, kc.special) == 0)
	{
		SpecialPlace where;
		size_t made = 0;

		where.place[0] = 1000;
		where.place[1] = -2000;
		where.place[2] = 3000;
		Check(SpecialObject_Create(file, kc.special, where, 1.0, kc.special == SpecialKind::PlayerStart ? "" : "movabletest", &made) == SpecialResult::Done && made == 0,
			what + ": none in the level, so one is made");
		all.clear();
		SpecialObjects_Read(file, &all);
	}

	SpecialObject before;

	if (!FindOne(all, kc.special, 0, &before))
	{
		Check(false, what + ": the first one is found");
		return;
	}

	// whether the game reads this one's heading (movable_special.cpp): a bad guy of type 1 an alien, 4 a xenoborg, 5 a predalien, 7 a marine, 8 a praetorian or 9 a sentry
	// gun (object_setup.cpp's switch), a generator with AVPGENFLAG_MULTIPLAYERSTART (0x40000000, avp_chunk.hpp)
	bool const headingKind = kc.special == SpecialKind::Generator || kc.special == SpecialKind::BadGuy;
	bool const headingRead = (kc.special == SpecialKind::Generator && (before.flags & 0x40000000u) != 0) || (kc.special == SpecialKind::BadGuy &&
		(before.type == 1 || before.type == 4 || before.type == 5 || before.type == 7 || before.type == 8 || before.type == 9));
	MovablePose got;

	Check(MovableSpecial_Get(file, RefOf(kc.movable, 0), &got) == MovableResult::Done && memcmp(got.place, before.place, sizeof(got.place)) == 0,
		what + ": the pose's place is the chunk's (" + std::to_string(before.place[0]) + " " + std::to_string(before.place[1]) + " " + std::to_string(before.place[2]) + ")");

	if (kc.special == SpecialKind::ParticleGenerator)
	{
		Check(SameTurn(got.turn, before.turn, 1e-6), what + ": the turn is the PARGENDA's quaternion as it is");
	}
	else if (kc.special == SpecialKind::Generator || kc.special == SpecialKind::BadGuy)
	{
		int32_t headingMatrix[9];
		float headingTurn[4];

		Movable_MatrixOfHeading(before.heading, headingMatrix);
		Movable_TurnOfMatrix(headingMatrix, headingTurn);
		Check(SameTurn(got.turn, headingTurn, 1e-6), what + ": the turn is its heading's (" + std::to_string(before.heading) + ")");
	}
	else if (!kc.turns)
	{
		Check(IsIdentity(got.turn), what + ": no turn: the identity");
	}

	MovablePose moved;

	moved.place[0] = before.place[0] + 1000;
	moved.place[1] = before.place[1] - 500;
	moved.place[2] = before.place[2] + 250;

	// a quarter turn about the vertical axis (unit length, as Movable_Set gives it)
	moved.turn[0] = 0.0f;
	moved.turn[1] = 0.70710678f;
	moved.turn[2] = 0.0f;
	moved.turn[3] = 0.70710678f;

	Check(MovableSpecial_Set(file, RefOf(kc.movable, 0), moved) == MovableResult::Done, what + ": the new pose is written (the game's loader took the level)");

	MovablePose back;

	Check(MovableSpecial_Get(file, RefOf(kc.movable, 0), &back) == MovableResult::Done && memcmp(back.place, moved.place, sizeof(back.place)) == 0, what + ": read back: the new place");

	std::vector<SpecialObject> after;
	SpecialObject now;

	Check(SpecialObjects_Read(file, &after) == SpecialResult::Done && after.size() == all.size() && FindOne(after, kc.special, 0, &now) && SameButPose(now, before),
		what + ": every other field is kept");

	if (headingKind && !headingRead)
	{
		int32_t keptMatrix[9];
		float keptTurn[4];

		Movable_MatrixOfHeading(before.heading, keptMatrix);
		Movable_TurnOfMatrix(keptMatrix, keptTurn);
		Check(SameTurn(back.turn, keptTurn, 1e-6), what + ": read back: its heading's turn as before, the turn given not used");
	}
	else if (kc.turns)
	{
		Check(SameTurn(back.turn, moved.turn, 1e-3), what + ": read back: the new turn");
	}
	else
	{
		Check(IsIdentity(back.turn) && memcmp(now.matrix, before.matrix, sizeof(now.matrix)) == 0 && memcmp(now.turn, before.turn, sizeof(now.turn)) == 0,
			what + ": no turn: the identity, and nothing turned in the file");
	}

	if (kc.special == SpecialKind::PlayerStart)
	{
		// the game's QuatToMat of (0, -0.7071, 0, 0.7071): mat11 0, mat13 = 2 w y = -1, mat22 1, mat31 = -2 w y = 1, mat33 0
		int32_t const want[9] = { 0, 0, -65536, 0, 65536, 0, 65536, 0, 0 };
		bool closeEnough = true;

		for (int i = 0; i < 9; i++)
		{
			closeEnough = closeEnough && abs(now.matrix[i] - want[i]) <= 2;
		}

		Check(closeEnough, what + ": the matrix is the game's QuatToMat of the turn with x y z negated, row by row (" + std::to_string(now.matrix[0]) + " " + std::to_string(now.matrix[2]) +
			" " + std::to_string(now.matrix[6]) + ")");
	}

	if (kc.special == SpecialKind::ParticleGenerator)
	{
		Check(SameTurn(now.turn, moved.turn, 1e-6), what + ": the PARGENDA holds the turn as it was given");
	}

	if (headingKind && headingRead)
	{
		// a quarter turn about y faces +x, as the player start's matrix above: the game's heading for that is 1024 (CreateEulerMatrix of (0, 1024, 0) turned round has
		// the third row (1, 0, 0): the checks after the levels hold every heading to the game's own sums)
		Check(now.heading == 1024, what + ": the AVPGENER holds the turn as the heading 1024 (" + std::to_string(now.heading) + ")");
	}
	else if (headingKind)
	{
		Check(now.heading == before.heading, what + ": the game doesn't read its heading (type " + std::to_string(before.type) + ", flags " + std::to_string(before.flags) +
			"): kept as it was, " + std::to_string(before.heading) + " (" + std::to_string(now.heading) + ")");
	}

	// the others of every kind did not move
	bool othersStill = true;

	for (SpecialObject const &each : all)
	{
		if (each.kind == kc.special && each.number == 0)
		{
			continue;
		}

		SpecialObject later;

		othersStill = othersStill && FindOne(after, each.kind, each.number, &later) && memcmp(later.place, each.place, sizeof(each.place)) == 0;
	}

	Check(othersStill, what + ": every other special object is where it was");

	std::string const saved = folder + "\\movable_special_copy.rif";

	if (file->SaveAs(saved.c_str()) == LevelSaveResult::Saved)
	{
		OpenLevelFile second;
		std::vector<SpecialObject> reread;
		SpecialObject there;

		Check(second.Open(saved.c_str()) == LevelOpenResult::Opened && SpecialObjects_Read(&second, &reread) == SpecialResult::Done &&
			FindOne(reread, kc.special, 0, &there) && memcmp(there.place, moved.place, sizeof(moved.place)) == 0, what + ": a saved copy is taken by the game's own loader with the new place");
		DeleteFileA(saved.c_str());
	}
	else
	{
		Check(false, what + ": a copy is saved");
	}

	// refusals
	int32_t const past = (int32_t)CountOf(after, kc.special);
	MovablePose untouched;

	untouched.place[0] = 12345;
	Check(MovableSpecial_Get(file, RefOf(kc.movable, past), &untouched) == MovableResult::NoSuchThing && untouched.place[0] == 12345 &&
		MovableSpecial_Set(file, RefOf(kc.movable, past), moved) == MovableResult::NoSuchThing, what + ": a number past the kind's list: NoSuchThing, nothing written");
	Check(MovableSpecial_Get(file, RefOf(kc.movable, -1), &untouched) == MovableResult::NoSuchThing, what + ": number -1: NoSuchThing");

	// and back where it was (the player start: the turn read from its own matrix gives that matrix again)
	Check(MovableSpecial_Set(file, RefOf(kc.movable, 0), got) == MovableResult::Done, what + ": the old pose is written back");

	std::vector<SpecialObject> last;
	SpecialObject restored;

	if (SpecialObjects_Read(file, &last) == SpecialResult::Done && FindOne(last, kc.special, 0, &restored))
	{
		bool closeEnough = memcmp(restored.place, before.place, sizeof(before.place)) == 0;

		for (int i = 0; i < 9; i++)
		{
			closeEnough = closeEnough && abs(restored.matrix[i] - before.matrix[i]) <= 2;
		}

		Check(closeEnough && SameTurn(restored.turn, before.turn, 1e-6), what + ": it is where it was, turned as it was (the matrix to 2 / 65536)");
	}
	else
	{
		Check(false, what + ": read again");
	}
}

static void TestFile(std::string const &path, std::string const &folder)
{
	printf("%s\n", path.c_str());

	OpenLevelFile file;

	if (file.Open(path.c_str()) != LevelOpenResult::Opened)
	{
		Check(false, "the level opens: " + path);
		return;
	}

	for (KindCase const &kc : kCases)
	{
		TestKind(&file, kc, folder, path);
	}

	// a kind that is not a special one
	MovablePose none;

	Check(MovableSpecial_Get(&file, RefOf(MovableKind::Light, 0), &none) == MovableResult::KindRefused && MovableSpecial_Set(&file, RefOf(MovableKind::Light, 0), none) ==
		MovableResult::KindRefused, path + ": a kind that is not a special object: KindRefused");
}

int main(int argc, char **argv)
{
	// the first word is the scratch folder ({OUT}), made whole and checked; the levels (when the test is given any) follow it, so the words are taken from the next one on
	if (argc < 2 || !GivenScratchFolder(argv[1], &scratchFolder))
	{
		printf("  FAILED  usage: host_movable_special_test <a scratch folder> <levels...>: nothing was tested\n");
		return 1;
	}

	argv++;   // (argv[0] is now the scratch folder's word; argv[1] is the first level, as it was)
	argc--;

	setvbuf(stdout, 0, _IONBF, 0);

	if (argc < 2)
	{
		printf("usage: host_movable_special_test <level file> [<level file> ...]\n");
		return 2;
	}

	std::string const folder = scratchFolder + "\\movable_special_test_" + std::to_string(GetCurrentProcessId());

	if (!CreateDirectoryA(folder.c_str(), 0))
	{
		printf("  FAILED  the test couldn't make its folder\n");
		return 1;
	}

	for (int a = 1; a < argc; a++)
	{
		TestFile(argv[a], folder);
	}

	RemoveDirectoryA(folder.c_str());

	MovablePose none;

	Check(MovableSpecial_Get(nullptr, RefOf(MovableKind::Sound, 0), &none) == MovableResult::NothingOpen, "no level open: NothingOpen");

	// A PLAYER START'S ICON (Bishop's item 4, 11-19): its axes are its AVPSTART matrix's rows, unit length; the third the way it faces
	{
		int32_t const identity[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
		int32_t const quarter[9] = { 0, 0, -65536, 0, 65536, 0, 65536, 0, 0 };   // a quarter turn about y: it faces +x
		int32_t const long2[9] = { 131072, 0, 0, 0, 0, 65536, 0, -98304, 0 };   // rows 2 and 1.5 long
		int32_t const zero[9] = { 65536, 0, 0, 0, 0, 0, 0, 0, 65536 };
		double axes[9], kept[9];

		for (int i = 0; i < 9; i++)
		{
			kept[i] = 7.0;
		}

		bool const one = Movable_MatrixAxes(identity, axes) && axes[0] == 1.0 && axes[4] == 1.0 && axes[8] == 1.0 && axes[1] == 0.0;
		bool const faces = Movable_MatrixAxes(quarter, axes) && axes[6] == 1.0 && axes[7] == 0.0 && axes[8] == 0.0 && axes[2] == -1.0;
		bool const unit = Movable_MatrixAxes(long2, axes) && axes[0] == 1.0 && axes[5] == 1.0 && axes[7] == -1.0;
		bool const refused = !Movable_MatrixAxes(zero, kept) && kept[0] == 7.0;

		Check(one && faces && unit, "Movable_MatrixAxes: the rows as the icon's axes, made 1 long; a quarter turn about y faces +x (its third row)");
		Check(refused, "a row of zeros (a hostile file's): false, nothing written, the icon drawn unturned");

		// the round trip the drag draws through: a turn written as the matrix, that matrix's third row the turn's facing
		float const turn[4] = { 0.0f, 0.38268343f, 0.0f, 0.92387953f };   // 45 degrees about y
		int32_t matrix[9];
		float back[4];

		Movable_MatrixOfTurn(turn, matrix);
		Movable_TurnOfMatrix(matrix, back);
		Check(Movable_MatrixAxes(matrix, axes) && fabs(axes[6] * axes[6] + axes[7] * axes[7] + axes[8] * axes[8] - 1.0) < 1e-9 && fabs(axes[7]) < 1e-4 && fabs(fabs(axes[6]) - 0.7071) < 1e-3 &&
			fabs(back[1] - turn[1]) < 1e-4, "a 45-degree turn about y: written as a matrix whose third row faces 45 degrees off z, and read back as the same turn");
	}

	// AN AVPGENER'S HEADING (issue #171), every one of the 4096, against the game's own sums: the matrix the game makes of it (CreateEulerMatrix of (0, heading, 0),
	// then TransposeMatrixCH, as bh_agun.cpp:372-374 does for a sentry gun), the heading the game's MatrixToEuler reads from that, and the round trip the gizmo makes
	// (heading -> turn -> matrix -> heading)
	{
		int worstEntry = 0, gameHeadingsOff = 0, gameHeadingsStepOff = 0, oursOff = 0, roundTripsOff = 0;

		for (int32_t heading = 0; heading < 4096; heading++)
		{
			EULER angles = {};
			MATRIXCH game;

			angles.EulerY = heading;
			CreateEulerMatrix(&angles, &game);
			TransposeMatrixCH(&game);

			int32_t const gameRows[9] = { game.mat11, game.mat12, game.mat13, game.mat21, game.mat22, game.mat23, game.mat31, game.mat32, game.mat33 };
			int32_t ours[9];

			Movable_MatrixOfHeading(heading, ours);

			for (int i = 0; i < 9; i++)
			{
				int const off = abs(ours[i] - gameRows[i]);

				worstEntry = off > worstEntry ? off : worstEntry;
			}

			EULER read = {};

			MatrixToEuler(&game, &read);

			// the game's own reading is in 16.16 through its arc tangent table, so it may land 1 step either side (measured 2026-12-17: 2046 of the 4096 do); the mirror,
			// 4096 - heading, would be far off at every heading but 0 and 2048
			int const apart = ((read.EulerY & 4095) - heading + 4096) % 4096;
			int const steps = apart > 2048 ? 4096 - apart : apart;

			gameHeadingsStepOff += steps == 1;

			if (steps > 1 || (read.EulerX & 4095) != 0 || (read.EulerZ & 4095) != 0)
			{
				gameHeadingsOff++;

				if (gameHeadingsOff <= 6)
				{
					printf("    MatrixToEuler: heading %d read as x %d y %d z %d\n", (int)heading, read.EulerX & 4095, read.EulerY & 4095, read.EulerZ & 4095);
				}
			}

			int32_t fromGame = -1;

			oursOff += !Movable_HeadingOfMatrix(gameRows, &fromGame) || fromGame != heading;

			float turn[4];
			int32_t matrix[9];
			int32_t back = -1;

			Movable_TurnOfMatrix(ours, turn);
			Movable_MatrixOfTurn(turn, matrix);
			roundTripsOff += !Movable_HeadingOfMatrix(matrix, &back) || back != heading;
		}

		Check(worstEntry <= 2, "every heading's matrix is the game's CreateEulerMatrix turned round, to 2 / 65536 (worst " + std::to_string(worstEntry) + ")");
		Check(gameHeadingsOff == 0, "the game's own MatrixToEuler reads each of those matrices back as its heading, upright, within 1 step (" + std::to_string(gameHeadingsOff) +
			" off; " + std::to_string(gameHeadingsStepOff) + " a step off, its rounding): the matrix is the one it inverts, not its mirror");
		Check(oursOff == 0, "Movable_HeadingOfMatrix reads each of the game's matrices as its heading (" + std::to_string(oursOff) + " off)");
		Check(roundTripsOff == 0, "heading -> turn -> matrix -> heading gives every heading back (" + std::to_string(roundTripsOff) + " off)");

		int32_t const up[9] = { 65536, 0, 0, 0, 0, -65536, 0, 65536, 0 };   // its third row (0, 1, 0): facing straight down the y axis
		int32_t kept = 77;

		Check(!Movable_HeadingOfMatrix(up, &kept) && kept == 77, "a thing facing straight up or down has no heading: false, nothing written");

		int32_t past[9], wrapped[9];

		Movable_MatrixOfHeading(4096 + 1024, past);
		Movable_MatrixOfHeading(-3072, wrapped);
		Check(memcmp(past, wrapped, sizeof(past)) == 0 && past[6] == 65536, "a heading past 4095 or below 0 is read as the game reads it, & 4095 (5120 and -3072 are both 1024)");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
