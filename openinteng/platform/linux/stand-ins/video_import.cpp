// video_import.cpp (Linux): Video mode's import (openinteng/modes/video/video_import.h), which reads a video through Windows' Media Foundation (openinteng/modes/video/video_import.cpp, in the Windows build's
// videomake_static library). Written 2026-12-19 for the Open Inteng Linux proof of concept. Every name here is NOT YET (see openinteng/platform/linux/stand-ins/windows_calls.cpp): it says once, in plain
// words, that video import isn't on Linux yet, and refuses. Nothing here ever answers that a file was read or that a video is good.
//
// WHAT A REAL ONE MUST DO, named by what it replaces:
//   - VideoImport_ReadFile: the Windows one is VideoImport_ContentType's ending check, then VideoImport_ReadPlainFile. ReadPlainFile, the editor's own rule for reading a
//     file a user names, is REAL on Linux (openinteng/platform/linux/stand-ins/read_plain_file.cpp); ReadFile stays NOT YET with the rest of video import, as no ending is taken without a decoder.
//   - VideoImport_Probe, VideoImport_ReadBytes, VideoImport_Still: a video decoder (Media Foundation on Windows; FFmpeg's libraries, or GStreamer, on Linux), held to the same
//     bounds (kVideoImportMostSeconds, the picture's size, the sound's rate) and the same refusals.
//   - VideoImport_ContentType and VideoImport_EndingsWords: the one list of endings the decoder takes (video_import.cpp's kTakenEndings). With no decoder, no ending is taken.
//   - VideoImport_SourceRect, VideoImport_FitWords, VideoImport_Words: plain sums and words (video_import.cpp), compiled as they are once the file's Windows parts are apart from them.
//   - VideoImport_LevelGain, VideoImport_SoundTo8Gained, VideoImport_Loudness8: the same, plain sums on a clip's sound (Video mode's volume, video_make.cpp's VideoMake_Level).
//     Only a loaded clip asks them, and no clip loads on Linux yet (the reads above refuse); here they change nothing: a gain of 1, no sound made, a loudness of 0.
#include <string>
#include <vector>

#include "video_import.h"
#include "editor_compat.h"

namespace
{
	char const kNotYet[] = "video import isn't on Linux yet";

	char const kVideo[] = "Video import (Windows' Media Foundation)";

	host::VideoImportResult Refused(char const *part, host::VideoImportResult result, std::string const &words, std::string *why)
	{
		OI_NotOnLinuxYet(part);

		if (why)
		{
			*why = words;
		}

		return result;
	}
}

char const *host::VideoImport_Words(VideoImportResult result)
{
	return result == VideoImportResult::Done ? "done" : kNotYet;
}

// No ending is taken on Linux yet: the drop says "Not taken: <name> is not a video the editor takes (video import isn't on Linux yet)"
char const *host::VideoImport_EndingsWords()
{
	return kNotYet;
}

wchar_t const *host::VideoImport_ContentType(std::wstring const &)
{
	return nullptr;
}

bool host::VideoImport_SourceRect(uint32_t, uint32_t, uint32_t, uint32_t, VideoImportFit, double rect[4])
{
	if (rect)
	{
		rect[0] = rect[1] = rect[2] = rect[3] = 0.0;
	}

	return false;
}

std::string host::VideoImport_FitWords(uint32_t, uint32_t, uint32_t, uint32_t, VideoImportFit)
{
	return kNotYet;
}

host::VideoImportResult host::VideoImport_ReadFile(std::wstring const &, std::vector<uint8_t> *bytes, std::string *why, uint64_t)
{
	if (bytes)
	{
		bytes->clear();
	}

	return Refused(kVideo, VideoImportResult::CantRead, kNotYet, why);
}

host::VideoImportResult host::VideoImport_Probe(std::vector<uint8_t> const &, wchar_t const *, VideoImportInfo *, std::string *why, int64_t)
{
	return Refused(kVideo, VideoImportResult::NoMediaFoundation, kNotYet, why);
}

host::VideoImportResult host::VideoImport_ReadBytes(std::vector<uint8_t> const &, wchar_t const *, VideoImportFit, VideoImportClip *, std::string *why, int64_t,
	VideoImportProgress const &)
{
	return Refused(kVideo, VideoImportResult::NoMediaFoundation, kNotYet, why);
}

host::VideoImportResult host::VideoImport_Still(std::vector<uint8_t> const &, wchar_t const *, int64_t, uint32_t, std::vector<uint8_t> *rgb, uint32_t *width, uint32_t *height,
	std::string *why)
{
	if (rgb)
	{
		rgb->clear();
	}

	if (width)
	{
		*width = 0;
	}

	if (height)
	{
		*height = 0;
	}

	return Refused(kVideo, VideoImportResult::NoMediaFoundation, kNotYet, why);
}

// THE SOUND'S SUMS (above): never asked on Linux yet, as no clip loads; they change nothing
double host::VideoImport_LevelGain(int16_t const *, size_t, double)
{
	OI_NotOnLinuxYet(kVideo);
	return 1.0;
}

void host::VideoImport_SoundTo8Gained(int16_t const *, size_t, double, std::vector<uint8_t> *)
{
	OI_NotOnLinuxYet(kVideo);
}

double host::VideoImport_Loudness8(std::vector<uint8_t> const &)
{
	OI_NotOnLinuxYet(kVideo);
	return 0.0;
}
