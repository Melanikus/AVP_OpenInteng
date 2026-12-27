// Opening a level to edit, and saving it back: the phase 2 plan's F7. Written 2026-11-14 by Melanikus for AVP_OpenInteng.
//
// TWO THINGS, kept apart:
// - THE LEVEL THE EDITOR HOLDS, and builds again for its own edits (BuildLevel): a chunk nobody changed is the very bytes it was read
//   from. Only a changed chunk is written by the game's chunk library, and always into memory this file fills with zeros first, so
//   every byte the library doesn't set is a zero. (Rule stated 2026-11-14, F7 N8.)
// - THE FILE A SAVE WRITES is what the original editor writes, with nothing changed too: the level as built is read by the game's own
//   loader, the whole tree is prepared as inteng prepares it (three version numbers go up) and written by the library, and the file
//   is packed (Huffman-coded) with the game's own packer, whatever the file read was: inteng packs every level it saves, and every
//   level the game comes with is packed. So a saved file is never the read file's bytes; the game reads it just the same. (The
//   packer can choose its codes differently each time: packing a stock level again gives back the same file for only 2 of the 86.)
//
// WHAT A SAVE DOES, in order (CODING-STANDARD.md, rule 2):
//   1. builds the whole level in memory, as above;
//   2. writes it to a file of its own beside the one the user picked, named after it with ".saving" on the end, and makes the disk
//      keep it (a flush);
//   3. loads that file back through the game's own loader, and if the game would refuse it, deletes it and stops;
//   4. the first time a file is saved over, copies the file as it was to the same name with ".bak" on the end. That happens once: a
//      .bak that's already there is never replaced, so it always holds the file from before the editor first touched it;
//   5. puts the new file in place of the old in one step, which the disk keeps even if the power goes straight after.
// If any step fails, the file the user picked is left as it was. No name from inside a level ever becomes part of a path: every path
// here is the one the user picked, with ".saving" or ".bak" added.
//
// WHAT COUNTS AS CHANGED. A mode that changes a chunk's numbers says so with MarkChanged. Only a chunk that holds numbers can be marked:
// a chunk that holds other chunks has nothing of its own but them, so the one inside it that changed is marked instead. No chunk may be
// added to the level or removed from it: the level is built for a save only while it's still the tree that was paired, chunk for chunk,
// and otherwise the save is refused (CantBuild). The modes that need to add or remove a chunk bring that. (Enforced 2026-11-14 by
// Melanikus (Drake), F7 L13.)

#ifndef AVP_OPENINTENG_LEVEL_FILE_H
#define AVP_OPENINTENG_LEVEL_FILE_H

#include <stddef.h>
#include <stdint.h>
#include <map>
#include <string>
#include <set>
#include <vector>

#include "level_pack.h"   // LevelFile_Pack: the one place a level is packed

class Chunk;
class Chunk_With_Children;
class File_Chunk;

// How opening a level went
enum class LevelOpenResult
{
	Opened,
	NoPath,               // no path was given, or it names a device or a file's stream, not a plain file (F7 N7)
	CantRead,             // the file couldn't be opened, or read whole, or is bigger than any level the game reads
	LoaderRefused,        // the game's own loader refuses the file, so the editor does too
	ChangedWhileOpening,  // the file the game's loader read isn't the one this file read a moment before: something changed it
	DoesntPair,           // the loaded chunks don't match the file's own, one for one, so they couldn't be written back as they were,
	                      // and the game's loader repaired nothing as it read them (RepairedAtOpen)
	TooManyChunks,        // the level has more chunks than the editor takes (far more than any real level has)
	NothingOpen,          // ReplaceLevel: no level is open, or the one open couldn't be paired
};

// How a save went. Only Saved means the file the user picked has changed.
enum class LevelSaveResult
{
	Saved,
	NothingOpen,          // no level is open, or the last one couldn't be paired with its bytes again
	NoPath,               // no path was given, or it can't be made whole, or it names a device or a file's stream (F7 N7)
	ReadOnly,             // the file picked is marked read-only
	ChangedOnDisk,        // the file picked is the one the level stands for (it was opened from it, or last saved to it), and it isn't
	                      // as it was then: something else changed it, so it isn't replaced (added 2026-11-14, F7 N3)
	CantBuild,            // the level couldn't be put together, or packed, or is too big for the game
	SavingFileInTheWay,   // a file with the ".saving" name is there already: it isn't this save's, so it's never deleted here
	OwnSavingFileInTheWay, // the ".saving" in the way is one an earlier save of this OpenLevelFile made and couldn't delete (LeftBehind),
	                       // the very same file still: the editor's own, safe to delete by hand, but never deleted here
	CantWrite,            // the new file couldn't be written whole and flushed, or what the disk gave back wasn't what was written
	GameWouldRefuse,      // the game's own loader refuses the new file, so nothing was replaced
	CantKeepBackup,       // the one-time ".bak" couldn't be made, so nothing was replaced
	CantReplace,          // the new file couldn't be put in place of the old one, which is still there as it was; or the file there
	                      // isn't a plain file on a disk with one name, which is never replaced (F7 N7)
	FileTransformRefused, // the host's transform of the bytes for the file (Set Parent's storage cube, openinteng/engine/level/avpx_cage.h) refused them: nothing was
	                      // written, and OpenLevelFile::FileTransformWords says why (added 2026-12-08 for the AvP port's Set Parent)
};

// A file the editor made itself and then couldn't delete again, and which file it is on its disk, so that a file put there since under
// the same name is never taken for it. (Added 2026-11-14 by Melanikus (Drake), F7 L10.)
struct LeftFile
{
	std::string name;
	bool identityKnown;           // whether the numbers below could be read
	unsigned char identity[24];   // Windows' FILE_ID_INFO for it: the disk's serial number, then the file's own 16-byte number there
};

// A PACKED FILE (REBCRIF1, the game's own Huffman package: as the game ships its levels and its avp_huds models) unpacked by the game's own checked
// decoder (huffman.cpp HuffmanDecompressChecked), the one the level open path uses: the open's own reader, shared (2026-12-09, AvP #430: the shape
// import of a packed model file, Disk.RIF). THE FILE IS HOSTILE (Tao 3): the size its heading says it unpacks to is asked first, before the decoder
// sets any memory aside: at least a chunk's heading, at most `most`. The decoder itself holds the file to exactly its heading and the packed bytes it
// counts (never a package cut short or with bytes after it), and refuses one that doesn't decode whole. NotPacked: the file isn't REBCRIF1 (nothing
// given). On anything but Done, *out is left as it was.
enum class LevelUnpackResult
{
	Done,
	NotPacked,      // not a REBCRIF1 file
	BadSize,        // its heading is cut short, or the size it says it unpacks to is under a chunk's heading or past `most`
	DoesntDecode,   // the game's decoder refused the package: not exactly its heading and the bytes it counts, or it doesn't decode whole
};

LevelUnpackResult LevelFile_Unpack(std::vector<char> const & file, size_t most, std::vector<char> * out);

// A LEVEL PACKED, the other way round, is LevelFile_Pack (level_pack.h, included above): the one place a level is packed.

// A CHUNK'S NAME AS IT IS SAID IN WORDS (the words of a level that is not held, WhyNotPaired). The name is the file's own 8 bytes, a stranger's: only its letters,
// digits and '_' are said, anything else as '?', and it stops at a zero. `have` is how many of the 8 bytes are there to read (a name cut by the level's end).
std::string LevelFile_ChunkNameForWords(char const * name, size_t have);

// One level file, opened to be edited. It holds the game's own loaded level, the file's bytes as they were read, and where in them
// each loaded chunk came from.
// WHICH LEVEL THIS IS: the identity of one open of a level. A cache, a draft or a take-back that outlives a frame keeps this and compares it; it never
// compares the address of the open file or of its chunks, because an address does not name a level: the next open can stand where the last one stood, and
// a level swapped in memory (ReplaceLevel) keeps the file object and gets new chunks.
struct LevelIdentity
{
	uint64_t open = 0;   // which open: from one count for the whole program, taken when a level is opened. Never the same twice in a run; 0 is no level
	uint64_t swap = 0;   // how many times that open's level has been swapped in memory since (ReplaceLevel, PutBackLevel, TakeAtOpen): 0 at the open
};

// The same open of a level, whatever was swapped in since: for work that must live through its own level's edits and end with the open. False when either is no level
bool SameOpen(LevelIdentity const & a, LevelIdentity const & b);

// The same open AND the same swap, so the very chunks: for a copy of what the chunks hold, or a number that names something in them. False when either is no level
bool SameLevel(LevelIdentity const & a, LevelIdentity const & b);

// BETWEEN TWO LOOKS OF ONE CALLER (the identity before a step and after it): the level was swapped in memory, or is another open, or came or went. Two looks that both saw
// no level saw no move (SameLevel is false for those, by its own rule, so it cannot be asked this)
bool LevelMoved(LevelIdentity const & before, LevelIdentity const & now);

class OpenLevelFile;

// WHAT A CACHE ASKS OF THE LEVEL EACH TIME IT IS USED. A cache of a level (a list read from its records, the game's numbers for its modules) is made again when the
// level's chunks are others. What belongs to the user's work on that level (a selection) is let go only when it is another open of a level: an edit swaps the level
// in memory, and the selection must live through the edits of its own level. One small helper, so no cache writes the two compares its own way.
enum class LevelSeenAs
{
	TheSame,        // the very level looked at last: the cache holds
	ChangedSince,   // the same open, its level changed since: swapped in memory, or edited in place (a chunk marked changed, a payload set): read the level again, keep what is the user's
	AnotherOpen,    // another open of a level, or a level where there was none, or none where there was one: read again, and let go of what belonged to the old one
};

class LevelSeen
{
public:
	// How the level this file holds now compares with the one looked at last; and this one is the one looked at from now on. No file, or a file that holds no level,
	// is "no level": TheSame when the last look saw none either
	LevelSeenAs Look(OpenLevelFile const * file);

	// As before the first look
	void Forget();

private:
	LevelIdentity last;   // the level looked at last; { 0, 0 }: none
	unsigned lastChanges = 0;   // its count of edits then (OpenLevelFile::Changes)
};

// THE LEVEL AS IT WAS: what a run, a take-back or a question keeps of the level its NUMBERS were taken from (object indexes, module numbers, bytes to put back): the
// identity and the count of edits (OpenLevelFile::Changes) at that moment. Still() is true only for that very level with no swap and no edit since: then the numbers
// still name what they named. A keeper that writes the level itself takes it again after its own write (Take), as a take-back does. It never keeps the file's address:
// the file at hand is asked for each time.
class LevelAsItWas
{
public:
	// The level this file holds now is the one kept from here on. No file, or a file that holds no level: nothing is kept
	void Take(OpenLevelFile const * file);

	// Nothing is kept
	void Forget();

	bool Holds() const;

	// The file holds the very level that was taken, not swapped and not edited since. False when nothing is kept
	bool Still(OpenLevelFile const * file) const;

	// The file holds the open that was taken, whatever was changed in it since: so the words can tell "the level was changed" from "another level was opened"
	bool SameOpenAs(OpenLevelFile const * file) const;

private:
	LevelIdentity identity;
	unsigned changes = 0;
};

class OpenLevelFile
{
public:
	OpenLevelFile();
	~OpenLevelFile();

	// Opens a level file. A level already open is closed first, whatever happens.
	LevelOpenResult Open(const char * path);

	// The loaded level, as the game's chunk library holds it, or nothing if no level is open
	File_Chunk * Level() const { return level; }

	// Says that a mode has changed this chunk's numbers, so the next save writes it from what the library holds. Gives back false, and
	// marks nothing, for a chunk that isn't one of this level's or that holds other chunks.
	bool MarkChanged(Chunk * chunk);

	// The bytes a chunk that holds only numbers holds NOW, after its 12-byte heading: the bytes the editor last put there with SetPayload,
	// or, if it never has, the very bytes the chunk was read from. The chunk's own class, which the library keeps, is never changed by an
	// edit, so it is these bytes, and never the class, that say what the chunk holds. Gives back false, with *payload left alone, for no
	// level open, no chunk, a chunk that isn't one of this level's, or one that holds other chunks. (Added 2026-11-14, F7 edits.)
	bool PayloadOf(Chunk * chunk, std::vector<unsigned char> * payload) const;

	// Replaces what a chunk that holds only numbers holds with these bytes, which have to be exactly as many as it has now: an edit of a
	// field never changes the chunk's size, and a chunk that grows or shrinks is a different kind of change. The chunk is marked changed, and
	// the next save writes these bytes for it, after its heading as it was, and every other byte as it was read. The bytes are not judged
	// here: the field model checks each value before it's put in, and the game's loader checks the whole file before a save replaces
	// anything (SaveAs, GameWouldRefuse). From now on, for as long as this level is open, MarkChanged refuses this chunk: the library's class
	// for it still says what the file held before the edit, so writing it the library's way would undo the edit. Gives back false, changing
	// nothing, for the chunks PayloadOf refuses and for a payload of another size. (Added 2026-11-14, F7 edits.)
	bool SetPayload(Chunk * chunk, std::vector<unsigned char> const & payload);

	bool HasChanges() const { return !changed.empty() || restructured; }

	// A LEVEL THE GAME REPAIRED AS IT READ IT (R-RIF-2 item 7; added 2026-12-12). The game's loader loads some community levels with pieces left
	// out or repaired (its log names each), and the level it makes can't be paired with the file's bytes one for one. Open then holds the level
	// as the game made it: the library writes it, the game's loader reads that again with nothing to repair, and it's paired with those bytes.
	// This is how many pieces the game left out or repaired (PiecesLeftOutOrRepaired, chunk.hpp), or 0 for a level held as its file is, or none.
	// The level held isn't marked changed, and the file is as it was; a save writes the level held, repaired.
	unsigned long RepairedAtOpen() const { return repairedAtOpen; }

	// Replaces the level the editor holds with another whole level, for an edit that adds or takes away a chunk (S5: create and delete an
	// object), which MarkChanged and SetPayload can't do. image is a whole unpacked level (REBINFF2 and its chunks, the form BuildLevel gives),
	// with the edit already made in its bytes. The game's own loader reads it first, from a private copy, and the new level is paired with its
	// bytes, all while the level the editor holds is untouched: only when every step has gone through is the new level swapped in. Then every
	// Chunk * handed out before is gone (the old level is deleted), the edits made so far are in the new bytes, the next save writes the new
	// level, and its identity's swap is one more. Gives back Opened when it's done; otherwise nothing has changed, and the result says what refused
	// it (LoaderRefused: the game wouldn't take that level). (Added 2026-11-15 by Melanikus (Drake), S5.)
	LevelOpenResult ReplaceLevel(std::vector<char> const & image);

	// Puts back the level as it was before an edit that's been given up (image: BuildLevel's bytes from before it; the picker's object attached
	// to the mouse, editor_main.cpp, given up by a right click or Esc), as ReplaceLevel does, and then marks it changed only if it is one: a
	// level put back that is, byte for byte, the level of the file it stands for (as it was opened, or as it was last saved) is not a change,
	// so HasChanges() is false again and nothing asks to save it. That is asked of the bytes themselves (their SHA-256 against the one kept at
	// the open and at each save), never taken from the caller, so a save in between (the file holds the edit then) or an edit the bytes still
	// carry leaves the level marked changed. (Added 2026-11-24 by Melanikus (Drake), Bishop's order for the attach: "Same bytes AND the same
	// changed state".)
	LevelOpenResult PutBackLevel(std::vector<char> const & image);

	// THE LEVEL AS OPENED, made again in memory (Set Parent's storage cube, host avpx_cage.h Cage_Take; added 2026-12-08): image (BuildLevel's
	// bytes with the caged objects put back where the game puts them) swapped in as ReplaceLevel does, and then held as THE LEVEL AS OPENED: no change
	// marked (HasChanges() false, nothing asks to save it), its sum kept as the file's level (KeepTheFileLevelSum, for PutBackLevel). The file's own bytes
	// are not touched: the file still holds the cage, and a save writes it again (with the cage, from the save's own Cage_Put). Called only right after
	// Open, before anything holds the level's chunks (every Chunk * of the level opened is gone after it). Changes() counts it as every swap, so the
	// caller takes its own "saved" mark after it.
	LevelOpenResult TakeAtOpen(std::vector<char> const & image);

	// The identity of the level held now (LevelIdentity, above); no level: { 0, 0 }. Written here, in the class, as Changes() is: a file that only asks a level's counters
	// (the Linux memory guard, stand-ins/oom_guard_linux.cpp, and its test) needs none of the level's code to be built with it
	LevelIdentity Identity() const
	{
		LevelIdentity identity;

		if (level)
		{
			identity.open = openNumber;
			identity.swap = swapCount;
		}

		return identity;
	}

	// The SHA-256 (64 small hex letters) of the FILE this level stands for, as it was read at the open or written by the last save: the very bytes on the disk (a package when the
	// file was packed), not the unpacked level. False when no file is held.
	bool FileBytesSumHex(std::string *out) const;

	// How many edits the level has taken since it was opened: every chunk marked changed (MarkChanged, SetPayload: the same size) and every level swapped in (ReplaceLevel). The view of the
	// level (editor_main.cpp ShowTheWorkingBytes, the view gap) loads the working bytes again when it differs from the count it last loaded at; the identity alone misses a same-size edit.
	// (Added 2026-11-17 by Melanikus (Dietrich): Drake's find, a Rescale was not shown after a screen change.)
	unsigned Changes() const { return changes; }
	// How many level images BuildLevel has made this run, in any file object. Each is a copy of the whole level, and the editor's freeze after
	// a change was mostly these, so a scene counts them per change (state line levelimages; added 2026-12-14 for the AvP port)
	static unsigned ImagesMade();

	// Saves the level to the file the user picked: the one it was opened from, or another. The steps are at the top of this file.
	LevelSaveResult SaveAs(const char * path);

	// SaveAs's own checks of the file it replaces, asked of path itself (Vasquez's find F-a, 2026-11-22). The save over the opened file (openinteng/engine/level/level_save.h) has SaveAs
	// write the level to "<path>.saving", then puts that file in place of path, so SaveAs's checks only ever looked at the temporary name and never at the file replaced.
	// Gives back Saved when nothing is there yet, or when path is a plain file on a disk with one name only (not a link or any other reparse point, a folder, a device,
	// or one of a hard link's names: F7 N7), read whole without following a link of that name, and, with againstOpened, when it is the file the level stands for (it was
	// opened from it, or last saved to it) it is as it was then, byte for byte (F7 N3). Then *asItIs holds its bytes (none when nothing is there), for the save's last
	// look before the replace (LevelFile_StillThese). Otherwise NoPath (it can't be made a whole path, or names a device or a stream), CantReplace (not a plain file
	// with one name, or it can't be read as one) or ChangedOnDisk, with *asItIs empty. The view gap's copy asks without againstOpened: a level opened with "Open with"
	// stands for its copy in avp_rifs\OpenedByEditor, which is the very file the view copy writes over at every screen change.
	LevelSaveResult MayWriteOver(const char * path, bool againstOpened, std::vector<char> * asItIs) const;

	// Whether the level stands for path: the same whole path (compared as the file system compares names) or the very same file on its disk. MayWriteOver compares
	// such a file with the bytes the level was opened from or last saved, so a file the level stands for that MayWriteOver let through is as this editor last left it
	bool StandsFor(const char * path) const;

	// From now on the level stands for path: the save over the opened file put what SaveAs wrote in place of path itself, not of the temporary name SaveAs was given, so
	// the next save's MayWriteOver compares path with the bytes saved. Its numbers on the disk are read again from path, without following a link of that name.
	// (Vasquez's F-a, 2026-11-22.)
	// IN TWO STEPS (2026-12-12, the out-of-memory catch): once the file is in place, the save can't be taken back, so nothing after it may ask for memory. Running out
	// there would leave the level standing for no file, and its next save without the "changed on disk" check. ReadyToStandFor makes path's whole path BEFORE the
	// file is put in place (it may run out of memory: then nothing is changed yet, and the save is refused); NowStandsForTheReady takes it after, asking for none.
	// False from ReadyToStandFor: path can't be made whole, and NowStandsForTheReady then leaves the level standing for no file, as the one step did.
	bool ReadyToStandFor(const char * path);
	void NowStandsForTheReady();

	// The level as the next save would write it, unpacked (a REBINFF2 block). For the save itself, and for tests. Running out of memory
	// refuses it (false, out empty), with the level as it was: no bad_alloc comes out of it. (Added 2026-12-11, Tao 1: the editor catches
	// nothing on the way out of its edits, so one let out here closed it.)
	bool BuildLevel(std::vector<char> & out);

	// THE BYTES FOR THE FILE (added 2026-12-08 for the AvP port's Set Parent: the storage cube, openinteng/engine/level/avpx_cage.h). The host gives one transform, at
	// its start, that every save runs on a COPY of the level as built before that copy is prepared and written: it gives back 0 for unchanged, 1 with
	// *out the bytes for the file, or 2 with *why when the file mustn't be written (the save is then FileTransformRefused, and FileTransformWords says
	// why). The level as built is what the editor's tree is paired with after the save (step 6), so the file's own bytes never come back into the tree.
	// None given: every save writes the level as built, as before
	using FileTransformFn = int (*)(std::vector<char> const & image, std::vector<char> * out, std::string * why);
	static void SetFileTransform(FileTransformFn transform);
	static FileTransformFn FileTransform();
	std::string const & FileTransformWords() const { return fileTransformWords; }

	// WHY THE LAST OPEN DID NOT PAIR (DoesntPair): the first chunk that could not be paired with its bytes, by its name and its place in the level, and why. Empty after an
	// open that paired, and when the open never came to the pairing
	std::string const & WhyNotPaired() const { return whyNotPaired; }

	// THE LEVEL HALF-MADE (added 2026-12-11, Tao 1). An edit of several steps puts the level back as it was when a later step fails (its
	// SetPayloads, or PutBackLevel). That put-back fails only when there is no memory for it, and then the level open is half-made: it must
	// never be saved. Each such place calls CantPutBack, naming the edit, and it never returns. The host's handler, given once at its start,
	// ends it: the editor's writes one line in its log, then closes with nothing saved (the file on the disk is as it was last saved). With no
	// handler given (the unit tests), or one that comes back, std::bad_alloc is thrown, as before.
	using CantPutBackFn = void (*)(char const * edit);
	static void SetCantPutBack(CantPutBackFn handler);
	[[noreturn]] static void CantPutBack(char const * edit);

	// The files this OpenLevelFile's opens and saves made and then couldn't delete again: a ".saving", a ".bak" a failed save had begun,
	// or a private copy for the game's loader. Each is the editor's own, so the editor can say so, and they're safe to delete by hand.
	// (Added 2026-11-14 by Melanikus (Drake), F7 L10.)
	std::vector<LeftFile> const & LeftBehind() const { return leftBehind; }

	OpenLevelFile(OpenLevelFile const &) = delete;
	OpenLevelFile & operator=(OpenLevelFile const &) = delete;

private:
	// The three below without their guard: Open, SaveAs and BuildLevel call these, and refuse if the memory they need can't be had
	LevelOpenResult OpenUnguarded(const char * path);
	LevelOpenResult TakeTheRepairedLevel();
	LevelSaveResult SaveAsUnguarded(const char * path);
	bool BuildLevelUnguarded(std::vector<char> & out);

	void Close();
	bool PairLevel();
	bool Pair(Chunk_With_Children * holder, size_t from, size_t to);
	bool NotPaired(size_t at, std::string const & why);   // keeps the first chunk that could not be paired, for WhyNotPaired; always false
	void NoteChange(Chunk * chunk);
	bool Write(size_t from, size_t to, std::vector<char> & out);
	bool TreeIsAsPaired(Chunk_With_Children * holder, size_t from, size_t to, size_t * bytesNow);

	File_Chunk * level;
	std::vector<char> fileBytes;    // the file exactly as it was on disk
	std::vector<char> levelBytes;   // the level unpacked: the same bytes as fileBytes for a file that isn't packed
	bool paired;
	size_t chunksSeen;               // the chunks counted so far by PairLevel, and whether there were more than the editor takes
	bool tooManyChunks;
	std::string savingMade;          // the ".saving" file this save made, while it's there and this save's own; otherwise empty
	std::string fileTransformWords;  // why the file transform refused the last save (FileTransformRefused); otherwise empty
	std::string whyNotPaired;        // WhyNotPaired
	bool pairAcrossPadding = false;  // set by PairLevel: the game's loader left out and repaired nothing, so a chunk may pair across padding (Pair)

	// The file the level stands for: the one it was opened from, or last saved to. Its whole path, and which file it is on its disk
	// (FILE_ID_INFO, when that could be read), so a save over it can first ask whether it's still as it was. (Added 2026-11-14 by
	// Melanikus (Drake), F7 N3.)
	std::wstring standsForPath;
	bool standsForKnown;
	unsigned char standsForIdentity[24];
	std::string readyPath;           // ReadyToStandFor's path and its whole path, kept for NowStandsForTheReady; empty otherwise
	std::wstring readyWhole;
	std::vector<LeftFile> leftBehind; // LeftBehind's files; kept across Close and Open, as the files stay on the disk

	// A loaded chunk, and its size in levelBytes as it was checked when it was paired
	struct ChunkPlace
	{
		Chunk * chunk;
		size_t bytes;
	};

	std::map<size_t, ChunkPlace> chunkAt;                 // the loaded chunk whose bytes start at each place in levelBytes
	std::map<Chunk *, Chunk_With_Children *> holderOf;     // the chunk each loaded chunk is inside: the level itself for the top ones
	std::set<Chunk *> changed;                             // marked by MarkChanged, or by SetPayload
	std::map<Chunk *, std::vector<unsigned char> > edited; // the bytes SetPayload put in a chunk, for the save to write (only chunks in changed)
	std::set<Chunk *> classIsStale;                        // every chunk SetPayload has edited, since the level was opened: MarkChanged refuses them
	std::map<Chunk *, size_t> placeOf;                     // where each paired chunk starts in levelBytes (the key of chunkAt, the other way round)
	std::set<Chunk *> holdsAChange;                        // every chunk with a changed one somewhere inside it
	std::set<Chunk *> holders;                             // every paired chunk that holds others, found as it was paired, so no
	                                                       // chunk handed in is ever asked itself (F7, 2026-11-14)

	bool restructured;                                     // ReplaceLevel has made the level different from the file's: a save writes levelBytes
	uint64_t openNumber;                                   // Identity(): this open's number, 0 while no level is held
	uint64_t swapCount;                                    // Identity(): the swaps since the open
	unsigned changes;                                      // Changes(): NoteChange's count and ReplaceLevel's
	unsigned char fileLevelSum[32];                        // the SHA-256 of the level of the file it stands for (levelBytes as opened, or as last saved),
	size_t fileLevelSize;                                  // and its size (0: not known), so PutBackLevel knows that level when it's put back
	unsigned long repairedAtOpen;                          // RepairedAtOpen(): the pieces the game left out or repaired as it read the level opened
	LevelOpenResult ReplaceLevelUnguarded(std::vector<char> const & image);
	void KeepTheFileLevelSum();
};

// The save's last look at the file it is about to replace, right before the replace (openinteng/engine/level/level_save.cpp): true only when path is there, a plain file on a disk with
// one name only, read without following a link of that name, holding exactly these bytes (the ones MayWriteOver gave). (Added 2026-11-22 by Melanikus (Vasquez), F-a.)
bool LevelFile_StillThese(const char * path, std::vector<char> const & bytes);

#endif
