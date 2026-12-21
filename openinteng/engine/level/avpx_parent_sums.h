// avpx_parent_sums.h: SET PARENT'S SUMS, by the game's own maths (added 2026-12-08; avpx_parents.h says what Set Parent is). A child that
// follows a parent is put, every frame, at the stored place turned by the parent's turn, from the parent's place, and turned by the stored turn times the
// parent's turn (the game's avpx_parent.cpp Place, as its particle generator follows a parent). So the level editor stores the child's place and turn in
// the parent's own frame, as the parent stands at its track's start. Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
//
// PINNED BY THE GAME'S OWN TEST (avpx tests/parent_transform_test.cpp, Set Parent's game side at f75f1d64; the game's maths.cpp on both sides):
//   - a placed object's turn, its file quaternion through the game's loader (x, y and z negated, a matrix, Euler angles, the Euler matrix, transposed),
//     is QuatToMat's own matrix of that quaternion, not its transpose; a track's turn is QuatToMat's too;
//   - the STORED TURN S is the quaternion whose matrix is C x P transposed (C the child's turn as the game makes it, P the parent's at its track's start),
//     in a level file's form (x, y and z negated, w kept at 0 or more);
//   - the STORED PLACE is the child's place less the parent's, turned by P transposed (the game's RotateVector).
// Each sum is checked the game's way before it is given: the stored turn's matrix times P must give the child's turn back within kTurnGive / 65536 in each
// number, and the stored place turned by P, plus the parent's place, the child's place within 1% of the offset's length and kPlaceGive units (P is a 16.16
// matrix, not quite a pure turn).
#pragma once

#include <stdint.h>

namespace host
{
	int32_t const kParentTurnGive = 200;    // 65536ths: the game's own check came back within 139 (parent_transform_test)
	int32_t const kParentPlaceGive = 8;     // level units, plus 1% of the offset's length

	// A track's turn at its start as the game makes it from its file quaternion (x y z w): QuatToMat of (-x, -y, -z, w), mat11 .. mat33 in 65536ths
	void ParentSums_TrackTurn(float const quat[4], int32_t matrix[9]);

	// The child's place and turn in its parent's frame (above). parentPlace and childPlace in level (file) units, parentMatrix as ParentSums_TrackTurn or
	// TrackPlay_PoseAtStart gives it, childQuat the child's file quaternion. False when the game's check doesn't give the child back (then nothing is given)
	bool ParentSums_ChildInParentFrame(int32_t const parentPlace[3], int32_t const parentMatrix[9], int32_t const childPlace[3], float const childQuat[4],
		int32_t place[3], float turn[4]);

	// THE OTHER WAY (the storage cube's Cage_Take, avpx_cage.h): where the game puts a child from its stored place, the stored place turned by the parent's
	// turn (the game's RotateVector) plus the parent's place, as avpx_parent.cpp Place does. Level (file) units. False, with nothing given, when a stored
	// place's part is past the record's own limit (2^24) or the place made would be past 2^30
	bool ParentSums_PlaceFromParentFrame(int32_t const parentPlace[3], int32_t const parentMatrix[9], int32_t const storedPlace[3], int32_t place[3]);

	// THE POSE THE GAME PUTS A CHILD AT EVERY FRAME (avpx_parent.cpp Place; 2026-12-20: the editor's Play Track carries a track object's riders by it): the stored place (the
	// level's units) times the level's scale, cut to a whole number as the loader does, turned by the parent's matrix, from the parent's world place; and the stored turn (as the game
	// loads a placed object's) times the parent's matrix. parentWorld and the pose put are in the game's units (the dynamics block's Position), the matrices the game's 16.16 (mat11 .. mat33).
	// False, with nothing given, for a scale that is not above 0, or a stored place past the record's limit (2^24) or a place made past 2^30, or a stored turn with a number that is not finite or is 32768 or more, or of no length
	bool ParentSums_CarriedPose(int32_t const parentWorld[3], int32_t const parentMatrix[9], int32_t const storedPlace[3], float const storedTurn[4], double levelScale,
		int32_t world[3], int32_t matrix[9]);

	// A RIDER THAT MOVES ON ITS OWN TRACK (the game's avpx_parent_track.h AvPxParent_TrackChildInWorld, which this calls: the same sums): where the rider stands when its carrier is at carrierNow, given
	// where the carrier stood at its start and where the rider's own track puts it (ownPlace and ownMatrix: here its pose at its track's start, the rider not being played). All places in the game's units
	// (file units times the level's scale, cut toward 0 as the loader does), the matrices the game's 16.16. At the start (carrierNow equal to carrierStart) the rider is exactly at its own pose.
	// False, with nothing given, for a scale that is not above 0 or a place past 2^30 either way
	bool ParentSums_TrackRiderPose(int32_t const carrierStartPlace[3], int32_t const carrierStartMatrix[9], int32_t const carrierNowWorld[3], int32_t const carrierNowMatrix[9],
		int32_t const ownPlace[3], int32_t const ownMatrix[9], double levelScale, int32_t world[3], int32_t matrix[9]);

	// The same for a rider whose own pose is not its start pose but where its own track has put it NOW (a track played alongside its carrier's): ownWorld in the game's units as the played
	// track gives it (the dynamics block's Position), ownMatrix the game's 16.16. ParentSums_TrackRiderPose is this with ownWorld the own start place times the scale
	bool ParentSums_TrackRiderPoseNow(int32_t const carrierStartPlace[3], int32_t const carrierStartMatrix[9], int32_t const carrierNowWorld[3], int32_t const carrierNowMatrix[9],
		int32_t const ownWorld[3], int32_t const ownMatrix[9], double levelScale, int32_t world[3], int32_t matrix[9]);
}
