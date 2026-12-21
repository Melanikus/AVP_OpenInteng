// See panel_paint.h. Written 2026-11-14 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "panel_paint.h"

#include <string.h>

#include "online_screens.h"
#include "screen_names.h"

namespace host
{
	std::string PanelPaint_SafeText(const std::string &text)
	{
		char safe[kPaintMostLetters + 1];
		OnlineScreens_SafeName(text.data(), text.size(), safe, sizeof(safe));
		return std::string(safe);
	}

	std::string PanelPaint_AnswerText(const std::string &words, size_t size)
	{
		// The paths are cut and the words fit first, then made safe: the safe text is at most kPaintMostLetters (255) and the buffers are smaller, so it clips nothing here, and it
		// still makes every letter outside the font a '?' and ends the words at the first 0
		return PanelPaint_SafeText(ScreenNames_CutFit(words, size < kPaintMostLetters + 1 ? size : kPaintMostLetters + 1));
	}

	std::string PanelPaint_AnswerText(const std::string &words, size_t size, std::string *wholeForLog)
	{
		std::string const shown = PanelPaint_AnswerText(words, size);

		if (!wholeForLog)
		{
			return shown;
		}

		wholeForLog->clear();

		// The whole words as the status line would show them if it had the room: the paths cut to their names, and each letter by the safe text's own rule (32 to 126 as they
		// are, any other a '?'), but going on past a zero byte, so nothing after one is lost either, and with no cap but the log's own
		std::string const cut = ScreenNames_Cut(words);
		std::string whole;

		whole.reserve(cut.size() < kPaintMostLogLetters ? cut.size() : kPaintMostLogLetters);

		for (size_t i = 0; i < cut.size() && i < kPaintMostLogLetters; i++)
		{
			unsigned char const letter = (unsigned char)cut[i];

			whole += (letter >= 32 && letter <= 126) ? (char)letter : '?';
		}

		if (cut.size() > kPaintMostLogLetters)
		{
			whole += " ... (the words were cut at " + std::to_string(kPaintMostLogLetters) + " letters)";
		}

		// the status line has them all: nothing extra for the log
		if (whole != shown)
		{
			*wholeForLog = whole;
		}

		return shown;
	}

	bool PanelPaint_AnswerLogWanted(const std::string &whole, std::string *last)
	{
		bool const wanted = !whole.empty() && whole != *last;

		*last = whole;   // every answer is kept, logged or not, so any other answer in between lets the same words go again
		return wanted;
	}

	std::string PanelPaint_StatusFit(const std::string &text, int64_t room, PaintLetterWidth widthOf)
	{
		// the clauses go to the byte cap first (the safe text clips at kPaintMostLetters letters, and a clip would take the newest clause), then the words are made safe
		std::string const safe = PanelPaint_AnswerText(text, kPaintMostLetters + 1);

		if (!widthOf || room <= 0)
		{
			return safe;
		}

		// the width as the game's cutter counts it: each letter's width from 0 to 1000 (a font that says more or less is held to it), summed in 64 bits
		auto const widthOfWords = [&](std::string const &words)
		{
			int64_t width = 0;

			for (char const letter : words)
			{
				int const one = widthOf((unsigned char)letter);

				width += one < 0 ? 0 : one > 1000 ? 1000 : one;
			}

			return width;
		};

		std::string const kept = ScreenNames_ClausesThatFit(safe, [&](std::string const &candidate) { return widthOfWords(candidate) <= room; });

		// not even the newest clause fits: it is the one the width fit cuts at its end
		return kept.empty() ? ScreenNames_NewestClause(safe) : kept;
	}

	bool PanelPaint_FitText(const std::string &text, const ui::Box &box, PaintLetterWidth widthOf, int32_t lineHeight, PaintText *out)
	{
		if (!out || !widthOf)
		{
			return false;
		}

		// The room inside the margin, and the line's height as counted (1 to kPaintTallestLine), in 64 bits
		int64_t const room = (int64_t)box.width - 2 * kPaintMarginAcross;
		int64_t const height = (int64_t)box.height - 2 * kPaintMarginDown;
		int64_t const line = lineHeight < 1 ? 1 : lineHeight > kPaintTallestLine ? kPaintTallestLine : lineHeight;

		// No room, or a box so near the end of the numbers that its text's place wouldn't fit one (the layout never gives one)
		if (room <= 0 || height < line || (int64_t)box.x + kPaintMarginAcross > INT32_MAX || (int64_t)box.y + kPaintMarginDown > INT32_MAX)
		{
			return false;
		}

		// Made safe, then cut. The safe text is at most kPaintMostLetters, so it always fits here with its 0. The room is at most a 32-bit
		// side, so it fits an int, and the game's cutting adds at most 1000 a letter for at most 255 letters, so its sum can't overflow.
		std::string const safe = PanelPaint_SafeText(text);
		char letters[kPaintMostLetters + 1];
		memcpy(letters, safe.data(), safe.size());
		letters[safe.size()] = '\0';
		OnlineScreens_FitToWidth(letters, (int)room, widthOf);

		if (letters[0] == '\0')
		{
			return false;
		}

		out->text = letters;
		out->x = (int32_t)((int64_t)box.x + kPaintMarginAcross);
		out->y = (int32_t)((int64_t)box.y + kPaintMarginDown);
		return true;
	}

	int PanelPaint_LayerOf(const PaintBox &box)
	{
		return box.top ? 2 : box.overlay ? 1 : 0;
	}

	int PanelPaint_LayerOf(const PaintText &text)
	{
		return text.top ? 2 : text.overlay ? 1 : 0;
	}

	bool PanelPaint_CutBox(const PaintBox &box, int32_t width, int32_t height, PaintBox *out)
	{
		if (!out)
		{
			return false;
		}

		// Its edges, held to the window's, in 64 bits. A box, or a window, of no size or of a size below 0 ends up with no room between its
		// edges, so the test after this refuses it with every other box that has no part inside.
		int64_t const left = box.x < 0 ? 0 : (int64_t)box.x;
		int64_t const top = box.y < 0 ? 0 : (int64_t)box.y;
		int64_t const rightEnd = (int64_t)box.x + box.width;
		int64_t const bottomEnd = (int64_t)box.y + box.height;
		int64_t const right = rightEnd > width ? (int64_t)width : rightEnd;
		int64_t const bottom = bottomEnd > height ? (int64_t)height : bottomEnd;

		if (right <= left || bottom <= top)
		{
			return false;
		}

		out->x = (int32_t)left;
		out->y = (int32_t)top;
		out->width = (int32_t)(right - left);
		out->height = (int32_t)(bottom - top);
		out->colour = box.colour;
		out->texture = box.texture;
		return true;
	}

	size_t PanelPaint_Plan(const ui::PanelLayout &layout, const PanelTexts &texts, PaintLetterWidth widthOf, int32_t lineHeight,
		PaintText *items, size_t mostItems)
	{
		if (!items)
		{
			return 0;
		}

		struct Line { const ui::Box *box; const std::string *text; };
		std::string const tooSmall = kPaintTooSmall;
		Line const lines[4] =
		{
			{ &layout.toolbar, &texts.toolbar },
			{ &layout.list, &texts.list },
			{ &layout.fields, &texts.fields },
			{ &layout.status, layout.roomy ? &texts.status : &tooSmall },
		};

		size_t count = 0;

		size_t const kStatusLine = 3;   // the last of the four: the status line

		for (size_t i = 0; i < 4 && count < mostItems; i++)
		{
			// the status line's earlier clauses go before the width fit cuts its end (PanelPaint_StatusFit)
			std::string const text = i == kStatusLine && layout.roomy ? PanelPaint_StatusFit(*lines[i].text, (int64_t)lines[i].box->width - 2 * kPaintMarginAcross, widthOf) : *lines[i].text;

			if (PanelPaint_FitText(text, *lines[i].box, widthOf, lineHeight, &items[count]))
			{
				count++;
			}
		}

		return count;
	}
}
