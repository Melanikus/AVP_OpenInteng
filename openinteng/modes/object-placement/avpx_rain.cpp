// See avpx_rain.h: the rain modules as BYTES, with no level open (the open level's read and write are avpx_rain_level.cpp). Written 2026-11-29 by Melanikus
// (Drake), on avpx_water.cpp's pattern, for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Modified 2026-12-01 by Melanikus (Vasquez) for AVP_OpenInteng: AVPXRAIN version 3, each room's wind, read and written (avpx_rain.h); a version 3 wind AvPx rains
// straight down is kept unread and its module left as it is (RainRead::newer, Frost's answer of 12-01). The record the game takes for each room (RainModules_Taken)
// and Wind on every rain room... on the records alone (RainModules_Wind): Frost's NIT 1 on acce9e99, Bishop's order of 12-01.

#include "avpx_rain.h"

#include <string.h>

#include <map>
#include <set>

#include "avpx_data.h"

namespace host
{
	namespace
	{
		char const kRain[] = "AVPXRAIN";
		size_t const kRainHeading = 12;
		size_t const kRainNameAt = kRainHeading + 2 * 4;   // the name's field, after the heading, the version and the number

		std::string RainNumberWords(long long value)
		{
			return std::to_string(value);
		}

		int32_t RainIntAt(std::vector<char> const &bytes, size_t at)
		{
			int32_t value;

			memcpy(&value, bytes.data() + at, sizeof(value));
			return value;
		}

		void RainAddInt(std::vector<char> *bytes, int32_t value)
		{
			char raw[sizeof(value)];

			memcpy(raw, &value, sizeof(value));
			bytes->insert(bytes->end(), raw, raw + sizeof(raw));
		}

		bool RainNamePrintable(std::string const &text)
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

		// The name's field as a name: the letters before its first NUL, all printable, and every byte after that NUL a zero. False when it isn't
		bool RainFieldName(std::vector<char> const &bytes, std::string *name)
		{
			char const *const field = bytes.data() + kRainNameAt;
			char const *const nul = (char const *)memchr(field, 0, kRainNameBytes);

			if (!nul)
			{
				return false;
			}

			for (char const *p = nul; p < field + kRainNameBytes; p++)
			{
				if (*p != 0)
				{
					return false;
				}
			}

			name->assign(field, (size_t)(nul - field));
			return RainNamePrintable(*name);
		}

		// Whether a wind is one AvPx rains as it is: a direction of 0 to 359 and a lean of 0 to 30
		bool RainWindReal(int32_t direction, int32_t lean)
		{
			return direction >= 0 && direction <= kRainMostDirection && lean >= 0 && lean <= kRainMostLean;
		}

		// One AVPXRAIN record as a module, or the words for why the editor keeps it as it is. *heldBack (with the module in *out): a record kept unread whose
		// module it names all the same (a version 3 wind AvPx rains straight down), so the editor leaves that module's rain as it is
		bool RainRecordRead(AvpxRecord const &record, size_t number, RainModule *out, std::string *why, bool *heldBack)
		{
			*heldBack = false;

			std::vector<char> const &b = record.bytes;
			std::string const name = "AVPXRAIN record " + RainNumberWords((long long)number);

			if (b.size() < kRainHeading + 4)
			{
				*why = name + ": too short to hold its version; kept as it is";
				return false;
			}

			int32_t const version = RainIntAt(b, kRainHeading);

			if (version < 1)
			{
				*why = name + ": version " + RainNumberWords(version) + " is no version; kept as it is";
				return false;
			}

			if (version > kRainVersion)
			{
				*why = name + ": version " + RainNumberWords(version) + " is newer than this editor reads (" + RainNumberWords(kRainVersion) + "); kept as it is";
				return false;
			}

			size_t const size = version == 1 ? kRainV1RecordBytes : (version == 2 ? kRainRecordBytes : kRainV3RecordBytes);

			if (b.size() != size)
			{
				*why = name + ": " + RainNumberWords((long long)b.size()) + " bytes, where version " + RainNumberWords(version) + " is " + RainNumberWords((long long)size) +
					"; kept as it is";
				return false;
			}

			RainModule m;

			m.index = RainIntAt(b, kRainHeading + 4);

			if (!RainFieldName(b, &m.name))
			{
				*why = name + ": its name's field isn't printable letters ended by zeros; kept as it is";
				return false;
			}

			// THE INTENSITY: version 1 has none, and AvPx gives it today's light rain; version 2's, after the name. Below the least AvPx leaves the record out, so it
			// is kept as it is; above the most AvPx holds it to the most, and so is it shown here
			if (version >= 2)
			{
				int32_t const intensity = RainIntAt(b, kRainNameAt + kRainNameBytes);

				if (intensity < kRainLeastIntensity)
				{
					*why = name + ": an intensity of " + RainNumberWords(intensity) + " hundredths of a drop per 100 square metres is no rain; kept as it is";
					return false;
				}

				m.intensity = intensity > kRainMostIntensity ? kRainMostIntensity : intensity;
			}

			if (!RainModule_Usable(m))
			{
				*why = name + ": module number " + RainNumberWords(m.index) + (m.name.empty() ? " with no name" : "") + " is no module a record can name; kept as it is";
				return false;
			}

			// THE WIND: versions 1 and 2 have none of their own (m keeps kRainNoWind: AvPx's own drift); version 3's, after the intensity. A direction or a
			// lean past 0-359 and 0-30 AvPx rains straight down (Tao 3): the editor keeps that record unread, as it is, and leaves its module's rain as it is,
			// so it never writes it again another way without a word
			if (version >= 3)
			{
				int32_t const direction = RainIntAt(b, kRainRecordBytes), lean = RainIntAt(b, kRainRecordBytes + 4);

				if (!RainWindReal(direction, lean))
				{
					*why = name + ": a wind toward " + RainNumberWords(direction) + " degrees, leaning " + RainNumberWords(lean) + ", isn't 0 to " +
						RainNumberWords(kRainMostDirection) + " and 0 to " + RainNumberWords(kRainMostLean) + " (AvPx rains it straight down); kept as it is, " +
						"its module's rain left as it is";
					*out = m;
					*heldBack = true;
					return false;
				}

				m.windDirection = direction;
				m.windLean = lean;
			}

			*out = m;
			return true;
		}

		// A NEWER RECORD'S MODULE (version 3, AvP #329's wind per room, or later): its number and its name, at version 1's places, when it holds them
		// (at least version 1's 84 bytes; HOSTILE BYTES, Tao 3: nothing is read past the record) and they can name a module. The record itself is kept
		// byte for byte, as every record the editor can't read
		bool RainRecordNewerModule(AvpxRecord const &record, RainModule *out)
		{
			std::vector<char> const &b = record.bytes;

			if (b.size() < kRainV1RecordBytes || RainIntAt(b, kRainHeading) <= kRainVersion)
			{
				return false;
			}

			RainModule m;

			m.index = RainIntAt(b, kRainHeading + 4);

			if (!RainFieldName(b, &m.name) || !RainModule_Usable(m))
			{
				return false;
			}

			*out = m;
			return true;
		}

		AvpxRecord RainRecordMade(RainModule const &m)
		{
			std::vector<char> body;
			bool const windOfItsOwn = m.windLean != kRainNoWind;   // a room with none stays version 2, so AvPx gives it its own drift as it always did

			RainAddInt(&body, windOfItsOwn ? kRainVersion : kRainNoWindVersion);
			RainAddInt(&body, m.index);

			std::vector<char> field(kRainNameBytes, 0);   // the name, then its NUL and the zeros (Usable held it to 63 letters)

			memcpy(field.data(), m.name.data(), m.name.size());
			body.insert(body.end(), field.begin(), field.end());
			RainAddInt(&body, m.intensity);   // version 2: the intensity, after the name (Usable held it to its range)

			if (windOfItsOwn)
			{
				RainAddInt(&body, m.windDirection);   // version 3: the way it blows toward, then its lean (Usable held them to 0-359 and 0-30)
				RainAddInt(&body, m.windLean);
			}

			return AvpxData_Record(kRain, body);
		}

		// The level's block, read as rain: which of its records are rain modules (the places AvpxData_Swap fills), and the RainRead
		struct RainFound
		{
			AvpxBlock block;
			std::vector<bool> isRain;
			RainRead read;
		};

		bool RainFoundInLevel(std::vector<char> const &image, RainFound *f)
		{
			if (!AvpxData_FromImage(image, &f->block))
			{
				return false;
			}

			f->read.containers = f->block.containers;
			f->read.damaged = f->block.damaged;
			f->read.damage = f->block.damage;

			size_t rains = 0;

			for (AvpxRecord const &record : f->block.records)
			{
				bool rain = false;

				if (record.kind == kRain)
				{
					rains++;

					RainModule m;
					std::string words;
					bool heldBack = false;

					if (rains > kRainMostRecords)
					{
						f->read.kept.push_back("AVPXRAIN record " + RainNumberWords((long long)rains) + ": past the " + RainNumberWords((long long)kRainMostRecords) +
							" records AvPx reads; kept as it is");
					}
					else if (RainRecordRead(record, rains, &m, &words, &heldBack))
					{
						// Every record that reads, a second one for a number already read too: AvPx takes, for each number, the first whose name is its
						// module's (Vasquez's NIT 2 on 95d5c33a: a stale name first, the live one second, rains in the live module), and only the open level
						// knows the names, so RainModules_SetPicked keeps that one when it writes, and the others of that number go
						f->read.modules.push_back(m);

						RainAsAvPx kept;

						kept.module = m;
						f->read.asAvPx.push_back(kept);   // a record AvPx keeps, as read
						rain = true;
					}
					else
					{
						f->read.kept.push_back(words);

						RainModule newer;

						if (heldBack)
						{
							RainAsAvPx straightDown;

							straightDown.module = m;
							straightDown.module.windDirection = 0;   // as AvPx rains it (avpx_data_rules.cpp RainRecordWhy: its wind held, straight down)
							straightDown.module.windLean = 0;
							straightDown.heldBack = true;
							f->read.asAvPx.push_back(straightDown);
							f->read.newer.push_back(m);   // a version 3 wind AvPx rains straight down: the editor leaves this module's rain as it is (RainModules_Pick)
						}
						else if (RainRecordNewerModule(record, &newer))
						{
							f->read.newer.push_back(newer);   // a newer version than the editor reads: it leaves this module's rain as it is (RainModules_Pick)
						}
					}
				}

				f->isRain.push_back(rain);
			}

			if (f->block.containers > 1)
			{
				f->read.kept.push_back(RainNumberWords((long long)f->block.containers) + " AVPXDATA chunks: AvPx reads only the first");
			}

			return true;
		}
	}

	char const *RainWords(RainResult result)
	{
		switch (result)
		{
			case RainResult::Done: return "done";
			case RainResult::NothingOpen: return "no level is open";
			case RainResult::CantRead: return "the level's AvPx data can't be read, so the editor won't change it";
			case RainResult::TwoContainers: return "the level holds more than one AVPXDATA, so the editor won't change its rain";
			case RainResult::NotUsable: return "a module's number or name can't be put in a rain record (a number from 0 to 65535, a name of 1 to 63 printable letters, an intensity of 0.01 to 1000 drops per 100 square metres, a wind toward 0 to 359 degrees leaning 0 to 30 or none of its own, one record a module)";
			case RainResult::TooMany: return "a level holds at most 1024 rain modules";
			case RainResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "an unknown answer";
	}

	bool RainModule_Usable(RainModule const &m)
	{
		// the wind: one AvPx rains as it is, or none of its own said one way (direction 0), so two rooms the same are written the same
		bool const wind = RainWindReal(m.windDirection, m.windLean) || (m.windLean == kRainNoWind && m.windDirection == 0);

		return m.index >= 0 && m.index <= kRainMostIndex && !m.name.empty() && m.name.size() < kRainNameBytes && RainNamePrintable(m.name) &&
			m.intensity >= kRainLeastIntensity && m.intensity <= kRainMostIntensity && wind;
	}

	bool RainModules_Has(std::vector<RainModule> const &modules, RainModule const &module)
	{
		for (RainModule const &m : modules)
		{
			if (m.index == module.index && m.name == module.name)
			{
				return true;
			}
		}

		return false;
	}

	std::vector<RainModule> RainModules_Pick(RainRead const &read, std::map<int32_t, std::string> const &liveNames, std::vector<RainModule> const &picked, bool add,
	                                         RainAsk const &asked, size_t *changed, size_t *leftAsTheyAre)
	{
		*changed = 0;
		*leftAsTheyAre = 0;

		// ONE RECORD A NUMBER, as AvPx takes them (Vasquez's NIT 2 on 95d5c33a): of a number's records, the first whose name is its module's name now, else
		// the first of them. The others of that number go with this write
		std::vector<RainModule> modules;

		for (size_t a = 0; a < read.modules.size(); a++)
		{
			bool taken = false;

			for (RainModule const &k : modules)
			{
				taken = taken || k.index == read.modules[a].index;
			}

			if (taken)
			{
				continue;
			}

			size_t keep = a;
			// auto, not the map's const_iterator spelled out: Snyk Code's parser (CLI v1.1308.3) refuses that whole file (FAILED_PARSING), as it did
			// npc_grid_rooms.h's (memory: the same family)
			auto const live = liveNames.find(read.modules[a].index);

			for (size_t b = a; live != liveNames.end() && b < read.modules.size(); b++)
			{
				if (read.modules[b].index == read.modules[a].index && read.modules[b].name == live->second)
				{
					keep = b;
					break;
				}
			}

			modules.push_back(read.modules[keep]);
		}

		for (RainModule const &one : picked)
		{
			// A RECORD THE EDITOR DOESN'T READ names this number (RainRead::newer): left as it is, neither ticked nor unticked, and counted for the words
			bool newer = false;

			for (RainModule const &w : read.newer)
			{
				newer = newer || w.index == one.index;
			}

			if (newer)
			{
				(*leftAsTheyAre)++;
				continue;
			}

			bool had = false;

			for (size_t k = 0; k < modules.size(); k++)
			{
				if (modules[k].index != one.index)
				{
					continue;
				}

				had = true;

				if (!add)
				{
					modules.erase(modules.begin() + (long)k);   // its number's record goes, whatever name it held
					(*changed)++;
				}
				else if (modules[k].name != one.name || modules[k].intensity != asked.intensity || modules[k].windDirection != asked.windDirection ||
				         modules[k].windLean != asked.windLean)
				{
					modules[k].name = one.name;   // a record of this number naming another module (renamed, or the number used again): it names this one now
					modules[k].intensity = asked.intensity;   // and rains as asked: the intensity and the wind (the same intensity with another wind is a change)
					modules[k].windDirection = asked.windDirection;
					modules[k].windLean = asked.windLean;
					(*changed)++;
				}

				break;
			}

			if (add && !had)
			{
				RainModule ticked = one;

				ticked.intensity = asked.intensity;
				ticked.windDirection = asked.windDirection;
				ticked.windLean = asked.windLean;
				modules.push_back(ticked);
				(*changed)++;
			}
		}

		return modules;
	}

	namespace
	{
		// A field of the wind's window as whole degrees: 1 to 3 digits and nothing else (no sign, no space, no point), read as digits only
		bool RainDegreesRead(std::string const &typed, int32_t most, int32_t *degrees)
		{
			if (typed.empty() || typed.size() > 3)
			{
				return false;
			}

			int32_t value = 0;

			for (char const c : typed)
			{
				if (c < '0' || c > '9')
				{
					return false;
				}

				value = value * 10 + (c - '0');
			}

			if (value > most)
			{
				return false;
			}

			*degrees = value;
			return true;
		}
	}

	std::vector<RainAsAvPx> RainModules_Taken(RainRead const &read, std::map<int32_t, std::string> const &liveNames)
	{
		std::vector<RainAsAvPx> taken;
		std::set<int32_t> numbers;

		for (RainAsAvPx const &one : read.asAvPx)
		{
			// auto: Snyk Code can't parse a map iterator spelled out (ca2239be)
			auto const live = liveNames.find(one.module.index);

			// the game leaves out a record whose name isn't its module's now (TakeRain's RainObjectWhy), and a number it already took (RainRecordWhy's earlier)
			if (live == liveNames.end() || live->second != one.module.name || numbers.count(one.module.index))
			{
				continue;
			}

			numbers.insert(one.module.index);
			taken.push_back(one);
		}

		return taken;
	}

	std::vector<RainModule> RainModules_Wind(RainRead const &read, std::map<int32_t, std::string> const &liveNames, int32_t windDirection, int32_t windLean,
	                                         size_t *changed, size_t *rooms, size_t *leftAsTheyAre)
	{
		size_t none = 0, notRead = 0;
		std::vector<RainModule> modules = RainModules_Pick(read, liveNames, std::vector<RainModule>(), true, RainAsk(), &none, &notRead);
		std::set<int32_t> held, left;

		// THE ROOMS WHOSE RECORD THE GAME TAKES IS ONE THE EDITOR HOLDS BACK: left as they are, every record of theirs (the one the editor could write is
		// one AvPx never reads, so changing it would change nothing in the game and say it did: Frost's NIT 1)
		for (RainAsAvPx const &one : RainModules_Taken(read, liveNames))
		{
			if (one.heldBack)
			{
				held.insert(one.module.index);
			}
		}

		// each room left as it is, once: a held-back record the game takes, or only records the editor doesn't read
		for (RainModule const &n : read.newer)
		{
			bool readable = false;

			for (RainModule const &m : modules)
			{
				readable = readable || m.index == n.index;
			}

			if (!readable || held.count(n.index))
			{
				left.insert(n.index);
			}
		}

		*changed = 0;
		*rooms = 0;
		*leftAsTheyAre = left.size();

		for (RainModule &m : modules)
		{
			if (held.count(m.index))
			{
				continue;   // written back as it was
			}

			(*rooms)++;

			if (m.windDirection != windDirection || m.windLean != windLean)
			{
				m.windDirection = windDirection;
				m.windLean = windLean;
				(*changed)++;
			}
		}

		return modules;
	}

	bool RainWind_Read(std::string const &typedDirection, std::string const &typedLean, int32_t *direction, int32_t *lean)
	{
		// both empty: no wind of its own (AvPx's own drift)
		if (typedDirection.empty() && typedLean.empty())
		{
			*direction = 0;
			*lean = kRainNoWind;
			return true;
		}

		int32_t d = 0, l = 0;

		// one empty and not the other, or either past its range: refused, and nothing is given back
		if (!RainDegreesRead(typedDirection, kRainMostDirection, &d) || !RainDegreesRead(typedLean, kRainMostLean, &l))
		{
			return false;
		}

		*direction = d;
		*lean = l;
		return true;
	}

	std::string RainWind_Words(int32_t direction, int32_t lean)
	{
		if (lean == kRainNoWind)
		{
			return "AvPx's own drift";
		}

		if (lean == 0)
		{
			return "straight down";
		}

		return "toward " + std::to_string((long long)direction) + " degrees, leaning " + std::to_string((long long)lean);
	}

	bool RainIntensity_Read(std::string const &typed, int32_t *hundredths)
	{
		// whole digits (1 to 4), then a point or a comma and 1 or 2 decimals, or none: read as digits only, never through a float, so 2.44 is 244 exactly
		size_t at = 0;
		int32_t whole = 0, decimals = 0, wholeDigits = 0, decimalDigits = 0;

		while (at < typed.size() && typed[at] >= '0' && typed[at] <= '9' && wholeDigits < 5)
		{
			whole = whole * 10 + (typed[at] - '0');
			wholeDigits++;
			at++;
		}

		if (at < typed.size() && (typed[at] == '.' || typed[at] == ','))
		{
			at++;

			while (at < typed.size() && typed[at] >= '0' && typed[at] <= '9' && decimalDigits < 3)
			{
				decimals = decimals * 10 + (typed[at] - '0');
				decimalDigits++;
				at++;
			}

			if (decimalDigits == 0)
			{
				return false;   // "2." with nothing after the point
			}
		}

		if (at != typed.size() || wholeDigits + decimalDigits == 0 || wholeDigits > 4 || decimalDigits > 2)
		{
			return false;   // anything else in it, nothing at all, a 5th whole digit, or a 3rd decimal
		}

		int32_t const value = whole * 100 + (decimalDigits == 1 ? decimals * 10 : decimals);

		if (value < kRainLeastIntensity || value > kRainMostIntensity)
		{
			return false;
		}

		*hundredths = value;
		return true;
	}

	std::string RainIntensity_Words(int32_t hundredths)
	{
		int32_t const held = hundredths < 0 ? 0 : hundredths;
		int32_t const cents = held % 100;

		return std::to_string((long long)(held / 100)) + "." + (cents < 10 ? "0" : "") + std::to_string((long long)cents);
	}

	bool RainModules_FromImage(std::vector<char> const &image, RainRead *out)
	{
		RainFound f;

		*out = RainRead();

		if (!RainFoundInLevel(image, &f))
		{
			return false;
		}

		*out = f.read;
		return true;
	}

	RainResult RainModules_ToImage(std::vector<char> const &image, std::vector<RainModule> const &modules, std::vector<char> *out, std::string *why)
	{
		RainFound f;

		why->clear();

		if (!RainFoundInLevel(image, &f))
		{
			*why = AvpxDataWords(AvpxDataResult::CantRead);
			return RainResult::CantRead;
		}

		if (f.read.damaged)
		{
			*why = f.read.damage;
			return RainResult::CantRead;
		}

		if (f.read.containers > 1)
		{
			return RainResult::TwoContainers;
		}

		if (modules.size() > kRainMostRecords)
		{
			return RainResult::TooMany;
		}

		std::vector<AvpxRecord> fresh;

		for (size_t i = 0; i < modules.size(); i++)
		{
			if (!RainModule_Usable(modules[i]))
			{
				return RainResult::NotUsable;
			}

			for (size_t j = 0; j < i; j++)
			{
				if (modules[j].index == modules[i].index)
				{
					return RainResult::NotUsable;   // one record a module: AvPx would leave the second out
				}
			}

			fresh.push_back(RainRecordMade(modules[i]));
		}

		std::vector<AvpxRecord> const records = AvpxData_Swap(f.block.records, f.isRain, fresh);
		AvpxDataResult const built = AvpxData_ToImage(image, records, out, why);

		switch (built)
		{
			case AvpxDataResult::Done: return RainResult::Done;
			case AvpxDataResult::TwoContainers: return RainResult::TwoContainers;
			default: return RainResult::CantRead;
		}
	}
}
