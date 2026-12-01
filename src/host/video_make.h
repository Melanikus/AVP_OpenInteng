// video_make.h: WHAT IS DONE TO A READ VIDEO before it is encoded, for the editor's Video mode (the owner's, 11-22: "cut start and ending, turn
// volume up and down"), in its own library (videomake_static.vcxproj). Written 2026-11-22 by Melanikus (Dietrich) for AVP_OpenInteng, its level code
// Vasquez's (11-18). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The clip comes from video_import.h (frames of 128 x 96 at 15 a second, its sound at 22050 Hz, 1470 samples a frame, in 8 bits and in 16); it goes to smk_encoder.h.
// THE CUT keeps a run of whole frames and exactly their sound. THE LEVEL brings the sound to AvP's own message videos' loudness (or keeps the source's), then the
// volume the user asked, in steps of kVideoMakeVolumeStepDb, its loudest sample still inside 8 bits. THE SAVE never writes over a film without being asked, and keeps
// the film it replaces in FMVs\backup\ first (the game reads only FMVs\message<n>.smk, never a folder under it).
#pragma once

#include <stdint.h>

#include <string>
#include <vector>

#include "video_import.h"

namespace host
{
	// The sound's loudness by default (the owner, 11-18: "the same level of the game's videos"): AvP's own message videos' median RMS, in 8-bit steps. Measured 11-18 by
	// Dietrich over all 53 stock FMVs\message*.smk, decoded by Barry's libsmackerdec (AvP-docs\tools\dietrich\smk-levels): median 22.18 (-15.2 dBFS), lowest 16.47,
	// highest 53.95; message101 21.97.
	double const kVideoMakeStockLevel = 22.18;

	// The Video mode's volume: a step of 3 dB (half again as loud, near enough), from -24 dB to +24 dB around the level
	double const kVideoMakeVolumeStepDb = 3.0;
	double const kVideoMakeMostVolumeDb = 24.0;

	// The frame nearest `seconds` into the clip (15 a second), held to 0 .. frameCount
	int32_t VideoMake_FrameAt(double seconds, int32_t frameCount);

	// THE CUT, as a film is made from it: frames fromFrame .. toFrame - 1 of `clip`, READ WHERE THEY ARE HELD (*firstFrame points at the first of them in
	// clip.frames; nothing of the pictures is copied), and exactly their sound COPIED into *sound (8-bit and 16-bit alike; its frames left empty, its frameCount
	// the cut's). Vasquez's MEDIUM on b6956a3d: the film was made from a whole copy of the held clip, asked for on the editor's own thread outside every catch, 370 MB
	// at 600 s in a 32-bit editor, so a failed allocation ended the editor; the sound alone is at most 13 + 26 MB, and is copied in the job's thread, inside its
	// catch. False, nothing given, unless 0 <= fromFrame < toFrame <= clip.frameCount and the clip holds all its frames
	bool VideoMake_Cut(VideoImportClip const &clip, int32_t fromFrame, int32_t toFrame, uint8_t const **firstFrame, VideoImportClip *sound);

	// THE LEVEL: the sound brought to `level` (RMS in 8-bit steps, 1 .. 128; 0 or less keeps the source's own), then volumeDb more or less (held to
	// +-kVideoMakeMostVolumeDb), never so loud that its loudest sample leaves 8 bits; *words (when given) says what was done, as the Video mode says it
	// ("sound level 9.4 -> 22.2 of 128 (RMS in 8-bit steps; target 22.2, gain x2.36, held so nothing clips)"). A clip with no sound is left as it is.
	void VideoMake_Level(VideoImportClip *clip, double level, double volumeDb, std::string *words);

	// The volume in words for the screen and the state line: "AvP's level", "AvP's level +3 dB", "AvP's level -6 dB"; with the source's level, "the video's own level ..."
	std::string VideoMake_VolumeWords(bool sourceLevel, double volumeDb);

	// THE SAVE of a made film at `path`: a file already there is kept first as backupFolder\<its name>.<stamp> (a new file there; never written over), then replaced
	// whole (Smk_Replace: the old one stays if the new one can't be put in its place); no file there: written new (Smk_WriteNew). The caller asked the user before a
	// replace. stamp: the time in the name, e.g. "20261122-131500". False with the reason in *why; *keptAs (when given) the backup's full name, empty when none was made.
	bool VideoMake_Save(std::wstring const &path, std::vector<uint8_t> const &smk, std::wstring const &backupFolder, std::wstring const &stamp, std::wstring *keptAs,
		std::string *why);

	// HOW MUCH SOUND A FILM KEEPS, the encoder's own rule (avpx dependencies/libsmackerenc/src/SmackerEncoder.cpp, Encode, step 4): the sound filled out to a whole 4
	// samples, but never past the frames' time and the one second frame 0 carries ahead ((frames + 15) x 22050 / 15, cut down to a whole 4). In bytes, one a sample
	// (8-bit mono); 0 for no sound. A saved film read back must hold exactly this (the owner's Blind Melon film, 2026-11-30: the sound is checked, not taken on trust)
	uint64_t VideoMake_FilmSoundBytes(uint32_t frames, uint64_t pcmBytes);

	// A SAVED FILM PUT IN PLACE once it is written and checked (the owner's Blind Melon film, 2026-11-30, through Bishop: "write to a temporary file, then put it in
	// place ... only once it's complete and verified"): `written` (a file of the editor's own beside `path`) becomes `path`. A film already at path is kept first as
	// VideoMake_Save keeps one (backupFolder\<its name>.<stamp>, never written over), then `written` is moved over it in one step (MoveFileEx, replace, through to the
	// disk), so the game finds either the old film or the new one whole, never part of one. False with the reason in *why, `written` taken away and the film there
	// left as it was; *keptAs (when given) the backup's full name, empty when none was made
	bool VideoMake_PutInPlace(std::wstring const &written, std::wstring const &path, std::wstring const &backupFolder, std::wstring const &stamp, std::wstring *keptAs,
		std::string *why);
}
