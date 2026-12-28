// The test for openinteng/modes/track-editing/track_sections, track_edit (TrackLoad / TrackStore / TrackRemove) and track_editor: inteng's Track Editing commands over the STOCK levels, each result put
// through the game's own loader (OpenLevelFile::ReplaceLevel). Written 2026-11-15 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// It is given level files on its command line (tests/host_track_editor_test.runargs: every stock level) and runs, for every object of every level that has an OBJTRAK2:
// - the track read as numbers and made into bytes again is the chunk's own payload (every stock track round-trips exactly), and stored back it changes nothing (the sounds are compared by their
//   numbers and name: the game's own save leaves the bytes after a sound's name uninitialised, win95/chunk_object.cpp:1135);
// - for the first two tracks of a level: Edit Track, Add Section (the track has one more, current = the new one, state "end edit"), Finish End Pos Edit at a place (the new section ends there and the
//   next one, if any, starts there), Delete Section (the track is as long as before, the first section's start unchanged), Properties > Section (2.5 seconds = 163840), Properties > Track
//   (Loop, Playing at start), Start Sound > Edit (a name and numbers): each read back from the level the loader took;
// - hostile answers are refused (a time under 65, a bad letter, a sound name with a slash, ranges the wrong way round) and change nothing;
// - Delete Track takes the OBJTRAK2 and every TRAKSOUN out; a track of one section deleted by Delete > Section does the same; an object with no track starts with the one-section default.
// A level that has no track at all is passed; at least one track in all the levels given has to be found, or the test fails (a test that tests nothing is not a pass).
//
// WHAT IT CAN'T SHOW: that the object moves right when the track is played, and where the game puts an object whose section has an offset: that is the game's own code (track_play_game.cpp),
// which this test does not link; the editor's -trackproof run shows both in the running editor.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "track_edit.h"
#include "track_editor.h"
#include "track_sections.h"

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

void avp_MessageBox(const char *, int)
{
}

void avp_exit(int code)
{
	exit(code);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

static int checksFailed = 0;
static int checksRun = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;

	if (!good)
	{
		checksFailed++;
		printf("  FAILED  %s\n", what.c_str());
		fflush(stdout);
	}
}

// the game's own save leaves the bytes after a sound's name uninitialised (fill_data_block copies only strlen + 1): the numbers and the name are what is compared
static bool SameSounds(std::vector<std::vector<char> > const &a, std::vector<std::vector<char> > const &b)
{
	if (a.size() != b.size())
	{
		return false;
	}

	for (size_t i = 0; i < a.size(); i++)
	{
		if (a[i].size() < 37 || b[i].size() < 37 || memcmp(a[i].data(), b[i].data(), 36) != 0 || strncmp(a[i].data() + 36, b[i].data() + 36, a[i].size() - 36) != 0)
		{
			return false;
		}
	}

	return true;
}

static int spinSections = 0;   // sections the file marks as spin sections (spare bit 0): inteng's < and > step their angle

static void OneObject(OpenLevelFile *f, uint8_t const *id, std::string const &where, int *tracks, int *edited, int *offsets)
{
	host::TrackClip clip;

	if (host::TrackCopy(f, id, &clip) != host::TrackEditResult::Done)
	{
		return;
	}

	(*tracks)++;

	// inteng (FUN_004f3330) asks the object it pastes on for a track first, then the clipboard: here the object has a track and nothing was copied
	host::TrackClip nothingCopied;

	Check(host::TrackExists(f, id), where + ": an object with a track is known to have one");
	Check(host::TrackPasteAbsolute(f, id, nothingCopied) == host::TrackEditResult::ClipboardEmpty && host::TrackPasteRelative(f, id, nothingCopied) == host::TrackEditResult::ClipboardEmpty, where + ": a paste with nothing copied says Use copy track first");

	host::TrackLoaded loaded;

	if (host::TrackLoad(f, id, &loaded) != host::TrackEditResult::Done)
	{
		Check(false, where + ": the track could not be read");
		return;
	}

	for (host::TrackSection const &s : loaded.track.sections)
	{
		if (s.offset[0] || s.offset[1] || s.offset[2])
		{
			(*offsets)++;
		}

		spinSections += (s.spare & 1) ? 1 : 0;
	}

	std::vector<uint8_t> payload;

	host::TrackData_Bytes(loaded.track, &payload);

	bool const same = !loaded.track.sections.empty() && clip.track.size() == payload.size() + 12 && memcmp(clip.track.data() + 12, payload.data(), payload.size()) == 0;

	Check(same || loaded.track.sections.empty(), where + ": the track as numbers is the chunk's own payload");

	if (!same)
	{
		return;
	}

	{
		host::TrackEditResult const r = host::TrackStore(f, id, loaded);
		host::TrackClip again;

		host::TrackCopy(f, id, &again);
		Check(r == host::TrackEditResult::Done && again.track == clip.track && SameSounds(again.sounds, clip.sounds), where + ": stored back unchanged");
	}

	if (*edited >= 2)
	{
		return;
	}

	(*edited)++;

	host::TrackEditor ed;
	host::TrackAction act;

	if (!host::TrackEdit_Enter(f, id, &ed, &act))
	{
		Check(false, where + ": Edit Track: " + act.words);
		return;
	}

	size_t const before = loaded.track.sections.size();
	int32_t const place[3] = { 1234, -5678, 91011 };

	host::TrackEdit_Command(f, &ed, 0x518, place, &act);
	Check(act.changed && ed.state == host::TrackState::EndEdit && ed.current == 1 && act.cursorSet, where + ": Add Section: " + act.words);

	// a command that is not on the page the state shows is refused and changes nothing
	host::TrackEdit_Command(f, &ed, 0x514, place, &act);
	Check(!act.changed && !act.startPlay && ed.state == host::TrackState::EndEdit, where + ": Play Track on page 3 is refused");

	host::TrackEdit_Command(f, &ed, 0x517, place, &act);
	Check(act.changed && ed.state == host::TrackState::Loaded, where + ": Finish End Pos Edit: " + act.words);

	// the track is in memory while it is edited (inteng's): the level still holds the old one until Stop Track Edit
	{
		host::TrackLoaded inLevel;

		host::TrackLoad(f, id, &inLevel);
		Check(ed.working && inLevel.track.sections.size() == before, where + ": the level still holds the track it had while it is edited");
	}

	host::TrackLoaded now;

	if (ed.working)
	{
		now = *ed.working;
	}
	Check(now.track.sections.size() == before + 1 && now.track.sections[1].pivotEnd[0] == 1234 && now.track.sections[1].pivotEnd[1] == -5678 && now.track.sections[1].pivotEnd[2] == 91011,
		where + ": the new section ends where it was finished");

	if (now.track.sections.size() > 2)
	{
		Check(now.track.sections[2].pivotStart[0] == 1234 && now.track.sections[2].pivotStart[2] == 91011, where + ": the section after starts at the new end");
	}

	host::TrackEdit_Command(f, &ed, 0x51f, place, &act);

	host::TrackLoaded gone;

	if (ed.working)
	{
		gone = *ed.working;
	}
	Check(act.changed && gone.track.sections.size() == before, where + ": Delete Section: " + act.words);

	if (before > 1)
	{
		Check(gone.track.sections[0].pivotStart[0] == loaded.track.sections[0].pivotStart[0], where + ": the first section's start is unchanged");
	}

	// the prompts' answers
	host::TrackEdit_AnswerTime(f, &ed, "2.5", &act);
	Check(act.changed, where + ": time: " + act.words);
	host::TrackEdit_AnswerTime(f, &ed, "0.0001", &act);
	Check(!act.changed, where + ": a time under 65 is refused");
	host::TrackEdit_AnswerFlags(f, &ed, "LP", &act);
	Check(act.changed, where + ": flags: " + act.words);
	host::TrackEdit_AnswerFlags(f, &ed, "Q", &act);
	Check(!act.changed, where + ": a flag letter that is not one is refused");
	host::TrackEdit_AnswerSound(f, &ed, 1, "door_open.wav 100 200 100 0 0", &act);
	Check(act.changed, where + ": sound: " + act.words);
	host::TrackEdit_AnswerSound(f, &ed, 1, "..\\evil.wav", &act);
	Check(!act.changed, where + ": a sound name with a slash is refused");
	host::TrackEdit_AnswerSound(f, &ed, 2, "x.wav 500 100", &act);
	Check(!act.changed, where + ": ranges the wrong way round are refused");

	// T-1: Sound > Edit hands the sound to edobtype's Sound Edit window (FUN_004f2bf0): the track's own, or (none) inteng's new one (FUN_004f2a60: "Not Set", flags 1, made in the editor's units)
	host::TrackEdit_Command(f, &ed, 0x528, place, &act);
	Check(act.prompt == host::TrackPrompt::Sound && act.soundIndex == 1 && !act.soundNew && act.sound.wav == "door_open.wav" && act.sound.innerRange == 100 && act.sound.outerRange == 200,
		where + ": Start Sound > Edit hands over the start sound as the track holds it");
	host::TrackEdit_Command(f, &ed, 0x52b, place, &act);
	host::TrackEdit_Command(f, &ed, 0x52a, place, &act);
	Check(act.prompt == host::TrackPrompt::Sound && act.soundIndex == 2 && act.soundNew && act.sound.wav == "Not Set" && act.sound.flags == 0 && act.sound.maxVolume == 127 && act.sound.pitch == 0,
		where + ": End Sound > Edit with no end sound hands over inteng's new one (Not Set, volume 127, pitch 0), its loop bit cleared: a start or end sound never loops (TE-F5)");
	host::TrackEdit_Command(f, &ed, 0x524, place, &act);
	Check(act.prompt == host::TrackPrompt::Sound && act.soundIndex == 0 && (act.soundNew ? act.sound.flags == 1 : true),
		where + ": Sound > Edit with no sound of its own hands over inteng's new one looping (the control: only the start and end sounds never loop)");

	// what the window gives back is taken whole, as inteng's __ftol takes it: "Not Set" (a Cancel on a new one), ranges the wrong way round
	{
		host::TrackSound back;

		back.wav = "Not Set";
		back.innerRange = 6250;
		back.outerRange = 3125;
		back.maxVolume = 101;
		back.pitch = -128;
		back.flags = 1;
		host::TrackEdit_SetSound(f, &ed, 2, back, &act);
		Check(act.changed, where + ": the window's sound is set whatever its numbers: " + act.words);

		host::TrackLoaded now;
		bool endIs = false;

		if (ed.working)
		{
			now = *ed.working;
		}

		for (host::TrackSound const &s : now.sounds)
		{
			endIs = endIs || (s.index == 2 && s.wav == "Not Set" && s.innerRange == 6250 && s.outerRange == 3125 && s.maxVolume == 101 && s.pitch == -128 && s.flags == 0);
		}

		Check(endIs, where + ": the end sound in memory is the window's, its loop bit cleared whatever the window's box said (inteng clears it after the window: TE-F5)");

		// the start sound the same way, and the track's own sound keeps what the window gives (the control)
		host::TrackSound start;

		start.wav = "door_open.wav";   // the start sound as the typed answer above made it, asked to loop
		start.innerRange = 100;
		start.outerRange = 200;
		start.maxVolume = 100;
		start.pitch = 0;
		start.flags = 1;
		host::TrackEdit_SetSound(f, &ed, 1, start, &act);
		host::TrackEdit_SetSound(f, &ed, 0, back, &act);

		bool startCleared = false, ownKept = false;

		if (ed.working)
		{
			for (host::TrackSound const &s : ed.working->sounds)
			{
				startCleared = startCleared || (s.index == 1 && s.flags == 0);
				ownKept = ownKept || (s.index == 0 && s.flags == 1);
			}
		}

		Check(startCleared && ownKept, where + ": the start sound's loop bit is cleared too; the track's own sound keeps it");

		// and a typed answer the same: a 1 to loop on the end sound is not kept, on the track's own sound it is
		host::TrackEdit_AnswerSound(f, &ed, 2, "typed_end.wav 100 200 100 0 1", &act);

		bool typedEnd = false;

		if (ed.working)
		{
			for (host::TrackSound const &s : ed.working->sounds)
			{
				typedEnd = typedEnd || (s.index == 2 && s.wav == "typed_end.wav" && s.flags == 0);
			}
		}

		Check(act.changed && typedEnd && act.words.find("never loops") != std::string::npos, where + ": a typed end sound asked to loop is kept with its loop bit cleared, and the words say so: " + act.words);

		// HOSTILE: a name longer than the file's bound or with a zero inside is never written (the game copies the name to its first zero)
		back.wav = std::string(host::kTrackSoundNameMost + 1, 'a');
		host::TrackEdit_SetSound(f, &ed, 2, back, &act);
		Check(!act.changed, where + ": a name longer than " + std::to_string(host::kTrackSoundNameMost) + " letters is refused");
		back.wav = std::string("a\0b.wav", 7);
		host::TrackEdit_SetSound(f, &ed, 2, back, &act);
		Check(!act.changed, where + ": a name with a zero inside is refused");
		back.wav.clear();
		host::TrackEdit_SetSound(f, &ed, 2, back, &act);
		Check(!act.changed, where + ": an empty name is refused");
	}

	host::TrackLoaded fin;

	if (ed.working)
	{
		fin = *ed.working;
	}

	bool soundIs = false;

	for (host::TrackSound const &s : fin.sounds)
	{
		soundIs = soundIs || (s.index == 1 && s.wav == "door_open.wav" && s.innerRange == 100 && s.outerRange == 200 && s.maxVolume == 100);
	}

	Check(fin.track.sections.size() > ed.current && fin.track.sections[ed.current].time == 163840 && (fin.track.flags & 0xf) == 3 && soundIs, where + ": time, flags and the start sound are read back from the track in memory");

	// the end of the session: Stop Track Edit leaves the track in the level
	host::TrackEdit_Command(f, &ed, 0x51c, place, &act);
	Check(act.leave && ed.state == host::TrackState::Off && !ed.working, where + ": Stop Track Edit leaves");

	// ... and writes the track: the level holds it now (through the game's loader)
	{
		host::TrackLoaded written;

		Check(host::TrackLoad(f, id, &written) == host::TrackEditResult::Done && written.track.sections.size() == fin.track.sections.size() && written.track.sections[ed.current].time == 163840, where + ": Stop Track Edit wrote the track");
	}

	// Delete Track (yes) takes the chunks out; a track that was there is gone
	host::TrackEdit_Enter(f, id, &ed, &act);
	host::TrackEdit_Command(f, &ed, 0x520, place, &act);
	Check(act.prompt == host::TrackPrompt::DeleteTrack, where + ": Delete > Track asks");
	host::TrackEdit_AnswerDelete(f, &ed, "no", &act);
	Check(!act.changed && !act.leave, where + ": a no keeps the track");
	host::TrackEdit_AnswerDelete(f, &ed, "yes", &act);

	host::TrackClip none;

	Check(act.leave && host::TrackCopy(f, id, &none) == host::TrackEditResult::NoTrack, where + ": Delete Track took the OBJTRAK2 out");

	// the object has no track now. inteng's FUN_004f3330 (0x4f335c-0x4f33c4) asks only whether the object has its level object ("Please use Mode->Save and try again" for a new one not
	// yet saved: every object here has one) and then for the clipboard: with nothing copied, "Use copy track first", and nothing is changed. (OUR BUG, FIXED 2026-11-17 by Frost: since
	// 60ae1e5 a paste asked the object for a track of its own first and refused an object with none, "Please use Mode->Save and try again".)
	Check(!host::TrackExists(f, id) && host::TrackPasteAbsolute(f, id, none) == host::TrackEditResult::ClipboardEmpty && host::TrackPasteRelative(f, id, none) == host::TrackEditResult::ClipboardEmpty &&
		!host::TrackExists(f, id), where + ": with nothing copied, a paste onto an object with no track says Use copy track first, and nothing is changed");

	// an object with no track starts with the one-section default, and Stop Track Edit makes it
	host::TrackLoaded def;

	Check(host::TrackLoad(f, id, &def) == host::TrackEditResult::Done && !def.had && def.track.sections.size() == 1, where + ": an object with no track starts with one section");

	// and a track pasted onto an object with no track is taken: it holds the copied track again (inteng: the object's own OBJTRAK2, if any, taken out at 0x4f3431, the clipboard's made)
	host::TrackClip back;

	Check(host::TrackPasteAbsolute(f, id, clip) == host::TrackEditResult::Done && host::TrackExists(f, id) && host::TrackCopy(f, id, &back) == host::TrackEditResult::Done && back.track == clip.track,
		where + ": a track pasted onto an object with no track is taken, the copied one");
}

// The track of each object as its numbers (TrackLoad's, as bytes), in the order of the IDs; an object whose track can't be read gives an empty entry
static std::vector<std::vector<uint8_t> > TracksOf(OpenLevelFile *f, std::vector<host::TrackObjectId> const &ids)
{
	std::vector<std::vector<uint8_t> > tracks;

	for (host::TrackObjectId const &id : ids)
	{
		host::TrackLoaded loaded;
		std::vector<uint8_t> bytes;

		if (host::TrackLoad(f, id.bytes, &loaded) == host::TrackEditResult::Done && loaded.had)
		{
			host::TrackData_Bytes(loaded.track, &bytes);
		}

		tracks.push_back(bytes);
	}

	return tracks;
}

static bool SameIds(std::vector<host::TrackObjectId> const &a, std::vector<host::TrackObjectId> const &b)
{
	if (a.size() != b.size())
	{
		return false;
	}

	for (size_t i = 0; i < a.size(); i++)
	{
		if (memcmp(a[i].bytes, b[i].bytes, 8) != 0)
		{
			return false;
		}
	}

	return true;
}

static bool SameQuat(float const a[4], float const b[4])
{
	return a[0] == b[0] && a[1] == b[1] && a[2] == b[2] && a[3] == b[3];
}

// JUMP TO START's TURN (T-3a; inteng 0x4dcda4 / 0x4dcdf5): in the end edit, Jump To Start > Next / This Section gives the end marker the start's turn with its place, so a Finish End right after
// it makes that turn the section's end turn. On a level opened afresh, the first track whose next section starts turned otherwise than the current section ends.
static void JumpTurn(char const *path, std::string const &where)
{
	OpenLevelFile f;

	if (f.Open(path) != LevelOpenResult::Opened)
	{
		Check(false, where + ": the level opens afresh for Jump To Start");
		return;
	}

	for (host::TrackObjectId const &id : host::TrackObjectsWithTracks(&f))
	{
		host::TrackLoaded loaded;

		if (host::TrackLoad(&f, id.bytes, &loaded) != host::TrackEditResult::Done || loaded.track.sections.size() < 2 ||
			SameQuat(loaded.track.sections[0].quatEnd, loaded.track.sections[1].quatStart) || SameQuat(loaded.track.sections[0].quatEnd, loaded.track.sections[0].quatStart))
		{
			continue;
		}

		float const nextStart[4] = { loaded.track.sections[1].quatStart[0], loaded.track.sections[1].quatStart[1], loaded.track.sections[1].quatStart[2], loaded.track.sections[1].quatStart[3] };
		float const ownStart[4] = { loaded.track.sections[0].quatStart[0], loaded.track.sections[0].quatStart[1], loaded.track.sections[0].quatStart[2], loaded.track.sections[0].quatStart[3] };
		host::TrackEditor ed;
		host::TrackAction act;
		float base[4];

		// Next Section's start, then Finish End: section 1's end turn is section 2's start turn
		Check(host::TrackEdit_Enter(&f, id.bytes, &ed, &act, false), where + ": Edit Track for Jump To Start");
		host::TrackEdit_Command(&f, &ed, 0x516, act.cursor, &act);
		host::TrackEdit_Command(&f, &ed, 0x522, act.cursor, &act);

		int32_t const at[3] = { act.cursor[0], act.cursor[1], act.cursor[2] };

		Check(act.cursorSet && act.markerTurnTaken && host::TrackEdit_MarkerBase(ed, base) && SameQuat(base, nextStart), where + ": Jump To Start > Next Section gives the end marker the next section's start turn");
		host::TrackEdit_Command(&f, &ed, 0x517, at, &act);
		Check(ed.working && SameQuat(ed.working->track.sections[0].quatEnd, nextStart) && !ed.markerBaseSet, where + ": Finish End right after it: section 1 ends turned as section 2 starts (" + act.words + ")");

		// This Section's start: back to section 1's own start turn
		host::TrackEdit_Command(&f, &ed, 0x516, at, &act);
		Check(host::TrackEdit_MarkerBase(ed, base) && SameQuat(base, nextStart), where + ": Edit Section End Position again: the marker starts as the end, now turned as section 2 starts");
		host::TrackEdit_Command(&f, &ed, 0x521, at, &act);

		int32_t const own[3] = { act.cursor[0], act.cursor[1], act.cursor[2] };

		host::TrackEdit_Command(&f, &ed, 0x517, own, &act);
		Check(ed.working && SameQuat(ed.working->track.sections[0].quatEnd, ownStart), where + ": Jump To Start > This Section, Finish End: section 1 ends turned as it starts");
		return;
	}
}

// THE OPEN TRACK BELONGS TO ONE OPEN OF A LEVEL (level_file.h LevelIdentity). A track is loaded and changed in memory, then the level is opened again as a reopen under the screen
// does it (the open it was loaded from is closed, another begins). The object's ID may name another object in the level open now, so Stop Track Edit must write NOTHING into it,
// let the track go and say so. The control: with no reopen the same Stop writes the change.
static void AnotherOpen(char const *path, std::string const &where)
{
	std::unique_ptr<OpenLevelFile> first(new OpenLevelFile);   // (its own, so it can be closed before the level is opened again)
	OpenLevelFile &f = *first;

	if (f.Open(path) != LevelOpenResult::Opened)
	{
		Check(false, where + ": the level opens afresh for the open track and another open");
		return;
	}

	std::vector<host::TrackObjectId> const tracked = host::TrackObjectsWithTracks(&f);

	if (tracked.empty())
	{
		return;   // (a level with no track)
	}

	host::TrackEditor ed;
	host::TrackAction act;
	int32_t const place[3] = { 0, 0, 0 };

	if (!host::TrackEdit_Enter(&f, tracked[0].bytes, &ed, &act, false) || !ed.working || ed.working->track.sections.empty())
	{
		Check(false, where + ": Edit Track on the first object with a track");
		return;
	}

	ed.working->track.sections[0].time += 65536;   // one second more: a change in memory only

	first.reset();   // the open the track was loaded from is over

	OpenLevelFile again;

	if (again.Open(path) != LevelOpenResult::Opened)
	{
		Check(false, where + ": the level opens again");
		return;
	}

	std::vector<std::vector<uint8_t> > const before = TracksOf(&again, tracked);

	host::TrackEdit_Command(&again, &ed, 0x51c, place, &act);
	Check(TracksOf(&again, tracked) == before && !act.changed, where + ": Stop Track Edit after the level was opened again writes nothing into the level open now");
	Check(ed.state == host::TrackState::Off && !ed.working && act.leave, where + ": the track is let go and the editing is over");
	Check(act.words.find("opened again") != std::string::npos, where + ": and the words say why (" + act.words + ")");

	// the control: the same change and the same Stop on the open it was loaded from: written
	host::TrackEditor control;

	if (!host::TrackEdit_Enter(&again, tracked[0].bytes, &control, &act, false) || !control.working || control.working->track.sections.empty())
	{
		Check(false, where + ": Edit Track for the control");
		return;
	}

	std::vector<std::vector<uint8_t> > const beforeControl = TracksOf(&again, tracked);
	std::vector<uint8_t> changed;

	control.working->track.sections[0].time += 65536;
	host::TrackData_Bytes(control.working->track, &changed);
	host::TrackEdit_Command(&again, &control, 0x51c, place, &act);

	std::vector<std::vector<uint8_t> > const after = TracksOf(&again, tracked);

	Check(act.changed && !after.empty() && after[0] == changed && after[0] != beforeControl[0], where + ": the control: with no reopen the same Stop writes the changed track (" + act.words + ")");
}

// A WRITE THE GAME'S LOADER REFUSES keeps the editing (TE-F6, the unit's own contract: Stop Track Edit goes on editing when the track can't be written). The object the track is for is taken from the
// editor (its ID names no object of the level), so the write is refused: the state is still the one it was, the track in memory is kept, nothing is written into the level, the command does not leave,
// and the words say the editing goes on. The control: with the ID back, the same Stop writes and leaves.
static void RefusedWrite(char const *path, std::string const &where)
{
	OpenLevelFile f;

	if (f.Open(path) != LevelOpenResult::Opened)
	{
		Check(false, where + ": the level opens for the refused write");
		return;
	}

	std::vector<host::TrackObjectId> const tracked = host::TrackObjectsWithTracks(&f);

	if (tracked.empty())
	{
		return;   // (a level with no track)
	}

	host::TrackEditor ed;
	host::TrackAction act;
	int32_t const place[3] = { 0, 0, 0 };

	if (!host::TrackEdit_Enter(&f, tracked[0].bytes, &ed, &act, false) || !ed.working || ed.working->track.sections.empty())
	{
		Check(false, where + ": Edit Track on the first object with a track, for the refused write");
		return;
	}

	ed.working->track.sections[0].time += 65536;   // one second more, in memory only

	host::TrackState const before = ed.state;
	std::vector<std::vector<uint8_t> > const level = TracksOf(&f, tracked);
	uint8_t real[8];

	memcpy(real, ed.id, sizeof(real));

	for (int i = 0; i < 8; i++)
	{
		ed.id[i] = (uint8_t)(real[i] ^ 0xFF);   // an ID no object of the level has
	}

	act = host::TrackAction();
	host::TrackEdit_Command(&f, &ed, 0x51c, place, &act);
	Check(ed.state == before && ed.working && !act.leave && !act.changed, where + ": a refused write keeps the state and the track in memory, and does not leave");
	Check(TracksOf(&f, tracked) == level, where + ": and writes nothing into the level");
	Check(act.words.find("the editing goes on") != std::string::npos, where + ": and the words say the editing goes on (" + act.words + ")");

	memcpy(ed.id, real, sizeof(real));
	act = host::TrackAction();
	host::TrackEdit_Command(&f, &ed, 0x51c, place, &act);
	Check(ed.state == host::TrackState::Off && !ed.working && act.leave && act.changed, where + ": the control: with the object back the same Stop writes and leaves (" + act.words + ")");
}

// SHIFT+T, "Updating track positions" (T-2, FUN_004efd50), on a level opened afresh. This test passes no re-base and no pose function (the game's track code is the editor's), so every track
// is written back as it was read: the same objects hold tracks, in the same order, with the same numbers. And TB-T2: a track being edited is written first, in whatever state its editing is
// (an end position being placed is not taken), and the editing is over.
static void ShiftT(char const *path, std::string const &where)
{
	OpenLevelFile f;

	if (f.Open(path) != LevelOpenResult::Opened)
	{
		Check(false, where + ": the level opens afresh for Shift+T");
		return;
	}

	std::vector<host::TrackObjectId> const tracked = host::TrackObjectsWithTracks(&f);
	size_t byHand = 0;
	List<Object_Chunk *> objects;

	f.Level()->list_objects(&objects);

	for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
	{
		byHand += each() && each()->lookup_single_child("OBJTRAK2") ? 1 : 0;
	}

	Check(tracked.size() == byHand, where + ": Shift+T's list is every object holding an OBJTRAK2 (" + std::to_string(byHand) + ")");

	// every track is written twice below and each write puts the level together again: the whole update is run on Invasion (his level, 50+ tracks) and on the first two other levels that hold
	// tracks, so the test stays inside its time (the list itself is checked on every level, above)
	static int shiftTLevels = 0;

	if (!tracked.empty() && where != "Invasion.RIF" && shiftTLevels >= 2)
	{
		return;
	}

	if (!tracked.empty() && where != "Invasion.RIF")
	{
		shiftTLevels++;
	}

	if (tracked.empty())
	{
		host::TrackEditor idle;
		host::TrackAction none;

		host::TrackEdit_UpdatePositions(&f, &idle, &none);
		Check(!none.changed && !none.leave && none.words == "Updating track positions: 0 of 0 tracks re-based onto their objects and written", where + ": Shift+T with no track changes nothing");
		return;
	}

	std::vector<std::vector<uint8_t> > const before = TracksOf(&f, tracked);

	// TB-T2: the first tracked object's track is being edited, its end position being placed (Edit Section End Position, state 3)
	host::TrackEditor ed;
	host::TrackAction act;
	int32_t const farAway[3] = { 123456, 0, 0 };

	Check(host::TrackEdit_Enter(&f, tracked[0].bytes, &ed, &act, true) && ed.state == host::TrackState::Loaded, where + ": Edit Track on the first tracked object");
	host::TrackEdit_Command(&f, &ed, 0x516, farAway, &act);
	Check(ed.state == host::TrackState::EndEdit, where + ": Edit Section End Position");

	host::TrackEdit_UpdatePositions(&f, &ed, &act);

	std::string const all = std::to_string(tracked.size());

	Check(act.changed && act.leave && ed.state == host::TrackState::Off && !ed.working && act.words == "Updating track positions: " + all + " of " + all + " tracks re-based onto their objects and written",
		where + ": Shift+T while a track is edited: every track written, the editing over and Track Editing left (TB-T2), said as \"" + act.words + "\"");
	Check(SameIds(host::TrackObjectsWithTracks(&f), tracked), where + ": after Shift+T the same objects hold tracks, in the same order");
	Check(TracksOf(&f, tracked) == before, where + ": after Shift+T each track is as it was (no re-base function here), the end marker being placed not taken");

	// Shift+T with nothing edited: the same, and Track Editing is not asked to be left
	host::TrackEdit_UpdatePositions(&f, &ed, &act);
	Check(act.changed && !act.leave && TracksOf(&f, tracked) == before, where + ": Shift+T again, with nothing edited: every track written as it was, nothing to leave");

	// with no level
	host::TrackEdit_UpdatePositions(nullptr, &ed, &act);
	Check(!act.changed && act.words == "Updating track positions: no level is open", where + ": Shift+T with no level open does nothing");
}

int main(int argc, char **argv)
{
	int levels = 0, tracks = 0, edited = 0, offsets = 0, anotherOpens = 0, refusedWrites = 0;

	// The folder of a level's loose sounds: every separator the system's own, the level's directory's ("env\kens-co-op", as the file keeps it) too
#ifdef _WIN32
	Check(host::TrackLevelSoundFolder("C:\\Games\\AvP", "env\\kens-co-op") == "C:\\Games\\AvP\\Sound\\env\\kens-co-op\\", "the sound folder on Windows: its own '\\' throughout");
	Check(host::TrackLevelSoundFolder("C:\\Games\\AvP", "env/kens-co-op") == "C:\\Games\\AvP\\Sound\\env\\kens-co-op\\", "the sound folder on Windows: a '/' in the level's directory made '\\'");
	Check(host::TrackLevelSoundFolder("C:\\Games\\AvP", "") == "C:\\Games\\AvP\\Sound\\\\", "a level with no sound directory: the folder as the joining always made it");
#else
	Check(host::TrackLevelSoundFolder("/home/u/AvP", "env\\kens-co-op") == "/home/u/AvP/Sound/env/kens-co-op/", "the sound folder on Linux: '/' throughout, none of the file's '\\' left");
#endif
	{
		std::string const slash(1, host::TrackLevelSoundFolder("", "").back());   // the system's separator, as the helper writes it

		Check(host::TrackLevelSoundFolder(nullptr, "env") == slash + "Sound" + slash + "env" + slash, "no game folder given: the rest joined, nothing read through a null pointer");
	}

	for (int a = 1; a < argc; a++)
	{
		OpenLevelFile f;

		if (f.Open(argv[a]) != LevelOpenResult::Opened)
		{
			continue;
		}

		levels++;

		List<Object_Chunk *> objects;

		f.Level()->list_objects(&objects);

		std::string const name = argv[a];

		// the IDs first: every edit replaces the level, so the list of chunks is not kept. ONLY THE OBJECTS THAT HOLD A TRACK (an OBJTRAK2, as the game's own chunk sees it, not the code
		// under test): OneObject checks nothing on any other object, and every track call puts the whole level together (track_edit.cpp Find: BuildLevel), so walking each of a big
		// level's ~1000 objects cost most of the test's time (Bishop's round 3, 11-17: over its 600 s limit). One object with no track, whose name no tracked object has (the calls find
		// an object by its name), is checked to have none.
		std::vector<std::vector<uint8_t> > ids;
		std::vector<std::string> trackedNames;
		std::vector<std::pair<std::string, std::vector<uint8_t> > > untracked;

		for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
		{
			Object_Chunk *const o = each();

			if (!o)
			{
				continue;
			}

			std::vector<uint8_t> const id((uint8_t const *)&o->object_data.ID, (uint8_t const *)&o->object_data.ID + 8);
			std::string const objectName = o->object_data.o_name ? o->object_data.o_name : "";

			if (o->lookup_single_child("OBJTRAK2"))
			{
				ids.push_back(id);
				trackedNames.push_back(objectName);
			}
			else if (untracked.size() < 8)
			{
				untracked.push_back(std::make_pair(objectName, id));
			}
		}

		for (std::pair<std::string, std::vector<uint8_t> > const &one : untracked)
		{
			bool nameTracked = one.first.empty();

			for (std::string const &n : trackedNames)
			{
				nameTracked = nameTracked || n == one.first;
			}

			if (!nameTracked)
			{
				host::TrackClip none;

				Check(!host::TrackExists(&f, one.second.data()) && host::TrackCopy(&f, one.second.data(), &none) == host::TrackEditResult::NoTrack,
					name.substr(name.find_last_of("/\\") + 1) + ": an object with no track (" + one.first + ") is known to have none, and Copy Track says so");
				break;
			}
		}

		int doneHere = 0;

		for (std::vector<uint8_t> const &id : ids)
		{
			OneObject(&f, id.data(), name.substr(name.find_last_of("\\/") + 1), &tracks, &doneHere, &offsets);
		}

		edited += doneHere;
		ShiftT(argv[a], name.substr(name.find_last_of("\\/") + 1));
		JumpTurn(argv[a], name.substr(name.find_last_of("\\/") + 1));

		if (refusedWrites < 1 && !host::TrackObjectsWithTracks(&f).empty())
		{
			refusedWrites++;
			RefusedWrite(argv[a], name.substr(name.find_last_of("\\/") + 1));
		}

		if (anotherOpens < 2 && !host::TrackObjectsWithTracks(&f).empty())
		{
			anotherOpens++;   // (each case opens the level twice and writes it once: the first two levels that hold a track)
			AnotherOpen(argv[a], name.substr(name.find_last_of("\\/") + 1));
		}
	}

	Check(levels > 0 && tracks > 0, "levels were given and held tracks (a test that tests nothing is not a pass)");
	printf("levels %d; tracks %d; sections with an object offset %d; spin sections %d; edit sequences %d; checks %d; failed %d\n", levels, tracks, offsets, spinSections, edited, checksRun, checksFailed);
	return checksFailed != 0;
}
