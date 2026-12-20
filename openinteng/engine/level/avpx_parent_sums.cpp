// avpx_parent_sums.cpp: Set Parent's sums by the game's own maths (avpx_parent_sums.h says what and why). Written 2026-12-08 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "3dc.h"
#include "inline.h"

#include <math.h>
#include <stdlib.h>

#include "avpx_parent_sums.h"
#include "avpx_parent_track.h"   // the game's own sums for a rider that keeps moving on its own track (needs 3dc.h and inline.h first)

namespace host
{
	namespace
	{
		// A level file's quaternion (x y z w) the game's way in, as its loader and TakeParent take one: x, y and z negated, in 65536ths
		QUAT GameQuat(float const q[4])
		{
			QUAT game;

			game.quatx = (int)-(q[0] * ONE_FIXED);
			game.quaty = (int)-(q[1] * ONE_FIXED);
			game.quatz = (int)-(q[2] * ONE_FIXED);
			game.quatw = (int)(q[3] * ONE_FIXED);
			return game;
		}

		// A placed object's turn as the game's loader makes it (object_setup.cpp, then pvisible.cpp's set-up): the quaternion a matrix, Euler angles, the
		// Euler matrix, transposed
		MATRIXCH PlacedTurn(float const q[4])
		{
			QUAT game = GameQuat(q);
			MATRIXCH m;
			EULER angles;

			QuatToMat(&game, &m);
			MatrixToEuler(&m, &angles);
			CreateEulerMatrix(&angles, &m);
			TransposeMatrixCH(&m);
			return m;
		}

		MATRIXCH FromNine(int32_t const n[9])
		{
			MATRIXCH m;

			m.mat11 = n[0]; m.mat12 = n[1]; m.mat13 = n[2];
			m.mat21 = n[3]; m.mat22 = n[4]; m.mat23 = n[5];
			m.mat31 = n[6]; m.mat32 = n[7]; m.mat33 = n[8];
			return m;
		}

		// The most any number of two matrices differ by, in 65536ths
		int Apart(MATRIXCH const &a, MATRIXCH const &b)
		{
			int const ea[9] = { a.mat11, a.mat12, a.mat13, a.mat21, a.mat22, a.mat23, a.mat31, a.mat32, a.mat33 };
			int const eb[9] = { b.mat11, b.mat12, b.mat13, b.mat21, b.mat22, b.mat23, b.mat31, b.mat32, b.mat33 };
			int most = 0;

			for (int i = 0; i < 9; i++)
			{
				most = abs(ea[i] - eb[i]) > most ? abs(ea[i] - eb[i]) : most;
			}

			return most;
		}

		// The quaternion whose QuatToMat is this matrix (QuatToMat's layout: mat32 - mat23 = 4wx, mat13 - mat31 = 4wy, mat21 - mat12 = 4wz), in doubles,
		// its w kept at 0 or more, then a level file's form (x, y and z negated): the game's own test's model (parent_transform_test.cpp FileQuatOf), word
		// for word in its sums. False for a matrix with no turn in it (a length of 0)
		bool FileQuatOf(MATRIXCH const &m, double out[4])
		{
			double const a[3][3] = { { m.mat11 / 65536.0, m.mat12 / 65536.0, m.mat13 / 65536.0 },
			                         { m.mat21 / 65536.0, m.mat22 / 65536.0, m.mat23 / 65536.0 },
			                         { m.mat31 / 65536.0, m.mat32 / 65536.0, m.mat33 / 65536.0 } };
			double const trace = a[0][0] + a[1][1] + a[2][2];
			double x, y, z, w;

			if (trace > 0.0)
			{
				double const s = sqrt(trace + 1.0) * 2.0;

				w = 0.25 * s;
				x = (a[2][1] - a[1][2]) / s;
				y = (a[0][2] - a[2][0]) / s;
				z = (a[1][0] - a[0][1]) / s;
			}
			else if (a[0][0] > a[1][1] && a[0][0] > a[2][2])
			{
				double const s = sqrt(1.0 + a[0][0] - a[1][1] - a[2][2]) * 2.0;

				w = (a[2][1] - a[1][2]) / s;
				x = 0.25 * s;
				y = (a[0][1] + a[1][0]) / s;
				z = (a[0][2] + a[2][0]) / s;
			}
			else if (a[1][1] > a[2][2])
			{
				double const s = sqrt(1.0 + a[1][1] - a[0][0] - a[2][2]) * 2.0;

				w = (a[0][2] - a[2][0]) / s;
				x = (a[0][1] + a[1][0]) / s;
				y = 0.25 * s;
				z = (a[1][2] + a[2][1]) / s;
			}
			else
			{
				double const s = sqrt(1.0 + a[2][2] - a[0][0] - a[1][1]) * 2.0;

				w = (a[1][0] - a[0][1]) / s;
				x = (a[0][2] + a[2][0]) / s;
				y = (a[1][2] + a[2][1]) / s;
				z = 0.25 * s;
			}

			double const length = sqrt(x * x + y * y + z * z + w * w);

			if (!(length > 0.0))
			{
				return false;
			}

			double const sign = (w < 0.0) ? -1.0 : 1.0;

			out[0] = -x / length * sign;
			out[1] = -y / length * sign;
			out[2] = -z / length * sign;
			out[3] = w / length * sign;
			return true;
		}
	}

	void ParentSums_TrackTurn(float const quat[4], int32_t matrix[9])
	{
		QUAT game = GameQuat(quat);
		MATRIXCH m;

		QuatToMat(&game, &m);
		matrix[0] = m.mat11; matrix[1] = m.mat12; matrix[2] = m.mat13;
		matrix[3] = m.mat21; matrix[4] = m.mat22; matrix[5] = m.mat23;
		matrix[6] = m.mat31; matrix[7] = m.mat32; matrix[8] = m.mat33;
	}

	bool ParentSums_ChildInParentFrame(int32_t const parentPlace[3], int32_t const parentMatrix[9], int32_t const childPlace[3], float const childQuat[4],
		int32_t place[3], float turn[4])
	{
		MATRIXCH p = FromNine(parentMatrix);
		MATRIXCH pt = p;
		MATRIXCH c = PlacedTurn(childQuat);
		MATRIXCH want;

		TransposeMatrixCH(&pt);
		MatrixMultiply(&c, &pt, &want);

		double stored[4];

		if (!FileQuatOf(want, stored))
		{
			return false;
		}

		float const madeTurn[4] = { (float)stored[0], (float)stored[1], (float)stored[2], (float)stored[3] };

		// the place: the child's less the parent's, turned by P transposed. Each difference first held to 2^25 (twice the record's own limit, 2^24), so the
		// game's RotateVector, three products of up to 2^25 each in a whole number, can't run past it
		long long const apart[3] = { (long long)childPlace[0] - parentPlace[0], (long long)childPlace[1] - parentPlace[1], (long long)childPlace[2] - parentPlace[2] };
		long long const kMostApart = 1LL << 25;

		for (int i = 0; i < 3; i++)
		{
			if (apart[i] > kMostApart || apart[i] < -kMostApart)
			{
				return false;
			}
		}

		VECTORCH madePlace = { (int)apart[0], (int)apart[1], (int)apart[2] };
		MATRIXCH undo = pt;

		RotateVector(&madePlace, &undo);

		// THE GAME'S CHECK: the stored turn's matrix (as the game makes a placed object's) times P is the child's turn, and the stored place turned by P,
		// plus the parent's place, is the child's place
		MATRIXCH s = PlacedTurn(madeTurn);
		MATRIXCH pp = p;
		MATRIXCH back;

		MatrixMultiply(&s, &pp, &back);

		VECTORCH again = madePlace;

		RotateVector(&again, &pp);

		double const length = sqrt((double)apart[0] * apart[0] + (double)apart[1] * apart[1] + (double)apart[2] * apart[2]);
		double const give = kParentPlaceGive + length / 100.0;
		bool const placeBack = fabs((double)again.vx - apart[0]) <= give && fabs((double)again.vy - apart[1]) <= give && fabs((double)again.vz - apart[2]) <= give;

		if (Apart(back, c) > kParentTurnGive || !placeBack)
		{
			return false;
		}

		place[0] = madePlace.vx;
		place[1] = madePlace.vy;
		place[2] = madePlace.vz;

		for (int i = 0; i < 4; i++)
		{
			turn[i] = madeTurn[i];
		}

		return true;
	}

	bool ParentSums_PlaceFromParentFrame(int32_t const parentPlace[3], int32_t const parentMatrix[9], int32_t const storedPlace[3], int32_t place[3])
	{
		long long const kMostStored = 1LL << 24;

		for (int i = 0; i < 3; i++)
		{
			if (storedPlace[i] > kMostStored || storedPlace[i] < -kMostStored)
			{
				return false;
			}
		}

		// the stored place turned by the parent's turn: three products of up to 2^24 by 65536ths each, which can't run past a whole number
		VECTORCH turned = { storedPlace[0], storedPlace[1], storedPlace[2] };
		MATRIXCH p = FromNine(parentMatrix);

		RotateVector(&turned, &p);

		long long const made[3] = { (long long)parentPlace[0] + turned.vx, (long long)parentPlace[1] + turned.vy, (long long)parentPlace[2] + turned.vz };
		long long const kMostMade = 1LL << 30;

		for (int i = 0; i < 3; i++)
		{
			if (made[i] > kMostMade || made[i] < -kMostMade)
			{
				return false;
			}
		}

		for (int i = 0; i < 3; i++)
		{
			place[i] = (int32_t)made[i];
		}

		return true;
	}

	bool ParentSums_CarriedPose(int32_t const parentWorld[3], int32_t const parentMatrix[9], int32_t const storedPlace[3], float const storedTurn[4], double levelScale,
		int32_t world[3], int32_t matrix[9])
	{
		if (!(levelScale > 0.0) || levelScale > 1.0e6)
		{
			return false;
		}

		// the loader's ScaledWithin: the stored number times the scale, cut toward 0 to a whole number, within 2^24 either way
		long long const kMostStored = 1LL << 24;
		int32_t scaled[3];

		for (int i = 0; i < 3; i++)
		{
			double const product = (double)storedPlace[i] * levelScale;

			if (!(product <= (double)kMostStored) || !(product >= -(double)kMostStored))
			{
				return false;
			}

			scaled[i] = (int32_t)product;
		}

		// the stored turn is four floats out of a level file: the game's own cast of each to a whole number in 65536ths (GameQuat) is undefined for a NaN, an infinity and anything of 32768 or more, so
		// none of those reach it; and a turn of no length (all four 0) is no turn
		double length2 = 0.0;

		for (int i = 0; i < 4; i++)
		{
			if (!(fabs((double)storedTurn[i]) < 32768.0))   // false for a NaN too
			{
				return false;
			}

			length2 += (double)storedTurn[i] * storedTurn[i];
		}

		if (!(length2 > 1.0e-12))
		{
			return false;
		}

		int32_t placed[3];

		if (!ParentSums_PlaceFromParentFrame(parentWorld, parentMatrix, scaled, placed))
		{
			return false;
		}

		MATRIXCH s = PlacedTurn(storedTurn);
		MATRIXCH p = FromNine(parentMatrix);
		MATRIXCH turn;

		MatrixMultiply(&s, &p, &turn);

		for (int i = 0; i < 3; i++)
		{
			world[i] = placed[i];
		}

		matrix[0] = turn.mat11; matrix[1] = turn.mat12; matrix[2] = turn.mat13;
		matrix[3] = turn.mat21; matrix[4] = turn.mat22; matrix[5] = turn.mat23;
		matrix[6] = turn.mat31; matrix[7] = turn.mat32; matrix[8] = turn.mat33;
		return true;
	}

	bool ParentSums_TrackRiderPoseNow(int32_t const carrierStartPlace[3], int32_t const carrierStartMatrix[9], int32_t const carrierNowWorld[3], int32_t const carrierNowMatrix[9],
		int32_t const ownWorld[3], int32_t const ownMatrix[9], double levelScale, int32_t world[3], int32_t matrix[9])
	{
		long long const kMost = 1LL << 30;

		if (!(levelScale > 0.0) || levelScale > 1.0e6)
		{
			return false;
		}

		for (int i = 0; i < 3; i++)
		{
			double const s = (double)carrierStartPlace[i] * levelScale;

			if (!(s <= (double)kMost) || !(s >= -(double)kMost) || carrierNowWorld[i] > kMost || carrierNowWorld[i] < -kMost || ownWorld[i] > kMost || ownWorld[i] < -kMost)
			{
				return false;
			}
		}

		VECTORCH start, own, now;

		start.vx = (int)((double)carrierStartPlace[0] * levelScale); start.vy = (int)((double)carrierStartPlace[1] * levelScale); start.vz = (int)((double)carrierStartPlace[2] * levelScale);
		own.vx = ownWorld[0]; own.vy = ownWorld[1]; own.vz = ownWorld[2];
		now.vx = carrierNowWorld[0]; now.vy = carrierNowWorld[1]; now.vz = carrierNowWorld[2];

		MATRIXCH const startTurn = FromNine(carrierStartMatrix), nowTurn = FromNine(carrierNowMatrix), ownTurn = FromNine(ownMatrix);
		VECTORCH placed;
		MATRIXCH turned;

		AvPxParent_TrackChildInWorld(start, startTurn, now, nowTurn, own, ownTurn, &placed, &turned);

		world[0] = placed.vx; world[1] = placed.vy; world[2] = placed.vz;
		matrix[0] = turned.mat11; matrix[1] = turned.mat12; matrix[2] = turned.mat13;
		matrix[3] = turned.mat21; matrix[4] = turned.mat22; matrix[5] = turned.mat23;
		matrix[6] = turned.mat31; matrix[7] = turned.mat32; matrix[8] = turned.mat33;
		return true;
	}

	bool ParentSums_TrackRiderPose(int32_t const carrierStartPlace[3], int32_t const carrierStartMatrix[9], int32_t const carrierNowWorld[3], int32_t const carrierNowMatrix[9],
		int32_t const ownPlace[3], int32_t const ownMatrix[9], double levelScale, int32_t world[3], int32_t matrix[9])
	{
		long long const kMost = 1LL << 30;

		if (!(levelScale > 0.0) || levelScale > 1.0e6)
		{
			return false;
		}

		VECTORCH start, own, now;
		for (int i = 0; i < 3; i++)
		{
			double const s = (double)carrierStartPlace[i] * levelScale, o = (double)ownPlace[i] * levelScale;

			if (!(s <= (double)kMost) || !(s >= -(double)kMost) || !(o <= (double)kMost) || !(o >= -(double)kMost) || carrierNowWorld[i] > kMost || carrierNowWorld[i] < -kMost)
			{
				return false;
			}
		}

		start.vx = (int)((double)carrierStartPlace[0] * levelScale); start.vy = (int)((double)carrierStartPlace[1] * levelScale); start.vz = (int)((double)carrierStartPlace[2] * levelScale);
		own.vx = (int)((double)ownPlace[0] * levelScale); own.vy = (int)((double)ownPlace[1] * levelScale); own.vz = (int)((double)ownPlace[2] * levelScale);
		now.vx = carrierNowWorld[0]; now.vy = carrierNowWorld[1]; now.vz = carrierNowWorld[2];

		MATRIXCH const startTurn = FromNine(carrierStartMatrix), nowTurn = FromNine(carrierNowMatrix), ownTurn = FromNine(ownMatrix);
		VECTORCH placed;
		MATRIXCH turned;

		AvPxParent_TrackChildInWorld(start, startTurn, now, nowTurn, own, ownTurn, &placed, &turned);

		world[0] = placed.vx; world[1] = placed.vy; world[2] = placed.vz;
		matrix[0] = turned.mat11; matrix[1] = turned.mat12; matrix[2] = turned.mat13;
		matrix[3] = turned.mat21; matrix[4] = turned.mat22; matrix[5] = turned.mat23;
		matrix[6] = turned.mat31; matrix[7] = turned.mat32; matrix[8] = turned.mat33;
		return true;
	}
}
