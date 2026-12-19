// fast_files.h: FAST FILES, the hub's menu that unpacks the game's textures from its fast file packs (<game>\fastfile\*.FFL) into loose files in <game>\graphics\.
// Written 2026-12-18 for AVP_OpenInteng (asked for on 2026-12-18: "Create an option in open inteng hub menu "Fast Files" and option
// Unpack Textures (this level) + Unpack Texture (All maps) and explain in a message what will be done"; "Game's own graphics\" for where; "Give option to also export
// rim"; "If two textures of same name show up (a conflict) then show them side by side with "use left, use right, rename, overwrite""). AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT DOES. "This level" unpacks every picture the open level names (its BMPNAMES list) that lives in a pack. "All maps" unpacks every graphics\...RIM of every
// pack in <game>\fastfile (the sound packs hold only .wav and are not touched). Each goes to <game>\graphics\<the pack's own path>, loose. Before anything is written a
// message says what will be done (FastFilePlan_Words); the PNG box adds a <name>.png beside each RIM that was written.
//
// WHAT THE GAME DOES WITH A LOOSE COPY (read at the pin, avpx/engine/files/FileStream.cpp FileStream::Open: "check for local version first"): AvPx opens a loose file BEFORE the pack, so
// an unpacked copy under a stock name is what AvPx shows. Steam's own AvP opens its pack first (export_map.h: tested 2026-11-27), so it ignores a loose copy
// of a packed name; only a new name shows there. The message says both.
//
// THE PACK IS HOSTILE INPUT (OURS, Tao 1 and 3; none of these was asked for): a pack can come from anyone (a community map pack). It is read whole, within
// kFastFileMostPackBytes, by the editor's one reader for a file someone could have touched (a plain path, no link). Its header's counts are held to its own size. Each
// member's name must pass FastFile_NameWhy: it starts graphics\ (or graphics/), ends .RIM in any capitals, and the rest is the game's own rule for a name from a level
// (LevelFileName_WhyRefused: plain letters, digits and _ - . + & @ and a space, no drive, no colon, no leading slash, no "..", no empty part, no part ending in a dot or
// a space, no device name), at most kFastFileMostNameBytes. A member's place and size are held to the pack's own size (sums in 64 bits). The destination is made from
// the checked name under <game>\graphics and never leaves it. A file is written through a temp file made with CREATE_NEW (nothing is written over another file or
// through a link), decoded by the game's own reader, then renamed into place; a file that doesn't decode is refused, with the reader's words, and nothing is left. The
// disk is asked before the run and before each write: a write that would leave less than kFastFileLeastFreeBytes free is refused.
//
// A CONFLICT is a destination that already holds a file of that name with other bytes (a community pack's loose copy), or two packs holding the same path (case folded,
// \ and / the same) with other bytes. The editor shows both and asks: Use left (keep the one that is there, skip this one), Use right (put the pack's in its place,
// keeping a file it replaces as <name>.RIM.bak-YYYYMMDD-HHMMSS, ours, for undo), Rename (write the pack's beside it as <name>_2.RIM, and so on), Overwrite (Use right for
// this and every conflict after it, without asking). Escape cancels the rest. Left is what is already there (or the earlier pack), right the pack's (or the later pack's).
#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

namespace host
{
	// The most bytes a pack file may be (read whole): the game's biggest is 1.4 MB, a community pack some tens of MB
	uint64_t const kFastFileMostPackBytes = 512ull * 1024 * 1024;
	// ALL THE PACKS TOGETHER (added 2026-12-18 after a review: the editor is a 32-bit program and keeps every pack's bytes for the whole run, and copies of members are made too): a pack
	// that would take the total past this is not read, and is said in the window as one that was left alone. The stock packs are 50 MB in all.
	uint64_t const kFastFileMostPacksBytes = 256ull * 1024 * 1024;

	// The most members one pack may list (the game's biggest lists 185), and the most bytes one member's picture may be (the game's biggest is 50 KB; a picture the
	// reader takes is at most 2048 x 2048 pixels)
	uint32_t const kFastFileMostMembers = 20000;
	uint32_t const kFastFileMostMemberBytes = 32u * 1024 * 1024;

	// The longest name a member may have (the game's rule for a level's name is 200; "graphics\" and the end ".RIM" are part of it here)
	size_t const kFastFileMostNameBytes = 199;

	// A write that would leave less than this free on the disk is refused (ours: the team's floor for the disk)
	uint64_t const kFastFileLeastFreeBytes = 20ull * 1024 * 1024 * 1024;

	// WHY A MEMBER'S NAME IS REFUSED: "" when it passes the rule above (graphics\ in front, .RIM at the end, the middle the game's own rule)
	std::string FastFile_NameWhy(std::string const &name);

	// The name of a member without graphics\, the way a level's BMPNAMES list holds it ("Envrnmts\Derelict\a.RIM"); "" for a name that doesn't start so
	std::string FastFile_EntryOf(std::string const &name);

	// The key two names have when they are the same file on the disk: lower case, \ and / one. Used for conflicts between packs and for the level's names
	std::string FastFile_KeyOf(std::string const &name);

	// ONE MEMBER of a pack: the name it holds (checked), and where its bytes are in the pack file (absolute, within the pack's size)
	struct FastFileMember
	{
		std::string name;       // as the pack holds it, e.g. "graphics\Common\aa_font.RIM"
		uint64_t offset = 0;    // from the start of the pack file
		uint32_t size = 0;
	};

	// A member left out, and why (a name the rule refuses, a place past the pack's end, ...)
	struct FastFileRefusal
	{
		std::string name;       // printable letters only (made safe for the words)
		std::string why;
	};

	struct FastFilePack
	{
		std::string fileName;                       // "Tex12.FFL"
		std::vector<uint8_t> bytes;                 // the whole pack file
		std::vector<FastFileMember> rims;           // the graphics\...RIM members that pass, in the pack's order
		std::vector<FastFileRefusal> refused;       // the ones that look like pictures and don't pass: left out, with why
		size_t others = 0;                          // members that are no graphics\...RIM (a sound): not touched
	};

	// Reads a pack from its bytes: false, with *why, for a file that is no pack (not 'RFFL', another version, a header the file can't hold). Members that fail a rule are
	// not an error: they are in refused. The counts are held to the file's own size, never trusted
	bool FastFile_ParsePack(std::string const &fileName, std::vector<uint8_t> const &bytes, FastFilePack *out, std::string *why);

	// The packs of <game>\fastfile: every *.FFL file, each read by the editor's plain-file reader, in the order of their names (case folded); a file that is no pack is
	// said in *notPacks with its why (common.ffl is one: the game itself throws it out). False only when the folder can't be listed
	// What the refusal adds when the file that was there was set aside as <name>.bak-<stamp> and could NOT be put back after the new one failed to take its place: where the old file is now.
	// (A review's SHOULD: the move back's result was never looked at, and the end report counted the .bak as given back.) entry: "Envrnmts\\a.RIM"
	std::string FastFile_MoveBackFailedWords(std::string const &entry, std::string const &stamp, unsigned long error);

	// mostBytes: the most all the packs together may hold (a test lowers it); a pack that would take the total past it is not read and is said in notPacks
	bool FastFile_ReadPacks(std::string const &gameFolder, std::vector<FastFilePack> *packs, std::vector<std::string> *notPacks, std::string *why, uint64_t mostBytes = kFastFileMostPacksBytes);

	// A PICTURE AS A PNG FILE'S BYTES, with nothing but this file (the game's own png_write.h is newer than the editor's pin of the game): 8-bit RGBA, no filter, the data in
	// zlib "stored" blocks (so the file is as big as the picture's pixels, which a stock RIM's few KB make a few dozen KB). Refused, with *why, for a side of 0 or past 16384, or
	// pixels that are not width x height x 4 bytes. bgra: the pixels as the game's reader gives them (blue first)
	bool FastFile_PngBytes(std::vector<uint8_t> const &bgra, uint32_t width, uint32_t height, std::vector<uint8_t> *png, std::string *why);

	// WHAT THE RUN NEEDS FROM THE OUTSIDE, so a test can stand in for each
	struct FastFileLook
	{
		bool ok = false;
		std::string why;                 // the reader's words when it doesn't
		uint32_t width = 0, height = 0;
		std::vector<uint8_t> bgra;       // the pixels, when asked for (4 bytes a pixel)
	};

	struct FastFileEnv
	{
		// the game's own reader decoding a file on the disk (the whole path). wantPixels: fill bgra too
		std::function<FastFileLook(std::string const &path, bool wantPixels)> decode;

		// free bytes on the disk that holds this folder
		std::function<uint64_t(std::string const &folder)> freeBytes;

		// the stamp for a backup's name, "YYYYMMDD-HHMMSS"
		std::function<std::string()> stamp;

		// a PNG's bytes from a picture (the game's png_write.h); false, with *why, when it refuses
		std::function<bool(FastFileLook const &, std::vector<uint8_t> *, std::string *)> encodePng;
	};

	// ONE UNIT OF WORK, as the plan holds it
	enum class FastFileState
	{
		ToWrite,       // nothing is there: the pack's file will be written
		AlreadyThere,  // a file is there with exactly the pack's bytes: left as it is
		Conflict,      // a file is there with other bytes, or another pack holds this path with other bytes: asked
		Refused,       // the destination can't be used (a folder, a link, a name Windows can't open): why in `why`
	};

	struct FastFileItem
	{
		std::string key;                 // FastFile_KeyOf of the member's name
		std::string entry;               // the BMPNAMES name, "Envrnmts\Derelict\a.RIM"
		std::string destination;         // the whole path under <game>\graphics
		std::vector<std::pair<size_t, size_t>> from;   // every (pack, member) that holds this path, in the order of the packs
		FastFileState state = FastFileState::ToWrite;
		std::string why;
		uint64_t bytes = 0;              // the bytes the first member holds
	};

	enum class FastFileWhat
	{
		ThisLevel,
		AllMaps,
	};

	// THE PLAN: what a run would do, counted, before anything is written
	struct FastFilePlan
	{
		std::string gameFolder;
		FastFileWhat what = FastFileWhat::AllMaps;
		std::vector<FastFileItem> items;
		std::vector<std::string> packsUsed;         // the names of the packs that have a picture the run takes
		uint64_t bytesToWrite = 0;                  // the bytes of every ToWrite item (the RIMs), and of a conflict's first member
		size_t toWrite = 0, alreadyThere = 0, conflicts = 0, refusedHere = 0;
		size_t refusedInPacks = 0;                  // members of the packs the rule refused (counted over the packs used)
		size_t alreadyLoose = 0;                    // this level: pictures that are loose and in no pack: left as they are
		std::vector<std::string> missing;           // this level: pictures that are neither loose nor in a pack
		uint64_t freeBytes = 0;                     // what the disk holds free now
	};

	// Builds the plan. levelEntries: for ThisLevel, the BMPNAMES names of the open level (any capitals, \ or /); ignored for AllMaps. A destination is looked at with
	// plain file reads only (a file that is there is read whole, within kFastFileMostMemberBytes)
	FastFilePlan FastFile_MakePlan(std::string const &gameFolder, std::vector<FastFilePack> const &packs, FastFileWhat what, std::vector<std::string> const &levelEntries,
		FastFileEnv const &env);

	// THE WORDS the person sees before anything is written: how many pictures, from which packs, into where, about how many MB, what happens to a file that is there, what the
	// game will do with a loose copy. png: whether the PNG box is ticked (the words say how many MB more it may add)
	std::string FastFilePlan_Words(FastFilePlan const &plan, bool png);

	// WHAT A CONFLICT ASKS
	enum class FastFileChoice
	{
		UseLeft,
		UseRight,
		Rename,
		Overwrite,
		Cancel,
	};

	struct FastFileSide
	{
		std::string source;         // "graphics\Envrnmts\a.RIM (loose)" or "Tex12.FFL"
		uint64_t bytes = 0;
		FastFileLook look;          // decoded by the game's reader, with pixels
		std::vector<uint8_t> raw;   // its bytes
		bool loose = false;
	};

	struct FastFileConflict
	{
		std::string entry;
		FastFileSide left;
		FastFileSide right;
	};

	// WHAT A RUN DID
	struct FastFileReport
	{
		size_t written = 0, skipped = 0, refused = 0;
		size_t usedLeft = 0, usedRight = 0, renamed = 0, overwritten = 0, backups = 0;
		size_t pngs = 0, pngsSkipped = 0;
		bool cancelled = false;
		std::vector<std::string> refusals;      // "<entry>: why", at most kFastFileMostRefusalsShown kept
		std::vector<std::string> notes;         // what happened that is not a refusal and the person should know (a temporary copy that could not be deleted)
		uint64_t bytesWritten = 0;
	};

	size_t const kFastFileMostRefusalsKept = 200;

	// THE RUN, one step at a time (the editor's dialogs answer in callbacks): Next() writes one item, or stops at a conflict and waits for Answer()
	class FastFileRun
	{
	public:
		enum class Step
		{
			Working,   // an item was done: call Next() again
			Asking,    // a conflict is waiting: show Conflict(), then Answer(choice) and call Next() again
			Done,      // finished (or cancelled): Report()
		};

		FastFileRun(FastFilePlan const &plan, std::vector<FastFilePack> const &packs, FastFileEnv const &env, bool png);

		Step Next();
		FastFileConflict const &Conflict() const { return conflict; }
		void Answer(FastFileChoice choice);
		FastFileReport const &Report() const { return report; }

	private:
		FastFilePlan plan;
		std::vector<FastFilePack> const &packs;
		FastFileEnv env;
		bool png;
		size_t at = 0;
		FastFileReport report;
		FastFileConflict conflict;
		bool asking = false;
		bool overwriteAll = false;
		bool finished = false;

		// the item being resolved (a conflict): the candidate that stays on the left (the file that was there, or a pack's), the next member to compare with it, the
		// member a question is about, and the members chosen to be written under a new name
		bool resolving = false;
		size_t nextMember = 0;
		std::string currentSource;
		std::vector<uint8_t> currentBytes;
		bool currentIsLoose = false;
		bool looseWas = false;
		size_t currentPack = 0, currentMember = 0;
		size_t pendingP = 0, pendingM = 0;
		std::vector<std::vector<uint8_t>> renames;

		void Refuse(FastFileItem const &item, std::string const &why);
		bool WriteMember(FastFileItem const &item, std::vector<uint8_t> const &bytes, std::string const &entry, bool replaceLoose);
		std::vector<uint8_t> MemberBytes(size_t pack, size_t member) const;
		Step Resolved(FastFileItem const &item);
		void Finish();
	};
}
