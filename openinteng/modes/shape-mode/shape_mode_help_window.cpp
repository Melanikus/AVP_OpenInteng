// See shape_mode_help.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE WINDOW. Three columns of labels (the menu entry, what it does, whether it changes the level), each column's words cut into lines of its own width, a row as tall as its tallest
// column; the rows fill a page, and a table that does not fit goes over several: Back and Next turn the pages, Close or Esc shuts the window. The last page holds the keys' line.

#include <stdint.h>

#include <string>
#include <vector>

#include "dialog_box.h"
#include "dialogs.h"
#include "shape_mode_help.h"

namespace
{
	int32_t const kBackAnswer = 21, kNextAnswer = 22;

	int32_t const kLineHeight = 18;
	int32_t const kRowGap = 8;
	int32_t const kHeadAt = 24;              // the column heads (under the window's title bar)
	int32_t const kTop = 52;                 // the first row's top, under the column heads
	int32_t const kPageHeight = 19 * kLineHeight;   // the rows' room on a page
	int32_t const kWindowWidth = 740;
	int32_t const kEntryAt = 16, kEntryWidth = 160, kEntryChars = 22;
	int32_t const kDoesAt = 184, kDoesWidth = 400, kDoesChars = 56;
	int32_t const kChangesAt = 596, kChangesWidth = 130, kChangesChars = 17;
	size_t const kKeysChars = 100;

	// The words cut into lines of at most `width` letters, at spaces
	std::vector<std::string> Lines(std::string const &words, size_t width)
	{
		std::vector<std::string> lines;
		std::string line;
		size_t at = 0;

		while (at < words.size())
		{
			size_t const space = words.find(' ', at);
			std::string const word = words.substr(at, space == std::string::npos ? std::string::npos : space - at);

			if (!line.empty() && line.size() + 1 + word.size() > width)
			{
				lines.push_back(line);
				line.clear();
			}

			line += (line.empty() ? "" : " ") + word;
			at = space == std::string::npos ? words.size() : space + 1;
		}

		if (!line.empty())
		{
			lines.push_back(line);
		}

		return lines;
	}

	host::DialogWidget Label(std::string const &text, int32_t x, int32_t y, int32_t width)
	{
		host::DialogWidget label;

		label.type = host::DialogWidgetType::Label;
		label.text = text;
		label.box = { x, y, width, kLineHeight };
		return label;
	}

	host::DialogWidget Button(std::string const &text, int32_t answer, int32_t x, int32_t y, bool enabled)
	{
		host::DialogWidget button;

		button.type = host::DialogWidgetType::Button;
		button.text = text;
		button.answer = answer;
		button.enabled = enabled;
		button.box = { x, y, 90, 22 };
		return button;
	}

	// One thing on a page: a row of the table (three columns) or the keys' line (one)
	struct Item
	{
		std::vector<std::string> entry, does, changes;
		bool keys = false;

		int32_t Lines() const
		{
			size_t most = entry.size() > does.size() ? entry.size() : does.size();

			most = changes.size() > most ? changes.size() : most;
			return (int32_t)most;
		}

		int32_t Height() const
		{
			return Lines() * kLineHeight + kRowGap;
		}
	};

	std::vector<Item> Items()
	{
		std::vector<Item> items;

		for (host::ShapeModeHelpRow const &row : host::ShapeModeHelp_Rows())
		{
			Item item;

			item.entry = Lines(row.entry, (size_t)kEntryChars);
			item.does = Lines(row.does, (size_t)kDoesChars);
			item.changes = Lines(row.changes, (size_t)kChangesChars);
			items.push_back(item);
		}

		Item keys;

		keys.keys = true;
		keys.does = Lines(host::ShapeModeHelp_Keys(), kKeysChars);
		items.push_back(keys);
		return items;
	}

	// The items cut into pages: as many in a row as the page's room holds (an item is never cut across two)
	std::vector<std::vector<Item>> Pages()
	{
		std::vector<std::vector<Item>> pages(1);
		int32_t used = 0;

		for (Item const &item : Items())
		{
			if (used > 0 && used + item.Height() > kPageHeight)
			{
				pages.emplace_back();
				used = 0;
			}

			pages.back().push_back(item);
			used += item.Height();
		}

		return pages;
	}

	void Open(size_t page)
	{
		std::vector<std::vector<Item>> const pages = Pages();

		if (page >= pages.size())
		{
			page = pages.size() - 1;
		}

		host::DialogFormSpec spec;

		spec.title = "Shape Mode: help";
		spec.width = kWindowWidth;
		spec.height = kTop + kPageHeight + 70;

		spec.widgets.push_back(Label("Menu entry", kEntryAt, kHeadAt, kEntryWidth));
		spec.widgets.push_back(Label("What it does", kDoesAt, kHeadAt, kDoesWidth));
		spec.widgets.push_back(Label("Changes the level?", kChangesAt, kHeadAt, kChangesWidth));

		int32_t y = kTop;

		for (Item const &item : pages[page])
		{
			if (item.keys)
			{
				for (size_t l = 0; l < item.does.size(); l++)
				{
					spec.widgets.push_back(Label(item.does[l], kEntryAt, y + (int32_t)l * kLineHeight, kWindowWidth - 32));
				}
			}
			else
			{
				for (size_t l = 0; l < item.entry.size(); l++)
				{
					spec.widgets.push_back(Label(item.entry[l], kEntryAt, y + (int32_t)l * kLineHeight, kEntryWidth));
				}

				for (size_t l = 0; l < item.does.size(); l++)
				{
					spec.widgets.push_back(Label(item.does[l], kDoesAt, y + (int32_t)l * kLineHeight, kDoesWidth));
				}

				for (size_t l = 0; l < item.changes.size(); l++)
				{
					spec.widgets.push_back(Label(item.changes[l], kChangesAt, y + (int32_t)l * kLineHeight, kChangesWidth));
				}
			}

			y += item.Height();
		}

		int32_t const buttonsAt = kTop + kPageHeight + 24;
		bool const last = page + 1 == pages.size();

		spec.widgets.push_back(Button("Back", kBackAnswer, kEntryAt, buttonsAt, page > 0));
		spec.widgets.push_back(Button("Next", kNextAnswer, kEntryAt + 100, buttonsAt, !last));
		spec.widgets.push_back(Label("Page " + std::to_string((unsigned long long)(page + 1)) + " of " + std::to_string((unsigned long long)pages.size()), kEntryAt + 210, buttonsAt + 2, 120));
		spec.widgets.push_back(Button("Close", host::kDialogEscape, kWindowWidth - 16 - 90, buttonsAt, true));
		spec.returnAnswer = last ? host::kDialogEscape : kNextAnswer;

		host::Dialogs_Form(spec, [page](int32_t answer, std::vector<host::DialogWidget> const &)
		{
			if (answer == kNextAnswer)
			{
				Open(page + 1);
			}
			else if (answer == kBackAnswer && page > 0)
			{
				Open(page - 1);
			}
		});
	}
}

void host::ShapeModeHelp_Open()
{
	Open(0);
}
