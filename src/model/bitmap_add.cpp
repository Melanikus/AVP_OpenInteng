// bitmap_add.cpp: a new picture named in a level's BMPNAMES list, and a picture's name changed in it, in the level's bytes (bitmap_add.h says what changes, the
// entry and what is refused). Written 2026-11-23 by Melanikus (Vasquez) for AVP_OpenInteng; the rename added 2026-11-27 (the list's walk moved, unchanged, into
// WalkTheList, so the two walk it the same way). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "bitmap_add.h"

#include <string.h>

#include "level_file_name.h"   // LevelFileName_WhyRefused: the game's own rule for a name from a level

namespace model
{
	namespace
	{
		typedef std::vector<char> Bytes;

		size_t const kHeading = 12;                 // a chunk's 8-letter name, then its size, which counts these 12 bytes too
		size_t const kEntryNumbers = 20;            // an entry's five numbers, before its name
		size_t const kLargest = 0x7fffffff;         // the most a size field holds
		int32_t const kMostVersion = 0xfff;         // the version << 8 has to fit the entry's 20 bits
		int32_t const kGameMostIndex = 32767;       // the loader refuses an entry's index outside 0 to this (bitmap_names.cpp)

		struct Span
		{
			size_t at;
			size_t size;
		};

		int32_t IntAt(Bytes const &bytes, size_t at)
		{
			int32_t value;

			memcpy(&value, bytes.data() + at, sizeof(value));
			return value;
		}

		void PutIntAt(Bytes *bytes, size_t at, int32_t value)
		{
			memcpy(bytes->data() + at, &value, sizeof(value));
		}

		bool NameIs(Bytes const &bytes, size_t at, char const *name)
		{
			return memcmp(bytes.data() + at, name, 8) == 0;
		}

		// The chunks from `from` to `to`, each wholly inside: false when one isn't (hostile bytes are never walked past their end)
		bool Children(Bytes const &bytes, size_t from, size_t to, std::vector<Span> *out)
		{
			out->clear();

			if (to > bytes.size() || from > to)
			{
				return false;
			}

			for (size_t at = from; at < to; )
			{
				if (to - at < kHeading)
				{
					return false;
				}

				int32_t const stored = IntAt(bytes, at + 8);

				if (stored < (int32_t)kHeading || (size_t)stored > to - at)
				{
					return false;
				}

				out->push_back(Span{ at, (size_t)stored });
				at += (size_t)stored;
			}

			return true;
		}

		// The same name in any capitals, as the game compares two pictures' names (_stricmp: A to Z only)
		bool SameName(char const *a, size_t length, std::string const &b)
		{
			if (length != b.size())
			{
				return false;
			}

			for (size_t i = 0; i < length; i++)
			{
				char const x = (a[i] >= 'a' && a[i] <= 'z') ? (char)(a[i] - 'a' + 'A') : a[i];
				char const y = (b[i] >= 'a' && b[i] <= 'z') ? (char)(b[i] - 'a' + 'A') : b[i];

				if (x != y)
				{
					return false;
				}
			}

			return true;
		}

		// A name the game's rule for a name from a level refuses, in words; nullptr when it takes it. A zero byte would end the name early, for the rule and
		// for the game alike
		bool NameRefused(std::string const &name, std::string *words)
		{
			char const *const refused = name.find('\0') != std::string::npos ? kLevelNameCharacter : LevelFileName_WhyRefused(name.c_str());

			if (!refused)
			{
				return false;
			}

			char shown[kLevelFileNameMost + 8];

			LevelFileName_ForTheLog(name.c_str(), shown, sizeof(shown));
			*words = std::string("the game won't open ") + shown + ": " + refused;
			return true;
		}

		// WHY A LIST CAN'T BE CHANGED, the same for the add and the rename
		enum class Walked
		{
			Ok,
			CantWalk,
			NoPictureList,
			Unusual,
		};

		// One entry of the list: where it starts, its name's letters, the bytes its name takes with its zeros, and its index
		struct ListEntry
		{
			size_t at;
			size_t nameLength;
			size_t field;
			int32_t index;
		};

		// The list as the game walks it: the level's top chunks, its first REBENVDT, the one BMPNAMES and BMNAMVER in it, the count, and each entry
		struct ListWalk
		{
			std::vector<Span> top;
			Span env = {};
			Span list = {};
			Span version = {};
			size_t versions = 0;
			int32_t count = 0;
			size_t payload = 0;          // BMPNAMES' payload: its count word
			size_t end = 0;              // BMPNAMES' end
			size_t entriesEnd = 0;       // the last entry's end
			std::vector<ListEntry> entries;
		};

		Walked Fail(Walked walked, std::string const &words, std::string *why)
		{
			*why = words;
			return walked;
		}

		// THE LEVEL'S LIST OF PICTURES, walked as the game's loader walks it, every size checked (the bytes are hostile)
		Walked WalkTheList(Bytes const &image, ListWalk *w, std::string *why)
		{
			// THE FILE: REBINFF2, its size the whole of it, then its chunks
			if (image.size() < kHeading || image.size() > kLargest || !NameIs(image, 0, "REBINFF2") || (size_t)IntAt(image, 8) != image.size() ||
				!Children(image, kHeading, image.size(), &w->top))
			{
				return Fail(Walked::CantWalk, "the level's bytes can't be walked chunk by chunk", why);
			}

			// THE FIRST REBENVDT, as the game's lookup_single_child gives it
			size_t environment = w->top.size();

			for (size_t i = 0; i < w->top.size() && environment == w->top.size(); i++)
			{
				environment = NameIs(image, w->top[i].at, "REBENVDT") ? i : environment;
			}

			if (environment == w->top.size())
			{
				return Fail(Walked::NoPictureList, "the level has no environment data (REBENVDT), so no list of pictures", why);
			}

			w->env = w->top[environment];

			std::vector<Span> inside;

			if (!Children(image, w->env.at + kHeading, w->env.at + w->env.size, &inside))
			{
				return Fail(Walked::CantWalk, "the level's environment data (REBENVDT) can't be walked chunk by chunk", why);
			}

			size_t lists = 0;

			for (Span const &chunk : inside)
			{
				if (NameIs(image, chunk.at, "BMPNAMES"))
				{
					w->list = chunk;
					lists++;
				}
				else if (NameIs(image, chunk.at, "BMNAMVER"))
				{
					w->version = chunk;
					w->versions++;
				}
			}

			if (lists == 0)
			{
				return Fail(Walked::NoPictureList, "the level has no list of pictures (BMPNAMES)", why);
			}

			if (lists > 1 || w->versions > 1)
			{
				return Fail(Walked::Unusual, "the level has " + std::to_string(lists) + " lists of pictures (BMPNAMES) and " + std::to_string(w->versions) +
					" of their version (BMNAMVER): a list this changes has one of each, at most", why);
			}

			// THE LIST: its count word, then each entry walked as the game's loader walks it, its name looked for inside the chunk
			w->payload = w->list.at + kHeading;
			w->end = w->list.at + w->list.size;

			if (w->end - w->payload < 4)
			{
				return Fail(Walked::CantWalk, "the list of pictures (BMPNAMES) holds no count", why);
			}

			int32_t const word = IntAt(image, w->payload);

			w->count = word & 0xffff;

			if ((word >> 16) & 0xffff)
			{
				return Fail(Walked::Unusual, "the list's count word has an old version in its top 16 bits (" + std::to_string((word >> 16) & 0xffff) +
					"), which the game would make the list's version: no stock level has one", why);
			}

			size_t at = w->payload + 4;

			for (int32_t i = 0; i < w->count; i++)
			{
				if (w->end - at < kEntryNumbers + 4)
				{
					return Fail(Walked::CantWalk, "the list of pictures ends inside entry " + std::to_string(i + 1) + " of " + std::to_string(w->count), why);
				}

				int32_t const entryIndex = IntAt(image, at + 4);
				char const *const entryName = image.data() + at + kEntryNumbers;
				char const *const zero = (char const *)memchr(entryName, 0, w->end - at - kEntryNumbers);

				if (entryIndex < 0 || entryIndex > kGameMostIndex || !zero)
				{
					return Fail(Walked::CantWalk, "entry " + std::to_string(i + 1) + " of the list of pictures has an index the game refuses, or a name with no end",
						why);
				}

				size_t const length = (size_t)(zero - entryName);
				size_t const field = length + (4 - length % 4);   // its letters, its zero, and zeros to a multiple of 4 (fill_data_block's)

				if (field > w->end - at - kEntryNumbers)
				{
					return Fail(Walked::CantWalk, "entry " + std::to_string(i + 1) + " of the list of pictures runs past the list's end", why);
				}

				w->entries.push_back(ListEntry{ at, length, field, entryIndex });
				at += kEntryNumbers + field;
			}

			w->entriesEnd = at;
			return Walked::Ok;
		}

		BitmapAddResult Refuse(BitmapAddResult result, std::string const &words, std::string *why)
		{
			*why = words;
			return result;
		}

		BitmapRenameResult Refuse(BitmapRenameResult result, std::string const &words, std::string *why)
		{
			*why = words;
			return result;
		}
	}

	BitmapAddResult BitmapAdd_ToImage(std::vector<char> const &image, std::string const &name, uint32_t width, uint32_t height, std::vector<char> *out,
		int32_t *index, std::string *why)
	{
		std::string notSaid;

		why = why ? why : &notSaid;
		why->clear();

		if (!out || !index)
		{
			if (out)
			{
				out->clear();
			}

			if (index)
			{
				*index = -1;
			}

			return Refuse(BitmapAddResult::BadCall, "no room for the answer", why);
		}

		out->clear();
		*index = -1;

		if (width == 0 || height == 0 || width > 0xffff || height > 0xffff)
		{
			return Refuse(BitmapAddResult::BadCall, "a picture of " + std::to_string(width) + " x " + std::to_string(height) + ": each side 1 to 65535", why);
		}

		std::string refusedWords;

		if (NameRefused(name, &refusedWords))
		{
			return Refuse(BitmapAddResult::BadCall, refusedWords, why);
		}

		ListWalk w;
		Walked const walked = WalkTheList(image, &w, why);

		if (walked != Walked::Ok)
		{
			BitmapAddResult const result = walked == Walked::CantWalk ? BitmapAddResult::CantWalk :
				walked == Walked::NoPictureList ? BitmapAddResult::NoPictureList : BitmapAddResult::Unusual;

			return Refuse(result, *why, why);
		}

		// THE VERSION: BMNAMVER's number, or 0 when there is none (as get_version_num gives it)
		int32_t listVersion = 0;

		if (w.versions == 1)
		{
			if (w.version.size < kHeading + 4)
			{
				return Refuse(BitmapAddResult::CantWalk, "the list's version (BMNAMVER) holds no number", why);
			}

			listVersion = IntAt(image, w.version.at + kHeading);
		}

		if (listVersion < 0 || listVersion > kMostVersion)
		{
			return Refuse(BitmapAddResult::ListFull, "the list's version is " + std::to_string(listVersion) + ": a new entry's version holds 0 to " +
				std::to_string(kMostVersion), why);
		}

		int32_t mostIndex = 0;

		for (size_t i = 0; i < w.entries.size(); i++)
		{
			ListEntry const &e = w.entries[i];

			if (SameName(image.data() + e.at + kEntryNumbers, e.nameLength, name))
			{
				return Refuse(BitmapAddResult::NameInList, "the level's list names " + name + " already (entry " + std::to_string(i + 1) + ", index " +
					std::to_string(e.index) + ")", why);
			}

			mostIndex = e.index > mostIndex ? e.index : mostIndex;
		}

		int32_t const newIndex = mostIndex + 1;   // never 0: every stock level's indices start at 1 or more

		if (newIndex > kBitmapAddMostIndex || w.count + 1 > 0xffff)
		{
			return Refuse(BitmapAddResult::ListFull, "the list's next index would be " + std::to_string(newIndex) + " (the editor writes at most " +
				std::to_string(kBitmapAddMostIndex) + ")", why);
		}

		// THE ENTRY, as fill_data_block writes one
		Bytes entry(kEntryNumbers, 0);

		PutIntAt(&entry, 0, kBitmapAddFlags);
		PutIntAt(&entry, 4, newIndex);
		PutIntAt(&entry, 8, (listVersion << 8) & 0x000fffff);   // the version; enum 0 in the top 12 bits
		PutIntAt(&entry, 12, kBitmapAddPriority);
		PutIntAt(&entry, 16, (int32_t)((height << 16) | width));
		entry.insert(entry.end(), name.begin(), name.end());
		entry.resize(kEntryNumbers + name.size() + (4 - name.size() % 4), 0);

		size_t const madeVersion = w.versions == 0 ? kHeading + 4 : 0;   // a BMNAMVER made when there is none

		if (image.size() + entry.size() + madeVersion > kLargest)
		{
			return Refuse(BitmapAddResult::ListFull, "the level would be larger than a level's size can say", why);
		}

		// THE NEW BYTES: everything before the list's end, the entry, then everything after it
		out->reserve(image.size() + entry.size() + madeVersion);
		out->insert(out->end(), image.begin(), image.begin() + (std::ptrdiff_t)w.entriesEnd);
		out->insert(out->end(), entry.begin(), entry.end());
		out->insert(out->end(), image.begin() + (std::ptrdiff_t)w.entriesEnd, image.end());

		PutIntAt(out, w.payload, w.count + 1);
		PutIntAt(out, w.list.at + 8, (int32_t)(w.list.size + entry.size()));

		if (w.versions == 1)
		{
			// one more, where it now is (after the list, it moved by the entry's size)
			size_t const versionAt = w.version.at > w.list.at ? w.version.at + entry.size() : w.version.at;

			PutIntAt(out, versionAt + kHeading, listVersion + 1);
		}
		else
		{
			// made at the end of REBENVDT, holding 1 (inc_version_num's new BMP_Names_Version_Chunk)
			Bytes made(kHeading + 4, 0);

			memcpy(made.data(), "BMNAMVER", 8);
			PutIntAt(&made, 8, (int32_t)made.size());
			PutIntAt(&made, kHeading, 1);
			out->insert(out->begin() + (std::ptrdiff_t)(w.env.at + w.env.size + entry.size()), made.begin(), made.end());
		}

		PutIntAt(out, w.env.at + 8, (int32_t)(w.env.size + entry.size() + madeVersion));
		PutIntAt(out, 8, (int32_t)out->size());

		*index = newIndex;
		return BitmapAddResult::Added;
	}

	BitmapRenameResult BitmapRename_InImage(std::vector<char> const &image, std::string const &oldName, std::string const &newName, std::vector<char> *out,
		std::string *why)
	{
		std::string notSaid;

		why = why ? why : &notSaid;
		why->clear();

		if (!out)
		{
			return Refuse(BitmapRenameResult::BadCall, "no room for the answer", why);
		}

		out->clear();

		std::string refusedWords;

		if (NameRefused(newName, &refusedWords))
		{
			return Refuse(BitmapRenameResult::BadCall, refusedWords, why);
		}

		ListWalk w;
		Walked const walked = WalkTheList(image, &w, why);

		if (walked != Walked::Ok)
		{
			BitmapRenameResult const result = walked == Walked::CantWalk ? BitmapRenameResult::CantWalk :
				walked == Walked::NoPictureList ? BitmapRenameResult::NoPictureList : BitmapRenameResult::Unusual;

			return Refuse(result, *why, why);
		}

		// THE ENTRY: the first that names oldName (the one the game would load for it); the new name named by none, itself included
		size_t found = w.entries.size();

		for (size_t i = 0; i < w.entries.size(); i++)
		{
			ListEntry const &e = w.entries[i];
			char const *const entryName = image.data() + e.at + kEntryNumbers;

			if (SameName(entryName, e.nameLength, newName))
			{
				return Refuse(BitmapRenameResult::NameInList, "the level's list names " + newName + " already (entry " + std::to_string(i + 1) + ", index " +
					std::to_string(e.index) + ")", why);
			}

			found = found == w.entries.size() && SameName(entryName, e.nameLength, oldName) ? i : found;
		}

		if (found == w.entries.size())
		{
			return Refuse(BitmapRenameResult::NotInList, "the level's list doesn't name " + oldName, why);
		}

		// THE NEW NAME'S FIELD: its letters, its zero and zeros to a multiple of 4; the entry's five numbers are not touched
		ListEntry const &e = w.entries[found];
		Bytes field(newName.begin(), newName.end());

		field.resize(newName.size() + (4 - newName.size() % 4), 0);

		size_t const nameAt = e.at + kEntryNumbers;
		size_t const newSize = image.size() - e.field + field.size();

		if (newSize > kLargest)
		{
			return Refuse(BitmapRenameResult::CantWalk, "the level would be larger than a level's size can say", why);
		}

		out->reserve(newSize);
		out->insert(out->end(), image.begin(), image.begin() + (std::ptrdiff_t)nameAt);
		out->insert(out->end(), field.begin(), field.end());
		out->insert(out->end(), image.begin() + (std::ptrdiff_t)(nameAt + e.field), image.end());

		// the sizes around it: BMPNAMES, REBENVDT, the file (each grows or shrinks by the same number of bytes)
		int64_t const change = (int64_t)field.size() - (int64_t)e.field;

		PutIntAt(out, w.list.at + 8, (int32_t)((int64_t)w.list.size + change));
		PutIntAt(out, w.env.at + 8, (int32_t)((int64_t)w.env.size + change));
		PutIntAt(out, 8, (int32_t)out->size());
		return BitmapRenameResult::Renamed;
	}

	bool BitmapList_Entries(std::vector<char> const &image, std::vector<BitmapListEntry> *entries)
	{
		if (!entries)
		{
			return false;
		}

		entries->clear();

		ListWalk w;
		std::string why;

		if (WalkTheList(image, &w, &why) != Walked::Ok)
		{
			return false;
		}

		for (ListEntry const &e : w.entries)
		{
			entries->push_back(BitmapListEntry{ std::string(image.data() + e.at + kEntryNumbers, e.nameLength), e.index, IntAt(image, e.at + 16) });
		}

		return true;
	}

	char const *BitmapAddResultWords(BitmapAddResult result)
	{
		switch (result)
		{
		case BitmapAddResult::Added:
			return "added";
		case BitmapAddResult::BadCall:
			return "not a call it takes";
		case BitmapAddResult::CantWalk:
			return "the level's bytes can't be walked";
		case BitmapAddResult::NoPictureList:
			return "the level has no list of pictures";
		case BitmapAddResult::Unusual:
			return "the list isn't one this adds to";
		case BitmapAddResult::NameInList:
			return "the list names it already";
		case BitmapAddResult::ListFull:
			return "the list has no room";
		}

		return "unknown";
	}

	char const *BitmapRenameResultWords(BitmapRenameResult result)
	{
		switch (result)
		{
		case BitmapRenameResult::Renamed:
			return "renamed";
		case BitmapRenameResult::BadCall:
			return "not a call it takes";
		case BitmapRenameResult::CantWalk:
			return "the level's bytes can't be walked";
		case BitmapRenameResult::NoPictureList:
			return "the level has no list of pictures";
		case BitmapRenameResult::Unusual:
			return "the list isn't one this changes";
		case BitmapRenameResult::NotInList:
			return "the list doesn't name it";
		case BitmapRenameResult::NameInList:
			return "the list names the new name already";
		}

		return "unknown";
	}

	bool BitmapList_EntryAt(std::vector<BitmapListEntry> const &entries, int32_t index, BitmapListEntry *entry)
	{
		BitmapListEntry const *found = nullptr;

		for (BitmapListEntry const &one : entries)
		{
			if (one.index != index)
			{
				continue;
			}

			if (found)
			{
				return false;   // two entries hold it: the polygons can't say which
			}

			found = &one;
		}

		if (!found || !entry)
		{
			return false;
		}

		*entry = *found;
		return true;
	}

	void BitmapList_SizeOf(int32_t sizeWord, uint32_t *width, uint32_t *height)
	{
		uint32_t const word = (uint32_t)sizeWord;   // read as the 32 bits it is, so a negative word gives its sides, never a sign

		if (width)
		{
			*width = word & 0xffffu;
		}

		if (height)
		{
			*height = word >> 16;
		}
	}

	std::string BitmapList_ShortName(std::string const &entry)
	{
		size_t const slash = entry.find_last_of("\\/");
		std::string const last = slash == std::string::npos ? entry : entry.substr(slash + 1);
		size_t const dot = last.find_last_of('.');

		return dot == std::string::npos || dot == 0 ? last : last.substr(0, dot);
	}
}
