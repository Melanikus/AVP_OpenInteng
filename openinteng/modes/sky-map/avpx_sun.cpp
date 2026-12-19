// See avpx_sun.h: the level's own sun as BYTES (its AVPXSUNS record, read and written by the game's own sun_settings.h) and as the parts of the
// sun's tabs (Sky Map's window since 2026-12-08: sky_map_screen.h), with no level open and no window, so the unit test can check both. Written 2026-12-06 for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_sun.h"

#include <limits.h>
#include <stdio.h>

#include "avpx_data.h"

namespace host
{
	namespace
	{
		bool IsSun(AvpxRecord const &record)
		{
			return record.kind == SunSettings::kRecordName;
		}

		// A record's body (its bytes after the 12-byte heading every record has) through the game's own hostile reader
		SunSettings::Reading ReadRecord(AvpxRecord const &record, SunSettings::Settings *settings)
		{
			size_t const body = record.bytes.size() >= 12 ? record.bytes.size() - 12 : 0;

			if (record.bytes.size() < 12 || body > (size_t)INT_MAX)
			{
				SunSettings::Reading refused = { false, "too short to hold its version", 0, "" };

				*settings = SunSettings::Defaults();
				return refused;
			}

			return SunSettings::Read(record.bytes.data() + 12, (int)body, settings);
		}

		// THE PARTS, by their place: the preset's words and list first, then each row's three
		size_t PresetList(size_t first)
		{
			return first + 1;
		}

		size_t RowPart(size_t first, int row, size_t which)
		{
			return first + kSunPresetParts + kSunPartsARow * (size_t)row + which;
		}

		size_t const kWords = 0, kControl = 1, kRange = 2;

		bool IsPick(SunSettings::Row const &row)
		{
			return row.kind == SunSettings::kPickByName || row.kind == SunSettings::kPick;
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

		// The words beside a typed box: its range, and what its lowest means when that is "none asked for"
		std::string RangeWords(SunSettings::Row const &row)
		{
			if (row.kind == SunSettings::kTimeOfDay)
			{
				return SunForm_Hour(row.lowest) + " TO " + SunForm_Hour(row.highest);
			}

			if (row.kind != SunSettings::kWholeNumber)
			{
				return std::string();
			}

			std::string words = std::to_string(row.lowest) + " TO " + std::to_string(row.highest);

			if (row.lowestWords)
			{
				words += " (" + std::to_string(row.lowest) + ": " + row.lowestWords + ")";
			}

			return words;
		}

		// A row's control set to show a value: a pick's row, a tick, the number or the hour typed
		void ShowValue(DialogWidget &control, SunSettings::Row const &row, int value)
		{
			if (IsPick(row))
			{
				int const at = (value >= row.lowest && value - row.lowest < (int)control.items.size()) ? value - row.lowest : row.byDefault - row.lowest;

				control.selected = at;
				control.text = (at >= 0 && at < (int)control.items.size()) ? control.items[(size_t)at] : std::string();
			}
			else if (row.kind == SunSettings::kTick)
			{
				control.checked = value != 0;
			}
			else
			{
				control.text = (row.kind == SunSettings::kTimeOfDay) ? SunForm_Hour(value) : std::to_string(value);
			}
		}

		// A row's value as its control holds it; false when the control holds none the row takes (a box typed wrong, a list with no row picked,
		// or a row the game names but doesn't draw yet: SunForm_HoldToDrawn puts that back as it is picked)
		bool ValueOf(DialogWidget const &control, SunSettings::Row const &row, int *value)
		{
			if (IsPick(row))
			{
				if (control.selected < 0 || control.selected >= (int)control.items.size() || !SunSettings::InRange(row, row.lowest + control.selected))
				{
					return false;
				}

				*value = row.lowest + control.selected;
				return true;
			}

			if (row.kind == SunSettings::kTick)
			{
				*value = control.checked ? 1 : 0;
				return true;
			}

			int typed = 0;
			bool const read = (row.kind == SunSettings::kTimeOfDay) ? SunForm_ReadHour(control.text, &typed) : WholeNumber(control.text, &typed);

			if (!read || !SunSettings::InRange(row, typed))
			{
				return false;
			}

			*value = typed;
			return true;
		}
	}

	char const *SunWords(SunResult result)
	{
		switch (result)
		{
			case SunResult::Done: return "done";
			case SunResult::NothingOpen: return "no level is open";
			case SunResult::CantRead: return "the level's AvPx data can't be read, so nothing was changed";
			case SunResult::TwoContainers: return "the level holds two AVPXDATA blocks, so nothing was changed";
			case SunResult::RefusedWhole: return "the level holds a sun record this Open Inteng can't read, so its sun is left as it is";
			case SunResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "?";
	}

	SunSettings::Settings Sun_NoneOfItsOwn()
	{
		SunSettings::Settings settings = SunSettings::Defaults();

		settings.star = SunSettings::kNoSun;
		return settings;
	}

	bool Sun_Same(SunSettings::Settings const &a, SunSettings::Settings const &b)
	{
		for (int which = 0; which < SunSettings::kRows; which++)
		{
			SunSettings::Row const &row = SunSettings::RowOf(which);

			if (a.*row.field != b.*row.field)
			{
				return false;
			}
		}

		return true;
	}

	bool Sun_FromImage(std::vector<char> const &image, SunRead *out)
	{
		AvpxBlock block;

		*out = SunRead();
		out->settings = Sun_NoneOfItsOwn();

		if (!AvpxData_FromImage(image, &block))
		{
			return false;
		}

		out->containers = block.containers;
		out->damaged = block.damaged;
		out->damage = block.damage;

		for (AvpxRecord const &record : block.records)
		{
			if (!IsSun(record))
			{
				continue;
			}

			out->records++;

			SunSettings::Settings read;
			SunSettings::Reading const reading = ReadRecord(record, &read);
			std::string const which = "sun record " + std::to_string((unsigned long long)out->records);

			if (!reading.read)
			{
				out->refusedWhole = true;
				out->leftOut.push_back(which + ": left out, " + reading.why);
				continue;
			}

			if (out->has)
			{
				out->leftOut.push_back(which + ": left out, a level has one sun of its own and it was read already");
				continue;
			}

			out->has = true;
			out->settings = read;
			out->fellBack = reading.fellBack;
			out->firstBad = reading.firstBad;
		}

		return true;
	}

	SunResult Sun_ToImage(std::vector<char> const &image, SunSettings::Settings const &settings, std::vector<char> *out, std::string *why)
	{
		AvpxBlock block;

		why->clear();

		if (!AvpxData_FromImage(image, &block))
		{
			*why = "the level can't be walked";
			return SunResult::CantRead;
		}

		if (block.damaged)
		{
			*why = block.damage;
			return SunResult::CantRead;
		}

		if (block.containers > 1)
		{
			return SunResult::TwoContainers;
		}

		// the places the new record may take: every AVPXSUNS the game's reader reads. One it refuses whole stops the write (avpx_sun.h)
		std::vector<bool> replaced;

		for (AvpxRecord const &record : block.records)
		{
			bool reads = false;

			if (IsSun(record))
			{
				SunSettings::Settings read;
				SunSettings::Reading const reading = ReadRecord(record, &read);

				if (!reading.read)
				{
					*why = std::string("its sun record is one the game leaves out whole: ") + reading.why;
					return SunResult::RefusedWhole;
				}

				reads = true;
			}

			replaced.push_back(reads);
		}

		// the record, by the game's own writer; none for NO SUN
		std::vector<AvpxRecord> fresh;

		if (settings.star != SunSettings::kNoSun)
		{
			std::vector<char> body((size_t)SunSettings::kBodyBytes, 0);

			SunSettings::Write(settings, reinterpret_cast<unsigned char *>(body.data()));
			fresh.push_back(AvpxData_Record(SunSettings::kRecordName, body));
		}

		std::vector<AvpxRecord> const records = AvpxData_Swap(block.records, replaced, fresh);

		switch (AvpxData_ToImage(image, records, out, why))
		{
			case AvpxDataResult::Done: return SunResult::Done;
			case AvpxDataResult::TwoContainers: return SunResult::TwoContainers;
			default: return SunResult::CantRead;
		}
	}

	size_t SunForm_Add(std::vector<DialogWidget> *parts, SunSettings::Settings const &settings, int32_t left, SunWordsWidth const &width, int32_t *right)
	{
		size_t const first = parts->size();
		std::string const presetWords = "PRESET: EVERY CHOICE FROM A LOOK KNOWN TO BE GOOD";
		std::vector<std::string> presets(1, "(PICK ONE)");

		for (int which = 0; which < SunSettings::kPresets; which++)
		{
			presets.push_back(SunSettings::PresetWords(which));
		}

		// the columns: the words, then the controls past the widest words, then the ranges past the widest typed box
		int32_t widestWords = width(presetWords);
		int32_t widestControl = 0;
		int32_t widestRange = 0;
		int32_t const boxWidth = 80;
		auto const listWidth = [&width](std::vector<std::string> const &items)
		{
			int32_t widest = 0;

			for (std::string const &item : items)
			{
				widest = width(item) > widest ? width(item) : widest;
			}

			return widest + 16 + 12;   // the arrow, and room either side of the words (strategy_screen.cpp FormComboWidth)
		};

		std::vector<std::vector<std::string>> items((size_t)SunSettings::kRows);

		for (int which = 0; which < SunSettings::kRows; which++)
		{
			SunSettings::Row const &row = SunSettings::RowOf(which);

			widestWords = width(row.words) > widestWords ? width(row.words) : widestWords;
			widestRange = width(RangeWords(row)) > widestRange ? width(RangeWords(row)) : widestRange;

			if (IsPick(row))
			{
				for (int value = row.lowest; value < row.lowest + row.named; value++)
				{
					items[(size_t)which].push_back(row.pickWords(value));
				}

				widestControl = listWidth(items[(size_t)which]) > widestControl ? listWidth(items[(size_t)which]) : widestControl;
			}
		}

		widestControl = listWidth(presets) > widestControl ? listWidth(presets) : widestControl;

		int32_t const controlX = left + widestWords + 16;
		int32_t const rangeX = controlX + boxWidth + 10;

		*right = controlX + widestControl > rangeX + widestRange ? controlX + widestControl : rangeX + widestRange;

		auto const label = [parts](std::string const &words, int32_t x, int32_t wide)
		{
			DialogWidget part;

			part.type = DialogWidgetType::Label;
			part.text = words;
			part.box = { x, 0, wide, 18 };
			part.visible = false;
			parts->push_back(part);
		};

		label(presetWords, left, widestWords);

		DialogWidget preset;

		preset.type = DialogWidgetType::Combo;
		preset.items = presets;
		preset.selected = 0;
		preset.text = presets[0];
		preset.box = { controlX, 0, listWidth(presets), 20 };
		preset.listRows = 12;
		preset.visible = false;
		parts->push_back(preset);

		for (int which = 0; which < SunSettings::kRows; which++)
		{
			SunSettings::Row const &row = SunSettings::RowOf(which);
			DialogWidget control;

			label(row.words, left, widestWords);

			if (IsPick(row))
			{
				control.type = DialogWidgetType::Combo;
				control.items = items[(size_t)which];
				control.box = { controlX, 0, listWidth(control.items), 20 };
				control.listRows = 12;
			}
			else if (row.kind == SunSettings::kTick)
			{
				control.type = DialogWidgetType::Check;
				control.group = -1;
				control.box = { controlX, 0, 16, 16 };
			}
			else
			{
				control.type = DialogWidgetType::Edit;
				control.most = (row.kind == SunSettings::kTimeOfDay) ? 5 : 7;
				control.takeWhole = true;
				control.box = { controlX, 0, boxWidth, 18 };
			}

			control.visible = false;
			ShowValue(control, row, settings.*row.field);
			parts->push_back(control);
			label(RangeWords(row), rangeX, widestRange);
		}

		return first;
	}

	int32_t SunForm_Foot(int page, int32_t top)
	{
		int32_t foot = top + (page == kSunStarPage ? kSunRowPitch : 0);

		for (int which = 0; which < SunSettings::kRows; which++)
		{
			foot += (SunSettings::RowOf(which).page == page) ? kSunRowPitch : 0;
		}

		return foot;
	}

	void SunForm_Show(std::vector<DialogWidget> &parts, size_t first, int page, int32_t top)
	{
		if (parts.size() < first + kSunParts)
		{
			return;
		}

		SunSettings::Settings const picked = SunForm_Picked(parts, first, SunSettings::Defaults());
		int32_t y = top;
		auto const place = [&parts](size_t part, bool shown, int32_t at)
		{
			parts[part].visible = shown;
			parts[part].listOpen = parts[part].listOpen && shown;
			parts[part].box.y = shown ? at : parts[part].box.y;
		};

		place(first, page == kSunStarPage, y);
		place(PresetList(first), page == kSunStarPage, y);
		y += (page == kSunStarPage) ? kSunRowPitch : 0;

		for (int which = 0; which < SunSettings::kRows; which++)
		{
			SunSettings::Row const &row = SunSettings::RowOf(which);
			bool const shown = row.page == page && SunSettings::Applies(row, picked);

			for (size_t part = kWords; part <= kRange; part++)
			{
				place(RowPart(first, which, part), shown, y);
			}

			y += shown ? kSunRowPitch : 0;
		}
	}

	SunSettings::Settings SunForm_Picked(std::vector<DialogWidget> const &parts, size_t first, SunSettings::Settings const &base)
	{
		SunSettings::Settings settings = base;

		for (int which = 0; which < SunSettings::kRows && parts.size() >= first + kSunParts; which++)
		{
			SunSettings::Row const &row = SunSettings::RowOf(which);
			int value = 0;

			if (ValueOf(parts[RowPart(first, which, kControl)], row, &value))
			{
				settings.*row.field = value;
			}
		}

		return settings;
	}

	bool SunForm_HoldToDrawn(std::vector<DialogWidget> &parts, size_t first, std::string *why)
	{
		bool held = false;

		for (int which = 0; which < SunSettings::kRows && parts.size() >= first + kSunParts; which++)
		{
			SunSettings::Row const &row = SunSettings::RowOf(which);
			DialogWidget &control = parts[RowPart(first, which, kControl)];

			if (!IsPick(row) || control.selected <= row.highest - row.lowest)
			{
				continue;
			}

			*why = std::string(row.words) + ": " + row.pickWords(row.lowest + control.selected) + ": the game doesn't draw it yet";
			ShowValue(control, row, row.byDefault);
			held = true;
		}

		return held;
	}

	bool SunForm_UsePreset(std::vector<DialogWidget> &parts, size_t first)
	{
		if (parts.size() < first + kSunParts)
		{
			return false;
		}

		int const picked = parts[PresetList(first)].selected;
		SunSettings::Settings settings;

		if (picked <= 0 || SunSettings::PresetSettings(picked - 1, &settings) != 0)
		{
			return false;
		}

		for (int which = 0; which < SunSettings::kRows; which++)
		{
			SunSettings::Row const &row = SunSettings::RowOf(which);

			ShowValue(parts[RowPart(first, which, kControl)], row, settings.*row.field);
		}

		return true;
	}

	bool SunForm_Read(std::vector<DialogWidget> const &parts, size_t first, SunSettings::Settings const &base, SunSettings::Settings *settings,
	                  std::string *wrong)
	{
		SunSettings::Settings read = base;

		if (parts.size() < first + kSunParts)
		{
			*wrong = "the window's sun parts are missing";
			return false;
		}

		SunSettings::Settings const picked = SunForm_Picked(parts, first, base);

		for (int which = 0; which < SunSettings::kRows; which++)
		{
			SunSettings::Row const &row = SunSettings::RowOf(which);
			DialogWidget const &control = parts[RowPart(first, which, kControl)];
			int value = 0;

			if (ValueOf(control, row, &value))
			{
				read.*row.field = value;
				continue;
			}

			// a row the picks use, on whichever tab it is: the user's to put right
			if (SunSettings::Applies(row, picked))
			{
				*wrong = std::string(SunSettings::PageWords(row.page)) + ": " + row.words + " must be " +
				         (IsPick(row) ? "one the game draws" : row.kind == SunSettings::kTimeOfDay ? "an hour, " + RangeWords(row) : "a whole number, " + RangeWords(row));
				return false;
			}
		}

		*settings = read;
		return true;
	}

	char const *SunForm_PageWords(int page)
	{
		return SunSettings::PageWords(page);
	}

	std::string SunForm_Hour(int minutes)
	{
		char words[16];

		snprintf(words, sizeof(words), "%02d:%02d", (minutes / 60) % 100, minutes % 60);
		return words;
	}

	bool SunForm_ReadHour(std::string const &words, int *minutes)
	{
		size_t const from = words.find_first_not_of(' ');
		size_t const to = words.find_last_not_of(' ');

		if (from == std::string::npos)
		{
			return false;
		}

		std::string const hour = words.substr(from, to - from + 1);
		size_t const colon = hour.find(':');

		// 1 or 2 digits, a colon, 2 digits
		if (colon == std::string::npos || colon < 1 || colon > 2 || hour.size() != colon + 3)
		{
			return false;
		}

		int number[2] = { 0, 0 };

		for (size_t i = 0; i < hour.size(); i++)
		{
			if (i == colon)
			{
				continue;
			}

			if (hour[i] < '0' || hour[i] > '9')
			{
				return false;
			}

			int &into = number[i < colon ? 0 : 1];

			into = into * 10 + (hour[i] - '0');
		}

		if (number[0] > 23 || number[1] > 59)
		{
			return false;
		}

		*minutes = number[0] * 60 + number[1];
		return true;
	}
}
