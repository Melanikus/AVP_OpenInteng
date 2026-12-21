// avpx_parents.h: SET PARENT (AvPx), THE EDITOR'S SIDE: a placed object made to follow a track object, as if it were bolted on. Asked for on 2026-12-08: "I would
// make the trolley, put a screen/smoke effects/whatever aligned to it and set 'parent' and pick up the carrying track object and everything on it works but gets
// carried/rotated with it", and "right click it, 'Set Parent (AvPx)'". Written 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// THE RECORD is the game's (avpx avpx/game/levels/avpx_data_rules.h, AVPXPRNT; read by projload.cpp TakeParent, followed by avpx_parent.cpp): one link per item of ONE
// packed record (born packed: avpx_data.cpp packs it at every write). A link holds the child's object index and name, the parent's, and the child's PLACE AND
// TURN FROM ITS PARENT, in the parent's own frame, as the parent stands at its track's start, in the level's units. The game puts the child there from wherever
// its parent is, every frame. Every link the editor writes is judged first by the game's own rules (ParentRecordWhy, ParentChainsWhy), so the editor never
// writes one the game would leave out.
//
// THE PARENT'S FRAME is where the game's own track code puts the parent at its track's timer start (TrackPlay_PoseAtStart: Update_Track_Position_Only, the
// pivot and the turn of the track's first section), not the object's own place in the file: the game moves a track object there as the level starts
// (bh_track.cpp TrackObjectBehaveInit).
//
// A TURNED PARENT: the child's place and turn in the parent's frame by the game's own maths (avpx_parent_sums.h), as the game's own test pins them (a placed
// object's turn and a track's are both QuatToMat's matrix of the quaternion), each checked the game's way before it is written. An unturned parent needs
// none of it: the offset is the two places' difference, and the child's turn is its own, exactly.
//
// WHAT CAN FOLLOW, in step with the game's follow pass (avpx_parent.cpp KindOf: a video screen, an inanimate object, a placed light, a placed sound, a
// small track object):
//   - a video screen, a pick-up (weapon, ammo, medikit, armour, key, IR goggles, data tape, motion tracker upgrade, pheromone pod, predator field charge), a
//     prop (a static or furniture simple object, any other placed object, and a placed object with no strategy), a placed light (an object with a PLOBJLIT)
//     and a placed sound;
//   - a TRACK OBJECT (strategy 72 or 80), one that carries riders too: it keeps moving along its own track (the game: avpx_parent_track.h). A link's stored
//     place and turn for it are written as for any child and are not read: its own track says where it is. A chain is allowed (asked for on 2026-12-17: "Allow
//     chains"): a track object that follows another may carry riders of its own, judged by the game's own ParentChainsWhy (no loop, at most
//     AvPxRules::kParentMostDepth links in a chain);
//   - a SWITCH that moves on its own track (strategy 52, 61 or 66 with a track; asked for on 2026-12-17: "Moving switch, own track"): the same, and it stays
//     usable while carried;
//   - NEVER (said so; asked for on 2026-12-17: doors, lifts, platform lifts, modules, consoles, teleports and generators; the port adds, and it was
//     confirmed: fans, hierarchies, enemies and autoguns, trigger volumes, messages, the Area switch and a switch with no track of its own).
// A PLACED SOUND follows too (the game's Kind::Sound: only its place moves, and its playing sound's): a special object, named in its link by its name alone
// (kParentChildIsASound), as the game finds it (projload.cpp SoundWithName, the first of the level's sounds with that name). Refused: a sound naming no
// sound file (the game makes none of it), and a name two of the level's sounds share (the game would carry only the first).
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "track_sections.h"   // TrackData: a rider's own track

#include "avpx_parent_kind.h"   // ParentChildKind, ParentChildFacts, Parents_ChildKindOf: the rule on what follows

class OpenLevelFile;

namespace host
{
	// PARENT NONE (AvP #430; the game's record, avpx_data_rules.h AvPxRules::kParentNone: parent index -1 and a parent name of 64 zero bytes): an object AvPx
	// alone places, as the level starts, at the place and turn its link keeps (its own world place, the place it stands in the editor). A save keeps the file's
	// copy of it in the storage cube (avpx_cage.h), so Steam's AvP never draws it. A Predator weapon pick-up (Parents_IsPredatorPickup) always has a link:
	// parent none, or a track object

	// Whether a pose's turn (the game's 16.16 matrix, mat11 .. mat33) is a turn at all: false when it is the identity, give or take 8 / 65536 in each number
	bool Parents_IsTurned(int32_t const matrix[9]);

	// An unturned parent's link: the child's place from the parent's (the two places' difference, file units) and the child's own turn (x y z w)
	void Parents_OffsetUnturned(int32_t const parentPlace[3], int32_t const childPlace[3], float const childQuat[4], int32_t place[3], float turn[4]);

	// A link's body as the game's AVPXPRNT item holds it (version 1, 168 bytes): each name 1 to 63 bytes, a NUL, then zeros. False for a name that can't fit
	bool Parents_Body(int32_t childIndex, std::string const &childName, int32_t parentIndex, std::string const &parentName, int32_t const place[3],
		float const turn[4], std::vector<char> *body);

	// THE OPEN LEVEL (avpx_parents.cpp)
	struct ParentTrackObject
	{
		uint8_t id[8] = {};
		int32_t index = 0;
		std::string name;
		bool carries = false;   // ticked "Carries riders (AvPx)", and the game takes its record
		bool hasTrack = false;
	};

	// Every placed track object (strategy 72 or 80), the ones that carry riders first, then by index
	std::vector<ParentTrackObject> Parents_TrackObjects(OpenLevelFile *file);

	// The children of the level's links the game keeps (each item judged by the game's own ParentRecordWhy): each one's object index (kParentChildIsASound,
	// -1, for a placed sound) and name. Save intensities and the view leave a placed light out when its object is one (light_scene.h LightScene_LeavePlacedOut)
	struct ParentChildName
	{
		int32_t index = 0;
		std::string name;
	};

	std::vector<ParentChildName> Parents_Children(OpenLevelFile *file);

	// The names of the objects whose links the game keeps with the object parentId as their PARENT (the same links Parents_Children reads, by the parent's number and name:
	// the game finds a parent the way it finds a child). Empty when it has none, or the object is not in the level. Shape Mode's Play says them: they lose their parent when it breaks
	std::vector<std::string> Parents_ChildrenOf(OpenLevelFile *file, uint8_t const *parentId);

	// THE RIDERS OF A TRACK OBJECT, for the editor's Play Track (2026-12-20): each placed object whose link the game keeps has the object parentId as its parent, with the object's
	// ID (its key: the 8 bytes the view finds its block by), the link's stored place (the level's units, in the parent's own frame as it stands at its track's start) and its stored turn
	// (x y z w, the file's). A placed sound is no rider here (it has no block to draw). Empty when none, or the object is not in the level
	struct ParentRider
	{
		uint8_t id[8] = {};
		std::string name;
		int32_t place[3] = { 0, 0, 0 };
		float turn[4] = { 0, 0, 0, 1 };
		// A rider that keeps moving on its OWN track (the game's TrackOwn: a small track object, or a switch that moves on its own track): its stored place and turn are not read; its own pose at
		// its track's start is, in file units and the game's 16.16 matrix (TrackPlay_PoseAtStart), for ParentSums_TrackRiderPose
		bool ownMotion = false;
		int32_t ownPlace[3] = { 0, 0, 0 };
		int32_t ownMatrix[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
		// its own track as the level holds it, and whether the track plays by itself when the level starts (its "Playing at start" flag, bit 1): the game plays such a rider along it while the
		// carrier plays; a rider whose track does not play at start stands at its start pose. Only read for ownMotion
		TrackData ownTrack;
		bool ownPlaysAtStart = false;
	};

	// most: how many riders are read in full (their keys, and the tracks of those that move on their own); the links past it are only counted, into *more when it is given, and read no further
	std::vector<ParentRider> Parents_RidersOf(OpenLevelFile *file, uint8_t const *parentId, size_t most = 1024, size_t *more = nullptr);

	// The rule above for the object with that ID in the open level; *words says what it is, and why not when it can't
	ParentChildKind Parents_ChildKind(OpenLevelFile *file, uint8_t const *childId, std::string *words);

	// The object childId made to follow the track object parentId: its link (a link it had before replaced), judged by the game's own rules, written into the
	// level the editor holds (AvpxData_Write: the level is put together again, so every Chunk * of the old one is gone). True when written; *words says what
	// was done or why not (nothing changed then)
	bool Parents_Set(OpenLevelFile *file, uint8_t const *childId, uint8_t const *parentId, std::string *words);

	// Whether the object childId follows a parent in the open level (a link the game keeps names its index and name); *parentName, that parent's name (empty
	// for parent none)
	bool Parents_ParentOf(OpenLevelFile *file, uint8_t const *childId, std::string *parentName);

	// Clear Parent (AvPx): the object's link taken out, every other one kept as it is, written into the level the editor holds (AvpxData_Write: the level is put
	// together again). A Predator pick-up on a track object goes back to parent none instead; one with parent none is refused. True when written; *words says
	// what was done or why not (nothing changed then)
	bool Parents_Clear(OpenLevelFile *file, uint8_t const *childId, std::string *words);

	// A PREDATOR WEAPON PICK-UP (AvP #430; the game's rule, weapon_pickups.h): a simple object of Type Data Tape (10) whose name starts with WPPISTOL, WPSPEAR,
	// WPCASTER, WPDISC or WPMEDI (case matters, anything may follow). *word: which
	bool Parents_IsPredatorPickup(OpenLevelFile *file, uint8_t const *childId, std::string *word);

	// The object given its parent-none link (any link it had replaced), at its own place and turn, judged by the game's own rules and written into the level the
	// editor holds (the level is put together again). True when written; *words says what was done or why not (nothing changed then)
	bool Parents_SetNone(OpenLevelFile *file, uint8_t const *childId, std::string *words);

	// A PLACED SOUND as a child: the level's sound with that number (its place among the placed sounds, from 0, in the file's order, as Object Placement's
	// pick names it, special_objects_edit.h): its name, its place (file units), whether it names a sound file, and how many of the level's sounds share its
	// name. False when there is no such sound
	struct ParentSound
	{
		std::string name;
		int32_t place[3] = { 0, 0, 0 };
		bool hasWav = false;
		int sharing = 0;
	};

	bool Parents_SoundOf(OpenLevelFile *file, size_t number, ParentSound *sound);

	// Whether the game would carry that sound: false, with *words saying why, for one naming no sound file or one whose name another of the level's sounds has
	bool Parents_SoundCanFollow(ParentSound const &sound, std::string *words);

	// Parents_Set, Parents_ParentOf and Parents_Clear for a placed sound: Set by its number (read again, so the sound is the one in the level now), the others by
	// its name, as its link holds it. A sound's link has no turn (0 0 0 1: the game moves only its place)
	bool Parents_SetSound(OpenLevelFile *file, size_t number, uint8_t const *parentId, std::string *words);
	bool Parents_ParentOfSound(OpenLevelFile *file, std::string const &soundName, std::string *parentName);
	bool Parents_ClearSound(OpenLevelFile *file, std::string const &soundName, std::string *words);
}
