// See avpx_water_taps.h: the water sources and drains as BYTES, with no level open (the open level's read and write are avpx_water_taps_level.cpp). Written
// 2026-12-27 for AVP_OpenInteng, after the waterfall's avpx_waterfall.cpp. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_water_taps.h"

#include <limits.h>
#include <stdint.h>
#include <string.h>

#include "avpx_data.h"

namespace host
{
	namespace
	{
		size_t const kHeading = 12;   // an AVPXDATA record's heading: its 8 letters and its size

		std::string ItemWords(size_t seen)
		{
			return std::string(WaterTapRecord::kRecordName) + " item " + std::to_string((unsigned long long)seen);
		}

		// The level's block, read as water taps: which of its records are the editable taps (the places AvpxData_Swap fills), which taps of the level the game takes
		// are kept unchanged (a newer layout), and the WaterTapsRead
		struct Found
		{
			AvpxBlock block;
			std::vector<bool> isTap;          // one for each record: an editable tap's place
			std::vector<bool> levelEditable;  // one for each tap of read.level: true for a layout-1 tap (in read.taps), false for a newer layout kept
			WaterTapsRead read;
		};

		bool TapsFoundInLevel(std::vector<char> const &image, Found *f)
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
				bool editable = false;

				// another kind (the water, the rain, the waterfalls) is its own code's: kept in its place, and not named here
				if (record.kind == WaterTapRecord::kRecordName)
				{
					seen++;

					if (record.bytes.size() < kHeading || record.bytes.size() - kHeading > (size_t)INT_MAX)
					{
						f->read.kept.push_back(ItemWords(seen) + ": its record's size can't be an item's; kept as it is");
					}
					else
					{
						unsigned char const *const body = (unsigned char const *)record.bytes.data() + kHeading;
						int const bytes = (int)(record.bytes.size() - kHeading);
						std::string why;

						// the game's own reader and the level's rules, in the file's order, as the game takes them
						if (WaterTapRecord::Take(&f->read.level, body, bytes, &why))
						{
							// Take read the version, so the body holds its 4 bytes: its layout is its low 16 bits
							int const layout = WaterTapRecord::NumberAt(body, 0) & 0xFFFF;

							if (layout == WaterTapRecord::kLayout)
							{
								f->read.taps.push_back(f->read.level.taps.back());
								editable = true;
							}
							else
							{
								f->read.kept.push_back(ItemWords(seen) + ": layout " + std::to_string(layout) + " is newer than this editor writes (" +
									std::to_string(WaterTapRecord::kLayout) + "); kept as it is, and not editable here");
							}

							f->levelEditable.push_back(editable);
						}
						else
						{
							f->read.kept.push_back(ItemWords(seen) + ": " + why + "; kept as it is");

							// its id, when it is long enough to hold one: a new tap never takes it, since this item can be taken later (another one gone)
							if (bytes >= WaterTapRecord::kIdAt + 4)
							{
								f->read.keptIds.push_back(WaterTapRecord::NumberAt(body, WaterTapRecord::kIdAt));
							}
						}
					}
				}

				f->isTap.push_back(editable);
			}

			if (f->block.containers > 1)
			{
				f->read.kept.push_back(std::to_string((unsigned long long)f->block.containers) + " AVPXDATA chunks: AvPx reads only the first");
			}

			return true;
		}

		// One tap joined to a level's list, as Take does once its rules are kept
		void JoinLevel(WaterTapRecord::Level *level, WaterTapRecord::Tap const &tap)
		{
			level->taps.push_back(tap);
			level->sources += tap.kind == WaterTapRecord::kSource ? 1 : 0;
			level->drains += tap.kind == WaterTapRecord::kDrain ? 1 : 0;
		}

		// The rules a list to be written keeps: each tap the record's own (WhyNot), and all of them together, beside the taps kept unchanged that the game takes,
		// the level's (WhyNotIn: the caps, one id a tap). The order does not change the answer: every one of them must keep them. "" when it keeps them all
		std::string WhyNotList(Found const &f, std::vector<WaterTapRecord::Tap> const &taps)
		{
			WaterTapRecord::Level level;

			for (size_t i = 0; i < f.read.level.taps.size() && i < f.levelEditable.size(); i++)
			{
				if (!f.levelEditable[i])
				{
					JoinLevel(&level, f.read.level.taps[i]);
				}
			}

			for (size_t i = 0; i < taps.size(); i++)
			{
				std::string why = WaterTapRecord::WhyNot(taps[i]);

				if (why.empty())
				{
					why = WaterTapRecord::WhyNotIn(level, taps[i]);
				}

				if (!why.empty())
				{
					return "water tap " + std::to_string((unsigned long long)(i + 1)) + " of the list: " + why;
				}

				JoinLevel(&level, taps[i]);
			}

			return std::string();
		}

		// The same tap as the game takes it: every field the record keeps (a drain keeps no turn)
		bool SameTap(WaterTapRecord::Tap const &a, WaterTapRecord::Tap const &b)
		{
			bool const turnSame = a.kind != WaterTapRecord::kSource || memcmp(a.turn, b.turn, sizeof(a.turn)) == 0;

			return a.id == b.id && a.kind == b.kind && a.shape == b.shape && a.place[0] == b.place[0] && a.place[1] == b.place[1] && a.place[2] == b.place[2] &&
				a.across == b.across && a.along == b.along && turnSame && a.flow == b.flow && a.onAtStart == b.onAtStart && a.name == b.name;
		}

		// AS THE GAME WILL READ IT (the review of 2026-12-27): the level as written, read back the game's way (its packed taps opened in place, each item
		// taken in order by Take). An item kept because the game refused it (a second id, one past a cap) can be taken once the list around it changes, and then
		// push one of the list's out: the game would never pour from a tap the screen shows. "" when the game takes every tap of the list as it is, else the words
		std::string ListLostByTheGame(std::vector<char> const &made, std::vector<WaterTapRecord::Tap> const &taps)
		{
			Found back;

			if (!TapsFoundInLevel(made, &back))
			{
				return "the level as written can't be read back";
			}

			for (WaterTapRecord::Tap const &tap : taps)
			{
				bool taken = false;

				for (WaterTapRecord::Tap const &one : back.read.level.taps)
				{
					taken = taken || SameTap(one, tap);
				}

				if (!taken)
				{
					std::string words;

					for (std::string const &kept : back.read.kept)
					{
						words += (words.empty() ? "" : "; ") + kept;
					}

					return "the game would leave out water tap " + std::to_string(tap.id) + " as the level would be written" + (words.empty() ? std::string() : " (" + words + ")");
				}
			}

			return std::string();
		}

		AvpxRecord TapRecordMade(WaterTapRecord::Tap const &tap)
		{
			std::vector<char> body((size_t)WaterTapRecord::kBodyBytes, 0);
			std::string why;

			// the list was held to WhyNot first (WhyNotList), so the writer takes it; were it to refuse, it would leave the body all zeros, which no reader takes
			WaterTapRecord::Write(tap, (unsigned char *)body.data(), &why);
			return AvpxData_Record(WaterTapRecord::kRecordName, body);
		}
	}

	char const *WaterTapsWords(WaterTapsResult result)
	{
		switch (result)
		{
			case WaterTapsResult::Done: return "done";
			case WaterTapsResult::NothingOpen: return "no level is open";
			case WaterTapsResult::CantRead: return "the level's AvPx data can't be read, so the editor won't change it";
			case WaterTapsResult::TwoContainers: return "the level holds more than one AVPXDATA, so the editor won't change its water sources and drains";
			case WaterTapsResult::Refused: return "that is no water source or drain AvPx reads";
			case WaterTapsResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "an unknown answer";
	}

	bool WaterTaps_FromImage(std::vector<char> const &image, WaterTapsRead *out)
	{
		Found f;

		*out = WaterTapsRead();

		if (!TapsFoundInLevel(image, &f))
		{
			return false;
		}

		*out = f.read;
		return true;
	}

	WaterTapsResult WaterTaps_ToImage(std::vector<char> const &image, std::vector<WaterTapRecord::Tap> const &taps, std::vector<char> *out, std::string *why)
	{
		Found f;

		why->clear();

		if (!TapsFoundInLevel(image, &f))
		{
			*why = AvpxDataWords(AvpxDataResult::CantRead);
			return WaterTapsResult::CantRead;
		}

		if (f.read.damaged)
		{
			*why = f.read.damage;
			return WaterTapsResult::CantRead;
		}

		if (f.read.containers > 1)
		{
			*why = WaterTapsWords(WaterTapsResult::TwoContainers);
			return WaterTapsResult::TwoContainers;
		}

		std::string const no = WhyNotList(f, taps);

		if (!no.empty())
		{
			*why = no;
			return WaterTapsResult::Refused;
		}

		std::vector<AvpxRecord> fresh;

		for (WaterTapRecord::Tap const &one : taps)
		{
			fresh.push_back(TapRecordMade(one));
		}

		std::vector<AvpxRecord> const records = AvpxData_Swap(f.block.records, f.isTap, fresh);
		std::vector<char> made;

		switch (AvpxData_ToImage(image, records, &made, why))
		{
			case AvpxDataResult::Done: break;
			case AvpxDataResult::TwoContainers: return WaterTapsResult::TwoContainers;
			default: return WaterTapsResult::CantRead;
		}

		std::string const lost = ListLostByTheGame(made, taps);

		if (!lost.empty())
		{
			*why = lost;
			return WaterTapsResult::Refused;
		}

		*out = made;
		return WaterTapsResult::Done;
	}

	int32_t WaterTaps_NextId(WaterTapsRead const &read)
	{
		int32_t highest = 0;

		for (WaterTapRecord::Tap const &tap : read.level.taps)
		{
			highest = tap.id > highest ? tap.id : highest;
		}

		for (int32_t const id : read.keptIds)
		{
			highest = id > highest ? id : highest;
		}

		return highest >= INT32_MAX ? 0 : highest + 1;
	}

	std::string WaterTaps_WhyNotNew(WaterTapsRead const &read, WaterTapRecord::Tap const &tap)
	{
		std::string const own = WaterTapRecord::WhyNot(tap);

		return own.empty() ? WaterTapRecord::WhyNotIn(read.level, tap) : own;
	}

	std::string WaterTaps_WhyNotEdit(WaterTapsRead const &read, WaterTapRecord::Tap const &tap)
	{
		std::string const own = WaterTapRecord::WhyNot(tap);

		if (!own.empty())
		{
			return own;
		}

		WaterTapRecord::Level others;

		for (WaterTapRecord::Tap const &one : read.level.taps)
		{
			if (one.id != tap.id)
			{
				JoinLevel(&others, one);
			}
		}

		return WaterTapRecord::WhyNotIn(others, tap);
	}
}
