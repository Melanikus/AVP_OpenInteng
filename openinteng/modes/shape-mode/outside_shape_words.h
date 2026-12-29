// outside_shape_words.h: WHAT AN UPDATE OF THE OUTSIDE SHAPES SAYS ON THE STATUS LINE: the shapes it brought up to date from their own files, the notes of their
// pictures, and the shapes it REFUSED, which keep the level's own copy. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHY THE REFUSALS ARE SAID HERE: the update (editor_prompts.cpp OutsideShapesUpdate) refuses a shape whole when its file cannot be read, when what it would make is not
// a shape the game takes (a picture list that cannot be mended, picture_zero.h), or the whole update when the level would pass what the game's loader takes. A refusal
// is right (Tao 3: reject whole what fails), and it must be SAID where the mapper looks, not only in the log: else the mapper takes the level as brought up to date when
// it is not. The status line names each refused shape with a short reason; the log keeps the whole of it.
//
// THE NAMES AND THE REASONS ARE THE LEVEL'S OWN TEXT, so they are hostile (Tao 3): a shape's name is its SHPEXTFN as the level holds it (shape_update.cpp
// ShapeUpdate_FileName checks no letter of it), and a refused one is any bytes at all. Each is shown made safe by the one rule every status answer goes through
// (OnlineScreens_SafeName, as panel_paint.cpp PanelPaint_SafeText uses it: each letter 32 to 126, any other a '?', ending at a 0), and held to a most of letters, here,
// where the words are made: so the status line, the harness's state line and every other reader of the words get them safe, not only the panel that draws them.
//
// No editor state and nothing of Windows: tests/host_outside_shape_words_test.cpp runs it on its own.
#pragma once

#include <stddef.h>

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

#include "online_screens.h"   // OnlineScreens_SafeName: the one making-safe of text from outside

// The most letters a name, and a reason, is shown with (ours, 2026-12-28): a name past 63 letters is no file name a mapper reads at a glance, and a reason is
// already the first clause of the update's words, at most 100 letters and "..." (OutsideShapes_ShortReason)
size_t const kOutsideShapesMostNameLetters = 63;
size_t const kOutsideShapesMostReasonLetters = 128;

// Text of the level's as the line shows it: made safe, at most mostLetters letters, then "..." when there were more before its first 0
inline std::string OutsideShapes_Shown(std::string const &text, size_t mostLetters)
{
	std::vector<char> safe(mostLetters + 1u, '\0');

	OnlineScreens_SafeName(text.data(), text.size(), safe.data(), safe.size());

	std::string const shown(safe.data());
	size_t const zero = text.find('\0');
	size_t const letters = zero == std::string::npos ? text.size() : zero;

	return letters > shown.size() ? shown + "..." : shown;
}

// One refusal of an update: the shape's file name and a short reason. A refusal with no name is the WHOLE update's (the level as it would be is refused: then no shape
// of it was brought up to date, whatever was made before)
struct OutsideShapeRefused
{
	std::string name;
	std::string reason;
};

// The short reason of a refusal, for the status line: the first clause of the update's own words (up to its first ": " or "; "), at most 100 letters, or the
// fallback when there are none. (The update's result alone can mislead there: a shape whose pictures cannot be mended comes back as "the level's shape can't be
// read", while its own words say "no number from 1 to 4095 is free".) The whole words stay in the log.
inline std::string OutsideShapes_ShortReason(std::string const &why, char const *fallback)
{
	size_t const kMostLetters = 100;
	size_t end = why.size();
	size_t const colon = why.find(": "), semicolon = why.find("; ");

	end = colon < end ? colon : end;
	end = semicolon < end ? semicolon : end;

	if (end == 0)
	{
		return fallback ? fallback : "";
	}

	return end > kMostLetters ? why.substr(0, kMostLetters) + "..." : why.substr(0, end);
}

// The status line's words of one update: "" when it brought nothing up to date and refused nothing.
// - brought up to date (refreshed: one file name for each shape, in the level's order): "Outside shapes brought up to date from their own files: A, B (2 shapes)", at most 8
//   files then "and N more files", then pictureNotes as given (each note begins "; ");
// - refused: "Outside shapes not brought up to date, the level's own copies are kept (the log says why): C (its short reason)", at most 4 then "and N more"; a refusal
//   of the whole update says "the level's own outside shapes are all kept: <its reason>" and leaves out every shape said brought up to date
inline std::string OutsideShapes_Words(std::vector<std::string> const &refreshed, std::string const &pictureNotes, std::vector<OutsideShapeRefused> const &refused)
{
	std::string words;
	std::string whole;

	for (OutsideShapeRefused const &one : refused)
	{
		if (one.name.empty())
		{
			whole = one.reason;
			break;
		}
	}

	if (!refreshed.empty() && whole.empty())
	{
		std::vector<std::pair<std::string, int> > named;

		for (std::string const &one : refreshed)
		{
			auto const same = std::find_if(named.begin(), named.end(), [&one](std::pair<std::string, int> const &n) { return n.first == one; });

			if (same == named.end())
			{
				named.push_back(std::make_pair(one, 1));
			}
			else
			{
				same->second++;
			}
		}

		words = "Outside shapes brought up to date from their own files:";

		for (size_t i = 0; i < named.size() && i < 8; i++)
		{
			words += (i ? ", " : " ") + OutsideShapes_Shown(named[i].first, kOutsideShapesMostNameLetters) + (named[i].second > 1 ? " (" + std::to_string(named[i].second) + " shapes)" : std::string());
		}

		if (named.size() > 8)
		{
			words += " and " + std::to_string(named.size() - 8) + " more files";
		}

		words += OutsideShapes_Shown(pictureNotes, pictureNotes.size());   // made safe too, as they name the files (at most four notes: OutsidePictureNotesWords)
	}

	if (!whole.empty())
	{
		return "Outside shapes not brought up to date, the level's own outside shapes are all kept: " + OutsideShapes_Shown(whole, kOutsideShapesMostReasonLetters) + " (the log says more)";
	}

	size_t said = 0, more = 0;
	std::string refusedWords;

	for (OutsideShapeRefused const &one : refused)
	{
		if (said < 4)
		{
			refusedWords += (said ? ", " : " ") + OutsideShapes_Shown(one.name, kOutsideShapesMostNameLetters)
				+ (one.reason.empty() ? std::string() : " (" + OutsideShapes_Shown(one.reason, kOutsideShapesMostReasonLetters) + ")");
			said++;
		}
		else
		{
			more++;
		}
	}

	if (said == 0)
	{
		return words;
	}

	if (more > 0)
	{
		refusedWords += " and " + std::to_string(more) + " more";
	}

	return words + (words.empty() ? "" : "; ") + "Outside shapes not brought up to date, the level's own copies are kept (the log says why):" + refusedWords;
}
