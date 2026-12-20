// avpx_riders.h: A TRACK OBJECT THAT CARRIES ITS RIDERS (AvPx), the owner's goal (2026-12-02, through Bishop): "animate an APC or a dropship arriving with AvPx
// players while AvP players have to walk"; his ruling: only track objects a mapper flags in Open Inteng carry riders, AvPx only, so Steam ignores the flag.
// Track Properties (Track Editing, Properties > Track) ticks it, as a fifth box after inteng's four: "Carries riders (AvPx)". Written 2026-12-02 by Melanikus
// (Vasquez) for AVP_OpenInteng, on avpx_rain.h's pattern. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". (Named avpx_riders, not
// avpx_ride: the game has its own avpx_ride.h.)
//
// WHERE IT LIVES: one AVPXRIDE record for each ticked track object, in AvPx's own block, AVPXDATA (avpx_data.h), beside the water's, the rain's and the waterfalls'
// records. Only AvPx reads it; Steam's AvP keeps AVPXDATA as plain bytes and never looks inside, so its track objects move as they always did and carry nothing.
// The released Open Inteng alpha.11, which has none of this, keeps the record byte for byte through an edit and a save (measured 2026-12-02).
//   AVPXRIDE version 1 (Frost's design, AvP-docs review/avpxride-record-frost.md section 1; his golden writer AvP-docs tools/frost/ghost/ghost-append.js
//   "ride <index> <name>" writes it): 84 bytes, its 12-byte heading included, AVPXRAIN version 1's shape:
//     version (1), the track object's object number (its OBJHEAD1 index_num, 0 to 65535), then 64 bytes: its name (1 to 63 printable letters), a NUL, zeros.
//   Both the number and the name: names repeat in a level, and a number can be used again once its object is deleted.
//
// ONE RULE SET (Drake's MUST 2 on 0aa73796): whether an object CARRIES is what the game decides, by its own three rules (avpx_data_rules.h, AvPxRules), run here in
// the game's order (its TakeRide, projload.cpp) over the open level: the record alone (RideRecordWhy: version, size, the cap counted over the records ACCEPTED so
// far, the number, the name, a number an ACCEPTED record named already), the object (RideObjectWhy: there, its name, a track object, made), and its track as the
// game makes it (RideTrackWhy: 50 m/s, a turn a second). The info line's note for a record left out is the game's own words.
//   A track object, as the game makes one: a PLACED object (its OBJHEAD1 flags hold 0x400 and not 0x200, a module's), with a track (an OBJTRAK2), whose strategy
//   (OBJPRJDT > AVPSTRAT) is a Track Object, kind 72, or one that can be destroyed, 80. A platform lift (54) is not one, nor a hierarchy (76).
//
// WHAT THE EDITOR WRITES: only its own object's records. A tick puts one record, the object's number and its name now, in the place of its number's first record
// (its number's others go: they are the object's own, stale); an untick takes its number's records out; a rename rewrites the records naming its number and its
// old name; a delete takes those out; a copy of an object that carries gets its own record, last. Every other record stays as it is, in its place, byte for byte:
// another object's, a second one for a number (the game takes the second when the first is left out), and every record the editor can't read.
// THE 32 (AvPx's kAvPxRideMost) is counted the game's way, over accepted records: a tick or a copy that would make a 33rd is refused, in words.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

class OpenLevelFile;   // openinteng/engine/files/level_file.h

namespace host
{
	size_t const kRideNameBytes = 64;                           // the name's field: the name, a NUL, then zeros
	size_t const kRideRecordBytes = 12 + 2 * 4 + kRideNameBytes; // AVPXRIDE version 1, 84 bytes, its heading included
	int32_t const kRideVersion = 1;
	int32_t const kRideMostIndex = 65535;                        // the game's Max_Index_Num
	size_t const kRideMostRecords = 32;                          // AvPx's kAvPxRideMost: accepted records past it are left out
	int32_t const kRideTrackKind = 72;                           // StratTrack
	int32_t const kRideTrackDestructKind = 80;                   // StratTrackDestruct

	// One track object, as a record names it
	struct RideObject
	{
		int32_t index = 0;   // its OBJHEAD1 index_num
		std::string name;    // its name, byte for byte
	};

	// The level's records, as read
	struct RideRead
	{
		std::vector<RideObject> objects;   // every AVPXRIDE record that reads, in the file's order (a second for a number included)
		std::vector<std::string> kept;     // why each one that doesn't read is kept as it is
		size_t containers = 0;             // AVPXDATA chunks at the top of the level
		bool damaged = false;              // AVPXDATA's insides can't be walked
		std::string damage;                // where, when damaged
	};

	enum class RideResult
	{
		Done,
		NothingOpen,       // no level is open
		CantRead,          // the level's AvPx data can't be read (damaged), or the level can't be put together: nothing is changed
		TwoContainers,     // the level holds more than one AVPXDATA: nothing is changed
		NotATrackObject,   // the object isn't a track object as AvPx makes one (above), or has no track yet: it carries no riders
		NotUsable,         // its number or name can't be put in a record (a number from 0 to 65535, a name of 1 to 63 printable letters)
		TooMany,           // a 33rd track object would carry riders (AvPx takes 32)
		LoaderRefused,     // the game's loader wouldn't take the changed level, so nothing was changed
	};

	char const *RideWords(RideResult result);

	// Whether a record can hold this object: a number from 0 to 65535, a name of 1 to 63 printable letters
	bool RideObject_Usable(RideObject const &object);

	// THE BYTES, on their own (the unit tests use these): a whole unpacked level, REBINFF2 and its chunks, as OpenLevelFile::BuildLevel gives it.
	// Reads the level's records; false only when the level itself can't be walked (then *out holds nothing).
	bool RideObjects_FromImage(std::vector<char> const &image, RideRead *out);

	// The level with its AVPXRIDE records that read replaced by one for each of these objects, in their places (avpx_data.h AvpxData_Swap): every record that
	// doesn't read, and every record of another kind, stays as it is. Two for one number are written as given (one read from the file stays). Refused, with
	// *out untouched and the words in *why: a damaged block, two AVPXDATA, an object a record can't hold.
	RideResult RideObjects_ToImage(std::vector<char> const &image, std::vector<RideObject> const &objects, std::vector<char> *out, std::string *why);

	// THE EDITS, on the records alone (the unit tests use these): each gives the objects the level's records should name after it, from what was read.
	// A tick (carries) or an untick: its number's records go, and when it carries, one for it in the place of the first (last when it had none). A tick refused
	// when acceptedOthers (the records the game accepts for other objects) is 32 already: *full, nothing changed.
	std::vector<RideObject> RideObjects_Set(std::vector<RideObject> const &objects, RideObject const &object, bool carries, size_t acceptedOthers, bool *full);

	// Rename (Object > Rename; Frost: "renaming the object rewrites the record's name"): every record naming that number and the old name names the new one, in
	// its place. A new name no record can hold drops them, *dropped true.
	std::vector<RideObject> RideObjects_Renamed(std::vector<RideObject> const &objects, int32_t index, std::string const &oldName, std::string const &newName,
		bool *dropped);

	// Delete: every record naming that number and that name goes. No other record changes: an object's number is written in its own header, and deleting one
	// renumbers no other (the game's library reads each from its OBJHEAD1, chunk_object.cpp:438, and keeps it on purpose, :360-363).
	std::vector<RideObject> RideObjects_Deleted(std::vector<RideObject> const &objects, int32_t index, std::string const &name);

	// Copy (Create Duplicate; the copy carries as the original does: the level layer asks the game's rules whether the original carries): a tick on the copy
	// (RideObjects_Set), so a stale record its number had (a deleted object's number used again) is replaced. Not when acceptedNow is 32 already (*full), nor
	// when a record can't hold its number or name.
	std::vector<RideObject> RideObjects_Copied(std::vector<RideObject> const &objects, RideObject const &copy, size_t acceptedNow, bool *full);

	// THE OPEN LEVEL (avpx_riders_level.cpp, apart so the unit tests need no level, no chunk library and no game)
	// The object with that ID as a record names it (its number and name), any object; false for none, or a number or name no record can hold
	bool RideObject_Of(OpenLevelFile *file, uint8_t const *id, RideObject *out);

	// The same, when it is a placed object whose strategy is a Track Object (kind 72 or 80); hasTrack, whether it holds its track (an OBJTRAK2) yet
	bool RideObject_OfTrackStrategy(OpenLevelFile *file, uint8_t const *id, RideObject *out, bool *hasTrack);

	// How the object's riders stand: offered (a track object's strategy, its track or not: Stop Track Edit writes one), carries (the game accepts its record),
	// and *note, the game's own words when a record naming its number is left out (renamed since, past 32, a track too fast ...)
	struct RideState
	{
		bool offered = false;
		bool carries = false;
		std::string note;
	};

	RideState Ride_StateOf(OpenLevelFile *file, uint8_t const *id);

	// How many records the game accepts in the open level, for objects other than `notIndex` (-1: all)
	size_t Ride_AcceptedCount(OpenLevelFile *file, int32_t notIndex);

	// The object made to carry its riders, or not (RideObjects_Set). Nothing to do is Done with nothing changed. Refused (nothing changed, the words in *why) as
	// RideResult says; to carry it must be a track object with its track, and the game must accept fewer than 32 others.
	RideResult Ride_Set(OpenLevelFile *file, uint8_t const *id, bool carries, std::string *why);

	// AFTER THE OBJECT EDITS (editor_main.cpp): each called right after its edit was done, with what the object was before it; each says in *words what it did
	// to the riders (empty when nothing), to go on the status line
	void Ride_AfterRename(OpenLevelFile *file, RideObject const &before, uint8_t const *newId, std::string *words);
	void Ride_AfterDelete(OpenLevelFile *file, RideObject const &before, std::string *words);
	void Ride_AfterCopy(OpenLevelFile *file, uint8_t const *originalId, uint8_t const *copyId, std::string *words);

	// The two functions Track Editing is given (track_editor.h TrackEdit_UseRiders): the read when its editing starts (offered and carries: Ride_StateOf's), and
	// the write when its track is let go (Ride_Set; false with the words)
	void Ride_TrackRead(OpenLevelFile *file, uint8_t const *id, bool *offered, bool *carries);
	bool Ride_TrackWrite(OpenLevelFile *file, uint8_t const *id, bool carries, std::string *why);
}
