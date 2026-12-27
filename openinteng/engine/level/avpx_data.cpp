// See avpx_data.h: AvPx's own block as BYTES, with no level open (the open level's read and write are avpx_data_level.cpp). Written 2026-11-29 by Melanikus
// (Drake), from Melanikus (Dietrich)'s water_surface.cpp reader of the same day (its walk, its two checks of the file's own size and of a record's size, and
// its words), for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_data.h"

#include <string.h>

#include <algorithm>

#include "level_image.h"   // the checked walk of a level's chunks (its OpenLevelFile helpers are not used here)
#include "avpx_data_rules.h"   // ONE RECORD PER KIND: the game's own walk unpacks a packed record, and its own PackKind packs one (below)
#include "sha256_stream.h"     // avpx/avpx: the loader's own SHA-256, header only (AvpxData_ViewKey)

namespace host
{
	using namespace image;

	namespace
	{
		char const kContainer[] = "AVPXDATA";

		// THE MOST A LEVEL MAY BE: what the game's loader takes, unpacked (OpenLevelFile's MostUnpackedBytes, level_file.cpp). Every kind packed
		// into one record has no cap of its own on the sum (the game's PackKind caps the items, not their bytes), so the block is refused past it
		size_t const kLoaderMostBytes = (size_t)32 << 20;

		// ONE RECORD PER KIND (the game's avpx_data_rules.h, ONE RECORD PER KIND; AvP #401, AVP_OpenInteng #150): the kinds that have items, each held
		// in one packed record whose items are today's records' bodies as they are. AVPXSUNS and AVPXSYST are never packed
		bool IsAPackedKind(std::string const &kind)
		{
			return kind == "AVPXWATR" || kind == "AVPXRAIN" || kind == "AVPXFALL" || kind == "AVPXRIDE" || kind == "AVPXPRNT" || kind == "AVPXTAPS";
		}

		// BORN PACKED: a kind the game reads only as the items of one packed record (avpx_data_rules.h; AVPXPRNT, Set Parent's links, added 2026-12-08),
		// so every write packs it, even in a level that held none before: a link written as a record of its own would never be read.
		// AVPXTAPS, the water sources and drains (avpx_water_taps.h; added 2026-12-27), is born packed too, as the game writes it; the game reads it either way
		bool IsBornPacked(std::string const &kind)
		{
			return kind == "AVPXPRNT" || kind == "AVPXTAPS";
		}

		// AN ITEM THE GAME'S PackKind CAN TAKE: a body of 4 to kPackedItemMostBytes bytes (an item's length is 2 bytes, and it holds its version first). One it
		// can't take (a hostile record of a packed kind, an empty one or one past 65,535 bytes) is kept as a record of its own, in its place, as the game reads it
		// then (it leaves it out, in words): so one such record never stops every AvPx write of its level (the review of 2026-12-27)
		bool PacksAsAnItem(AvpxRecord const &record)
		{
			return record.bytes.size() >= kHeadingBytes + 4 && record.bytes.size() - kHeadingBytes <= (size_t)AvPxRules::kPackedItemMostBytes;
		}

		// A record already in the packed form: a kind that has items, its body's first number the packed version
		bool IsPacked(Bytes const &record)
		{
			return record.size() >= kHeadingBytes + 4 && IsAPackedKind(std::string(record.data(), 8)) && IntAt(record, kHeadingBytes) == AvPxRules::kPackedVersion;
		}

		// A packed record's items, each made the whole record it was (its kind's heading round its body), by the game's own walk: false, and the
		// record is opened whole as it is, unless every item it counts reads as an item (form kPackedItemAsIs, a version) and nothing but up to
		// three zero bytes (the padding to a whole 4-byte word) comes after the last
		bool OpenPacked(Bytes const &record, std::vector<AvpxRecord> *items)
		{
			items->clear();

			size_t const bodyBytes = record.size() - kHeadingBytes;

			if (bodyBytes < 8)
			{
				return false;
			}

			int32_t const count = IntAt(record, kHeadingBytes + 4);

			// where the items end, by their own lengths, and that only padding comes after
			size_t at = kHeadingBytes + 8;

			for (int32_t i = 0; i < count; i++)
			{
				if (record.size() - at < 3)
				{
					return false;
				}

				size_t const length = (size_t)(unsigned char)record[at] | ((size_t)(unsigned char)record[at + 1] << 8);

				if ((unsigned char)record[at + 2] != AvPxRules::kPackedItemAsIs || record.size() - at - 3 < length)
				{
					return false;
				}

				at += 3 + length;
			}

			if (count < 0 || record.size() - at > 3)
			{
				return false;
			}

			for (size_t pad = at; pad < record.size(); pad++)
			{
				if (record[pad] != 0)
				{
					return false;
				}
			}

			// the items as the game takes them: its own walk of a block holding this record alone
			std::vector<AvPxRules::Found> const found = AvPxRules::Walk(record.data(), (int)record.size());
			std::string const kind(record.data(), 8);

			for (AvPxRules::Found const &one : found)
			{
				if (one.item < 1)
				{
					continue;   // the packed record's own line (its padding said, until the game takes the padding silently)
				}

				if (one.kind == 0 || !one.body || one.bytes < 4 || one.bytes % 4 != 0)
				{
					return false;
				}

				items->push_back(AvpxData_Record(kind.c_str(), Bytes(one.body, one.body + one.bytes)));
			}

			return items->size() == (size_t)count;
		}

		std::string AvpxDataNumberWords(long long value)
		{
			return std::to_string(value);
		}

		// The level's top chunks, or false. The file's own size must be the bytes' (the game's loader refuses a level whose root size disagrees with the file)
		bool AvpxDataTopChunks(Bytes const &image, std::vector<Span> *top)
		{
			if (image.size() < kHeadingBytes || image.size() > kLargest || !NameIs(image, 0, "REBINFF2") || IntAt(image, 8) != (int32_t)image.size())
			{
				return false;
			}

			return Children(image, kHeadingBytes, image.size(), top);
		}

		// AVPXDATA's records: each heading whole, its size 12 or more, a multiple of 4, and ending inside AVPXDATA; at most kAvpxMostRecords. False, with the
		// place of the first one that isn't, when they can't be walked
		bool AvpxDataWalkRecords(Bytes const &bytes, Span const &container, std::vector<Span> *out, std::string *why)
		{
			out->clear();

			size_t const end = container.at + container.size;

			for (size_t at = container.at + kHeadingBytes; at < end; )
			{
				size_t size = 0;

				if (out->size() >= kAvpxMostRecords)
				{
					*why = "AvPx data: more than " + AvpxDataNumberWords((long long)kAvpxMostRecords) + " records, more than any level holds";
					return false;
				}

				if (!ChunkSizeAt(bytes, at, end, &size) || size % 4 != 0)
				{
					*why = "AvPx data: record " + AvpxDataNumberWords((long long)out->size() + 1) + " (byte " + AvpxDataNumberWords((long long)(at - container.at)) +
						" of AVPXDATA) has a size that can't be real";
					return false;
				}

				Span const span = { at, size };

				out->push_back(span);
				at += size;
			}

			return true;
		}

		// A record handed in to be written: a whole chunk named as its kind says, its size field its length, 12 or more and a multiple of 4
		bool AvpxDataRecordIsWhole(AvpxRecord const &record)
		{
			Bytes const &b = record.bytes;

			return record.kind.size() == 8 && b.size() >= kHeadingBytes && b.size() % 4 == 0 && b.size() <= kLargest &&
				memcmp(b.data(), record.kind.data(), 8) == 0 && IntAt(b, 8) == (int32_t)b.size();
		}
	}

	char const *AvpxDataWords(AvpxDataResult result)
	{
		switch (result)
		{
			case AvpxDataResult::Done: return "done";
			case AvpxDataResult::CantRead: return "the level's chunks can't be walked";
			case AvpxDataResult::Damaged: return "the level's AvPx data can't be read, so the editor won't change it";
			case AvpxDataResult::TwoContainers: return "the level holds more than one AVPXDATA, so the editor won't change its AvPx data";
			case AvpxDataResult::BadRecord: return "an AvPx record to be written isn't whole";
			case AvpxDataResult::TooBig: return "the level would be too big";
			case AvpxDataResult::NothingOpen: return "no level is open";
			case AvpxDataResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "an unknown answer";
	}

	std::string AvpxData_ShownKind(char const *eightLetters)
	{
		std::string name(eightLetters, 8);

		for (char &c : name)
		{
			c = (unsigned char)c >= 32 && (unsigned char)c <= 126 ? c : '.';
		}

		return name;
	}

	AvpxRecord AvpxData_Record(char const *kind, std::vector<char> const &body)
	{
		AvpxRecord record;

		record.kind.assign(kind, 8);
		record.bytes = MakeChunk(kind, body);
		return record;
	}

	bool AvpxData_FromImage(std::vector<char> const &image, AvpxBlock *out)
	{
		std::vector<Span> top;

		*out = AvpxBlock();

		if (!AvpxDataTopChunks(image, &top))
		{
			return false;
		}

		std::vector<Span> containers;

		for (Span const &chunk : top)
		{
			if (NameIs(image, chunk.at, kContainer))
			{
				containers.push_back(chunk);
			}
		}

		out->containers = containers.size();

		if (containers.empty())
		{
			return true;
		}

		std::vector<Span> records;
		std::string why;

		if (!AvpxDataWalkRecords(image, containers[0], &records, &why))
		{
			out->damaged = true;
			out->damage = why;
			return true;
		}

		for (Span const &r : records)
		{
			AvpxRecord record;

			record.kind.assign(image.data() + r.at, 8);
			record.bytes.assign(image.begin() + (std::ptrdiff_t)r.at, image.begin() + (std::ptrdiff_t)(r.at + r.size));

			// ONE RECORD PER KIND: a packed record opens as its items, each the record it was, in its place; one that can't be read whole is kept
			// as it is, and written back so
			std::vector<AvpxRecord> items;

			if (IsPacked(record.bytes) && OpenPacked(record.bytes, &items))
			{
				out->records.insert(out->records.end(), items.begin(), items.end());
				continue;
			}

			out->records.push_back(record);
		}

		return true;
	}

	namespace
	{
		// The kinds the level's block holds packed: each one with a record the editor opens as its items (IsPacked, OpenPacked)
		std::vector<std::string> KindsPackedIn(Bytes const &image)
		{
			std::vector<std::string> kinds;
			std::vector<Span> top;

			if (!AvpxDataTopChunks(image, &top))
			{
				return kinds;
			}

			for (Span const &chunk : top)
			{
				std::vector<Span> records;
				std::string why;

				if (!NameIs(image, chunk.at, kContainer) || !AvpxDataWalkRecords(image, chunk, &records, &why))
				{
					continue;
				}

				for (Span const &r : records)
				{
					Bytes const record(image.begin() + (std::ptrdiff_t)r.at, image.begin() + (std::ptrdiff_t)(r.at + r.size));
					std::vector<AvpxRecord> items;
					std::string const kind(record.data(), 8);

					if (IsPacked(record) && OpenPacked(record, &items) && std::find(kinds.begin(), kinds.end(), kind) == kinds.end())
					{
						kinds.push_back(kind);
					}
				}

				break;   // the first AVPXDATA only, the one AvPx reads
			}

			return kinds;
		}
	}

	// The block written: each kind packed when packAll (the save) or when the level already holds it packed (AvpxData_ToImage, AvpxData_ToImagePacked)
	static AvpxDataResult ToImageAs(Bytes const &image, std::vector<AvpxRecord> const &records, Bytes *out, std::string *why, bool packAll);

	AvpxDataResult AvpxData_ToImage(std::vector<char> const &image, std::vector<AvpxRecord> const &records, std::vector<char> *out, std::string *why)
	{
		return ToImageAs(image, records, out, why, false);
	}

	AvpxDataResult AvpxData_ToImagePacked(std::vector<char> const &image, std::vector<AvpxRecord> const &records, std::vector<char> *out, std::string *why)
	{
		return ToImageAs(image, records, out, why, true);
	}

	static AvpxDataResult ToImageAs(Bytes const &image, std::vector<AvpxRecord> const &records, Bytes *out, std::string *why, bool packAll)
	{
		std::vector<Span> top;

		why->clear();

		if (!AvpxDataTopChunks(image, &top))
		{
			*why = AvpxDataWords(AvpxDataResult::CantRead);
			return AvpxDataResult::CantRead;
		}

		AvpxBlock block;

		AvpxData_FromImage(image, &block);

		if (block.containers > 1)
		{
			*why = AvpxDataNumberWords((long long)block.containers) + " AVPXDATA chunks: AvPx reads only the first";
			return AvpxDataResult::TwoContainers;
		}

		if (block.damaged)
		{
			*why = block.damage;
			return AvpxDataResult::Damaged;
		}

		if (records.size() > kAvpxMostRecords)
		{
			*why = "more than " + AvpxDataNumberWords((long long)kAvpxMostRecords) + " AvPx records";
			return AvpxDataResult::BadRecord;
		}

		// ONE RECORD PER KIND: a kind with items written as one packed record, by the game's own PackKind, at the place of its first item (each item the
		// record's body as it is), when every kind is packed (the save), the kind is born packed, or the level already holds this one packed; otherwise its
		// items as records of their own, as given. A record already packed (one the editor couldn't open whole) stays as it is, in its place
		std::vector<std::string> const packedBefore = packAll ? std::vector<std::string>() : KindsPackedIn(image);
		std::vector<AvpxRecord> packed;

		for (size_t i = 0; i < records.size(); i++)
		{
			AvpxRecord const &record = records[i];

			if (!AvpxDataRecordIsWhole(record))
			{
				std::string const kind = (record.kind + "        ").substr(0, 8);   // padded, so a short hostile kind still shows as 8 letters

				*why = "AvPx record " + AvpxDataNumberWords((long long)i + 1) + " (" + AvpxData_ShownKind(kind.c_str()) + ") isn't a whole chunk of its kind";
				return AvpxDataResult::BadRecord;
			}

			bool const packThisKind = packAll || IsBornPacked(record.kind) || std::find(packedBefore.begin(), packedBefore.end(), record.kind) != packedBefore.end();

			if (!IsAPackedKind(record.kind) || IsPacked(record.bytes) || !packThisKind || !PacksAsAnItem(record))
			{
				packed.push_back(record);
				continue;
			}

			bool firstOfItsKind = true;

			for (size_t before = 0; before < i && firstOfItsKind; before++)
			{
				firstOfItsKind = !(records[before].kind == record.kind && !IsPacked(records[before].bytes) && PacksAsAnItem(records[before]));
			}

			if (!firstOfItsKind)
			{
				continue;   // packed with the first, below
			}

			std::vector<std::vector<char> > bodies;

			for (size_t j = i; j < records.size(); j++)
			{
				if (records[j].kind == record.kind && !IsPacked(records[j].bytes) && AvpxDataRecordIsWhole(records[j]) && PacksAsAnItem(records[j]))
				{
					bodies.push_back(Bytes(records[j].bytes.begin() + (std::ptrdiff_t)kHeadingBytes, records[j].bytes.end()));
				}
			}

			std::vector<char> body;
			std::string packWhy;

			if (!AvPxRules::PackKind(bodies, &body, &packWhy))
			{
				*why = AvpxData_ShownKind(record.kind.c_str()) + ": " + packWhy;
				return AvpxDataResult::BadRecord;
			}

			// padded with zeros to a whole number of 4-byte words, as every AvPx record is (the game takes up to three zero bytes after the last item)
			body.resize((body.size() + 3) / 4 * 4, 0);
			packed.push_back(AvpxData_Record(record.kind.c_str(), body));
		}

		std::vector<AvpxRecord> const &written = packed;

		// AVPXDATA's new insides; each record's size was checked, so the sum can't wrap before it's compared with the largest a chunk says
		size_t insideBytes = 0;

		for (size_t i = 0; i < written.size(); i++)
		{
			insideBytes += written[i].bytes.size();

			if (insideBytes > kLargest)
			{
				*why = AvpxDataWords(AvpxDataResult::TooBig);
				return AvpxDataResult::TooBig;
			}
		}

		Bytes made(image.begin(), image.begin() + (std::ptrdiff_t)kHeadingBytes);

		for (Span const &chunk : top)
		{
			if (!NameIs(image, chunk.at, kContainer))
			{
				AddCopy(&made, image, chunk);
			}
		}

		if (!written.empty())
		{
			if (made.size() + kHeadingBytes + insideBytes > kLargest)
			{
				*why = AvpxDataWords(AvpxDataResult::TooBig);
				return AvpxDataResult::TooBig;
			}

			made.insert(made.end(), kContainer, kContainer + 8);
			AddInt(&made, (int32_t)(kHeadingBytes + insideBytes));

			for (AvpxRecord const &record : written)
			{
				made.insert(made.end(), record.bytes.begin(), record.bytes.end());
			}
		}

		if (made.size() > kLoaderMostBytes)
		{
			*why = "the level would be " + AvpxDataNumberWords((long long)made.size()) + " bytes, past the 32 MB (" + AvpxDataNumberWords((long long)kLoaderMostBytes) +
				" bytes) the game's loader takes";
			return AvpxDataResult::TooBig;
		}

		PutIntAt(&made, 8, (int32_t)made.size());
		*out = made;
		return AvpxDataResult::Done;
	}

	std::vector<AvpxRecord> AvpxData_Swap(std::vector<AvpxRecord> const &records, std::vector<bool> const &replaced, std::vector<AvpxRecord> const &fresh)
	{
		std::vector<AvpxRecord> swapped;
		size_t next = 0;

		for (size_t i = 0; i < records.size(); i++)
		{
			bool const place = i < replaced.size() && replaced[i];

			if (!place)
			{
				swapped.push_back(records[i]);
			}
			else if (next < fresh.size())
			{
				swapped.push_back(fresh[next++]);
			}
		}

		for (; next < fresh.size(); next++)
		{
			swapped.push_back(fresh[next]);
		}

		return swapped;
	}

	// THE VIEW'S KEY (avpx_data.h; added 2026-12-12 for the AvP port)
	bool AvpxData_ViewKey(std::vector<char> const &image, unsigned char key[32])
	{
		AvpxBlock block;

		if (!AvpxData_FromImage(image, &block) || block.damaged || block.containers > 1)
		{
			return false;
		}

		// every record but the sky's (its sun, its star system and its ships), in its place; then the level as the next save writes it, so a packed and an unpacked block key the same
		std::vector<AvpxRecord> kept;

		for (AvpxRecord const &record : block.records)
		{
			if (record.kind != "AVPXSUNS" && record.kind != "AVPXSYST" && record.kind != "AVPXSHIP")
			{
				kept.push_back(record);
			}
		}

		std::vector<char> made;
		std::string why;

		if (AvpxData_ToImagePacked(image, kept, &made, &why) != AvpxDataResult::Done)
		{
			return false;
		}

		Sha256Stream sum;

		Sha256_Start(&sum);
		Sha256_Add(&sum, made.data(), made.size());
		Sha256_Finish(&sum, key);
		return true;
	}
}
