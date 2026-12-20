// text_wrap.h: words cut into lines by their WIDTH in pixels, for a window whose label is one line (the slicer's result words). AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// The slicer window used to cut its words every 70 letters; wide letters made a line wider than the window, and what did not fit in the lines given was dropped with no sign. TextWrap
// measures each line with the caller's own width function (the dialogs' font), keeps every word in order, breaks a word wider than the width into pieces that fit, and when the lines
// allowed are not enough ends the last one with "..." (still within the width) and says so.

#pragma once

#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

namespace host
{
	// The words cut at spaces into at most `most` lines, none wider than `width` by widthOf. *cut (when given) says whether words were left out for want of lines: the last line then ends in
	// "...". A width too small for even one letter gives the lines of single letters it can, never a hang. The words are read once: a hostile text of any length costs time in proportion.
	inline std::vector<std::string> TextWrap(std::string const &words, int32_t width, size_t most, std::function<int32_t(std::string const &)> const &widthOf, bool *cut)
	{
		std::vector<std::string> lines;
		std::string line;
		size_t at = 0;
		bool left = false;

		while (at < words.size())
		{
			size_t const space = words.find(' ', at);
			std::string word = words.substr(at, space == std::string::npos ? std::string::npos : space - at);

			at = space == std::string::npos ? words.size() : space + 1;

			if (word.empty())
			{
				continue;
			}

			// a word wider than a whole line is broken into the pieces that fit (a piece of at least one letter)
			while (!word.empty())
			{
				std::string const joined = line.empty() ? word : line + " " + word;

				if (widthOf(joined) <= width)
				{
					line = joined;
					word.clear();
					continue;
				}

				if (!line.empty())
				{
					// the line is full: it goes, the word starts the next one
					lines.push_back(line);
					line.clear();

					if (lines.size() >= most)
					{
						left = true;
						break;
					}

					continue;
				}

				// the word alone is wider than a line: its longest front that fits (one letter at least) is the line
				size_t letters = 1;

				while (letters < word.size() && widthOf(word.substr(0, letters + 1)) <= width)
				{
					letters++;
				}

				lines.push_back(word.substr(0, letters));
				word.erase(0, letters);

				if (lines.size() >= most && !word.empty())
				{
					left = true;
					break;
				}
			}

			if (left || lines.size() >= most)
			{
				left = left || at < words.size() || !line.empty();
				break;
			}
		}

		if (!line.empty() && lines.size() < most)
		{
			lines.push_back(line);
		}
		else if (!line.empty())
		{
			left = true;
		}

		if (lines.size() > most)
		{
			lines.resize(most);
			left = true;
		}

		if (left && !lines.empty())
		{
			// the last line gives up words from its end until it and "..." fit
			std::string &last = lines.back();

			while (!last.empty() && widthOf(last + "...") > width)
			{
				size_t const space = last.rfind(' ');

				last.resize(space == std::string::npos ? last.size() - 1 : space);
			}

			last += "...";
		}

		if (cut)
		{
			*cut = left;
		}

		return lines;
	}
}
