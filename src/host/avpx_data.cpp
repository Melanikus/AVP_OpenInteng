// See avpx_data.h: AvPx's own block as BYTES, with no level open (the open level's read and write are avpx_data_level.cpp). Written 2026-11-29 by Melanikus
// (Drake), from Melanikus (Dietrich)'s water_surface.cpp reader of the same day (its walk, its two checks of the file's own size and of a record's size, and
// its words), for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_data.h"

#include <string.h>

#include "level_image.h"   // the checked walk of a level's chunks (its OpenLevelFile helpers are not used here)

namespace host
{
	using namespace image;

	namespace
	{
		char const kContainer[] = "AVPXDATA";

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
			out->records.push_back(record);
		}

		return true;
	}

	AvpxDataResult AvpxData_ToImage(std::vector<char> const &image, std::vector<AvpxRecord> const &records, std::vector<char> *out, std::string *why)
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

		// AVPXDATA's new insides; each record's size was checked, so the sum can't wrap before it's compared with the largest a chunk says
		size_t insideBytes = 0;

		for (size_t i = 0; i < records.size(); i++)
		{
			if (!AvpxDataRecordIsWhole(records[i]))
			{
				std::string const kind = (records[i].kind + "        ").substr(0, 8);   // padded, so a short hostile kind still shows as 8 letters

				*why = "AvPx record " + AvpxDataNumberWords((long long)i + 1) + " (" + AvpxData_ShownKind(kind.c_str()) + ") isn't a whole chunk of its kind";
				return AvpxDataResult::BadRecord;
			}

			insideBytes += records[i].bytes.size();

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

		if (!records.empty())
		{
			if (made.size() + kHeadingBytes + insideBytes > kLargest)
			{
				*why = AvpxDataWords(AvpxDataResult::TooBig);
				return AvpxDataResult::TooBig;
			}

			made.insert(made.end(), kContainer, kContainer + 8);
			AddInt(&made, (int32_t)(kHeadingBytes + insideBytes));

			for (AvpxRecord const &record : records)
			{
				made.insert(made.end(), record.bytes.begin(), record.bytes.end());
			}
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
}
