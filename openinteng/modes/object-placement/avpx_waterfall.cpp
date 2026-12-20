// See avpx_waterfall.h: the waterfalls as BYTES, with no level open (the open level's read and write are avpx_waterfall_level.cpp). Written 2026-11-29 by Melanikus
// (Dietrich) for AVP_OpenInteng, after Drake's avpx_water.cpp of the same day (its reader's words and checks). AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "avpx_waterfall.h"

#include <string.h>

#include "avpx_data.h"

namespace host
{
	namespace
	{
		char const kFall[] = "AVPXFALL";
		size_t const kHeading = 12;
		size_t const kNumbers = 13;                                   // the version and the twelve after it
		size_t const kTextureAt = kHeading + kNumbers * 4;           // the texture's field, after the heading and the thirteen numbers

		std::string FallNumberWords(long long value)
		{
			return std::to_string(value);
		}

		int32_t FallIntAt(std::vector<char> const &bytes, size_t at)
		{
			int32_t value;

			memcpy(&value, bytes.data() + at, sizeof(value));
			return value;
		}

		void FallAddInt(std::vector<char> *bytes, int32_t value)
		{
			char raw[sizeof(value)];

			memcpy(raw, &value, sizeof(value));
			bytes->insert(bytes->end(), raw, raw + sizeof(raw));
		}

		bool FallNamePrintable(std::string const &text)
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

		// The texture's field as a name: the letters before its first NUL, 0 to 127 of them, all printable, and every byte after that NUL a zero (a field of zeros is
		// the empty name a stock picture has). False when it isn't
		bool FallTextureName(std::vector<char> const &bytes, std::string *name)
		{
			char const *const field = bytes.data() + kTextureAt;
			char const *const nul = (char const *)memchr(field, 0, kWaterfallTextureBytes);

			if (!nul)
			{
				return false;
			}

			for (char const *p = nul; p < field + kWaterfallTextureBytes; p++)
			{
				if (*p != 0)
				{
					return false;
				}
			}

			name->assign(field, (size_t)(nul - field));
			return FallNamePrintable(*name);
		}

		// One AVPXFALL record as a waterfall, or the words for why the editor keeps it as it is
		bool FallRecordRead(AvpxRecord const &record, size_t number, Waterfall *out, std::string *why)
		{
			std::vector<char> const &b = record.bytes;
			std::string const name = "AVPXFALL record " + FallNumberWords((long long)number);

			if (b.size() < kHeading + 4)
			{
				*why = name + ": too short to hold its version; kept as it is";
				return false;
			}

			int32_t const version = FallIntAt(b, kHeading);

			if (version < 1)
			{
				*why = name + ": version " + FallNumberWords(version) + " is no version; kept as it is";
				return false;
			}

			if (version > kWaterfallVersion)
			{
				*why = name + ": version " + FallNumberWords(version) + " is newer than this editor reads (" + FallNumberWords(kWaterfallVersion) + "); kept as it is";
				return false;
			}

			if (b.size() != kWaterfallRecordBytes)
			{
				*why = name + ": " + FallNumberWords((long long)b.size()) + " bytes, where version 1 is " + FallNumberWords((long long)kWaterfallRecordBytes) + "; kept as it is";
				return false;
			}

			Waterfall f;
			int32_t *const fields[12] = { &f.along, &f.lipFrom, &f.lipTo, &f.lipAt, &f.topY, &f.bottomY, &f.pours, &f.scroll, &f.alpha, &f.spray, &f.textureRepeat,
				&f.stockWater };

			for (size_t k = 0; k < 12; k++)
			{
				*fields[k] = FallIntAt(b, kHeading + 4 + 4 * k);
			}

			if (!FallTextureName(b, &f.texture))
			{
				*why = name + ": its texture's field isn't printable letters ended by zeros; kept as it is";
				return false;
			}

			if (!Waterfall_Usable(f))
			{
				*why = name + ": along " + FallNumberWords(f.along) + ", lip " + FallNumberWords(f.lipFrom) + " to " + FallNumberWords(f.lipTo) + " at " + FallNumberWords(f.lipAt) +
					", y " + FallNumberWords(f.topY) + " to " + FallNumberWords(f.bottomY) + ", pours " + FallNumberWords(f.pours) + ", scroll " + FallNumberWords(f.scroll) +
					", alpha " + FallNumberWords(f.alpha) + ", spray " + FallNumberWords(f.spray) + ", repeat " + FallNumberWords(f.textureRepeat) + ", stock " +
					FallNumberWords(f.stockWater) + " is no waterfall AvPx reads; kept as it is";
				return false;
			}

			*out = f;
			return true;
		}

		AvpxRecord FallRecordMade(Waterfall const &f)
		{
			std::vector<char> body;
			int32_t const numbers[kNumbers] = { kWaterfallVersion, f.along, f.lipFrom, f.lipTo, f.lipAt, f.topY, f.bottomY, f.pours, f.scroll, f.alpha, f.spray,
				f.textureRepeat, f.stockWater };

			for (int32_t const n : numbers)
			{
				FallAddInt(&body, n);
			}

			std::vector<char> field(kWaterfallTextureBytes, 0);   // the name, then its NUL and the zeros (Usable held it to 127 letters; a stock picture has none)

			memcpy(field.data(), f.texture.data(), f.texture.size());
			body.insert(body.end(), field.begin(), field.end());
			return AvpxData_Record(kFall, body);
		}

		// The level's block, read as waterfalls: which of its records are waterfalls (the places AvpxData_Swap fills), and the WaterfallRead
		struct Found
		{
			AvpxBlock block;
			std::vector<bool> isFall;
			WaterfallRead read;
		};

		bool FallFoundInLevel(std::vector<char> const &image, Found *f)
		{
			if (!AvpxData_FromImage(image, &f->block))
			{
				return false;
			}

			f->read.containers = f->block.containers;
			f->read.damaged = f->block.damaged;
			f->read.damage = f->block.damage;

			size_t seen = 0;

			for (AvpxRecord const &record : f->block.records)
			{
				bool fall = false;

				// another kind (the water, the rain) is its own code's: kept in its place, and not named here (the water's own read names what it keeps)
				if (record.kind == kFall)
				{
					seen++;

					Waterfall one;
					std::string words;

					if (f->read.falls.size() >= kWaterfallMost)
					{
						f->read.kept.push_back("AVPXFALL record " + FallNumberWords((long long)seen) + ": past the " + FallNumberWords((long long)kWaterfallMost) +
							" waterfalls a level holds; kept as it is");
					}
					else if (FallRecordRead(record, seen, &one, &words))
					{
						f->read.falls.push_back(one);
						fall = true;
					}
					else
					{
						f->read.kept.push_back(words);
					}
				}

				f->isFall.push_back(fall);
			}

			if (f->block.containers > 1)
			{
				f->read.kept.push_back(FallNumberWords((long long)f->block.containers) + " AVPXDATA chunks: AvPx reads only the first");
			}

			return true;
		}
	}

	char const *WaterfallWords(WaterfallResult result)
	{
		switch (result)
		{
			case WaterfallResult::Done: return "done";
			case WaterfallResult::NothingOpen: return "no level is open";
			case WaterfallResult::CantRead: return "the level's AvPx data can't be read, so the editor won't change it";
			case WaterfallResult::TwoContainers: return "the level holds more than one AVPXDATA, so the editor won't change its waterfalls";
			case WaterfallResult::NotUsable: return "that is no waterfall AvPx reads (a lip from below its end, a top above its bottom, every place within 16,777,216, a scroll up to 100,000, a picture)";
			case WaterfallResult::TooMany: return "a level holds at most 16 waterfalls";
			case WaterfallResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "an unknown answer";
	}

	bool Waterfall_Usable(Waterfall const &f)
	{
		int32_t const places[5] = { f.lipFrom, f.lipTo, f.lipAt, f.topY, f.bottomY };

		for (int32_t const n : places)
		{
			if (n < -kWaterfallMostPlace || n > kWaterfallMostPlace)
			{
				return false;
			}
		}

		bool const shapeOk = (f.along == 0 || f.along == 1) && f.lipFrom < f.lipTo && f.topY < f.bottomY && (f.pours == 1 || f.pours == -1);
		bool const lookOk = f.scroll >= 0 && f.scroll <= kWaterfallMostScroll && f.alpha >= 0 && f.alpha <= 255 && (f.spray == 0 || f.spray == 1);
		bool const repeatOk = f.textureRepeat == 0 || (f.textureRepeat >= kWaterfallShortestRepeat && f.textureRepeat <= kWaterfallMostPlace);
		bool const stockOk = f.stockWater >= 1 && f.stockWater <= kWaterfallStockPictures && f.texture.empty();
		bool const textureOk = f.stockWater == 0 && !f.texture.empty() && f.texture.size() < kWaterfallTextureBytes && FallNamePrintable(f.texture);

		return shapeOk && lookOk && repeatOk && (stockOk || textureOk);
	}

	bool Waterfalls_FromImage(std::vector<char> const &image, WaterfallRead *out)
	{
		Found f;

		*out = WaterfallRead();

		if (!FallFoundInLevel(image, &f))
		{
			return false;
		}

		*out = f.read;
		return true;
	}

	WaterfallResult Waterfalls_ToImage(std::vector<char> const &image, std::vector<Waterfall> const &falls, std::vector<char> *out, std::string *why)
	{
		Found f;

		why->clear();

		if (!FallFoundInLevel(image, &f))
		{
			*why = AvpxDataWords(AvpxDataResult::CantRead);
			return WaterfallResult::CantRead;
		}

		if (f.read.damaged)
		{
			*why = f.read.damage;
			return WaterfallResult::CantRead;
		}

		if (f.read.containers > 1)
		{
			return WaterfallResult::TwoContainers;
		}

		if (falls.size() > kWaterfallMost)
		{
			return WaterfallResult::TooMany;
		}

		std::vector<AvpxRecord> fresh;

		for (Waterfall const &one : falls)
		{
			if (!Waterfall_Usable(one))
			{
				return WaterfallResult::NotUsable;
			}

			fresh.push_back(FallRecordMade(one));
		}

		std::vector<AvpxRecord> const records = AvpxData_Swap(f.block.records, f.isFall, fresh);
		AvpxDataResult const built = AvpxData_ToImage(image, records, out, why);

		switch (built)
		{
			case AvpxDataResult::Done: return WaterfallResult::Done;
			case AvpxDataResult::TwoContainers: return WaterfallResult::TwoContainers;
			default: return WaterfallResult::CantRead;
		}
	}
}
