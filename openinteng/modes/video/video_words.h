// video_words.h: THE WORDS VIDEO MODE SAYS TO A PERSON, kept pure so a test can say each one (2026-12-21). Written for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// Import video's refusals start with "Import video: ", a label for the log and for the tests of the importer ("Import video: it is 601 s long; at most 600 s is taken"). A person reading the
// status line after "Not loaded: " does not need it: it is the name of an inside part. VideoWords_ForThePerson takes it out, wherever it stands in the words.
// A refusal always says why: where a decoder gave no words, the words of the place that asked are used instead of an empty reason ("Not previewed: " and nothing after it).
#pragma once

#include <stdint.h>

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

	// THE EMPTY SCREEN'S WORDS, the black Video screen with nothing loaded (2026-12-21). Windows: its words as they were, byte for byte (Media Foundation reads whatever codecs a Windows has, so the list ends in "...").
	// Linux: the same sentence with the endings THIS build reads, from the decoders' own list (`endings`, VideoImport_EndingsWords: ".smk, .bik, .mp4, .m4v, .mov"), the game's own films (.smk, .bik) last,
	// and no "...": it lists only what it reads, so it never promises .mkv. With no decoder built (`anyEnding` false) it says so.
	inline char const *VideoWords_EmptyScreenOnWindows()
	{
		return "Drag and drop a video (.mp4, .mkv, .mov, ...) or use Load -> Browse";
	}

	inline std::string VideoWords_EmptyScreen(bool onLinux, bool anyEnding, std::string const &endings)
	{
		if (!onLinux)
		{
			return VideoWords_EmptyScreenOnWindows();
		}

		if (!anyEnding)
		{
			return "Video import isn't on Linux yet: this build has no video decoder";
		}

		std::string others, films;

		for (size_t at = 0; at < endings.size();)
		{
			size_t const comma = endings.find(',', at);
			size_t const end = comma == std::string::npos ? endings.size() : comma;
			size_t first = at;

			while (first < end && endings[first] == ' ')
			{
				first++;
			}

			std::string const one = endings.substr(first, end - first);
			bool const film = one == ".smk" || one == ".bik";

			if (!one.empty())
			{
				std::string &to = film ? films : others;

				to += (to.empty() ? "" : ", ") + one;
			}

			at = comma == std::string::npos ? endings.size() : comma + 1;
		}

		std::string const list = others.empty() ? films : (films.empty() ? others : others + ", " + films);

		return list.empty() ? "Drag and drop a video or use Load -> Browse" : "Drag and drop a video (" + list + ") or use Load -> Browse";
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

	// A SOUND THE EDITOR DOES NOT TAKE (added 2026-12-21): the film has a sound, of a kind this editor does not read, so the clip comes in silent and says so. `codec` is the sound's short name
	// ("mp3", "opus": letters, digits, . _ - only; "" when it is not known). Words only. Windows says the same thing for a sound Media Foundation does not take, in the same place
	// (VideoImportInfo::soundLeftOut), in its own words (video_import.cpp: "its sound (MP3) is left out: ..."); both are read by Video mode's status line after "silent: "
	inline std::string VideoWords_SoundNotTaken(std::string const &codec)
	{
		// The sound is AAC and is still left out: the editor reads AAC, so it is the FFmpeg on this computer that has no decoder for it (the library says so at its start when it has none, so this is
		// a last word, not a usual one). Said so, not "AAC is left out because only AAC is read"
		if (codec == "aac")
		{
			return "its sound (aac) is left out: the FFmpeg on this computer has no AAC decoder";
		}

		return "its sound (" + (codec.empty() ? std::string("of a kind not known") : codec) + ") is left out: the Linux editor reads only AAC sound";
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

	// A FILE OVER THE MOST A READ TAKES: how big it is, in whole megabytes, and the most. A file that is over by less than a megabyte has the same whole number as the most, and "is 256 MB; at most 256
	// MB is taken" is not a refusal anyone can follow, so it says "is more than 256 MB" (true: it is over the most). Words only
	inline std::string VideoWords_FileTooBig(uint64_t size, uint64_t most)
	{
		uint64_t const sizeMegabytes = size >> 20, mostMegabytes = most >> 20;

		return "is " + (sizeMegabytes > mostMegabytes ? std::to_string((unsigned long long)sizeMegabytes) : "more than " + std::to_string((unsigned long long)mostMegabytes)) + " MB; at most " +
			std::to_string((unsigned long long)mostMegabytes) + " MB is taken";
	}

	// WHERE THE FILM THE PREVIEW PLAYS COMES FROM (added 2026-12-21). The film preview (fmv_preview.h) plays a film from one of two places, and the one who starts it
	// says which, so that its words name the place the film is really in. Before, every film was named "FMVs\<name>": a Video mode Preview that could not start said
	// "the decoder would not open FMVs\preview-5421.smk", a file that was never there, because Preview's own film is in the temp folder.
	enum class VideoFilmFrom
	{
		GameFmvs,      // the game's own FMVs folder: Strategy's Message window, and a test build's -fmvplay
		PreviewTemp,   // Video mode's Preview: its own film, made a moment before in the temp folder (video_mode.h VideoMode_PreviewFolder)
	};

	// the film's own name, without any folder in front of it: the words never show a folder's whole path (a temp folder's path holds the user's own name)
	inline std::string VideoWords_FilmOwnName(std::string const &name)
	{
		size_t const lastSeparator = name.find_last_of("\\/");

		return lastSeparator == std::string::npos ? name : name.substr(lastSeparator + 1);
	}

	// the film as the preview's words name it: "FMVs\message47.smk" for a game film, "the preview film preview-5421.smk in the temp folder" for Preview's own.
	// Words only: nothing is ever opened by them
	inline std::string VideoWords_Film(VideoFilmFrom from, std::string const &name)
	{
		std::string const own = VideoWords_FilmOwnName(name);

		return from == VideoFilmFrom::GameFmvs ? "FMVs\\" + own : "the preview film " + own + " in the temp folder";
	}

	// the words when the film isn't there: a game film can be copied into the game's FMVs; Preview's own film was made a moment before, so something took it away
	inline std::string VideoWords_FilmMissing(VideoFilmFrom from, std::string const &name)
	{
		if (from == VideoFilmFrom::GameFmvs)
		{
			return "No " + VideoWords_Film(from, name) + " to play: copy it into the game folder's FMVs";
		}

		return "Not played: " + VideoWords_Film(from, name) + " is not there any more";
	}
}
