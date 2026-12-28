// See avpx_flood.h: the level's look and play as BYTES (its AVPXFLOD record, read and written by the game's own flood_settings.h) and as the parts of its form (the Weather screen's:
// weather_screen.h), with no level open and no window. Written 2026-12-28 for AVP_OpenInteng, on avpx_weather.cpp's pattern. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "avpx_flood.h"

#include <limits.h>
#include <string.h>

#include "avpx_data.h"
#include "card_material.h"     // the water's own numbers: AvPxCardMaterial_Numbers (avpx/game/weather-water, as the header below)
#include "flood_apply.h"       // the six switches the game starts with, and what it keeps of them while a level's record is put on (FloodApply::HeldState)

namespace host
{
	namespace
	{
		bool IsFlood(AvpxRecord const &record)
		{
			return record.kind == FloodSettings::kRecordName;
		}

		// A record's body (its bytes after the 12-byte heading every record has) through the game's own hostile reader
		FloodSettings::Reading ReadRecord(AvpxRecord const &record, FloodSettings::Settings *settings)
		{
			size_t const body = record.bytes.size() >= 12 ? record.bytes.size() - 12 : 0;

			if (record.bytes.size() < 12 || body > (size_t)INT_MAX)
			{
				FloodSettings::Reading refused = { false, "it is too short to hold its version and its material", 0, "" };

				*settings = FloodSettings::Settings();
				return refused;
			}

			return FloodSettings::Read(reinterpret_cast<unsigned char const *>(record.bytes.data()) + 12, (int)body, settings);
		}

		// The layout a record that READS is written in (its version's low 16 bits: flood_settings.h THE LAYOUT). Only asked of a record the reader read, which holds at least kHeadBytes
		int LayoutOf(AvpxRecord const &record)
		{
			return record.bytes.size() >= 12 + 4 ? (FloodSettings::NumberAt(reinterpret_cast<unsigned char const *>(record.bytes.data()) + 12, 0) & 0xFFFF) : 0;
		}

		// THE ROWS, in the order of the parts: the material first, then the game's table, row for row
		size_t const kMaterialRow = 0;
		size_t const kWords = 0, kControl = 1, kBox = 2, kHelp = 3;

		size_t RowPart(size_t first, size_t row, size_t which)
		{
			return first + kFloodPartsARow * row + which;
		}

		// a row's field in the game's table (rows from 1)
		FloodSettings::Field const &FieldOf(size_t row)
		{
			return FloodSettings::Fields()[row - 1];
		}

		// A YES / NO FIELD: its values are the two numbers kNo and kYes and nothing else (rainfeeds, fog, wallfoot, wallpattern). Every other field is a number typed in a box
		bool IsYesNo(FloodSettings::Field const &field)
		{
			return field.least == FloodSettings::kNo && field.most == FloodSettings::kYes && !field.alsoZero;
		}

		std::string Upper(std::string words)
		{
			for (char &letter : words)
			{
				letter = (letter >= 'a' && letter <= 'z') ? (char)(letter - 'a' + 'A') : letter;
			}

			return words;
		}

		char const *ServesWords(int serves)
		{
			switch (serves)
			{
				case FloodSettings::kServesWater: return "WATER";
				case FloodSettings::kServesSnow: return "SNOW";
				case FloodSettings::kServesBoth: return "SNOW AND WATER";
				case FloodSettings::kServesRain: return "THE RAIN";
			}

			return "?";
		}

		std::string RowWords(size_t row)
		{
			if (row == kMaterialRow)
			{
				return "BUILD-UP";
			}

			FloodSettings::Field const &field = FieldOf(row);

			return Upper(field.key) + " (" + ServesWords(field.serves) + ")";
		}

		std::string RangeWords(FloodSettings::Field const &field)
		{
			std::string const span = std::to_string(field.least) + " TO " + std::to_string(field.most);

			return field.alsoZero ? "0, OR " + span : span;
		}

		std::string HelpWords(size_t row)
		{
			if (row == kMaterialRow)
			{
				return "what builds up on the ground (water needs the level's weather to be rain)";
			}

			FloodSettings::Field const &field = FieldOf(row);

			return IsYesNo(field) ? std::string(field.sets) : std::string(field.sets) + ": " + RangeWords(field);
		}

		char const *MaterialWords(int material)
		{
			return material == kAvPxCardMaterialWater ? "WATER" : "SNOW";
		}

		// TODAY'S NUMBER of a field left as the game's own: the five card numbers from the water's own constant table, the six switches as the game STARTS them. The switches are
		// not read live: the editor builds the game's loader, and its load of the level the editor shows puts that level's own record on them (projload.cpp TakeFlood,
		// FloodApply::Apply) until the level is let go (PutBack). While a record is put on, the game keeps what the switches held before it (FloodApply::HeldState), so that is read;
		// with none put on, the switches are the game's own (nothing else in the editor sets them). False for the rain look, which has none (the rain is drawn as it falls),
		// and for a field this editor doesn't know yet
		bool GameOwnNumber(int field, int *number)
		{
			AvPxCardMaterialNumbers const water = AvPxCardMaterial_Numbers(kAvPxCardMaterialWater);
			auto const whole = [](double value) { return (int)(value + 0.5); };
			FloodApply::Held const &was = FloodApply::HeldState();
			bool const noRain = was.held ? was.noRain : AvPxWaterTaps::NoRain();
			bool const fog = was.held ? was.fog : HeightFog_On();
			bool const ballsDrawn = was.held ? was.ballsDrawn : AvPxSnowBallsDrawn();
			int const ballsPerMetre = was.held ? was.ballsPerMetre : AvPxSnowBallsPerMetre();
			bool const wallFoot = was.held ? was.wallFoot : AvPxSnowWallFoot_Keep();
			bool const wallPattern = was.held ? was.wallPattern : AvPxSnowWallPattern_World();

			switch (field)
			{
				case FloodSettings::kRainFeeds: *number = noRain ? FloodSettings::kNo : FloodSettings::kYes; return true;
				case FloodSettings::kFog: *number = fog ? FloodSettings::kYes : FloodSettings::kNo; return true;
				case FloodSettings::kWave: *number = whole(water.waveMm); return true;
				case FloodSettings::kClear: *number = whole(water.shallowPercent); return true;
				case FloodSettings::kShake: *number = whole(water.shakePixels); return true;
				case FloodSettings::kMirror: *number = whole(water.mirrorPercent); return true;
				case FloodSettings::kRoughness: *number = FloodSettings::Thousandths(water.roughness); return true;
				case FloodSettings::kBalls: *number = ballsDrawn ? ballsPerMetre : 0; return true;
				case FloodSettings::kWallFoot: *number = wallFoot ? FloodSettings::kYes : FloodSettings::kNo; return true;
				case FloodSettings::kWallPattern: *number = wallPattern ? FloodSettings::kYes : FloodSettings::kNo; return true;
			}

			return false;
		}

		// the number a number's box shows when the field is the game's own: today's, or the field's least when there is none, so "this level's" opens on a value it takes
		int BoxStart(int field)
		{
			int number = 0;

			return GameOwnNumber(field, &number) && FloodSettings::Holds(FloodSettings::Fields()[field], number) ? number : FloodSettings::Fields()[field].least;
		}

		// A whole number as typed: 1 to 9 digits, spaces around them taken away; nothing else (no field takes a number below 0: -1, the game's own, is the list's first row)
		bool WholeNumber(std::string const &typed, int *value)
		{
			size_t const from = typed.find_first_not_of(' ');
			size_t const to = typed.find_last_not_of(' ');

			if (from == std::string::npos || to - from + 1 > 9)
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

			*value = number;
			return true;
		}

		// how many digits a field's most takes, so its box holds every value and no more
		size_t DigitsOf(int most)
		{
			size_t digits = 1;

			for (int left = most; left >= 10; left /= 10)
			{
				digits++;
			}

			return digits;
		}

		// A row's choice and box set to show a value
		void ShowValue(DialogWidget &control, DialogWidget &box, size_t row, int value)
		{
			if (row == kMaterialRow)
			{
				control.selected = value == kAvPxCardMaterialWater ? 1 : 0;
				control.text = control.items[(size_t)control.selected];
				return;
			}

			int const field = (int)row - 1;

			if (IsYesNo(FieldOf(row)))
			{
				control.selected = value == FloodSettings::kYes ? 1 : value == FloodSettings::kNo ? 2 : kFloodGameOwnRow;
			}
			else
			{
				control.selected = value == FloodSettings::kGameOwn ? kFloodGameOwnRow : kFloodThisLevelsRow;
				box.text = std::to_string(value == FloodSettings::kGameOwn ? BoxStart(field) : value);
			}

			control.text = control.items[(size_t)control.selected];
		}

		// A row's value as its choice and box hold it; false when they hold none the row takes
		bool ValueOf(DialogWidget const &control, DialogWidget const &box, size_t row, int *value)
		{
			if (row == kMaterialRow)
			{
				if (control.selected != 0 && control.selected != 1)
				{
					return false;
				}

				*value = control.selected == 1 ? kAvPxCardMaterialWater : kAvPxCardMaterialSnow;
				return true;
			}

			FloodSettings::Field const &field = FieldOf(row);

			if (control.selected == kFloodGameOwnRow)
			{
				*value = FloodSettings::kGameOwn;
				return true;
			}

			if (IsYesNo(field))
			{
				if (control.selected != 1 && control.selected != 2)
				{
					return false;
				}

				*value = control.selected == 1 ? FloodSettings::kYes : FloodSettings::kNo;
				return true;
			}

			int typed = 0;

			if (control.selected != kFloodThisLevelsRow || !WholeNumber(box.text, &typed) || !FloodSettings::Holds(field, typed))
			{
				return false;
			}

			*value = typed;
			return true;
		}

		int &ValueAt(FloodSettings::Settings &settings, size_t row)
		{
			return row == kMaterialRow ? settings.material : settings.field[row - 1];
		}

		int ValueIn(FloodSettings::Settings const &settings, size_t row)
		{
			return row == kMaterialRow ? settings.material : settings.field[row - 1];
		}

		// a row's choice and its box show "this level's" number
		bool BoxShown(DialogWidget const &control, size_t row)
		{
			return row != kMaterialRow && !IsYesNo(FieldOf(row)) && control.selected == kFloodThisLevelsRow;
		}
	}

	char const *FloodWords(FloodResult result)
	{
		switch (result)
		{
			case FloodResult::Done: return "done";
			case FloodResult::NothingOpen: return "no level is open";
			case FloodResult::CantRead: return "the level's AvPx data can't be read, so nothing was changed";
			case FloodResult::TwoContainers: return "the level holds two AVPXDATA blocks, so nothing was changed";
			case FloodResult::RefusedWhole: return "the level holds a look and play record this Open Inteng can't read, so it is left as it is";
			case FloodResult::NewerLayout: return "the level holds a look and play record of a newer layout than this Open Inteng writes, so it is left as it is";
			case FloodResult::LoaderRefused: return "the game's loader wouldn't take the changed level, so nothing was changed";
		}

		return "?";
	}

	std::string Flood_GameOwnWords(int field)
	{
		int number = 0;

		if (field < 0 || field >= FloodSettings::kFieldCount)
		{
			return "AS THE GAME STARTS IT";
		}

		if (!GameOwnNumber(field, &number))
		{
			return field == FloodSettings::kRainLook ? "AS IT FALLS" : "AS THE GAME STARTS IT";
		}

		return IsYesNo(FloodSettings::Fields()[field]) ? Flood_ValueWords(field, number) : std::to_string(number);
	}

	std::string Flood_ValueWords(int field, int value)
	{
		std::string const fallback = value == FloodSettings::kYes ? "1" : "0";

		if (field < 0 || field >= FloodSettings::kFieldCount || (value != FloodSettings::kYes && value != FloodSettings::kNo))
		{
			return fallback;
		}

		// the game's words for the two: "(1 <word> ..., 0 <word> ...)" in the row's "sets"
		std::string const sets = FloodSettings::Fields()[field].sets;
		std::string const mark = value == FloodSettings::kYes ? "(1 " : ", 0 ";
		size_t const at = sets.find(mark);

		if (at == std::string::npos)
		{
			return fallback;
		}

		size_t const from = at + mark.size();
		size_t to = from;

		while (to < sets.size() && sets[to] >= 'a' && sets[to] <= 'z')
		{
			to++;
		}

		return to > from ? Upper(sets.substr(from, to - from)) : fallback;
	}

	bool Flood_Same(FloodSettings::Settings const &a, FloodSettings::Settings const &b)
	{
		return a.material == b.material && memcmp(a.field, b.field, sizeof(a.field)) == 0;
	}

	bool Flood_FromImage(std::vector<char> const &image, FloodRead *out)
	{
		AvpxBlock block;

		*out = FloodRead();

		if (!AvpxData_FromImage(image, &block))
		{
			return false;
		}

		out->containers = block.containers;
		out->damaged = block.damaged;
		out->damage = block.damage;

		for (AvpxRecord const &record : block.records)
		{
			if (!IsFlood(record))
			{
				continue;
			}

			out->records++;

			FloodSettings::Settings read;
			FloodSettings::Reading const reading = ReadRecord(record, &read);
			std::string const which = "look and play record " + std::to_string((unsigned long long)out->records);

			if (!reading.read)
			{
				out->refusedWhole = true;
				out->leftOut.push_back(which + ": left out, " + reading.why);
				continue;
			}

			out->newerLayout = out->newerLayout || LayoutOf(record) > FloodSettings::kLayout;

			if (out->has)
			{
				out->leftOut.push_back(which + ": left out, a level has one look and play record of its own and it was read already");
				continue;
			}

			out->has = true;
			out->settings = read;
			out->fellBack = reading.fellBack;
			out->firstBad = reading.firstBad;
		}

		return true;
	}

	FloodResult Flood_ToImage(std::vector<char> const &image, FloodSettings::Settings const &settings, std::vector<char> *out, std::string *why)
	{
		AvpxBlock block;

		why->clear();

		if (!AvpxData_FromImage(image, &block))
		{
			*why = "the level can't be walked";
			return FloodResult::CantRead;
		}

		if (block.damaged)
		{
			*why = block.damage;
			return FloodResult::CantRead;
		}

		if (block.containers > 1)
		{
			return FloodResult::TwoContainers;
		}

		// the places the new record may take: every AVPXFLOD the game's reader reads. One it refuses whole, or one of a newer layout, stops the write (avpx_flood.h)
		std::vector<bool> replaced;

		for (AvpxRecord const &record : block.records)
		{
			bool reads = false;

			if (IsFlood(record))
			{
				FloodSettings::Settings read;
				FloodSettings::Reading const reading = ReadRecord(record, &read);

				if (!reading.read)
				{
					*why = std::string("its look and play record is one the game leaves out whole: ") + reading.why;
					return FloodResult::RefusedWhole;
				}

				if (LayoutOf(record) > FloodSettings::kLayout)
				{
					*why = "its look and play record is of layout " + std::to_string(LayoutOf(record)) + ", and this Open Inteng writes layout " + std::to_string(FloodSettings::kLayout) +
					       ": writing over it would drop the fields it can't read";
					return FloodResult::NewerLayout;
				}

				reads = true;
			}

			replaced.push_back(reads);
		}

		// the record, whole, by the game's own writer (every field: -1 for the game's own)
		std::vector<char> body((size_t)FloodSettings::kBodyBytes, 0);
		std::vector<AvpxRecord> fresh;

		FloodSettings::Write(settings, reinterpret_cast<unsigned char *>(body.data()));
		fresh.push_back(AvpxData_Record(FloodSettings::kRecordName, body));

		std::vector<AvpxRecord> const records = AvpxData_Swap(block.records, replaced, fresh);

		switch (AvpxData_ToImage(image, records, out, why))
		{
			case AvpxDataResult::Done: return FloodResult::Done;
			case AvpxDataResult::TwoContainers: return FloodResult::TwoContainers;
			default: return FloodResult::CantRead;
		}
	}

	size_t FloodForm_Add(std::vector<DialogWidget> *parts, FloodSettings::Settings const &settings, int32_t left, FloodWordsWidth const &width, int32_t *right)
	{
		size_t const first = parts->size();
		std::vector<std::vector<std::string>> choices(kFloodRows);
		int32_t widestWords = 0, widestChoice = 0, widestHelp = 0, widestBox = 0;

		choices[kMaterialRow] = { MaterialWords(kAvPxCardMaterialSnow), MaterialWords(kAvPxCardMaterialWater) };

		for (size_t row = 1; row < kFloodRows; row++)
		{
			int const field = (int)row - 1;
			std::string const own = "THE GAME'S OWN (" + Flood_GameOwnWords(field) + ")";

			choices[row] = IsYesNo(FieldOf(row)) ? std::vector<std::string>{ own, Flood_ValueWords(field, FloodSettings::kYes), Flood_ValueWords(field, FloodSettings::kNo) }
			                                    : std::vector<std::string>{ own, "THIS LEVEL'S" };

			if (!IsYesNo(FieldOf(row)))
			{
				int32_t const box = width(std::string(DigitsOf(FieldOf(row).most), '8')) + 16;

				widestBox = box > widestBox ? box : widestBox;
			}
		}

		for (size_t row = 0; row < kFloodRows; row++)
		{
			widestWords = width(RowWords(row)) > widestWords ? width(RowWords(row)) : widestWords;
			widestHelp = width(HelpWords(row)) > widestHelp ? width(HelpWords(row)) : widestHelp;

			for (std::string const &choice : choices[row])
			{
				widestChoice = width(choice) > widestChoice ? width(choice) : widestChoice;
			}
		}

		widestChoice += 16 + 12;   // the arrow, and room either side of the words (strategy_screen.cpp FormComboWidth)

		int32_t const choiceX = left + widestWords + 16;
		int32_t const boxX = choiceX + widestChoice + 10;
		int32_t const helpX = boxX + widestBox + 10;

		*right = helpX + widestHelp;

		auto const label = [parts](std::string const &words, int32_t x, int32_t wide)
		{
			DialogWidget part;

			part.type = DialogWidgetType::Label;
			part.text = words;
			part.box = { x, 0, wide, 18 };
			part.visible = false;
			parts->push_back(part);
		};

		for (size_t row = 0; row < kFloodRows; row++)
		{
			DialogWidget control, box;

			label(RowWords(row), left, widestWords);

			control.type = DialogWidgetType::Combo;
			control.items = choices[row];
			control.box = { choiceX, 0, widestChoice, 20 };
			control.listRows = (int32_t)choices[row].size();
			control.visible = false;

			box.type = DialogWidgetType::Edit;
			box.most = row == kMaterialRow ? 1 : DigitsOf(FieldOf(row).most);
			box.takeWhole = true;
			box.box = { boxX, 0, widestBox, 18 };
			box.visible = false;

			ShowValue(control, box, row, ValueIn(settings, row));
			parts->push_back(control);
			parts->push_back(box);
			label(HelpWords(row), helpX, widestHelp);
		}

		return first;
	}

	int32_t FloodForm_Foot(int32_t top)
	{
		return top + kFloodRowPitch * (int32_t)kFloodRows;
	}

	void FloodForm_Show(std::vector<DialogWidget> &parts, size_t first, bool shown, int32_t top)
	{
		if (parts.size() < first + kFloodParts)
		{
			return;
		}

		for (size_t row = 0; row < kFloodRows; row++)
		{
			int32_t const y = top + kFloodRowPitch * (int32_t)row;
			bool const box = shown && BoxShown(parts[RowPart(first, row, kControl)], row);

			for (size_t part = kWords; part <= kHelp; part++)
			{
				DialogWidget &widget = parts[RowPart(first, row, part)];

				widget.visible = part == kBox ? box : shown;
				widget.listOpen = widget.listOpen && widget.visible;
				widget.box.y = y;
			}
		}
	}

	FloodSettings::Settings FloodForm_Picked(std::vector<DialogWidget> const &parts, size_t first, FloodSettings::Settings const &base)
	{
		FloodSettings::Settings settings = base;

		for (size_t row = 0; row < kFloodRows && parts.size() >= first + kFloodParts; row++)
		{
			DialogWidget const &control = parts[RowPart(first, row, kControl)];
			int value = 0;

			if (ValueOf(control, parts[RowPart(first, row, kBox)], row, &value))
			{
				ValueAt(settings, row) = value;
			}
			else if (BoxShown(control, row) && ValueIn(base, row) == FloodSettings::kGameOwn)
			{
				ValueAt(settings, row) = BoxStart((int)row - 1);   // "this level's" stays picked, with a number the field takes
			}
		}

		return settings;
	}

	bool FloodForm_Read(std::vector<DialogWidget> const &parts, size_t first, FloodSettings::Settings const &base, FloodSettings::Settings *settings, std::string *wrong)
	{
		FloodSettings::Settings read = base;

		if (parts.size() < first + kFloodParts)
		{
			*wrong = "the window's look and play parts are missing";
			return false;
		}

		for (size_t row = 0; row < kFloodRows; row++)
		{
			DialogWidget const &control = parts[RowPart(first, row, kControl)];
			int value = 0;

			if (!ValueOf(control, parts[RowPart(first, row, kBox)], row, &value))
			{
				*wrong = "THE LEVEL'S LOOK AND PLAY: " + RowWords(row) + " must be " +
				         (BoxShown(control, row) ? "a whole number, " + RangeWords(FieldOf(row)) : std::string("one of the list"));
				return false;
			}

			ValueAt(read, row) = value;
		}

		*settings = read;
		return true;
	}
}
