// shapes_disclaimer_ui.cpp: the disclaimer before a map's shapes are copied, its form (shapes_disclaimer_ui.h says what and why). Written 2026-11-29 by
// Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "shapes_disclaimer_ui.h"

#include <vector>

#include "all_stock_maps_ui.h"   // AllStockMaps_Wrapped: the notices' one way of wrapping words to a window
#include "first_launch_ui.h"     // kFirstLaunchTitle: the notices' title
#include "shapes_scanned.h"      // ShapesScanned_Name: a map's name as the lists keep it (safe text, at most 64 bytes)

namespace host
{
	char const kShapesDisclaimerWords[] = "Open Inteng will index this map's shapes and copy them to your local cache of shapes. Make sure the map's author allows "
		"their use before you place them in your own maps.";
	char const kShapesDisclaimerContinueWords[] = "Continue";
	char const kShapesDisclaimerDontLoadWords[] = "Don't load this map's shapes";

	namespace
	{
		// the FOUND form's own measures (first_launch_ui.cpp), so the two notices look alike
		int32_t const kMargin = 12;
		int32_t const kGap = 12;
		int32_t const kButtonHeight = 0x10;
		int32_t const kButtonLeast = 0x32;

		int64_t WidthOf(std::string const &text, std::function<int32_t(unsigned char)> const &widthOf)
		{
			int64_t sum = 0;

			for (char const letter : text)
			{
				sum += widthOf((unsigned char)letter);
			}

			return sum;
		}

		size_t LinesIn(std::string const &text)
		{
			size_t lines = 1;

			for (char const letter : text)
			{
				lines += letter == '\n';
			}

			return lines;
		}
	}

	DialogFormSpec ShapesDisclaimer_Form(std::string const &mapFile, std::function<int32_t(unsigned char)> const &widthOf, int32_t fontHeight, int32_t screenWidth)
	{
		DialogFormSpec spec;
		int32_t const lineHeight = fontHeight > 0 ? fontHeight : 15;
		int32_t const room = screenWidth - 64;

		spec.title = kFirstLaunchTitle;
		spec.width = room > 760 ? 760 : (room < 400 ? 400 : room);

		// the map's name on its own line (the lists' rule: safe text, at most 64 bytes), then the owner's sentence, wrapped to the window
		std::string const name = ShapesScanned_Name(mapFile);
		std::string const wrapped = AllStockMaps_Wrapped((name.empty() ? std::string() : name + "\n\n") + kShapesDisclaimerWords, widthOf,
			spec.width - 2 * kMargin - 1);
		int32_t const wordsHeight = (int32_t)LinesIn(wrapped) * lineHeight;
		DialogWidget words;

		words.type = DialogWidgetType::Label;
		words.text = wrapped;
		words.box = { kMargin, 0x12, spec.width - 2 * kMargin, wordsHeight };
		spec.widgets.push_back(words);

		// the two buttons under the words, a quarter and a half across as the FOUND form's are, each wide enough for its words
		struct Press
		{
			char const *text;
			int32_t answer;
		};

		std::vector<Press> const presses = { { kShapesDisclaimerContinueWords, kShapesDisclaimerContinue },
			{ kShapesDisclaimerDontLoadWords, kShapesDisclaimerDontLoad } };
		int32_t const y = 0x12 + wordsHeight + kGap;
		int32_t x = spec.width / 4;

		for (Press const &press : presses)
		{
			int64_t const textWidth = WidthOf(press.text, widthOf) + 16;
			int32_t const width = textWidth > kButtonLeast ? (int32_t)textWidth : kButtonLeast;
			DialogWidget button;

			button.type = DialogWidgetType::Button;
			button.text = press.text;
			button.answer = press.answer;
			button.box = { x, y + 6, width, kButtonHeight };
			spec.widgets.push_back(button);

			int32_t const next = x + width + 16;
			x = next > spec.width / 2 ? next : spec.width / 2;
		}

		spec.height = y + 6 + 0x3c;
		return spec;
	}
}
