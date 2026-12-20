// ffmpeg_decoder.h: WHAT THE FFMPEG WRAPPER GIVES video_decode_dispatch.cpp. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The FFmpeg wrapper (video_decode_ffmpeg.cpp, built only with OI_FFMPEG_DECODER) has the same four calls as the game's films decoder (gamefilm.h), in a namespace of its own, so that both can be built
// together and video_decode_dispatch.cpp picks between them. The names are the same on purpose: a third decoder, if there is ever one, takes the same four.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <memory>
#include <string>

#include "video_decode.h"

namespace host
{
	namespace ffmpeg
	{
		char const *EndingsWords();                                   // ".mp4, .m4v, .mov, .3gp, .mkv, .webm, .avi": with their dots, as the game's films decoder's ".smk, .bik" has them, so the two lists join as one
		bool TakesEnding(std::string const &name);                    // a name that ends in one of them (capitals or not)
		VideoImportResult Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why);
	}
}
