// shapes_trigger.h: THE SEARCH OF NEW MAPS FOR OBJECT SHAPES, one map a frame (the owner, 2026-11-23: "whenever any new map not in its ini is found it'll scan
// it too"; the spec: AvP-docs/director/plan-first-launch-shapes.md, "The owner's new rule", 2 to 4). Written 2026-11-23 by Melanikus (Drake) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: the reading and the search are given to it (the host gives
// Frost's ShapeExtract_ReadMapFile and ShapeExtract_LevelToFolder), so it is tested without files.
//
// WHAT IT DOES with the maps found (every .rif under the data folder's avp_rifs and avp_huds, and a level the editor opens, in a fixed order) and the lists
// already kept (shapes_scanned.h: the maps searched, and the maps whose shapes the player declined): each Step takes ONE map, so the editor keeps drawing:
//   - its SHA-256 (the map read as hostile input); a map that can't be read is named, and not put on a list (it has no SHA-256);
//   - on a list already, or met earlier in this run (two copies of one map): nothing more;
//   - REBELLION'S OWN (its bytes are Steam's): it is searched (shapes written into shape_rifs, never over a file there), and its SHA-256 goes on the list,
//     even when the search failed (a map cut short or with a bad chunk), so it isn't searched again at every start: a changed map has another SHA-256;
//   - NOT BY REBELLION (the owner, 2026-11-28, director/spec-shapes-disclaimer.md: "All maps not rebellion", "Only when I open it", "Remember per map"):
//       - found at the start: never searched, never listed (it waits until the player opens it);
//       - opened: scanned in memory first. With no shape that shape_rifs lacks (no file there has its bytes), it goes on the list, no question. With one or
//         more, Step STOPS and asks (Asking): the editor shows the disclaimer (shapes_disclaimer_ui.h) and gives the answer to Answer. Continue: searched and
//         listed. Don't load: never searched, and put on the declined list. Escape: nothing copied and nothing kept in the ini, the map known for this sitting (not asked again until the next start);
//   - the lists hold at most kShapesScannedMost: a new map past that is named, not searched.
// At the end, the lists to write (when they changed) and the status line's words: "Shapes: 2 new maps scanned, 5 new shapes in shape_rifs", with the maps
// that failed or couldn't be read named once, and the maps whose shapes the player declined counted.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "shapes_scanned.h"

namespace host
{
	// What one map's search gave (the host fills it from Frost's ShapeLevelReport)
	struct ShapesMapSearch
	{
		size_t written = 0;        // new shape files written into shape_rifs
		bool failed = false;       // the search failed (why says how); the map still goes on the list
		std::string why;
	};

	// What one map's scan in memory gave (a map not by Rebellion, opened: before anything is asked or copied)
	struct ShapesMapScan
	{
		size_t fresh = 0;          // its shapes that no file in shape_rifs holds
		std::string why;           // empty when it was scanned, else why it couldn't be
		// the scan failed for a passing reason, not for the map's bytes (the editor short of memory; Vasquez's NIT 1 on 5fcbb844): it is NOT put on the list,
		// so it is scanned again when it is next opened. A map whose bytes can't be scanned (again false) is listed, as a failed search is
		bool again = false;
	};

	struct ShapesTriggerHooks
	{
		// (const FIRST in these template arguments: Snyk Code's parser can't read "std::string const &" there and leaves the whole file out)
		std::function<std::string(const std::string &path, std::string *sha256)> read;   // "" with *sha256 (64 small hex) when read, else why not
		std::function<ShapesMapSearch(const std::string &path)> search;                 // the map searched for shapes
		// THE OWNER'S DISCLAIMER (2026-11-28): whether the map just read is Rebellion's own, its bytes Steam's (the size and SHA-256 of a stock file of the
		// identity table, whatever its folder or name). None given: no map is Rebellion's (each one asks)
		std::function<bool(const std::string &sha256)> rebellions;
		// how many of the map just read's shapes would be new (no file in shape_rifs holds their bytes): the map scanned in memory, nothing written
		std::function<ShapesMapScan(const std::string &path)> newShapes;
		// the bytes of the map just read let go (up to 16 MB): called whenever a map's turn ends without a search, which lets them go itself (Vasquez's NIT 2
		// on 5fcbb844: after Don't load, Escape or nothing new they stayed until the next read, which may be the next open)
		std::function<void()> letGo;
	};

	class ShapesTrigger
	{
	public:
		// The lists as the ini holds them (the maps searched; the maps declined), and the maps found at the start, in the order they are to be taken
		void Begin(ShapesScannedList const &list, ShapesScannedList const &declined, std::vector<std::string> const &paths);

		// One map; false when every map has been taken, or while a map waits for the player's answer (Asking: then nothing happens)
		bool Step(ShapesTriggerHooks const &hooks);

		// A MAP OPENED (a level the editor opens: at the start, Open, Open with, a reopen; Frost 11-23, the spec's 2): taken after the maps still to be taken,
		// by the same rules (read as hostile input, its SHA-256 judged), and as OPENED: a map not by Rebellion is scanned, and asks if it has new shapes. A path
		// still waiting is not added twice (it is marked opened); one already taken is added again, since a level saved since has another SHA-256 (the owner:
		// a changed map is searched again). Done() is false again until it is taken.
		void Add(std::string const &path);

		// THE QUESTION: a map not by Rebellion, opened, holding new shapes: its file's name (as the lists keep names) and how many of its shapes are new
		bool Asking() const;
		std::string AskedFile() const;
		size_t AskedNew() const;

		// THE EDITOR'S OWN SAVE carries a map's answer over to the file it wrote (savedPath, whose bytes' SHA-256 is given): the map the editor opened (the path given to Add). Over the
		// opened file itself, the map now has those bytes: a map that was declined has its line REPLACED by the saved bytes' (never one added beside it). To another file (a copy), the
		// opened map keeps its line and the saved file gets one of its own, one line for each saved path, replaced by a later save of that path (the list grows a line for each file
		// saved to, not for each save). A map that was Escaped is known for the sitting by its saved bytes in both cases. A path the trigger never read, or a SHA-256 that is not 64 hex letters, changes nothing.
		void Saved(std::string const &openedPath, std::string const &savedSha256, std::string const &savedPath, bool overTheOpenedFile);

		// Whether a path was read (so a save of it has an old SHA-256 to carry over)
		bool Knows(std::string const &path) const;

		// The player's answer (shapes_disclaimer_ui.h kShapesDisclaimerContinue / kShapesDisclaimerDontLoad; any other is Escape); nothing when not Asking.
		// Continue searches the map with hooks.search: the map Step read last, as nothing else is read while it asks
		void Answer(int32_t answer, ShapesTriggerHooks const &hooks);

		bool Done() const;                                       // every map taken, and no question waiting
		bool Changed() const;                                    // a map was added to the list searched: the ini's [ShapesScanned] is to be written
		bool DeclinedChanged() const;                            // a map was declined: the ini's [ShapesDeclined] is to be written
		size_t DeclinedReplaced() const;                         // how many times a save changed the declined list: a line given the saved bytes' SHA-256 in its place, or a line added for a saved copy (a change in place leaves the length as it was, so the host counts these)
		std::vector<ShapesScannedEntry> const &List() const;     // the list searched, the maps added after the old ones
		std::vector<ShapesScannedEntry> const &Declined() const; // the list declined, the same way
		std::string Words() const;                               // the status line's words at the end ("" when nothing new was met)
		size_t Scanned() const;
		size_t Written() const;
		size_t LeftForOpening() const;                           // maps found at the start not by Rebellion: not searched (each waits until it is opened)

	private:
		struct Waiting
		{
			std::string path;
			bool opened = false;
		};

		void Take(Waiting const taken, ShapesTriggerHooks const &hooks);   // one map's turn (Step's): judged, searched, left, listed or asked
		void Search(std::string const &path, std::string const &key, std::string const &file, ShapesTriggerHooks const &hooks);

		std::vector<ShapesScannedEntry> list;
		std::vector<ShapesScannedEntry> declined;
		std::set<std::string> known;
		std::map<std::string, std::string> keyOfPath;        // each path read: the SHA-256 of what it held when it was last read or saved (lower case)
		std::map<std::string, std::string> keyOfSavedPath;   // each other file saved to: the SHA-256 its line on the declined list holds (lower case)
		std::vector<Waiting> paths;
		size_t next = 0;
		size_t scanned = 0;
		size_t written = 0;
		size_t declinedNow = 0;
		size_t leftForOpening = 0;
		bool changed = false;
		bool declinedChanged = false;
		size_t declinedReplaced = 0;
		bool asking = false;
		std::string askedPath, askedKey, askedFile;
		size_t askedNew = 0;
		std::vector<std::string> named;   // the maps that failed, couldn't be read, or didn't fit on the list: "<file>: <why>"
	};
}
