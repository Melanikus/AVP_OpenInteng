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

	// WHAT AN IMPORT COULD NOT READ (added 2026-12-21): a cut or damaged file is still imported, with all of it that could be read, and the import says what was lost.
	// The sound of the file: all of it read (or the file has none), only part of it, or none of it.
	enum class VideoSoundLost
	{
		Nothing,   // all of it was read, or the file has no sound
		Part,      // only part of it could be read: the rest of the clip is silent
		All,       // the file has a sound, and none of it could be read: the clip is silent
	};

	// The words for it: picturesTaken pictures of the picturesThere the file's own tables hold (none lost when there are not more), and its sound. "" when nothing was lost.
	inline std::string VideoWords_ImportLost(long long picturesTaken, long long picturesThere, VideoSoundLost sound)
	{
		if (picturesTaken >= 0 && picturesThere > picturesTaken)
		{
			return "Imported " + std::to_string(picturesTaken) + " of " + std::to_string(picturesThere) + " pictures" +
				(sound == VideoSoundLost::All ? ", without its sound" : sound == VideoSoundLost::Part ? ", with only part of its sound" : "") + ": the rest of the file could not be read";
		}

		if (sound == VideoSoundLost::All)
		{
			return "Imported without its sound: the sound could not be read";
		}

		if (sound == VideoSoundLost::Part)
		{
			return "Imported with only part of its sound: the rest of the sound could not be read";
		}

		return "";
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
