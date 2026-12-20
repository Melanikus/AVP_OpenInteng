// See avpx_pieces_mark.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_pieces_mark.h"

#include <stdint.h>
#include <string.h>

namespace host
{
	namespace
	{
		int32_t const kVersion = 1;
		size_t const kHeading = 12;   // a record's own chunk heading: 8 letters of kind, 4 of size

		bool IntAt(std::vector<char> const &bytes, size_t at, int32_t *out)
		{
			if (at > bytes.size() || bytes.size() - at < 4)
			{
				return false;
			}

			memcpy(out, bytes.data() + at, 4);
			return true;
		}

		bool GoodKey(std::string const &key)
		{
			if (key.size() < 3 || key.size() > kPiecesMarkKeyMost)
			{
				return false;
			}

			for (char const letter : key)
			{
				if ((unsigned char)letter < 0x20)
				{
					return false;
				}
			}

			return true;
		}

		// The record of this kind among a block's, by place (-1: none)
		int FirstOfKind(AvpxBlock const &block)
		{
			for (size_t k = 0; k < block.records.size(); k++)
			{
				if (block.records[k].kind == kPiecesMarkKind)
				{
					return (int)k;
				}
			}

			return -1;
		}
	}

	bool PiecesMark_MakeBody(std::set<std::string> const &keys, std::vector<char> *body)
	{
		if (keys.size() > kPiecesMarkMostKeys)
		{
			return false;
		}

		body->clear();

		auto const put = [body](int32_t value)
		{
			char bytes[4];

			memcpy(bytes, &value, 4);
			body->insert(body->end(), bytes, bytes + 4);
		};

		put(kVersion);
		put((int32_t)keys.size());

		for (std::string const &key : keys)
		{
			if (!GoodKey(key))
			{
				return false;
			}

			put((int32_t)key.size());
			body->insert(body->end(), key.begin(), key.end());
			body->insert(body->end(), (4 - key.size() % 4) % 4, '\0');
		}

		return true;
	}

	bool PiecesMark_ReadBody(std::vector<char> const &body, std::set<std::string> *keys, std::string *why)
	{
		keys->clear();

		auto const refuse = [&](char const *what)
		{
			keys->clear();

			if (why)
			{
				*why = what;
			}

			return false;
		};

		int32_t version = 0, count = 0;

		if (body.size() % 4 != 0 || !IntAt(body, 0, &version) || !IntAt(body, 4, &count))
		{
			return refuse("its body is not whole numbers of 4 bytes or is shorter than its heading");
		}

		if (version != kVersion)
		{
			return refuse("its version is not 1 (a newer editor's, kept as it is)");
		}

		if (count < 0 || (size_t)count > kPiecesMarkMostKeys)
		{
			return refuse("it names more keys than a level may hold, or a number below 0");
		}

		size_t at = 8;

		for (int32_t k = 0; k < count; k++)
		{
			int32_t length = 0;

			if (!IntAt(body, at, &length) || length < 3 || (size_t)length > kPiecesMarkKeyMost)
			{
				return refuse("a key's length is not 3 to 511 bytes, or is not there");
			}

			at += 4;

			size_t const padded = ((size_t)length + 3) & ~(size_t)3;

			if (at > body.size() || body.size() - at < padded)
			{
				return refuse("a key does not fit the record's body");
			}

			std::string const key(body.data() + at, (size_t)length);

			for (size_t p = (size_t)length; p < padded; p++)
			{
				if (body[at + p] != 0)
				{
					return refuse("a key's padding is not zeros");
				}
			}

			if (!GoodKey(key) || !keys->insert(key).second)
			{
				return refuse("a key holds a byte under 0x20, or is there twice");
			}

			at += padded;
		}

		if (at != body.size())
		{
			return refuse("the record's body is longer than its keys");
		}

		return true;
	}

	bool PiecesMark_Keys(std::vector<char> const &image, std::set<std::string> *keys, std::string *said)
	{
		keys->clear();

		AvpxBlock block;

		if (!AvpxData_FromImage(image, &block))
		{
			if (said)
			{
				*said = "the level can't be walked";
			}

			return false;
		}

		if (block.damaged || block.containers > 1)
		{
			if (said)
			{
				*said = block.damaged ? "its AvPx block can't be walked (" + block.damage + ")" : std::string("the level holds two AvPx blocks");
			}

			return false;
		}

		int const at = FirstOfKind(block);

		if (at < 0)
		{
			return true;   // no record: no mark
		}

		AvpxRecord const &record = block.records[(size_t)at];
		std::vector<char> body;

		if (record.bytes.size() >= kHeading)
		{
			body.assign(record.bytes.begin() + (std::ptrdiff_t)kHeading, record.bytes.end());
		}

		std::string why;

		if (!PiecesMark_ReadBody(body, keys, &why))
		{
			if (said)
			{
				*said = std::string("the ") + kPiecesMarkKind + " record " + why;
			}

			return false;
		}

		return true;
	}

	AvpxDataResult PiecesMark_Add(std::vector<char> const &image, std::string const &key, std::vector<char> *out, std::string *why)
	{
		std::string never;

		why = why ? why : &never;

		if (!GoodKey(key))
		{
			*why = "the shape's name is not one a mark can hold (3 to 511 letters, no control byte)";
			return AvpxDataResult::BadRecord;
		}

		AvpxBlock block;

		if (!AvpxData_FromImage(image, &block))
		{
			*why = "the level can't be walked";
			return AvpxDataResult::CantRead;
		}

		// a block that can't be changed (damaged, two of them) is refused by AvpxData_ToImage with its own words, below; a record of this kind that can't be read is refused here, never written over
		std::set<std::string> keys;
		int const at = FirstOfKind(block);

		if (at >= 0 && !block.damaged && block.containers == 1)
		{
			std::vector<char> body;
			std::string bodyWhy;
			AvpxRecord const &record = block.records[(size_t)at];

			if (record.bytes.size() >= kHeading)
			{
				body.assign(record.bytes.begin() + (std::ptrdiff_t)kHeading, record.bytes.end());
			}

			if (!PiecesMark_ReadBody(body, &keys, &bodyWhy))
			{
				*why = std::string("the level's ") + kPiecesMarkKind + " record " + bodyWhy + ": it is left as it is, and nothing is applied";
				return AvpxDataResult::BadRecord;
			}
		}

		keys.insert(key);

		std::vector<char> body;

		if (!PiecesMark_MakeBody(keys, &body))
		{
			*why = "the level would hold more marks than a level may";
			return AvpxDataResult::TooBig;
		}

		std::vector<AvpxRecord> records = block.records;
		AvpxRecord const made = AvpxData_Record(kPiecesMarkKind, body);

		if (at >= 0)
		{
			records[(size_t)at] = made;
		}
		else
		{
			records.push_back(made);
		}

		return AvpxData_ToImage(image, records, out, why);
	}
}
