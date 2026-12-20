// colour_picker.cpp: the editor's own colour picker (colour_picker.h). Written 2026-12-19 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "colour_picker.h"

#include <stdio.h>

#include <string>
#include <vector>

#include "dialogs.h"

namespace host
{
	namespace
	{
		struct Named
		{
			char const *name;
			int32_t red, green, blue;
		};

		// Sixteen colours to press: the basic ones of Windows' own picker, in the order a person looks for them (the dark and the light of each)
		Named const kPalette[kColourPickerPaletteCount] = {
			{ "Black", 0, 0, 0 },       { "Grey", 128, 128, 128 },  { "White", 255, 255, 255 }, { "Red", 255, 0, 0 },
			{ "Maroon", 128, 0, 0 },    { "Orange", 255, 165, 0 },  { "Yellow", 255, 255, 0 },  { "Olive", 128, 128, 0 },
			{ "Lime", 0, 255, 0 },      { "Green", 0, 128, 0 },     { "Aqua", 0, 255, 255 },    { "Teal", 0, 128, 128 },
			{ "Blue", 0, 0, 255 },      { "Navy", 0, 0, 128 },      { "Magenta", 255, 0, 255 }, { "Purple", 128, 0, 128 },
		};

		// The parts of the form, by number (the order they are made in ColourPicker_Form)
		size_t const kRedEdit = 2, kGreenEdit = 4, kBlueEdit = 6;

		size_t Add(DialogFormSpec *spec, DialogWidgetType type, std::string const &words, int32_t x, int32_t y, int32_t width, int32_t height)
		{
			DialogWidget part;

			part.type = type;
			part.text = words;
			part.box = { x, y, width, height };
			spec->widgets.push_back(part);
			return spec->widgets.size() - 1;
		}

		size_t Number(DialogFormSpec *spec, std::string const &words, int32_t x, int32_t y)
		{
			size_t const at = Add(spec, DialogWidgetType::Edit, words, x, y, 56, 18);

			spec->widgets[at].most = 3;
			spec->widgets[at].takeWhole = true;   // the first digit typed replaces the number there
			return at;
		}

		// One box's words as a number of 0 to 255: spaces around, then 1 to 3 digits, nothing else
		bool Whole(std::string const &words, int32_t *out)
		{
			size_t from = 0, to = words.size();

			while (from < to && words[from] == ' ')
			{
				from++;
			}

			while (to > from && words[to - 1] == ' ')
			{
				to--;
			}

			if (to == from || to - from > 3)
			{
				return false;
			}

			int32_t value = 0;

			for (size_t i = from; i < to; i++)
			{
				if (words[i] < '0' || words[i] > '9')
				{
					return false;
				}

				value = value * 10 + (words[i] - '0');
			}

			if (value > 255)
			{
				return false;
			}

			*out = value;
			return true;
		}

		void OpenWords(std::string const &subject, std::string const &red, std::string const &green, std::string const &blue, std::function<void(bool, int32_t, int32_t, int32_t)> const &then)
		{
			Dialogs_Form(ColourPicker_Form(subject, red, green, blue), [subject, then](int32_t answer, std::vector<DialogWidget> const &widgets)
			{
				if (widgets.size() <= kBlueEdit)
				{
					then(false, 0, 0, 0);
					return;
				}

				// a named colour: its numbers in the boxes, the window again
				if (answer >= kColourPickerPaletteAnswer && answer < kColourPickerPaletteAnswer + (int32_t)kColourPickerPaletteCount)
				{
					Named const &named = kPalette[answer - kColourPickerPaletteAnswer];

					OpenWords(subject, std::to_string((long long)named.red), std::to_string((long long)named.green), std::to_string((long long)named.blue), then);
					return;
				}

				if (answer != kDialogOk)
				{
					then(false, 0, 0, 0);   // Cancel, Escape
					return;
				}

				int32_t red = 0, green = 0, blue = 0;
				std::string const typedRed = widgets[kRedEdit].text, typedGreen = widgets[kGreenEdit].text, typedBlue = widgets[kBlueEdit].text;

				if (!ColourPicker_Numbers(typedRed, typedGreen, typedBlue, &red, &green, &blue))
				{
					// what was typed is kept, and the window says what is wanted
					Dialogs_Message("Red, green and blue are each a whole number from 0 to 255", [subject, typedRed, typedGreen, typedBlue, then]()
					{
						OpenWords(subject, typedRed, typedGreen, typedBlue, then);
					});
					return;
				}

				then(true, red, green, blue);
			});
		}
	}

	char const *ColourPicker_PaletteName(size_t i)
	{
		return i < kColourPickerPaletteCount ? kPalette[i].name : nullptr;
	}

	bool ColourPicker_PaletteColour(size_t i, int32_t *red, int32_t *green, int32_t *blue)
	{
		if (i >= kColourPickerPaletteCount)
		{
			return false;
		}

		*red = kPalette[i].red;
		*green = kPalette[i].green;
		*blue = kPalette[i].blue;
		return true;
	}

	bool ColourPicker_Numbers(std::string const &red, std::string const &green, std::string const &blue, int32_t *redOut, int32_t *greenOut, int32_t *blueOut)
	{
		int32_t r = 0, g = 0, b = 0;

		if (!Whole(red, &r) || !Whole(green, &g) || !Whole(blue, &b))
		{
			return false;
		}

		*redOut = r;
		*greenOut = g;
		*blueOut = b;
		return true;
	}

	size_t ColourPicker_EditPart(int32_t which)
	{
		return which == 0 ? kRedEdit : (which == 1 ? kGreenEdit : kBlueEdit);
	}

	DialogFormSpec ColourPicker_Form(std::string const &subject, std::string const &red, std::string const &green, std::string const &blue)
	{
		DialogFormSpec spec;

		spec.title = "Pick a colour";
		spec.width = 440;
		spec.height = 300;
		Add(&spec, DialogWidgetType::Label, "Colour for " + subject + ": type the three numbers, or press a colour", 12, 12, 416, 18);

		Add(&spec, DialogWidgetType::Label, "Red", 30, 42, 70, 18);
		Number(&spec, red, 110, 42);
		Add(&spec, DialogWidgetType::Label, "Green", 30, 68, 70, 18);
		Number(&spec, green, 110, 68);
		Add(&spec, DialogWidgetType::Label, "Blue", 30, 94, 70, 18);
		Number(&spec, blue, 110, 94);

		Add(&spec, DialogWidgetType::Label, "(0 to 255)", 180, 42, 120, 18);
		Add(&spec, DialogWidgetType::Label, "(0 to 255)", 180, 68, 120, 18);
		Add(&spec, DialogWidgetType::Label, "(0 to 255)", 180, 94, 120, 18);

		// the colour the boxes hold now, in words (hex too, as the pictures' own files give it); nothing when a box isn't a number yet
		int32_t r = 0, g = 0, b = 0;
		std::string now = "Type three numbers from 0 to 255";

		if (ColourPicker_Numbers(red, green, blue, &r, &g, &b))
		{
			char hex[16];

			snprintf(hex, sizeof(hex), "%02X%02X%02X", (unsigned)r, (unsigned)g, (unsigned)b);
			now = "The colour: red " + std::to_string((long long)r) + ", green " + std::to_string((long long)g) + ", blue " + std::to_string((long long)b) + " (" + hex + ")";
		}

		Add(&spec, DialogWidgetType::Label, now, 12, 126, 416, 18);

		for (size_t i = 0; i < kColourPickerPaletteCount; i++)
		{
			size_t const at = Add(&spec, DialogWidgetType::Button, kPalette[i].name, 12 + (int32_t)(i % 4) * 104, 156 + (int32_t)(i / 4) * 24, 96, 20);

			spec.widgets[at].answer = kColourPickerPaletteAnswer + (int32_t)i;
		}

		spec.widgets[Add(&spec, DialogWidgetType::Button, "OK", 110, 266, 80, 22)].answer = kDialogOk;
		spec.widgets[Add(&spec, DialogWidgetType::Button, "Cancel", 250, 266, 80, 22)].answer = kDialogEscape;
		return spec;
	}

	void ColourPicker_Open(std::string const &subject, int32_t red, int32_t green, int32_t blue, std::function<void(bool, int32_t, int32_t, int32_t)> const &then)
	{
		auto const held = [](int32_t value)
		{
			return std::to_string((long long)(value < 0 ? 0 : (value > 255 ? 255 : value)));
		};

		OpenWords(subject, held(red), held(green), held(blue), then);
	}
}
