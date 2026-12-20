// See menu_paint.h. Written 2026-11-14 by Melanikus (Dietrich) for AVP_OpenInteng (F3). AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "menu_paint.h"

namespace host
{
	// How wide the font draws a text, after it's made safe as it will be shown: at most kPaintMostLetters letters, summed in 64 bits and
	// held to ui::kPanelMostSide
	static int32_t TextWidth(const char *text, PaintLetterWidth widthOf)
	{
		if (!text || !widthOf)
		{
			return 0;
		}

		std::string const safe = PanelPaint_SafeText(text);
		int64_t width = 0;

		for (size_t i = 0; i < safe.size(); i++)
		{
			int const letter = widthOf((unsigned char)safe[i]);

			width += letter > 0 ? letter : 0;
		}

		return width > ui::kPanelMostSide ? ui::kPanelMostSide : (int32_t)width;
	}

	static int32_t underlineRow = -1;
	static bool menuGlyphs = false;

	void MenuPaint_SetMenuGlyphs(bool on)
	{
		menuGlyphs = on;
	}

	void MenuPaint_SetUnderlineRow(int32_t row)
	{
		underlineRow = row;
	}

	static int32_t HeldToMostSide(int64_t value)
	{
		return value > ui::kPanelMostSide ? ui::kPanelMostSide : (value < 0 ? 0 : (int32_t)value);
	}

	int32_t MenuPaint_ItemHeight(int32_t lineHeight)
	{
		int32_t const line = lineHeight < 1 ? 1 : (lineHeight > kPaintTallestLine ? kPaintTallestLine : lineHeight);

		return line + 2 * kPaintMarginDown;
	}

	void MenuPaint_Measure(const ui::Menu *menus, size_t count, PaintLetterWidth widthOf, int32_t *titleWidths, int32_t *dropWidths, int32_t *cascadeWidths)
	{
		if (!menus || !titleWidths || !dropWidths)
		{
			return;
		}

		// each cascade as wide as its widest row (FUN_004b6f70 0x4b6fb9-0x4b6fff: the widest words + 2 x the margin, BAR-11)
		for (size_t m = 0; cascadeWidths && m < ui::kMenuMostMenus; m++)
		{
			for (size_t i = 0; i < ui::kMenuMostItems; i++)
			{
				int32_t widest = 0;

				for (size_t k = 0; m < count && i < menus[m].count && k < menus[m].items[i].subCount && menus[m].items[i].subItems; k++)
				{
					ui::MenuItem const &row = menus[m].items[i].subItems[k];
					int32_t const words = HeldToMostSide((int64_t)TextWidth(row.name, widthOf) + TextWidth(row.tag, widthOf));

					widest = words > widest ? words : widest;
				}

				cascadeWidths[m * ui::kMenuMostItems + i] = widest > 0 ? HeldToMostSide((int64_t)widest + 2 * kPaintMarginAcross) : 0;
			}
		}

		for (size_t m = 0; m < count; m++)
		{
			int32_t widestName = 0;
			int32_t widestKeys = 0;
			bool hasSubMenu = false;

			for (size_t i = 0; i < menus[m].count; i++)
			{
				// An item's words are its name and, right after it, its tag (A6)
				int32_t const name = HeldToMostSide((int64_t)TextWidth(menus[m].items[i].name, widthOf) + TextWidth(menus[m].items[i].tag, widthOf));
				int32_t const keys = TextWidth(menus[m].items[i].keys, widthOf);

				widestName = name > widestName ? name : widestName;
				hasSubMenu = hasSubMenu || menus[m].items[i].subMenu;
				widestKeys = keys > widestKeys ? keys : widestKeys;
			}

			titleWidths[m] = HeldToMostSide((int64_t)TextWidth(menus[m].title, widthOf) + 2 * kPaintMarginAcross);
			// The words and the keys are each drawn in a box of their own, with the margin each side of each, and the gap between
			dropWidths[m] = HeldToMostSide((int64_t)widestName + 2 * kPaintMarginAcross + (widestKeys > 0 ? kMenuKeysGap + widestKeys + 2 * kPaintMarginAcross : 0) + (hasSubMenu ? kMenuSubMarkRoom : 0));
		}
	}

	// One line, fitted to its box, added while there's room
	static void AddLine(const char *text, const ui::Box &box, PaintLetterWidth widthOf, int32_t lineHeight, PaintText *lines, size_t mostLines,
		size_t *lineCount)
	{
		if (*lineCount < mostLines && text && PanelPaint_FitText(text, box, widthOf, lineHeight, &lines[*lineCount]))
		{
			lines[*lineCount].menuFont = true;   // inteng's own menu font when it was read (panel_pass.h)
			(*lineCount)++;
		}
	}

	static void AddBox(const ui::Box &box, uint32_t colour, PaintBox *boxes, size_t mostBoxes, size_t *boxCount)
	{
		if (*boxCount < mostBoxes && box.width > 0 && box.height > 0)
		{
			PaintBox const paint = { box.x, box.y, box.width, box.height, colour };

			boxes[*boxCount] = paint;
			(*boxCount)++;
		}
	}

	// The underline of the letter at place access of the line just drawn (FUN_0046ce70 0x46cffb-0x46d04d: the letter's width along the glyph's LAST row, in the words' own colour; view-state-table.md
	// H-5c). The line is what was drawn (cut with ".." when it did not fit): a letter past what was drawn is not underlined. NAMED: the row is our font's last (lineHeight - 2 under the line's top) until
	// inteng's own menu font is drawn.
	static void AddUnderline(const PaintText &line, int32_t access, PaintLetterWidth widthOf, int32_t lineHeight, PaintBox *boxes, size_t mostBoxes, size_t *boxCount)
	{
		if (access < 0 || (size_t)access >= line.text.size() || !widthOf)
		{
			return;
		}

		if (line.text.size() >= 2 && line.text.compare(line.text.size() - 2, 2, "..") == 0 && (size_t)access >= line.text.size() - 2)
		{
			return;
		}

		int64_t x = line.x;

		for (int32_t i = 0; i < access; i++)
		{
			int const w = widthOf((unsigned char)line.text[(size_t)i]);

			x += w > 0 ? w : 0;
		}

		int const letter = widthOf((unsigned char)line.text[(size_t)access]);
		ui::Box const under = { HeldToMostSide(x), line.y + (underlineRow >= 0 ? underlineRow : lineHeight - 2), letter > 0 ? letter : 0, 1 };

		AddBox(under, line.colour, boxes, mostBoxes, boxCount);
	}

	void MenuPaint_Plan(const ui::MenuBar &bar, const ui::Menu *menus, PaintLetterWidth widthOf, int32_t lineHeight, PaintText *lines,
		size_t mostLines, size_t *lineCount, PaintBox *boxes, size_t mostBoxes, size_t *boxCount, bool greyOff)
	{
		*lineCount = 0;
		*boxCount = 0;

		if (!menus || !lines || !boxes || !bar.Loaded())
		{
			return;
		}

		int const open = bar.OpenMenu();

		// The open menu's title is the bar's pointed item: its band is ORANGE (H-5d), drawn before its words
		if (open >= 0)
		{
			AddBox(bar.TitleBox((size_t)open), kMenuPointedColour, boxes, mostBoxes, boxCount);
		}
		else if (bar.PointedTitle() >= 0)
		{
			// a bare title (its menu is one row with its own words) under the pointer, no menu open: lit as an open title is. Our difference from inteng, which lights nothing until a
			// press (BAR-4); it lets a picture taken before the press show the entry about to be pressed (Added 2026-12-20 for the AvP port).
			AddBox(bar.TitleBox((size_t)bar.PointedTitle()), kMenuPointedColour, boxes, mostBoxes, boxCount);
		}

		for (size_t m = 0; m < ui::kMenuMostMenus && bar.TitleBox(m).height > 0; m++)
		{
			size_t const was = *lineCount;

			AddLine(menus[m].title, bar.TitleBox(m), widthOf, lineHeight, lines, mostLines, lineCount);

			if (*lineCount > was)
			{
				AddUnderline(lines[was], menus[m].titleAccess, widthOf, lineHeight, boxes, mostBoxes, boxCount);
			}
		}

		if (open < 0)
		{
			return;
		}

		ui::Box const drop = bar.DropBox();
		int32_t const itemHeight = MenuPaint_ItemHeight(lineHeight);

		AddBox(drop, kMenuBlueColour, boxes, mostBoxes, boxCount);   // FUN_004b6f70: the drop-down's surface filled BLUE (style +0x30)

		for (size_t row = 0; row < bar.ShownItems(); row++)
		{
			size_t const item = bar.FirstShownItem() + row;
			const ui::MenuItem &entry = menus[open].items[item];
			ui::Box const rowBox = { drop.x, (int32_t)((int64_t)drop.y + (int64_t)row * itemHeight), drop.width, itemHeight };

			// the pointed row's background is ORANGE (FUN_004b6c50 in the row's band, H-5d); an "on" item has no band: its words turn YELLOW (H-5e)
			if ((int)item == bar.LitItem())
			{
				AddBox(rowBox, kMenuPointedColour, boxes, mostBoxes, boxCount);
			}

			uint32_t const words = greyOff && !bar.IsEnabled((size_t)open, item) ? kMenuOffColour : (bar.IsChecked((size_t)open, item) ? kMenuOnColour : 0xFFFFFFFFu);
			size_t const firstLine = *lineCount;

			// The keys sit at the row's right, and the words have the rest of the row, less the gap
			int32_t const keysWidth = TextWidth(entry.keys, widthOf);
			int64_t const keysRoom = entry.keys ? (int64_t)keysWidth + 2 * kPaintMarginAcross : 0;
			int64_t const nameRoom = (int64_t)drop.width - (entry.keys ? keysRoom + kMenuKeysGap : 0);
			ui::Box const nameBox = { drop.x, rowBox.y, HeldToMostSide(nameRoom), itemHeight };

			// A tag goes right after the name and is never cut: the name gets the room the tag leaves, shortened with the game's own ".." when
			// it doesn't fit, and the tag is drawn right after what was drawn of the name (Melanikus: "[wip] besides them"). (Added 2026-11-15
			// by Melanikus (Frost), A6.)
			int32_t const tagWidth = TextWidth(entry.tag, widthOf);
			ui::Box wordsBox = nameBox;

			wordsBox.width = HeldToMostSide((int64_t)nameBox.width - tagWidth);

			size_t const before = *lineCount;

			AddLine(entry.name, wordsBox, widthOf, lineHeight, lines, mostLines, lineCount);

			if (entry.tag)
			{
				int32_t const drawn = *lineCount > before ? TextWidth(lines[before].text.c_str(), widthOf) : 0;
				ui::Box const tagBox = { (int32_t)((int64_t)nameBox.x + drawn), rowBox.y, HeldToMostSide((int64_t)tagWidth + 2 * kPaintMarginAcross), itemHeight };

				AddLine(entry.tag, tagBox, widthOf, lineHeight, lines, mostLines, lineCount);
			}

			if (entry.keys && nameRoom > 0)
			{
				ui::Box const keysBox = { (int32_t)((int64_t)drop.x + drop.width - keysRoom), rowBox.y, HeldToMostSide(keysRoom), itemHeight };

				AddLine(entry.keys, keysBox, widthOf, lineHeight, lines, mostLines, lineCount);
			}

			for (size_t l = firstLine; l < *lineCount; l++)
			{
				lines[l].colour = words;
			}

			// the name is the row's first line
			if (*lineCount > firstLine)
			{
				AddUnderline(lines[firstLine], entry.access, widthOf, lineHeight, boxes, mostBoxes, boxCount);
			}

			// a sub-menu's row: inteng's glyph 2 (a right-pointing triangle) in the words' colour, its 16-pixel cell at the row's right (NAMED: inteng puts it at the surface's width less
			// its margin, style +0x48, not read: here the cell ends at the row's right edge); ">" in the small font when inteng's font was not read
			if (entry.subMenu && *lineCount < mostLines)
			{
				PaintText mark;

				mark.text = menuGlyphs ? std::string(1, (char)2) : std::string(">");
				mark.x = (int32_t)((int64_t)drop.x + drop.width - (menuGlyphs ? kMenuSubMarkRoom : kPaintMarginAcross + (widthOf ? widthOf('>') : 0)));
				mark.y = *lineCount > firstLine ? lines[firstLine].y : rowBox.y;
				mark.colour = words;
				mark.menuFont = menuGlyphs;
				lines[(*lineCount)++] = mark;
			}
		}

		// THE CASCADE (BAR-11, BAR-12): the lit item's rows in a box of their own beside the drop-down, drawn as a drop-down is (blue, the lit row orange, an "on" row's words yellow, the
		// underlined letter); it is drawn after the drop-down, as inteng blits it after (FUN_004b6a00 at 0x4b82bd)
		int const owner = bar.CascadeOf();
		ui::Box const cascade = bar.CascadeBox();

		if (owner < 0 || cascade.height <= 0)
		{
			return;
		}

		ui::MenuItem const &holder = menus[open].items[owner];

		AddBox(cascade, kMenuBlueColour, boxes, mostBoxes, boxCount);

		for (size_t row = 0; row < holder.subCount && (int64_t)(row + 1) * itemHeight <= cascade.height; row++)
		{
			ui::MenuItem const &entry = holder.subItems[row];
			ui::Box const rowBox = { cascade.x, (int32_t)((int64_t)cascade.y + (int64_t)row * itemHeight), cascade.width, itemHeight };

			if ((int)row == bar.CascadeLit())
			{
				AddBox(rowBox, kMenuPointedColour, boxes, mostBoxes, boxCount);
			}

			size_t const firstLine = *lineCount;

			AddLine(entry.name, rowBox, widthOf, lineHeight, lines, mostLines, lineCount);

			if (*lineCount > firstLine)
			{
				lines[firstLine].colour = bar.IsCascadeChecked(row) ? kMenuOnColour : 0xFFFFFFFFu;
				AddUnderline(lines[firstLine], entry.access, widthOf, lineHeight, boxes, mostBoxes, boxCount);
			}
		}
	}
}
