// See avpx_water.h: the water surfaces as BYTES, with no level open (the open level's read and write are avpx_water_level.cpp). Written 2026-11-29 by
// Melanikus (Drake), from Melanikus (Dietrich)'s water_surface.cpp of the same day (its reader's words and checks), for AVP_OpenInteng. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_water.h"

#include <string.h>

#include "avpx_data.h"

namespace host
{
	// One four-byte number of a record (avpx_water.h). Out of the reader's own helpers since 2026-12-06, so the unit tests can read it on its own
	int32_t WaterIntAt(std::vector<char> const &bytes, size_t at)
	{
		int32_t value = 0;

		// four bytes from at, all inside the record: worked out without adding to at, so a place near the largest a size holds can't wrap round
		if (at > bytes.size() || bytes.size() - at < sizeof(value))
		{
			return 0;
		}

		memcpy(&value, bytes.data() + at, sizeof(value));
		return value;
	}

	namespace
	{
		char const kWater[] = "AVPXWATR";
		size_t const kHeading = 12;
		size_t const kTextureAt = kHeading + 8 * 4;   // the texture's field, after the heading and the eight numbers
		size_t const kFourAt = kTextureAt + kWaterTextureBytes;   // version 2's four numbers, after the texture's field (byte 172; added 2026-12-04 for the AvP port)

		std::string WaterNumberWords(long long value)
		{
			return std::to_string(value);
		}

		void WaterAddInt(std::vector<char> *bytes, int32_t value)
		{
			char raw[sizeof(value)];

			memcpy(raw, &value, sizeof(value));
			bytes->insert(bytes->end(), raw, raw + sizeof(raw));
		}

		bool WaterNamePrintable(std::string const &text)
		{
			for (char const c : text)
			{
				if ((unsigned char)c < 32 || (unsigned char)c > 126)
				{
					return false;
				}
			}

			return true;
		}

		// The texture's field as a name: the letters before its first NUL, 0 to 127 of them, all printable, and every byte after that NUL a zero (a field of
		// zeros is the empty name a stock picture has). False when it isn't
		bool WaterTextureName(std::vector<char> const &bytes, std::string *name)
		{
			char const *const field = bytes.data() + kTextureAt;
			char const *const nul = (char const *)memchr(field, 0, kWaterTextureBytes);

			if (!nul)
			{
				return false;
			}

			for (char const *p = nul; p < field + kWaterTextureBytes; p++)
			{
				if (*p != 0)
				{
					return false;
				}
			}

			name->assign(field, (size_t)(nul - field));
			return WaterNamePrintable(*name);
		}

		// One AVPXWATR record as a surface, or the words for why the editor keeps it as it is
		bool WaterRecordRead(AvpxRecord const &record, size_t number, WaterSurface *out, std::string *why)
		{
			std::vector<char> const &b = record.bytes;
			std::string const name = "AVPXWATR record " + WaterNumberWords((long long)number);

			if (b.size() < kHeading + 4)
			{
				*why = name + ": too short to hold its version; kept as it is";
				return false;
			}

			int32_t const version = WaterIntAt(b, kHeading);

			if (version < 1)
			{
				*why = name + ": version " + WaterNumberWords(version) + " is no version; kept as it is";
				return false;
			}

			// a newer layout, or any breaking number (the version's high 16 bits, which make it larger than any layout this editor writes), is kept as it is
			if (version > kWaterVersion)
			{
				*why = name + ": version " + WaterNumberWords(version) + " is newer than this editor reads (" + WaterNumberWords(kWaterVersion) + "); kept as it is";
				return false;
			}

			// each version is exactly its own size: version 1 is 172 bytes, version 2 is 188 (version 1's, then its four), version 3 is 224 (version 2's, then its
			// height, then its reserved numbers). A version 3 of 192 bytes, its height and no reserved numbers, is the one the test editor of 2026-12-04 wrote:
			// read the same (its reserved numbers 0) and written as 224, so a level saved with it keeps its water (AvPx reads both). Layout 6 is 232, layout 5's
			// and then its 8 more bytes (added 2026-12-05 for the AvP port)
			size_t const exact = version == 1 ? kWaterRecordBytes : (version == 2 ? kWaterRecordBytesV2 : (version >= 6 ? kWaterRecordBytesL6 : kWaterRecordBytesV3));
			bool const early3 = version == 3 && b.size() == kWaterRecordBytesV3Early;

			if (b.size() != exact && !early3)
			{
				*why = name + ": " + WaterNumberWords((long long)b.size()) + " bytes, where version " + WaterNumberWords(version) + " is " + WaterNumberWords((long long)exact) +
					"; kept as it is";
				return false;
			}

			WaterSurface s;

			s.xMin = WaterIntAt(b, kHeading + 4);
			s.zMin = WaterIntAt(b, kHeading + 8);
			s.xMax = WaterIntAt(b, kHeading + 12);
			s.zMax = WaterIntAt(b, kHeading + 16);
			s.y = WaterIntAt(b, kHeading + 20);
			s.textureRepeat = WaterIntAt(b, kHeading + 24);
			s.stockWater = WaterIntAt(b, kHeading + 28);

			// version 2's four, as the record holds them: AvPx holds a number past its bounds and still draws the surface, so the editor keeps it as it is
			if (version >= 2)
			{
				s.quadSize = WaterIntAt(b, kFourAt);
				s.rippleSpread = WaterIntAt(b, kFourAt + 4);
				s.rippleFade = WaterIntAt(b, kFourAt + 8);
				s.swellSpeed = WaterIntAt(b, kFourAt + 12);
				s.version2 = version == 2;
			}

			// version 3's height, kept as it is the same way (added 2026-12-04 for the AvP port), and its reserved numbers as read (2026-12-05). Layout 4
			// (added 2026-12-05 for the AvP port) is version 3's 224 bytes with the first reserved number its floor depth, kept as it is too
			if (version >= 3)
			{
				s.height = WaterIntAt(b, kFourAt + 16);
				s.version3 = version == 3;
				s.version4 = version == 4;
				s.version5 = version == 5;   // added 2026-12-05 for the AvP port

				for (size_t i = 0; i < kWaterReservedInts && !early3; i++)
				{
					s.reserved[i] = WaterIntAt(b, kFourAt + 20 + 4 * i);
				}

				if (version >= 4)
				{
					s.floorDepth = s.reserved[0];
					s.reserved[0] = 0;
				}

				// layout 5 (added 2026-12-05 for the AvP port): its shape in the next two, kept as they are too
				if (version >= 5)
				{
					s.sharpness = s.reserved[1];
					s.ringEdge = s.reserved[2];
					s.reserved[1] = 0;
					s.reserved[2] = 0;
				}

				// layout 6 (added 2026-12-05 for the AvP port): its wind and colour in the last five, then the tint's amount and the view distance in its 8 more
				// bytes, all kept as they are too (AvPx holds each within its bounds)
				if (version >= 6)
				{
					s.windDirection = s.reserved[3];
					s.windStrength = s.reserved[4];
					s.windSize = s.reserved[5];
					s.colourFlags = s.reserved[6];
					s.tintColour = s.reserved[7];
					s.tintAmount = WaterIntAt(b, kFourAt + 20 + 4 * kWaterReservedInts);
					s.viewDistance = WaterIntAt(b, kFourAt + 24 + 4 * kWaterReservedInts);
					s.version6 = true;

					for (size_t i = 3; i < kWaterReservedInts; i++)
					{
						s.reserved[i] = 0;
					}
				}
			}

			if (!WaterTextureName(b, &s.texture))
			{
				*why = name + ": its texture's field isn't printable letters ended by zeros; kept as it is";
				return false;
			}

			if (s.stockWater < 0 || s.stockWater > kWaterStockPictures)
			{
				*why = name + ": stock water " + WaterNumberWords(s.stockWater) + " is no stock picture this editor knows (1 to " + WaterNumberWords(kWaterStockPictures) +
					", or 0 for the level's own texture); kept as it is";
				return false;
			}

			if (s.stockWater != 0 && !s.texture.empty())
			{
				*why = name + ": it picks stock water " + WaterNumberWords(s.stockWater) + " and also names a texture; kept as it is";
				return false;
			}

			if (s.stockWater == 0 && s.texture.empty())
			{
				*why = name + ": its texture name is empty; kept as it is";
				return false;
			}

			if (!WaterSurface_Usable(s))
			{
				*why = name + ": x " + WaterNumberWords(s.xMin) + " to " + WaterNumberWords(s.xMax) + ", z " + WaterNumberWords(s.zMin) + " to " + WaterNumberWords(s.zMax) + ", y " + WaterNumberWords(s.y) +
					", texture repeat " + WaterNumberWords(s.textureRepeat) + " is no surface AvPx draws; kept as it is";
				return false;
			}

			*out = s;
			return true;
		}

		AvpxRecord WaterRecordMade(WaterSurface const &s)
		{
			std::vector<char> body;
			int32_t const version = WaterSurface_WrittenVersion(s);

			WaterAddInt(&body, version);
			WaterAddInt(&body, s.xMin);
			WaterAddInt(&body, s.zMin);
			WaterAddInt(&body, s.xMax);
			WaterAddInt(&body, s.zMax);
			WaterAddInt(&body, s.y);
			WaterAddInt(&body, s.textureRepeat);
			WaterAddInt(&body, s.stockWater);

			std::vector<char> field(kWaterTextureBytes, 0);   // the name, then its NUL and the zeros (Usable held it to 127 letters; a stock picture has none)

			memcpy(field.data(), s.texture.data(), s.texture.size());
			body.insert(body.end(), field.begin(), field.end());

			if (version >= 2)
			{
				WaterAddInt(&body, s.quadSize);
				WaterAddInt(&body, s.rippleSpread);
				WaterAddInt(&body, s.rippleFade);
				WaterAddInt(&body, s.swellSpeed);
			}

			if (version >= 3)
			{
				WaterAddInt(&body, s.height);

				// layout 4: the floor depth in the first reserved number's place; layout 5: the sharpness and the ring edge in the next two; layout 6: the
				// wind and the colour in the last five (added 2026-12-05 for the AvP port)
				int32_t const layout6[kWaterReservedInts] = { 0, 0, 0, s.windDirection, s.windStrength, s.windSize, s.colourFlags, s.tintColour };

				for (size_t i = 0; i < kWaterReservedInts; i++)
				{
					int32_t const own = version >= 4 && i == 0 ? s.floorDepth :
						(version >= 5 && i == 1 ? s.sharpness : (version >= 5 && i == 2 ? s.ringEdge : (version >= 6 && i >= 3 ? layout6[i] : s.reserved[i])));

					WaterAddInt(&body, own);
				}
			}

			// layout 6's 8 more bytes: the tint's amount and the view distance (added 2026-12-05 for the AvP port)
			if (version >= 6)
			{
				WaterAddInt(&body, s.tintAmount);
				WaterAddInt(&body, s.viewDistance);
			}

			return AvpxData_Record(kWater, body);
		}

		// The level's block, read as water: which of its records are surfaces (the places AvpxData_Swap fills), and the WaterRead
		struct Found
		{
			AvpxBlock block;
			std::vector<bool> isSurface;
			WaterRead read;
		};

		bool WaterFoundInLevel(std::vector<char> const &image, Found *f)
		{
			if (!AvpxData_FromImage(image, &f->block))
			{
				return false;
			}

			f->read.containers = f->block.containers;
			f->read.damaged = f->block.damaged;
			f->read.damage = f->block.damage;

			size_t waters = 0;

			for (AvpxRecord const &record : f->block.records)
			{
				bool surface = false;

				if (record.kind == kWater)
				{
					waters++;

					WaterSurface s;
					std::string words;

					if (f->read.surfaces.size() >= kWaterMostSurfaces)
					{
						f->read.kept.push_back("AVPXWATR record " + WaterNumberWords((long long)waters) + ": past the " + WaterNumberWords((long long)kWaterMostSurfaces) +
							" surfaces a level holds; kept as it is");
					}
					else if (WaterRecordRead(record, waters, &s, &words))
					{
						f->read.surfaces.push_back(s);
						surface = true;
					}
					else
					{
						f->read.kept.push_back(words);
					}
				}
				else
				{
					f->read.kept.push_back("a record named " + AvpxData_ShownKind(record.kind.c_str()) + " that this editor doesn't read; kept as it is");
				}

				f->isSurface.push_back(surface);
			}

			if (f->block.containers > 1)
			{
				f->read.kept.push_back(WaterNumberWords((long long)f->block.containers) + " AVPXDATA chunks: AvPx reads only the first");
			}

			return true;
		}
	}

	char const *WaterWords(WaterResult result)
	{
		switch (result)
		{
			case WaterResult::Done: return "done";
			case WaterResult::NothingOpen: return "no level is open";
			case WaterResult::CantRead: return "the level's AvPx data can't be read, so the editor won't change it";
			case WaterResult::TwoContainers: return "the level holds more than one AVPXDATA, so the editor won't change its water";
			case WaterResult::NotUsable: return "that is no surface AvPx draws (min below max, every number within 16,777,216, a texture repeat of 0 or 64 or more, a texture name or a stock water 1 to 5)";
			case WaterResult::TooMany: return "a level holds at most 64 water surfaces";
			case WaterResult::NotFound: return "there is no such water surface";
			case WaterResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "an unknown answer";
	}

	bool WaterSurface_Usable(WaterSurface const &s)
	{
		int32_t const numbers[5] = { s.xMin, s.zMin, s.xMax, s.zMax, s.y };

		for (int32_t const n : numbers)
		{
			if (n < -kWaterMostPlace || n > kWaterMostPlace)
			{
				return false;
			}
		}

		bool const repeatOk = s.textureRepeat == 0 || (s.textureRepeat >= kWaterShortestRepeat && s.textureRepeat <= kWaterMostPlace);
		bool const stockOk = s.stockWater >= 1 && s.stockWater <= kWaterStockPictures && s.texture.empty();
		bool const textureOk = s.stockWater == 0 && !s.texture.empty() && s.texture.size() < kWaterTextureBytes && WaterNamePrintable(s.texture);
		bool const pictureOk = stockOk || textureOk;

		return s.xMin < s.xMax && s.zMin < s.zMax && repeatOk && pictureOk;
	}

	int32_t WaterSurface_WrittenVersion(WaterSurface const &s)
	{
		if (s.version6 || s.windDirection != 0 || s.windStrength != 0 || s.windSize != 0 || s.colourFlags != 0 || s.tintColour != 0 || s.tintAmount != 0 ||
		    s.viewDistance != 0)   // added 2026-12-05 for the AvP port
		{
			return 6;
		}

		if (s.version5 || s.sharpness != 0 || s.ringEdge != 0)   // added 2026-12-05 for the AvP port
		{
			return 5;
		}

		if (s.version4 || s.floorDepth != 0)
		{
			return 4;
		}

		if (s.version3 || s.height != 0)
		{
			return 3;
		}

		return s.version2 || s.quadSize != 0 || s.rippleSpread != 0 || s.rippleFade != 0 || s.swellSpeed != 0 ? 2 : 1;
	}

	// THE WATER'S COLOUR IN USE (avpx_water.h; added 2026-12-05 for the AvP port), the game's rule step by step
	WaterColour WaterColour_InUse(int32_t flags, int32_t tint, int32_t amount)
	{
		WaterColour c;

		// 0, or boxes without SET: the defaults, the tint and its amount not read
		if ((flags & AvPxRules::kWaterColourSet) == 0)
		{
			return c;
		}

		// the three boxes (a box past SET is left out)
		c.picture = (flags & AvPxRules::kWaterColourFromPicture) != 0;
		c.behind = (flags & AvPxRules::kWaterColourFromBehind) != 0;
		c.tint = (flags & AvPxRules::kWaterColourFromTint) != 0;

		// the tint, 0x00RRGGBB; a top byte that isn't 0 is the default tint
		if (((uint32_t)tint >> 24) == 0)
		{
			c.red = (tint >> 16) & 0xFF;
			c.green = (tint >> 8) & 0xFF;
			c.blue = tint & 0xFF;
		}

		// its amount, held from 0 to 100
		c.amount = amount < 0 ? 0 : (amount > AvPxRules::kWaterMostTintAmount ? AvPxRules::kWaterMostTintAmount : amount);
		return c;
	}

	void WaterColour_Kept(WaterColour const &colour, int32_t *flags, int32_t *tint, int32_t *amount)
	{
		auto const held = [](int32_t value, int32_t most)
		{
			return value < 0 ? 0 : (value > most ? most : value);
		};
		WaterColour c = colour;

		c.red = held(c.red, 255);
		c.green = held(c.green, 255);
		c.blue = held(c.blue, 255);
		c.amount = held(c.amount, AvPxRules::kWaterMostTintAmount);

		// the defaults are kept as 0, so a surface at them is written as the oldest layout that holds the rest
		if (WaterColour_Same(c, WaterColour()))
		{
			*flags = 0;
			*tint = 0;
			*amount = 0;
			return;
		}

		*flags = AvPxRules::kWaterColourSet | (c.picture ? AvPxRules::kWaterColourFromPicture : 0) | (c.behind ? AvPxRules::kWaterColourFromBehind : 0) |
			(c.tint ? AvPxRules::kWaterColourFromTint : 0);
		*tint = (c.red << 16) | (c.green << 8) | c.blue;
		*amount = c.amount;
	}

	bool WaterColour_Same(WaterColour const &a, WaterColour const &b)
	{
		return a.picture == b.picture && a.behind == b.behind && a.tint == b.tint && a.red == b.red && a.green == b.green && a.blue == b.blue && a.amount == b.amount;
	}

	bool WaterSurfaces_FromImage(std::vector<char> const &image, WaterRead *out)
	{
		Found f;

		*out = WaterRead();

		if (!WaterFoundInLevel(image, &f))
		{
			return false;
		}

		*out = f.read;
		return true;
	}

	WaterResult WaterSurfaces_ToImage(std::vector<char> const &image, std::vector<WaterSurface> const &surfaces, std::vector<char> *out, std::string *why)
	{
		Found f;

		why->clear();

		if (!WaterFoundInLevel(image, &f))
		{
			*why = AvpxDataWords(AvpxDataResult::CantRead);
			return WaterResult::CantRead;
		}

		if (f.read.damaged)
		{
			*why = f.read.damage;
			return WaterResult::CantRead;
		}

		if (f.read.containers > 1)
		{
			return WaterResult::TwoContainers;
		}

		if (surfaces.size() > kWaterMostSurfaces)
		{
			return WaterResult::TooMany;
		}

		std::vector<AvpxRecord> fresh;

		for (WaterSurface const &s : surfaces)
		{
			if (!WaterSurface_Usable(s))
			{
				return WaterResult::NotUsable;
			}

			fresh.push_back(WaterRecordMade(s));
		}

		std::vector<AvpxRecord> const records = AvpxData_Swap(f.block.records, f.isSurface, fresh);
		AvpxDataResult const built = AvpxData_ToImage(image, records, out, why);

		switch (built)
		{
			case AvpxDataResult::Done: return WaterResult::Done;
			case AvpxDataResult::TwoContainers: return WaterResult::TwoContainers;
			default: return WaterResult::CantRead;
		}
	}
}
