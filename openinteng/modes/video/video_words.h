// video_words.h: THE WORDS VIDEO MODE SAYS TO A PERSON, kept pure so a test can say each one (2026-12-21). Written for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// Import video's refusals start with "Import video: ", a label for the log and for the tests of the importer ("Import video: it is 601 s long; at most 600 s is taken"). A person reading the
// status line after "Not loaded: " does not need it: it is the name of an inside part. VideoWords_ForThePerson takes it out, wherever it stands in the words.
// A refusal always says why: where a decoder gave no words, the words of the place that asked are used instead of an empty reason ("Not previewed: " and nothing after it).
#pragma once

#include <string>

namespace host
{
	// the label Import video puts before its refusals
	inline char const *VideoWords_Label()
	{
		return "Import video: ";
	}

	// `words` with every "Import video: " taken out
	inline std::string VideoWords_ForThePerson(std::string words)
	{
		std::string const label = VideoWords_Label();

		for (size_t at = words.find(label); at != std::string::npos; at = words.find(label, at))
		{
			words.erase(at, label.size());
		}

		return words;
	}

	// the status words after a preview that did not start: the decoder's own reason when it gave one, else the reason this program knows
	inline std::string VideoWords_NotPreviewed(std::string const &decoderWhy, bool hadAPlace)
	{
		if (!decoderWhy.empty())
		{
			return "Not previewed: " + decoderWhy;
		}

		return hadAPlace ? "Not previewed: the decoder gave no reason" : "Not previewed: the screen has no place to show it";
	}

	// the words when the game's film decoder could not be started and said nothing
	inline std::string VideoWords_NoDecoder(std::string const &why)
	{
		return why.empty() ? std::string("Not played: the game's film decoder could not be started") : why;
	}
}
