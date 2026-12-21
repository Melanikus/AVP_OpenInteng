// avpx_cage.h: SET PARENT'S STORAGE CUBE, the level editor's half: in every file that leaves the editor, the objects that follow a track object (the game's
// AVPXPRNT links, avpx_parents.h) are parked in ONE cage module far from the level, so Steam's AvP never shows them, and AvPx puts each where it belongs
// as the level starts (avpx avpx/game/level-objects/avpx_parent.h). Asked for on 2026-12-08 ("Storage cube"; "a little square module to hold them 'caged'"). Written
// 2026-12-08 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY A CAGE (read at 8674a888, the community's copy of the 1999 code, the nearest to Steam's own exe, which is Rebellion's 2010 build and closed; the
// proof in Steam is a caged map played in it): an object outside every module is moved into the nearest room as the level loads (pvisible.cpp
// EmergencyRelocateObject), where Steam players would see it; one inside a module that no other module links to, and that links to none, is never drawn,
// never reached by an AI, never moved (module.cpp, bh_far.cpp, pvisible.cpp). Far placed hierarchies assert each coordinate within +-1,000,000
// (hmodel.cpp ProveHModel_Far), so the cage stays inside that.
//
// THE CAGE MODULE, as the team's test-map maker cage-map.js writes it (in the team's tools): a copy of one of the level's own modules and its shape,
// the first module that is WHOLE (modified 2026-12-09 for the AvP port: a crafted level's short heading was copied past its end): one OBJHEAD1 of 61
// bytes or more, one MODULEDT whose chunks read, and a shape with one SHPHEAD1 of 68 bytes or more (the version at +60, the count of users at +64);
//   - REBSHAPE: the shape, its SHPHEAD1 file id the level's largest + 1, and its list of the objects that use it (SHPHEAD1 +64: a count, +68: the
//     names) the cage alone, as the editor's own save lists them;
//   - RBOBJECT: OBJHEAD1 with the cage's place, an index the level's largest + 1, the new shape's id and the name AVPXCAGE (the reserved name); MODULEDT
//     WITHOUT its ADJMDLEP (no AI links, so no entry points) and WITHOUT its VMDARRAY (so the loader gives it a list of only itself); the rest kept;
// put just before AVPXDATA (or at the end). Its place: 100 m (game units) or more clear of the level's box (every other module's box), its whole box
// within +-1,000,000 game units on every axis; the first side with room, in the order below, +y, -y, +z, -z, +x, -x.
//
// Cage_Put, AT EVERY WRITE (the bytes going to the file only, never the editor's tree; OpenLevelFile::SaveAsUnguarded and Export map): each linked child
// (a placed object by its index and name, a placed sound by its name) that isn't inside the cage's box already is moved to its middle; nothing else in
// the file changes, a child's turn included (the link keeps the place it follows by). A level with no link, or every child in the cage already, is
// Unchanged. REFUSED, in words, nothing given:
//   a. no room for a cage within +-1,000,000 game units, 100 m clear of the level, or no whole module to copy it from, or no number left for it (the
//      level's largest object number is the game's largest, 65535, or its largest shape number the game's largest, Max_File_Id_Num in
//      chunk_shape.hpp; added 2026-12-11);
//   b. anything inside the cage's box that no link names (a generator, an NPC, anything): only linked objects may be in it;
//   c. a linked placed sound whose outer range reaches the level from the cage (its range, at the level's scale, as far as the level's box or farther);
//   d. a cage the file holds that isn't one: two AVPXCAGE modules, one that links (ADJMDLEP or VMDARRAY), one with no shape, or one whose box is past
//      +-1,000,000 game units.
// A LINK WITH NO PARENT (added 2026-12-09 for the AvP port, AvP #430: a pick-up only AvPx shows): its child is parked as any linked child, and first
// its own place and turn, as the editor holds them, are stored in its link (the game puts it there once); a place or turn the game's own record
// rule would refuse refuses the save, in words. Cage_Take puts it back at that stored place, with no pose.
// Cage_Take, AT OPEN (the open level made from the file, before any mode holds it): each linked child inside the cage put back where the game puts it
// at the level's start, its parent's pose at its track's start (given by `pose`, the game's own track code) plus its stored place turned by that pose
// (ParentSums_PlaceFromParentFrame). Unchanged, with nothing copied, when the file has no cage or nothing in it to take. A cage the file holds that isn't
// one (d) is left as the file has it, and *why says so: nothing in it is trusted or moved.
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <string>
#include <vector>

namespace host
{
	enum class CageResult
	{
		Unchanged,   // nothing to do: *out isn't touched
		Changed,     // *out is the image with the cage
		Refused,     // a, b, c or d above: *why says which; *out isn't touched
	};

	char const kCageName[] = "AVPXCAGE";

	// THE ONE RULE FOR EVERY LIST, COUNT AND PICK (2026-12-21): the cage is the editor's own storage cube, never a room of the map. Whatever walks a level's modules to list them, count them, pick one
	// under the pointer or link them leaves the module with this name out. `name` is an object's name as its fixed array holds it (up to `most` letters, ended by a 0 or by the array's end).
	// What matches the game's module NUMBERS (GameModuleNumbers) does not leave it out: the cube is a module of the game's, and the numbers after it count it.
	inline bool Cage_IsName(char const *name, size_t most)
	{
		size_t length = 0;

		while (name && length < most && name[length] != 0)
		{
			length++;
		}

		return name && length == sizeof(kCageName) - 1 && memcmp(name, kCageName, length) == 0;
	}

	// The pose of a track object at its track's start, from its OBJTRAK2's body: its place in level (file) units and its turn as the game's 16.16 matrix
	// (mat11 .. mat33). The editor passes the game's own (TrackData_Parse, then TrackPlay_PoseAtStart); false when it can't be made
	using CagePoseFn = bool (*)(uint8_t const *track, size_t bytes, int32_t place[3], int32_t matrix[9]);

	// image: a level as OpenLevelFile::BuildLevel makes it (REBINFF2, then its chunks, unpacked)
	CageResult Cage_Put(std::vector<char> const &image, std::vector<char> *out, std::string *why);
	CageResult Cage_Take(std::vector<char> const &image, CagePoseFn pose, std::vector<char> *out, std::string *why);

	// Cage_Put as every save runs it (io/level_file.h OpenLevelFile::SetFileTransform, given at the editor's start): 0 unchanged, 1 *out the bytes for the
	// file, 2 refused with *why
	int Cage_ForTheFile(std::vector<char> const &image, std::vector<char> *out, std::string *why);
}
