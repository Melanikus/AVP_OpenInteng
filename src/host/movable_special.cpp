// movable_special.cpp: movable.h's adapter for Object Placement's SPECIAL OBJECTS (special_objects_edit.h): the player start and the particle generator with their turn, the AVP
// generator and the bad guy with their heading (since 2026-12-17, issue #171), the sound with the place only. Each is read with SpecialObjects_Read and written whole
// again with SpecialObject_Write, so every other field and child is
// kept, and the write goes through the game's loader, which checks the changed level; nothing is changed if it refuses. Written 2026-11-18 by Melanikus (Frost) for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHICH ONE: the ref's kind and its number among the objects of that kind (SpecialObject::number, the file's order).
// DECIDED P2-SPECIAL-WRITER: the plan names SpecialMode_MoveCurrent for the move-only kinds. That is "read the mode's current object, put the place in, SpecialObject_Write"
// (special_mode.cpp), and it needs the Object Placement mode's state. So the same writer is called here without it.
//
// THE TURN, as movable.h gives it (x y z w, OBJHEAD1's way):
// - a particle generator's PARGENDA holds it the same way, and the game reads both alike, x y z negated, then QuatToMat (object_setup.cpp:3992-3998 and 899-905). As it is.
// - a player start's AVPSTART holds a 3 x 3 of 16.16 numbers, row by row (mat11 mat12 mat13 mat21 ...), which the game takes as the player's matrix as it is
//   (projload.cpp:170-178, player.cpp:341), turned to and from a turn by movable_matrix.h (the editor's own pairing; the light's adapter uses the same).
// - an AVP generator's and a bad guy's AVPGENER holds a heading alone (the turn about the vertical axis, 0 to 4095), which the game reads for a sentry gun, an alien, a marine, a
//   xenoborg and a generator that is a multiplayer start (object_setup.cpp:3141, 2651, 2726, 3203, 3562). It is given as the turn of the matrix the game makes of it, and a turn
//   given is written as its heading (movable_matrix.h Movable_MatrixOfHeading, Movable_HeadingOfMatrix): the gizmo turns them about the vertical axis only (movable.h
//   Movable_HeadingOnly). A turn the same way as the heading already says leaves the file's own number as it is (one past 4095, say, that the game reads & 4095); one
//   facing straight up or down is refused (TurnRefused), with nothing written. Before 2026-12-17 (issue #171, "bad guys can't be rotated, which is important for sentry
//   guns") their heading was kept as it was and they couldn't be turned.
// - the sound holds none: the identity is given, and a turn given is not used.

#include "movable.h"

#include <string.h>

#include <vector>

#include "movable_matrix.h"
#include "special_objects_edit.h"

namespace host
{
	namespace
	{
		bool SpecialKindOf(MovableKind kind, SpecialKind *out)
		{
			switch (kind)
			{
				case MovableKind::PlayerStart: *out = SpecialKind::PlayerStart; return true;
				case MovableKind::ParticleGenerator: *out = SpecialKind::ParticleGenerator; return true;
				case MovableKind::Sound: *out = SpecialKind::Sound; return true;
				case MovableKind::AvpGenerator: *out = SpecialKind::Generator; return true;
				case MovableKind::BadGuy: *out = SpecialKind::BadGuy; return true;
				default: return false;
			}
		}

		// The object the ref names. NothingOpen with no level; NoSuchThing when there is no such object.
		MovableResult Find(OpenLevelFile *file, MovableRef const &ref, SpecialObject *out)
		{
			SpecialKind kind;

			if (!SpecialKindOf(ref.kind, &kind))
			{
				return MovableResult::KindRefused;
			}

			if (!file)
			{
				return MovableResult::NothingOpen;
			}

			std::vector<SpecialObject> all;
			SpecialResult const read = SpecialObjects_Read(file, &all);

			if (read == SpecialResult::BadCall)
			{
				return MovableResult::NothingOpen;
			}

			if (read != SpecialResult::Done || ref.number < 0)
			{
				return MovableResult::NoSuchThing;
			}

			for (SpecialObject const &each : all)
			{
				if (each.kind == kind && each.number == (size_t)ref.number)
				{
					*out = each;
					return MovableResult::Done;
				}
			}

			return MovableResult::NoSuchThing;
		}
	}

	MovableResult MovableSpecial_Get(OpenLevelFile *file, MovableRef const &ref, MovablePose *pose)
	{
		SpecialObject object;
		MovableResult const found = Find(file, ref, &object);

		if (found != MovableResult::Done)
		{
			return found;
		}

		MovablePose read;

		memcpy(read.place, object.place, sizeof(read.place));

		if (object.kind == SpecialKind::PlayerStart)
		{
			Movable_TurnOfMatrix(object.matrix, read.turn);
		}
		else if (object.kind == SpecialKind::ParticleGenerator)
		{
			memcpy(read.turn, object.turn, sizeof(read.turn));
		}
		else if (object.kind == SpecialKind::Generator || object.kind == SpecialKind::BadGuy)
		{
			int32_t matrix[9];

			Movable_MatrixOfHeading(object.heading, matrix);
			Movable_TurnOfMatrix(matrix, read.turn);
		}

		*pose = read;
		return MovableResult::Done;
	}

	MovableResult MovableSpecial_Set(OpenLevelFile *file, MovableRef const &ref, MovablePose const &pose)
	{
		SpecialObject object;
		MovableResult const found = Find(file, ref, &object);

		if (found != MovableResult::Done)
		{
			return found;
		}

		memcpy(object.place, pose.place, sizeof(object.place));

		if (object.kind == SpecialKind::PlayerStart)
		{
			Movable_MatrixOfTurn(pose.turn, object.matrix);
		}
		else if (object.kind == SpecialKind::ParticleGenerator)
		{
			memcpy(object.turn, pose.turn, sizeof(object.turn));
		}
		else if (object.kind == SpecialKind::Generator || object.kind == SpecialKind::BadGuy)
		{
			int32_t matrix[9];
			int32_t heading = 0;

			Movable_MatrixOfTurn(pose.turn, matrix);

			if (!Movable_HeadingOfMatrix(matrix, &heading))
			{
				return MovableResult::TurnRefused;
			}

			if (heading != (object.heading & 4095))
			{
				object.heading = heading;
			}
		}

		switch (SpecialObject_Write(file, object))
		{
			case SpecialResult::Done: return MovableResult::Done;
			case SpecialResult::BadCall: return MovableResult::NothingOpen;
			case SpecialResult::NotFound: case SpecialResult::NoEnvironment: return MovableResult::NoSuchThing;
			default: return MovableResult::WriterRefused;
		}
	}
}
