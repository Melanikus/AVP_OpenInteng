// See avpx_weather.h: the level's own weather as BYTES (its AVPXWTHR record, read and written by the game's own weather_settings.h) and as the parts of the WEATHER tab (Sky Map's
// window: sky_map_screen.h), with no level open and no window. Written 2026-12-22 for AVP_OpenInteng, on avpx_sun.cpp's pattern. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "avpx_weather.h"

#include <limits.h>

#include "avpx_data.h"

namespace host
{
	namespace
	{
		bool IsWeather(AvpxRecord const &record)
		{
			return record.kind == WeatherSettings::kRecordName;
		}

		// A record's body (its bytes after the 12-byte heading every record has) through the game's own hostile reader
		WeatherSettings::Reading ReadRecord(AvpxRecord const &record, WeatherSettings::Settings *settings)
		{
			size_t const body = record.bytes.size() >= 12 ? record.bytes.size() - 12 : 0;

			if (record.bytes.size() < 12 || body > (size_t)INT_MAX)
			{
				WeatherSettings::Reading refused = { false, "too short to hold its version", 0, "" };

				*settings = WeatherSettings::Settings();
				return refused;
			}

			return WeatherSettings::Read(reinterpret_cast<unsigned char const *>(record.bytes.data()) + 12, (int)body, settings);
		}

		// THE ROWS, in the order of the parts
		size_t const kKindRow = 0, kBuildUpRow = 1, kDensityRow = 2, kCrystalRow = 3;
		size_t const kWords = 0, kControl = 1, kRange = 2;

		size_t RowPart(size_t first, size_t row, size_t which)
		{
			return first + kWeatherPartsARow * row + which;
		}

		char const *RowWords(size_t row)
		{
			switch (row)
			{
				case kKindRow: return "WEATHER";
				case kBuildUpRow: return "BUILD-UP SPEED";
				case kDensityRow: return "DENSITY";
				default: return "CRYSTALS";
			}
		}

		std::string RangeWords(size_t row)
		{
			switch (row)
			{
				case kKindRow: return "EVERY MODULE OF THE LEVEL";
				case kBuildUpRow: return "1 TO " + std::to_string(WeatherSettings::kMostBuildUp) + " (1: FULL IN AN HOUR, 120: FULL IN 30 SECONDS)";
				case kDensityRow: return "0 TO " + std::to_string(WeatherSettings::kMostDensity) + " PER 100 SQUARE METRES (0: THE KIND'S OWN)";
				default: return "0 TO " + std::to_string(WeatherSettings::kMostCrystalShare) + " PERCENT OF THE FLAKES (THE REST ARE CLUMPS)";
			}
		}

		int Least(size_t row)
		{
			return row == kBuildUpRow ? WeatherSettings::kLeastBuildUp : 0;
		}

		int Most(size_t row)
		{
			return row == kBuildUpRow ? WeatherSettings::kMostBuildUp : row == kDensityRow ? WeatherSettings::kMostDensity : WeatherSettings::kMostCrystalShare;
		}

		int WeatherSettings::Settings::*FieldOf(size_t row)
		{
			return row == kKindRow ? &WeatherSettings::Settings::kind : row == kBuildUpRow ? &WeatherSettings::Settings::buildUp :
			       row == kDensityRow ? &WeatherSettings::Settings::density : &WeatherSettings::Settings::crystalShare;
		}

		// A whole number as typed: an optional minus, then 1 to 9 digits, spaces around it taken away; nothing else
		bool WholeNumber(std::string const &typed, int *value)
		{
			size_t from = typed.find_first_not_of(' ');
			size_t const to = typed.find_last_not_of(' ');

			if (from == std::string::npos)
			{
				return false;
			}

			bool const minus = typed[from] == '-';

			from += minus ? 1 : 0;

			if (from > to || to - from + 1 > 9)
			{
				return false;
			}

			int number = 0;

			for (size_t i = from; i <= to; i++)
			{
				if (typed[i] < '0' || typed[i] > '9')
				{
					return false;
				}

				number = number * 10 + (typed[i] - '0');
			}

			*value = minus ? -number : number;
			return true;
		}

		char const *KindWords(int kind)
		{
			return kind == WeatherSettings::kRain ? "RAIN" : kind == WeatherSettings::kSnow ? "SNOW" : "NO WEATHER";
		}

		// A row's control set to show a value
		void ShowValue(DialogWidget &control, size_t row, int value)
		{
			if (row == kKindRow)
			{
				int const at = (value >= WeatherSettings::kNone && value <= WeatherSettings::kSnow) ? value : WeatherSettings::kNone;

				control.selected = at;
				control.text = KindWords(at);
			}
			else
			{
				control.text = std::to_string(value);
			}
		}

		// A row's value as its control holds it; false when the control holds none the row takes
		bool ValueOf(DialogWidget const &control, size_t row, int *value)
		{
			if (row == kKindRow)
			{
				if (control.selected < WeatherSettings::kNone || control.selected > WeatherSettings::kSnow)
				{
					return false;
				}

				*value = control.selected;
				return true;
			}

			int typed = 0;

			if (!WholeNumber(control.text, &typed) || typed < Least(row) || typed > Most(row))
			{
				return false;
			}

			*value = typed;
			return true;
		}

		// Whether a row means something for the kind picked: the crystals are the snow's alone, and every number is for a weather
		bool RowApplies(size_t row, int kind)
		{
			return row == kKindRow || (row == kCrystalRow ? kind == WeatherSettings::kSnow : kind != WeatherSettings::kNone);
		}
	}

	char const *WeatherWords(WeatherResult result)
	{
		switch (result)
		{
			case WeatherResult::Done: return "done";
			case WeatherResult::NothingOpen: return "no level is open";
			case WeatherResult::CantRead: return "the level's AvPx data can't be read, so nothing was changed";
			case WeatherResult::TwoContainers: return "the level holds two AVPXDATA blocks, so nothing was changed";
			case WeatherResult::RefusedWhole: return "the level holds a weather record this Open Inteng can't read, so its weather is left as it is";
			case WeatherResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "?";
	}

	bool Weather_Same(WeatherSettings::Settings const &a, WeatherSettings::Settings const &b)
	{
		return a.kind == b.kind && a.buildUp == b.buildUp && a.density == b.density && a.crystalShare == b.crystalShare;
	}

	bool Weather_FromImage(std::vector<char> const &image, WeatherRead *out)
	{
		AvpxBlock block;

		*out = WeatherRead();

		if (!AvpxData_FromImage(image, &block))
		{
			return false;
		}

		out->containers = block.containers;
		out->damaged = block.damaged;
		out->damage = block.damage;

		for (AvpxRecord const &record : block.records)
		{
			if (!IsWeather(record))
			{
				continue;
			}

			out->records++;

			WeatherSettings::Settings read;
			WeatherSettings::Reading const reading = ReadRecord(record, &read);
			std::string const which = "weather record " + std::to_string((unsigned long long)out->records);

			if (!reading.read)
			{
				out->refusedWhole = true;
				out->leftOut.push_back(which + ": left out, " + reading.why);
				continue;
			}

			if (out->has)
			{
				out->leftOut.push_back(which + ": left out, a level has one weather of its own and it was read already");
				continue;
			}

			out->has = true;
			out->settings = read;
			out->fellBack = reading.fellBack;
			out->firstBad = reading.firstBad;
		}

		return true;
	}

	WeatherResult Weather_ToImage(std::vector<char> const &image, WeatherSettings::Settings const &settings, std::vector<char> *out, std::string *why)
	{
		AvpxBlock block;

		why->clear();

		if (!AvpxData_FromImage(image, &block))
		{
			*why = "the level can't be walked";
			return WeatherResult::CantRead;
		}

		if (block.damaged)
		{
			*why = block.damage;
			return WeatherResult::CantRead;
		}

		if (block.containers > 1)
		{
			return WeatherResult::TwoContainers;
		}

		// the places the new record may take: every AVPXWTHR the game's reader reads. One it refuses whole stops the write (avpx_weather.h)
		std::vector<bool> replaced;

		for (AvpxRecord const &record : block.records)
		{
			bool reads = false;

			if (IsWeather(record))
			{
				WeatherSettings::Settings read;
				WeatherSettings::Reading const reading = ReadRecord(record, &read);

				if (!reading.read)
				{
					*why = std::string("its weather record is one the game leaves out whole: ") + reading.why;
					return WeatherResult::RefusedWhole;
				}

				reads = true;
			}

			replaced.push_back(reads);
		}

		// the record, by the game's own writer; none for NO WEATHER
		std::vector<AvpxRecord> fresh;

		if (settings.kind != WeatherSettings::kNone)
		{
			std::vector<char> body((size_t)WeatherSettings::kBodyBytes, 0);

			WeatherSettings::Write(settings, reinterpret_cast<unsigned char *>(body.data()));
			fresh.push_back(AvpxData_Record(WeatherSettings::kRecordName, body));
		}

		std::vector<AvpxRecord> const records = AvpxData_Swap(block.records, replaced, fresh);

		switch (AvpxData_ToImage(image, records, out, why))
		{
			case AvpxDataResult::Done: return WeatherResult::Done;
			case AvpxDataResult::TwoContainers: return WeatherResult::TwoContainers;
			default: return WeatherResult::CantRead;
		}
	}

	size_t WeatherForm_Add(std::vector<DialogWidget> *parts, WeatherSettings::Settings const &settings, int32_t left, WeatherWordsWidth const &width, int32_t *right)
	{
		size_t const first = parts->size();
		std::vector<std::string> const kinds = { KindWords(WeatherSettings::kNone), KindWords(WeatherSettings::kRain), KindWords(WeatherSettings::kSnow) };
		int32_t const boxWidth = 80;
		int32_t widestWords = 0;
		int32_t widestRange = 0;
		int32_t widestKind = 0;

		for (size_t row = 0; row < kWeatherRows; row++)
		{
			widestWords = width(RowWords(row)) > widestWords ? width(RowWords(row)) : widestWords;
			widestRange = width(RangeWords(row)) > widestRange ? width(RangeWords(row)) : widestRange;
		}

		for (std::string const &kind : kinds)
		{
			widestKind = width(kind) > widestKind ? width(kind) : widestKind;
		}

		widestKind += 16 + 12;   // the arrow, and room either side of the words (strategy_screen.cpp FormComboWidth)

		int32_t const controlX = left + widestWords + 16;
		int32_t const rangeX = controlX + (boxWidth > widestKind ? boxWidth : widestKind) + 10;

		*right = rangeX + widestRange;

		auto const label = [parts](std::string const &words, int32_t x, int32_t wide)
		{
			DialogWidget part;

			part.type = DialogWidgetType::Label;
			part.text = words;
			part.box = { x, 0, wide, 18 };
			part.visible = false;
			parts->push_back(part);
		};

		for (size_t row = 0; row < kWeatherRows; row++)
		{
			DialogWidget control;

			label(RowWords(row), left, widestWords);

			if (row == kKindRow)
			{
				control.type = DialogWidgetType::Combo;
				control.items = kinds;
				control.box = { controlX, 0, widestKind, 20 };
				control.listRows = 3;
			}
			else
			{
				control.type = DialogWidgetType::Edit;
				control.most = 5;
				control.takeWhole = true;
				control.box = { controlX, 0, boxWidth, 18 };
			}

			control.visible = false;
			ShowValue(control, row, settings.*FieldOf(row));
			parts->push_back(control);
			label(RangeWords(row), rangeX, widestRange);
		}

		return first;
	}

	int32_t WeatherForm_Foot(int32_t top)
	{
		return top + kWeatherRowPitch * (int32_t)kWeatherRows;
	}

	void WeatherForm_Show(std::vector<DialogWidget> &parts, size_t first, bool shown, int32_t top)
	{
		if (parts.size() < first + kWeatherParts)
		{
			return;
		}

		int const kind = WeatherForm_Picked(parts, first, WeatherSettings::Settings()).kind;
		int32_t y = top;

		for (size_t row = 0; row < kWeatherRows; row++)
		{
			bool const here = shown && RowApplies(row, kind);

			for (size_t part = kWords; part <= kRange; part++)
			{
				DialogWidget &widget = parts[RowPart(first, row, part)];

				widget.visible = here;
				widget.listOpen = widget.listOpen && here;
				widget.box.y = here ? y : widget.box.y;
			}

			y += here ? kWeatherRowPitch : 0;
		}
	}

	WeatherSettings::Settings WeatherForm_Picked(std::vector<DialogWidget> const &parts, size_t first, WeatherSettings::Settings const &base)
	{
		WeatherSettings::Settings settings = base;

		for (size_t row = 0; row < kWeatherRows && parts.size() >= first + kWeatherParts; row++)
		{
			int value = 0;

			if (ValueOf(parts[RowPart(first, row, kControl)], row, &value))
			{
				settings.*FieldOf(row) = value;
			}
		}

		return settings;
	}

	bool WeatherForm_Read(std::vector<DialogWidget> const &parts, size_t first, WeatherSettings::Settings const &base, WeatherSettings::Settings *settings, std::string *wrong)
	{
		WeatherSettings::Settings read = base;

		if (parts.size() < first + kWeatherParts)
		{
			*wrong = "the window's weather parts are missing";
			return false;
		}

		int const kind = WeatherForm_Picked(parts, first, base).kind;

		for (size_t row = 0; row < kWeatherRows; row++)
		{
			int value = 0;

			if (ValueOf(parts[RowPart(first, row, kControl)], row, &value))
			{
				read.*FieldOf(row) = value;
				continue;
			}

			// a row that applies to the kind picked: to be put right in the window; one that doesn't keeps what the level held
			if (RowApplies(row, kind))
			{
				*wrong = std::string("WEATHER: ") + RowWords(row) + " must be " + (row == kKindRow ? std::string("one of the list") : "a whole number, " + RangeWords(row));
				return false;
			}
		}

		*settings = read;
		return true;
	}

	char const *WeatherForm_PageWords()
	{
		return "WEATHER";
	}
}
