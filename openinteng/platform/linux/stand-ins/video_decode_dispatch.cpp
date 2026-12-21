// video_decode_dispatch.cpp: THE FOUR VideoDecode_ NAMES (platform/linux/video_decode.h), CHOOSING BETWEEN THE DECODERS THAT ARE BUILT. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// THE BUILD STATES (CMake): none of the decoders (video_decode_none.cpp refuses in words, and this file is not built); the game's own films only (OI_GAMEFILMS_DECODER); the game's films and FFmpeg
// (OI_GAMEFILMS_DECODER and OI_FFMPEG_DECODER, the wrapper's own, FFmpeg's libraries behind it). The PNG-film test build (OI_PNGFILM_STANDIN) has the names itself. So the day FFmpeg is built the whole
// change is the second option: nothing here is rewritten.
//
// WHICH DECODER OPENS A FILE (limits.ending is the name's ending, small letters with its dot, or ""):
//   1. the file's first bytes are a Smacker or Bink film's (SMK2, SMK4, BIKf to BIKi, and the old revisions, which that decoder refuses in words), and the name's ending is one the OTHER decoder takes
//      (.mp4 ...): refused in words naming both, and nothing is decoded: a name is only a claim;
//   2. the name's ending is the game's films' (.smk, .bik), or the first bytes are theirs: the game's films decoder opens it (it holds the ending against the bytes itself);
//   3. otherwise FFmpeg opens it, when it is built; when it is not, the game's films decoder refuses it in words.
// The words of the endings are the lists joined: ".smk, .bik, .mp4, ...".
// The second decoder is the static FFmpeg wrapper (OI_FFMPEG_DECODER) or the loader of the video library (OI_VIDEO_SYSTEM_LOADER): the same three ffmpeg:: names (ffmpeg_decoder.h) either way
#if defined(OI_FFMPEG_DECODER) || defined(OI_VIDEO_SYSTEM_LOADER)
#define OI_SECOND_DECODER
#endif

#if !defined(OI_PNGFILM_STANDIN) && (defined(OI_GAMEFILMS_DECODER) || defined(OI_SECOND_DECODER))

#include "video_decode.h"

#include <ctype.h>

#ifdef OI_GAMEFILMS_DECODER
#include "gamefilm.h"
#endif

#ifdef OI_SECOND_DECODER
#include "ffmpeg_decoder.h"
#endif

namespace host
{
	namespace
	{
		std::string EndingsJoined()
		{
			std::string words;

#ifdef OI_GAMEFILMS_DECODER
			words = gamefilm::EndingsWords();
#endif

#ifdef OI_SECOND_DECODER
			words += words.empty() ? "" : ", ";
			words += ffmpeg::EndingsWords();
#endif

			return words;
		}

		// a bare ending (".mp4") as a name the decoders' own TakesEnding takes
		std::string AsName(std::string const &ending)
		{
			std::string name = "x";

			for (char const letter : ending)
			{
				name.push_back((char)tolower((unsigned char)letter));
			}

			return name;
		}
	}

	char const *VideoDecode_EndingsWords()
	{
		static std::string const words = EndingsJoined();

		return words.c_str();
	}

	bool VideoDecode_TakesEnding(std::string const &name)
	{
#ifdef OI_GAMEFILMS_DECODER
		if (gamefilm::TakesEnding(name))
		{
			return true;
		}
#endif

#ifdef OI_SECOND_DECODER
		if (ffmpeg::TakesEnding(name))
		{
			return true;
		}
#endif

		return false;
	}

	VideoImportResult VideoDecode_Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why)
	{
#ifdef OI_GAMEFILMS_DECODER
		bool const gameBytes = bytes && gamefilm::TakesBytes(bytes, size);
		bool const gameEnding = !limits.ending.empty() && gamefilm::TakesEnding(AsName(limits.ending));
#ifdef OI_SECOND_DECODER
		bool const otherEnding = !limits.ending.empty() && ffmpeg::TakesEnding(AsName(limits.ending));

		// 1. a name of the other decoder over a game film's bytes
		if (gameBytes && otherEnding && !gameEnding)
		{
			if (out)
			{
				out->reset();
			}

			if (why)
			{
				*why = "Import video: the name ends in " + limits.ending + " but the film inside is Smacker (.smk) or Bink (.bik)";
			}

			return VideoImportResult::NotAVideo;
		}
#endif

		// 2. and 3. (no FFmpeg built): the game's films decoder opens it, or refuses it in words
		if (gameEnding || gameBytes)
		{
			return gamefilm::Open(bytes, size, limits, out, why);
		}

#ifndef OI_SECOND_DECODER
		return gamefilm::Open(bytes, size, limits, out, why);
#endif
#endif

#ifdef OI_SECOND_DECODER
		// 3. FFmpeg opens everything else
		return ffmpeg::Open(bytes, size, limits, out, why);
#endif
	}
}

#endif
