// video_import.cpp (Linux): Video mode's import (src/host/video_import.h), which reads a video through Windows' Media Foundation (src/host/video_import.cpp, in the Windows build's
// videomake_static library). Written 2026-12-19 for the Open Inteng Linux proof of concept. Every name here is NOT YET (see linux/stand_ins/windows_calls.cpp): it says once, in plain
// words, that video import isn't on Linux yet, and refuses. Nothing here ever answers that a file was read or that a video is good.
//
// WHAT A REAL ONE MUST DO, named by what it replaces:
//   - VideoImport_ReadPlainFile, VideoImport_ReadFile: THE EDITOR'S OWN RULE FOR READING A FILE A USER NAMES (a security check: its link and folder checks; Tao 3, the file is hostile).
//     The Windows one refuses a 0 in the name, a device's name, a file's own stream, any folder on the way that is a link, and a file that is a link, a folder or not one plain file;
//     then reads it whole on that one handle, at most mostBytes. On Linux the same rule is: each folder on the way opened with O_NOFOLLOW from the top (openat), the file opened
//     with O_NOFOLLOW | O_NONBLOCK on the last folder's handle, fstat saying a regular file with one name, the size read on that handle. Until then it REFUSES, so every feature
//     that reads a user's file through it (a picture for a texture, a sound, Fast Files, Export Map, New File, a RIM, the films) says that reading isn't on Linux yet.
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
	char const kFileRead[] = "Reading a file you name (the editor's link and folder checks, VideoImport_ReadPlainFile)";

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

// THE FILE READ (a security check, above): refused, never read
host::VideoImportResult host::VideoImport_ReadPlainFile(std::wstring const &, std::vector<uint8_t> *bytes, std::string *why, uint64_t, char const *what, char const *)
{
	if (bytes)
	{
		bytes->clear();
	}

	return Refused(kFileRead, VideoImportResult::CantRead, std::string(what ? what : "the file") + ": reading a file you name isn't on Linux yet (its link and folder checks are Windows' own)", why);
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
