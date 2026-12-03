// See avpx_riders.h: the track objects that carry their riders, as BYTES, with no level open (the open level's read and write are avpx_riders_level.cpp).
// Written 2026-12-02 by Melanikus (Vasquez), on avpx_rain.cpp's pattern, for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_riders.h"

#include <string.h>

#include "avpx_data.h"

namespace host
{
	namespace
	{
		char const kRide[] = "AVPXRIDE";
		size_t const kRideHeading = 12;
		size_t const kRideNameAt = kRideHeading + 2 * 4;   // the name's field, after the heading, the version and the number

		int32_t RideIntAt(std::vector<char> const &bytes, size_t at)
		{
			int32_t value;

			memcpy(&value, bytes.data() + at, sizeof(value));
			return value;
		}

		void RideAddInt(std::vector<char> *bytes, int32_t value)
		{
			char raw[sizeof(value)];

			memcpy(raw, &value, sizeof(value));
			bytes->insert(bytes->end(), raw, raw + sizeof(raw));
		}

		bool RideNamePrintable(std::string const &text)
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

		// One AVPXRIDE record as a track object, or the words for why the editor keeps it as it is (the record's own form, as the game's RideRecordWhy reads it)
		bool RideRecordRead(AvpxRecord const &record, size_t number, RideObject *out, std::string *why)
		{
			std::vector<char> const &b = record.bytes;
			std::string const name = "AVPXRIDE record " + std::to_string((unsigned long long)number);

			if (b.size() < kRideHeading + 4)
			{
				*why = name + ": too short to hold its version; kept as it is";
				return false;
			}

			int32_t const version = RideIntAt(b, kRideHeading);

			if (version != kRideVersion)
			{
				*why = name + ": version " + std::to_string((long long)version) + " is not one this editor reads (" + std::to_string((long long)kRideVersion) + "); kept as it is";
				return false;
			}

			if (b.size() != kRideRecordBytes)
			{
				*why = name + ": " + std::to_string((unsigned long long)b.size()) + " bytes, where version 1 is " + std::to_string((unsigned long long)kRideRecordBytes) + "; kept as it is";
				return false;
			}

			RideObject o;

			o.index = RideIntAt(b, kRideHeading + 4);

			// the name's field: the letters before its first NUL, and every byte after that NUL a zero (the field is 64 bytes: the size above held it so)
			char const *const field = b.data() + kRideNameAt;
			char const *const nul = (char const *)memchr(field, 0, kRideNameBytes);
			bool zeros = nul != nullptr;

			for (char const *p = nul; zeros && p < field + kRideNameBytes; p++)
			{
				zeros = *p == 0;
			}

			if (!zeros)
			{
				*why = name + ": its name's field isn't letters ended by zeros; kept as it is";
				return false;
			}

			o.name.assign(field, (size_t)(nul - field));

			if (!RideObject_Usable(o))
			{
				*why = name + ": its number (" + std::to_string((long long)o.index) + ") or its name can't be AvPx's (a number from 0 to 65535, a name of 1 to 63 printable letters); kept as it is";
				return false;
			}

			*out = o;
			return true;
		}

		AvpxRecord RideRecordMade(RideObject const &o)
		{
			std::vector<char> body;

			RideAddInt(&body, kRideVersion);
			RideAddInt(&body, o.index);

			std::vector<char> field(kRideNameBytes, 0);   // the name, then its NUL and the zeros (Usable held it to 63 letters, inside the 64)

			memcpy(field.data(), o.name.data(), o.name.size());
			body.insert(body.end(), field.begin(), field.end());
			return AvpxData_Record(kRide, body);
		}

		// The level's block, read as riders: which of its records are track objects that read (the places AvpxData_Swap fills), and the RideRead
		struct RideFound
		{
			AvpxBlock block;
			std::vector<bool> isRide;
			RideRead read;
		};

		bool RideFoundInLevel(std::vector<char> const &image, RideFound *f)
		{
			if (!AvpxData_FromImage(image, &f->block))
			{
				return false;
			}

			f->read.containers = f->block.containers;
			f->read.damaged = f->block.damaged;
			f->read.damage = f->block.damage;

			size_t rides = 0;

			for (AvpxRecord const &record : f->block.records)
			{
				bool ride = false;

				if (record.kind == kRide)
				{
					rides++;

					RideObject o;
					std::string words;

					if (RideRecordRead(record, rides, &o, &words))
					{
						f->read.objects.push_back(o);
						ride = true;
					}
					else
					{
						f->read.kept.push_back(words);
					}
				}

				f->isRide.push_back(ride);
			}

			if (f->block.containers > 1)
			{
				f->read.kept.push_back(std::to_string((unsigned long long)f->block.containers) + " AVPXDATA chunks: AvPx reads only the first");
			}

			return true;
		}
	}

	char const *RideWords(RideResult result)
	{
		switch (result)
		{
			case RideResult::Done: return "done";
			case RideResult::NothingOpen: return "no level is open";
			case RideResult::CantRead: return "the level's AvPx data can't be read, so the editor won't change it";
			case RideResult::TwoContainers: return "the level holds more than one AVPXDATA, so the editor won't change it";
			case RideResult::NotATrackObject: return "only a track object with its track carries riders: a placed object whose strategy is a Track Object (kind 72 or 80)";
			case RideResult::NotUsable: return "its number or name can't be put in a riders record (a number from 0 to 65535, a name of 1 to 63 printable letters)";
			case RideResult::TooMany: return "AvPx takes at most 32 track objects that carry riders in a level";
			case RideResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "an unknown answer";
	}

	bool RideObject_Usable(RideObject const &object)
	{
		return object.index >= 0 && object.index <= kRideMostIndex && !object.name.empty() && object.name.size() < kRideNameBytes && RideNamePrintable(object.name);
	}

	bool RideObjects_FromImage(std::vector<char> const &image, RideRead *out)
	{
		RideFound f;

		*out = RideRead();

		if (!RideFoundInLevel(image, &f))
		{
			return false;
		}

		*out = f.read;
		return true;
	}

	RideResult RideObjects_ToImage(std::vector<char> const &image, std::vector<RideObject> const &objects, std::vector<char> *out, std::string *why)
	{
		RideFound f;

		why->clear();

		if (!RideFoundInLevel(image, &f))
		{
			*why = AvpxDataWords(AvpxDataResult::CantRead);
			return RideResult::CantRead;
		}

		if (f.read.damaged)
		{
			*why = f.read.damage;
			return RideResult::CantRead;
		}

		if (f.read.containers > 1)
		{
			return RideResult::TwoContainers;
		}

		std::vector<AvpxRecord> fresh;

		for (RideObject const &o : objects)
		{
			if (!RideObject_Usable(o))
			{
				return RideResult::NotUsable;
			}

			fresh.push_back(RideRecordMade(o));
		}

		std::vector<AvpxRecord> const records = AvpxData_Swap(f.block.records, f.isRide, fresh);
		AvpxDataResult const built = AvpxData_ToImage(image, records, out, why);

		switch (built)
		{
			case AvpxDataResult::Done: return RideResult::Done;
			case AvpxDataResult::TwoContainers: return RideResult::TwoContainers;
			default: return RideResult::CantRead;
		}
	}

	std::vector<RideObject> RideObjects_Set(std::vector<RideObject> const &objects, RideObject const &object, bool carries, size_t acceptedOthers, bool *full)
	{
		*full = carries && acceptedOthers >= kRideMostRecords;

		if (*full)
		{
			return objects;
		}

		std::vector<RideObject> out;
		bool placed = false;

		for (RideObject const &o : objects)
		{
			if (o.index != object.index)
			{
				out.push_back(o);
			}
			else if (carries && !placed)
			{
				out.push_back(object);   // its number's first place, with its name now
				placed = true;
			}
		}

		if (carries && !placed)
		{
			out.push_back(object);
		}

		return out;
	}

	std::vector<RideObject> RideObjects_Renamed(std::vector<RideObject> const &objects, int32_t index, std::string const &oldName, std::string const &newName,
		bool *dropped)
	{
		RideObject renamed;

		renamed.index = index;
		renamed.name = newName;
		*dropped = false;

		std::vector<RideObject> out;

		for (RideObject const &o : objects)
		{
			if (o.index != index || o.name != oldName)
			{
				out.push_back(o);
			}
			else if (RideObject_Usable(renamed))
			{
				out.push_back(renamed);
			}
			else
			{
				*dropped = true;
			}
		}

		return out;
	}

	std::vector<RideObject> RideObjects_Deleted(std::vector<RideObject> const &objects, int32_t index, std::string const &name)
	{
		std::vector<RideObject> out;

		for (RideObject const &o : objects)
		{
			if (o.index != index || o.name != name)
			{
				out.push_back(o);
			}
		}

		return out;
	}

	std::vector<RideObject> RideObjects_Copied(std::vector<RideObject> const &objects, RideObject const &copy, size_t acceptedNow, bool *full)
	{
		*full = false;

		if (!RideObject_Usable(copy))
		{
			return objects;
		}

		// a tick on the copy: a record its number had already can only be a stale one (a deleted object's number used again), which it replaces
		return RideObjects_Set(objects, copy, true, acceptedNow, full);
	}
}
