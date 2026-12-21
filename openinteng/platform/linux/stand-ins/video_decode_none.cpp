// video_decode_none.cpp: the Linux video decoder when NONE is built (platform/linux/video_decode.h): it refuses in words. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". The PNG-film stand-in (OI_PNGFILM_STANDIN, a test build) and, later, the FFmpeg wrapper take its place: each defines these four names, so this file is
// compiled only when neither is built.
#if !defined(OI_PNGFILM_STANDIN) && !defined(OI_FFMPEG_DECODER) && !defined(OI_VIDEO_SYSTEM_LOADER) && !defined(OI_GAMEFILMS_DECODER)

#include "video_decode.h"

namespace host
{
	char const *VideoDecode_EndingsWords()
	{
		return "";
	}

	bool VideoDecode_TakesEnding(std::string const &)
	{
		return false;
	}

	VideoImportResult VideoDecode_Open(uint8_t const *, size_t, VideoDecodeLimits const &, std::unique_ptr<VideoDecoder> *out, std::string *why)
	{
		if (out)
		{
			out->reset();
		}

		if (why)
		{
			*why = "video import isn't on Linux yet (this build has no video decoder)";
		}

		return VideoImportResult::NotAVideo;
	}
}

#endif
