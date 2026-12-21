// track_play_game.h: a track played with the GAME's own track code (avpx avpx/game/level-objects/track.cpp: Preprocess_Track_Controller, Update_Track_Position). Written
// 2026-11-15 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// inteng's Play Track (0x514, FUN_004f09e0) moves a marker along the track with code of its own; the game is what plays a track in a level, so the editor
// builds the game's TRACK_CONTROLLER from the same numbers the game's loader reads (setup_track_controller, avp/win95/object_setup.cpp:252-351, copied
// line by line apart from the sounds, which are not played here) and runs the game's Update_Track_Position on it. The place the game's code gives is the
// position of the track's OBJECT (the pivot plus the object's offset turned by the section's turn, track.cpp:352-378), in the level's file units.
//
// Start (inteng's Play, 0x514): from section 0 at the track's timer start (FUN_004f09e0 0x4f0a0d), always playing whatever the "Playing at start" flag says.

#pragma once

#include <stdint.h>

#include <string>
#include <memory>
#include <vector>

#include "track_sections.h"

namespace host
{
	struct TrackPose
	{
		int32_t place[3];     // the object's place, in file units (the game's millimetres divided by the level's scale)
		int32_t section;      // the section the game is in
		int32_t timer;        // 16.16 seconds into that section
		bool playing;         // false once a track that does not loop has reached its end
		int32_t world[3];     // TE-4: the object's place in the GAME's units (the dynamics block's Position), where the view draws it while it plays
		int32_t matrix[9];    // TE-4: its orientation as the game's 16.16 matrix, row by row (the dynamics block's OrientMat), when turned
		bool turned;          // TE-4: the track turns the object (the controller's no_rotation is clear); otherwise the object keeps its own turn
	};

	// Makes the game's controller for these sections and puts it at its start. False for no sections. Any controller made before is let go.
	bool TrackPlay_Start(TrackData const &track, double levelScale, TrackPose *pose, std::vector<TrackSound> const *sounds = nullptr);

	// THE SOUNDS (inteng plays the track's start, middle and end sounds as the track plays): given to Start, they are loaded and played by the GAME's own sound code (psnd.cpp, openal_audio.cpp: Start_Track_Sound,
	// Update_Track_Sound of track.cpp, run by the game's Update_Track_Position). The sound system is started when the first track with a sound plays; with no sound device the track plays silently and this says false.
	// A hidden run makes NO NOISE (somebody may be asleep at the machine): the game still makes and starts the sounds, but the sound system's volume is 0
	void TrackPlay_UseSilence(bool silent);

	// The sound system's output volume now: OpenAL's listener gain (0.00001 at the game's volume 0, 1 at its 127, openal_audio.cpp vol_to_gain_table); -1 with no sound system
	float TrackPlay_OutputGain();

	bool TrackPlay_SoundsAvailable();

	// The level's sound directory for the sounds Start is given (the game's Rif_Sound_Directory while it loads them); empty: none
	void TrackPlay_UseSoundDirectory(std::string const &directory);

	// How many of the playing track's sounds are sounding now (a handle of the sound system's in use), and how many it has loaded
	int TrackPlay_SoundsSounding();
	int TrackPlay_SoundsLoaded();

	// Runs the game's Update_Track_Position for frameTime (16.16 seconds, as NormalFrameTime is: 65536 is one second). False when nothing is playing.
	bool TrackPlay_Step(int32_t frameTime, TrackPose *pose);

	// The level's scale for TrackPlay_ObjectPlace (the editor sets it from the level, as for Start)
	void TrackPlay_UseLevelScale(double levelScale);

	// The place the OBJECT takes at the start or the end of a section, by the game's own code (Update_Track_Position_Only on a controller of its own, timer 0 or the
	// section's whole time): the marker inteng's Finish End Pos Edit and Edit Pivot Point work with. A TrackObjectPlaceFn (track_sections.h).
	bool TrackPlay_ObjectPlace(TrackData const &track, size_t section, bool atEnd, int32_t place[3]);

	// The pose of the object at the track's timer start, by the game's own code (a controller of its own, scale 1: file units): its place, and its orientation as the game's 16.16 matrix
	// (mat11 mat12 mat13 mat21 mat22 mat23 mat31 mat32 mat33). A track that turns nowhere keeps the first section's start turn, as the game's loader leaves the object's own.
	bool TrackPlay_PoseAtStart(TrackData const &track, int32_t place[3], int32_t matrix[9]);

	// The same pose with the turn as a file turn (x y z w), for the object's record: inteng's FUN_004f0870 puts this pose into the object when its track is let go
	bool TrackPlay_PoseAtStartAsFile(TrackData const &track, int32_t place[3], float quat[4]);

	// AVPX'S RIDERS (avpx_riders.h; Drake's MUST 2 on 0aa73796: one rule set): the game's own phase-3 rule (AvPxRules::RideTrackWhy) on this track as the game
	// makes it, at the level's scale (Build: setup_track_controller's copy): each section's travel, its time, and its turn (none when the track never turns), as
	// AvPx's TakeRide gives them (projload.cpp), with no speed multiplier (the game sets none when it makes a track, object_setup.cpp:277). *made false when the
	// track can't be set up (the game's add_trackobject drops such an object); *why the game's own words, empty when the track may carry.
	void TrackPlay_RideTrack(TrackData const &track, double levelScale, bool *made, std::string *why);

	// PASTE TRACK RELATIVE (inteng FUN_004f0490 with FUN_004f0870): the whole track is turned and moved so that its pose at the timer start is the object's own place and turn:
	// R = (the object's matrix) x (the pose's matrix, transposed), every pivot becomes R (pivot - P0) + objectPlace (P0 = the pose's place), every turn is R x turn. objectQuat is the
	// object's orientation as the file has it (x y z w).
	bool TrackPlay_Rebase(TrackData *track, int32_t const objectPlace[3], float const objectQuat[4]);

	// The object's orientation at the start or the end of a section, by the game's own code, as the game's 16.16 matrix (nine numbers, as TrackPlay_PoseAtStart). False when it cannot be asked.
	bool TrackPlay_OrientationAt(TrackData const &track, size_t section, bool atEnd, int32_t matrix[9]);

	// TURN THE END: the start turn (a file turn, x y z w) turned by yaw (about the vertical axis), pitch and roll, in degrees, with the game's own Euler matrix (4096 to a turn): the new end turn, a file turn
	bool TrackPlay_TurnedBy(float const startQuat[4], double yaw, double pitch, double roll, float outQuat[4]);

	// The world directions of an object's three local axes (x, y, z: rows of the game's matrix, as PositionPlayersWeapon uses its row 3 for the way it points), unit lengths, from a file turn (x y z w): the end marker's arrows
	bool TrackPlay_QuatAxes(float const quat[4], double axes[9]);

	// Every sound the track player keeps is let go (the listen's, then the track's), then the sound system ends (only if a track started it): at the editor's end, and before
	// any level the view shows goes (LetGoOfTheLevelsSounds, editor_main.cpp)
	void TrackPlay_EndSounds();

	void TrackPlay_Stop();
	bool TrackPlay_Playing();

	// The sound chooser's right click (Hierarchy's "Right click to listen to sound": FUN_00481740's handler 0x481720): what the last listen started is stopped (FUN_00501080 stops what plays),
	// then the wav (found as the game finds a track's, under the sound folder TrackPlay_UseSoundDirectory gave) plays once at the place, with its ranges, volume (0 to 127) and pitch
	// (FUN_004ec0a0: Sound_Play(index, "nvp", position and ranges, volume, pitch)). The ranges and the place in the game's unit. False when nothing plays (no sound device, no such wav).
	bool TrackPlay_Listen(std::string const &wav, int32_t inner, int32_t outer, int32_t volume, int32_t pitch, int32_t const place[3]);

	// What the last listen started is stopped, and its sound let go (Frost 2026-11-24, the reload audit's HELD 1, Tao 1): the next listen does it first, and so do leaving the
	// Hierarchy screen and TrackPlay_EndSounds, which runs before any level the view shows goes (LetGoOfTheLevelsSounds): the game frees every loaded sound with its level, so
	// a sound kept past that would be gone memory. Nothing kept: nothing done.
	void TrackPlay_ListenStop();

	// The sounds this file keeps, for the state line's tracksounds field (Frost 2026-11-24, the reload audit): the listen's ("listen none", "listen held", or "listen held,
	// freed by the level": the game freed it with the level and this file still keeps it), the playing track's ("track none", or how many it holds and how many of those
	// the level freed), and how many kept sounds were let go after the game had freed them ("stale let-gos")
	std::string TrackPlay_HeldSoundsWords();

	// ANOTHER TRACK PLAYING AT THE SAME TIME, with no sound: the game's controller for these sections, kept in an object of its own, so any number play together (the editor's one Play Track, with its
	// sounds, is TrackPlay_Start and the calls beside it, which are one such player kept in the file). A rider that moves on its own track while its carrier plays is played by one. Not copyable: the
	// game's controller points at the blocks inside it. Start's pose is the object's at the track's start; Step runs the game's Update_Track_Position for frameTime (16.16 seconds) as TrackPlay_Step does.
	class TrackPlayer
	{
	public:
		TrackPlayer();
		~TrackPlayer();
		TrackPlayer(TrackPlayer const &) = delete;
		TrackPlayer &operator=(TrackPlayer const &) = delete;

		bool Start(TrackData const &track, double levelScale, TrackPose *pose);   // false for no sections; any play it had before is let go
		bool Step(int32_t frameTime, TrackPose *pose);                           // false when nothing is playing
		void Stop();
		bool Playing() const;

	private:
		struct Impl;
		std::unique_ptr<Impl> impl;
	};
}
