// What the picture-0 tests build their bytes with: picture lists, polygons, animations and chunks, laid out as the game's readers take them. Written
// 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Everything here is made in memory by the test that includes it: no file is read.
#pragma once

#include <stdint.h>
#include <string.h>

#include <string>
#include <vector>

#include "picture_zero.h"

typedef std::vector<char> Bytes;

int32_t const kTextured = 7;     // I_3dTexturedPolygon, the type the stock files use most
int32_t const kPlain = 1;        // a type that is not textured

inline void Put(Bytes *bytes, int32_t value)
{
	char raw[sizeof(value)];

	memcpy(raw, &value, sizeof(value));
	bytes->insert(bytes->end(), raw, raw + sizeof(raw));
}

inline int32_t At(Bytes const &bytes, size_t at)
{
	int32_t value;

	memcpy(&value, bytes.data() + at, sizeof(value));
	return value;
}

inline void Set(Bytes *bytes, size_t at, int32_t value)
{
	memcpy(bytes->data() + at, &value, sizeof(value));
}

// One entry of a picture list: where its index lies is kept, so a check can name the very bytes
struct ListEntry
{
	int32_t index;
	char const *name;
};

// A picture list's payload as the game's reader takes it (avpx bitmap_names.cpp): the count, then for each picture five numbers (the second is its
// index) and its name, ended by a 0 and padded to a whole 4
inline Bytes ListPayload(std::vector<ListEntry> const &entries, std::vector<size_t> *indexAt)
{
	Bytes out;

	Put(&out, (int32_t)entries.size());

	for (ListEntry const &entry : entries)
	{
		Put(&out, 0x100);          // flags

		if (indexAt)
		{
			indexAt->push_back(out.size());
		}

		Put(&out, entry.index);
		Put(&out, 1);              // a version word
		Put(&out, 5);              // a priority
		Put(&out, 0);              // a transparent colour

		size_t const length = strlen(entry.name);

		out.insert(out.end(), entry.name, entry.name + length);
		out.insert(out.end(), 4 - length % 4, 0);
	}

	return out;
}

// (not named Polygon: Windows has a function of that name)
struct MadePolygon
{
	int32_t type;
	int32_t colour;
};

// A SHPPOLYS payload: 36 bytes a polygon, the type at +0, the flags at +8, the colour at +12, five corner numbers
inline Bytes PolygonsPayload(std::vector<MadePolygon> const &polygons)
{
	Bytes out;

	for (MadePolygon const &polygon : polygons)
	{
		Put(&out, polygon.type);
		Put(&out, 0x11111111);     // the normal's number: a byte pattern that must come back untouched
		Put(&out, 0x22222222);     // the flags
		Put(&out, polygon.colour);

		for (int corner = 0; corner < 5; corner++)
		{
			Put(&out, corner);
		}
	}

	return out;
}

// A TEXTANIM payload of one polygon with one sequence: the game's layout (avpx animation_chunk.cpp): the count; six numbers a polygon; five a
// sequence; then each frame's picture number, then six numbers a frame
inline Bytes AnimPayload(std::vector<int32_t> const &pictures, std::vector<size_t> *pictureAt)
{
	Bytes out;

	Put(&out, 1);                   // one polygon
	Put(&out, 0);                   // its number in SHPPOLYS
	Put(&out, 7);                   // its group
	Put(&out, 1);                   // one sequence
	Put(&out, 3);                   // three corners
	Put(&out, 0);                   // flags
	Put(&out, 0);                   // its anim number
	Put(&out, 65536);               // the sequence's speed
	Put(&out, 0);                   // its flags
	Put(&out, (int32_t)pictures.size());
	Put(&out, 0);
	Put(&out, 0);

	for (int32_t const picture : pictures)
	{
		if (pictureAt)
		{
			pictureAt->push_back(out.size());
		}

		Put(&out, picture);
	}

	for (size_t i = 0; i < pictures.size() * 6; i++)
	{
		Put(&out, (int32_t)(i * 3));
	}

	return out;
}

// A chunk as a level holds it: its 8-letter name, its size (which counts these 12 bytes too), its payload
inline Bytes Chunk(char const *name, Bytes const &payload)
{
	Bytes out(name, name + 8);

	Put(&out, (int32_t)(12 + payload.size()));
	out.insert(out.end(), payload.begin(), payload.end());
	return out;
}

inline Bytes Joined(std::vector<Bytes> const &parts)
{
	Bytes out;

	for (Bytes const &part : parts)
	{
		out.insert(out.end(), part.begin(), part.end());
	}

	return out;
}

// 7: a shape's own picture space found by walking its chunks
// The name the picture number `number` has in a list payload, or "" when no entry has it
inline std::string NameOfPicture(Bytes const &bytes, host::PictureZeroSpan const &list, int32_t number)
{
	int32_t const count = At(bytes, list.at) & 0xffff;
	size_t at = list.at + 4;

	for (int32_t i = 0; i < count && at + 24 <= list.at + list.size; i++)
	{
		int32_t const index = At(bytes, at + 4);
		std::string const name(bytes.data() + at + 20);

		if (index == number)
		{
			return name;
		}

		at += 20 + name.size() + (4 - name.size() % 4);
	}

	return std::string();
}

// 8: the import of a shape file that numbers a picture 0
