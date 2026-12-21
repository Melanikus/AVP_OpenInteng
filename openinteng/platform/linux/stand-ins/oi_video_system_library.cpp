// oi_video_system_library.cpp: THE VIDEO LIBRARY'S SIDE OF THE SEAM (oi_video_system.h). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT IS. oi_video_system.so is this file and the FFmpeg wrapper (video_decode_ffmpeg.cpp), linked against the FFmpeg of the user's own Linux (its signed packages), never one we ship. The
// editor loads it with dlopen (video_system_loader.cpp) and knows it only through the one table below. Everything here turns the wrapper's C++ (host::ffmpeg::Open and its VideoDecoder) into
// the seam's plain C: numbers in, words in the caller's buffers out, and no C++ exception ever crosses (each call catches them all and says so in words).
//
// WHAT IS CHECKED HERE, ON TOP OF WHAT THE WRAPPER CHECKS:
//   - every pointer and room the editor gives, before it is used: a call with a NULL where one is needed, or a room of 0, is refused (OI_VIDEO_SYSTEM_BAD_CALL, or 0) and nothing is written;
//   - the ending must end inside its 16 bytes;
//   - a picture is copied only when the wrapper's is exactly width * height * 4 bytes and fits the room; a sound only when it is exactly the count asked for and fits the room;
//   - the version check (check): the FFmpeg the library finds at run time must be the major versions it was built against and NOT OLDER than them, every one of the four
//     (oi_video_system_versions.h), and must have the MOV reader and the H.264 and AAC decoders. A library that fails it is never used for a film (the editor's rule). Its words have
//     no "Import video: " of their own: the editor's loader puts it first.
// The library's only exported name is oi_video_system_table: the build gives it -fvisibility=hidden and a version script that keeps every other name local (CMakeLists.txt).
#ifdef OI_VIDEO_SYSTEM_LIBRARY

#include "oi_video_system.h"

#include "oi_video_system_versions.h"
#include "ffmpeg_decoder.h"
#include "video_decode.h"

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <atomic>
#include <memory>
#include <new>
#include <string>
#include <vector>

extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/avutil.h>
#include <libswresample/swresample.h>
}

// The library's own open film: the wrapper's decoder, and the buffers it fills before they are copied into the editor's
struct OiVideoSystemFilm
{
	std::unique_ptr<host::VideoDecoder> decoder;
	std::vector<uint8_t> picture;
	std::vector<int16_t> sound;
};

namespace
{
	// Words into the caller's buffer: at most room - 1 letters and the NUL. Nothing is written when there is no buffer or no room
	void PutWords(char *why, size_t whyRoom, char const *words)
	{
		if (!why || whyRoom == 0)
		{
			return;
		}

		size_t length = words ? strlen(words) : 0;

		if (length > whyRoom - 1)
		{
			length = whyRoom - 1;
		}

		if (length > 0)
		{
			memcpy(why, words, length);
		}

		why[length] = '\0';
	}

	void PutWords(char *why, size_t whyRoom, std::string const &words)
	{
		PutWords(why, whyRoom, words.c_str());
	}

	// The wrapper's result as the seam's own number. A result the seam has no number for cannot come from the wrapper (it gives only those below); if one ever does, it is a refusal
	int32_t AsSeamResult(host::VideoImportResult result)
	{
		switch (result)
		{
		case host::VideoImportResult::Done:
			return OI_VIDEO_SYSTEM_DONE;
		case host::VideoImportResult::BadCall:
			return OI_VIDEO_SYSTEM_BAD_CALL;
		case host::VideoImportResult::NotAFile:
			return OI_VIDEO_SYSTEM_NOT_A_FILE;
		case host::VideoImportResult::Empty:
			return OI_VIDEO_SYSTEM_EMPTY;
		case host::VideoImportResult::TooBig:
			return OI_VIDEO_SYSTEM_TOO_BIG;
		case host::VideoImportResult::TooLong:
			return OI_VIDEO_SYSTEM_TOO_LONG;
		case host::VideoImportResult::TooLarge:
			return OI_VIDEO_SYSTEM_TOO_LARGE;
		case host::VideoImportResult::NotAVideo:
			return OI_VIDEO_SYSTEM_NOT_A_VIDEO;
		case host::VideoImportResult::BadPicture:
			return OI_VIDEO_SYSTEM_BAD_PICTURE;
		case host::VideoImportResult::BadSound:
			return OI_VIDEO_SYSTEM_BAD_SOUND;
		case host::VideoImportResult::Stopped:
			return OI_VIDEO_SYSTEM_STOPPED;
		case host::VideoImportResult::CantRead:
			return OI_VIDEO_SYSTEM_CANT_READ;
		default:
			return OI_VIDEO_SYSTEM_BAD_CALL;
		}
	}

	// ---- the version check: the major version of each library, as built and as found
	struct LibraryVersion
	{
		char const *name;
		unsigned builtMajor;
		unsigned builtMinor;
		unsigned builtMicro;
		unsigned (*found)(void);
	};

	LibraryVersion const kLibraries[] =
	{
		{ "libavformat", LIBAVFORMAT_VERSION_MAJOR, LIBAVFORMAT_VERSION_MINOR, LIBAVFORMAT_VERSION_MICRO, avformat_version },
		{ "libavcodec", LIBAVCODEC_VERSION_MAJOR, LIBAVCODEC_VERSION_MINOR, LIBAVCODEC_VERSION_MICRO, avcodec_version },
		{ "libavutil", LIBAVUTIL_VERSION_MAJOR, LIBAVUTIL_VERSION_MINOR, LIBAVUTIL_VERSION_MICRO, avutil_version },
		{ "libswresample", LIBSWRESAMPLE_VERSION_MAJOR, LIBSWRESAMPLE_VERSION_MINOR, LIBSWRESAMPLE_VERSION_MICRO, swresample_version },
	};

	int Check(char *why, size_t whyRoom)
	{
		try
		{
			// each of the four: the same major as the one this library was built against, and not older than it (oi_video_system_versions.h says why an older minor is refused: its structs
			// are shorter than the ones this library reads)
			for (LibraryVersion const &library : kLibraries)
			{
				if (!oi_video_system::VersionFits(library.name, library.found(), oi_video_system::VersionNumber(library.builtMajor, library.builtMinor, library.builtMicro), why, whyRoom))
				{
					return 0;
				}
			}

			// the reader and the two decoders the wrapper asks for by name: a system FFmpeg built without one of them cannot read the films the editor takes
			if (!av_find_input_format("mov"))
			{
				PutWords(why, whyRoom, "this system's FFmpeg has no reader for MP4 and MOV files: the video library is not used");
				return 0;
			}

			if (!avcodec_find_decoder(AV_CODEC_ID_H264) || !avcodec_find_decoder(AV_CODEC_ID_AAC))
			{
				PutWords(why, whyRoom, "this system's FFmpeg has no H.264 picture decoder or no AAC sound decoder: the video library is not used");
				return 0;
			}

			PutWords(why, whyRoom, "");
			return 1;
		}
		catch (...)
		{
			PutWords(why, whyRoom, "the video library's version check failed (no memory)");
			return 0;
		}
	}

	// ---- open: the seam's limits as the wrapper's, and the film handed back
	//
	// The editor's keepGoing and its data are only promised to live during the open (the seam's header). The wrapper keeps a copy of its limits with the film, so the call handed to it asks
	// the editor's one only while the open runs: after that it answers "go on" by itself and never touches the editor's data. (The wrapper asks it during the open only, today.)
	struct OpenAsking
	{
		int (*keepGoing)(void *data) = nullptr;
		void *data = nullptr;
		std::atomic<bool> open { true };
	};

	int Open(uint8_t const *bytes, size_t size, OiVideoSystemLimits const *limits, OiVideoSystemFilm **film, int32_t *result, char *why, size_t whyRoom)
	{
		if (film)
		{
			*film = nullptr;
		}

		if (result)
		{
			*result = OI_VIDEO_SYSTEM_BAD_CALL;
		}

		if (!film || !result || !limits)
		{
			PutWords(why, whyRoom, "Import video: the video library was asked to open a film with no limits, no place for the film or no place for the result");
			return 0;
		}

		if (!memchr(limits->ending, '\0', sizeof limits->ending))
		{
			PutWords(why, whyRoom, "Import video: the video library was given a file name's ending that does not end");
			return 0;
		}

		if (limits->needSound > 1)
		{
			PutWords(why, whyRoom, "Import video: the video library was asked for the sound by a number that is not 0 or 1");
			return 0;
		}

		try
		{
			host::VideoDecodeLimits wrapperLimits;
			wrapperLimits.mostBytes = limits->mostBytes;
			wrapperLimits.mostSeconds = limits->mostSeconds;
			wrapperLimits.mostSide = limits->mostSide;
			wrapperLimits.ending = limits->ending;
			wrapperLimits.needSound = limits->needSound == 1;

			std::shared_ptr<OpenAsking> asking;

			if (limits->keepGoing)
			{
				asking = std::make_shared<OpenAsking>();
				asking->keepGoing = limits->keepGoing;
				asking->data = limits->keepGoingData;
				wrapperLimits.keepGoing = [asking]()
				{
					return !asking->open.load() || asking->keepGoing(asking->data) != 0;
				};
			}

			std::unique_ptr<OiVideoSystemFilm> made(new OiVideoSystemFilm);
			std::string words;
			host::VideoImportResult const opened = host::ffmpeg::Open(bytes, size, wrapperLimits, &made->decoder, &words);

			if (asking)
			{
				asking->open.store(false);
			}

			if (opened != host::VideoImportResult::Done || !made->decoder)
			{
				*result = opened == host::VideoImportResult::Done ? OI_VIDEO_SYSTEM_BAD_CALL : AsSeamResult(opened);
				PutWords(why, whyRoom, words.empty() ? std::string("Import video: the video library could not open the film") : words);
				return 0;
			}

			*result = OI_VIDEO_SYSTEM_DONE;
			*film = made.release();
			PutWords(why, whyRoom, "");
			return 1;
		}
		catch (...)
		{
			*result = OI_VIDEO_SYSTEM_CANT_READ;
			PutWords(why, whyRoom, "Import video: there was no memory to open the film");
			return 0;
		}
	}

	int Info(OiVideoSystemFilm *film, OiVideoSystemInfo *info)
	{
		if (!film || !film->decoder || !info)
		{
			return 0;
		}

		host::VideoDecodeInfo const &from = film->decoder->Info();
		OiVideoSystemInfo made;
		memset(&made, 0, sizeof made);
		made.frames = from.frames;
		made.lengthMs = from.lengthMs;
		made.framesPerSecond = from.framesPerSecond;
		made.soundSamples = from.soundSamples;
		made.declaredLengthMs = from.declaredLengthMs;
		made.declaredSoundSamples = from.declaredSoundSamples;
		made.width = from.width;
		made.height = from.height;
		made.parWidth = from.parWidth;
		made.parHeight = from.parHeight;
		made.soundRate = from.soundRate;
		made.soundChannels = from.soundChannels;
		made.hasSound = from.hasSound ? 1 : 0;
		made.soundUnread = from.soundUnread ? 1 : 0;
		memcpy(made.soundCodec, from.soundCodec.c_str(), std::min(from.soundCodec.size(), sizeof made.soundCodec - 1));   // memset above: the rest is 0, so it ends with a NUL
		*info = made;
		return 1;
	}

	int Frame(OiVideoSystemFilm *film, int64_t n, uint8_t *bgra, size_t bgraRoom, int64_t *timeUnits, char *why, size_t whyRoom)
	{
		if (!film || !film->decoder || !bgra || !timeUnits)
		{
			PutWords(why, whyRoom, "Import video: the video library was asked for a picture with no film or no place for it");
			return 0;
		}

		try
		{
			host::VideoDecodeInfo const &info = film->decoder->Info();
			uint64_t const pictureBytes = (uint64_t)info.width * info.height * 4;   // (the sides are each at most the limits' mostSide, 1 to 16,384: the product fits in 64 bits)

			if (pictureBytes > bgraRoom)
			{
				PutWords(why, whyRoom, "Import video: the room given for a picture is smaller than the picture");
				return 0;
			}

			film->picture.clear();
			std::string words;
			int64_t time = 0;

			if (!film->decoder->Frame(n, &film->picture, &time, &words))
			{
				PutWords(why, whyRoom, words);   // empty at the film's end, as the seam has it
				return 0;
			}

			if (film->picture.size() != pictureBytes)
			{
				PutWords(why, whyRoom, "Import video: the decoder gave a picture of another size than the film's");
				return 0;
			}

			memcpy(bgra, film->picture.data(), (size_t)pictureBytes);
			*timeUnits = time;
			PutWords(why, whyRoom, "");
			return 1;
		}
		catch (...)
		{
			PutWords(why, whyRoom, "Import video: there was no memory to decode a picture");
			return 0;
		}
	}

	int Sound(OiVideoSystemFilm *film, int64_t from, int64_t count, int16_t *out, size_t outRoom, char *why, size_t whyRoom)
	{
		if (!film || !film->decoder || (!out && count != 0))
		{
			PutWords(why, whyRoom, "Import video: the video library was asked for sound with no film or no place for it");
			return 0;
		}

		if (count < 0 || from < 0 || (uint64_t)count > outRoom)
		{
			PutWords(why, whyRoom, "Import video: the sound was asked for by numbers that are not allowed, or more of it than there is room for");
			return 0;
		}

		try
		{
			film->sound.clear();
			std::string words;

			if (!film->decoder->Sound(from, count, &film->sound, &words))
			{
				PutWords(why, whyRoom, words.empty() ? std::string("Import video: the sound could not be decoded") : words);
				return 0;
			}

			if (film->sound.size() != (uint64_t)count)
			{
				PutWords(why, whyRoom, "Import video: the decoder gave another number of sound samples than were asked for");
				return 0;
			}

			if (count > 0)
			{
				memcpy(out, film->sound.data(), (size_t)count * sizeof(int16_t));
			}

			PutWords(why, whyRoom, "");
			return 1;
		}
		catch (...)
		{
			PutWords(why, whyRoom, "Import video: there was no memory to decode the sound");
			return 0;
		}
	}

	void Close(OiVideoSystemFilm *film)
	{
		delete film;   // the decoder frees all of FFmpeg's state with it (the wrapper's own destructor)
	}

	// "FFmpeg 6.1.1-3ubuntu5 on this system: libavformat 60.16.100, ... (built for 60.16.100, ...)": made once; char arrays are never freed, so the words live as long as the library
	char const *VersionWords()
	{
		static char words[512];
		static std::atomic<bool> made(false);
		static std::atomic<bool> making(false);

		if (made.load())
		{
			return words;
		}

		if (making.exchange(true))
		{
			return "FFmpeg on this system: its version words are being made";
		}

		char found[256] = "";
		char built[256] = "";
		size_t foundAt = 0;
		size_t builtAt = 0;

		for (LibraryVersion const &library : kLibraries)
		{
			unsigned const version = library.found();
			int const wroteFound = snprintf(found + foundAt, sizeof found - foundAt, "%s%s %u.%u.%u", foundAt ? ", " : "", library.name, AV_VERSION_MAJOR(version),
				AV_VERSION_MINOR(version), AV_VERSION_MICRO(version));
			int const wroteBuilt = snprintf(built + builtAt, sizeof built - builtAt, "%s%u.%u.%u", builtAt ? ", " : "", library.builtMajor, library.builtMinor, library.builtMicro);

			if (wroteFound < 0 || (size_t)wroteFound >= sizeof found - foundAt || wroteBuilt < 0 || (size_t)wroteBuilt >= sizeof built - builtAt)
			{
				break;
			}

			foundAt += (size_t)wroteFound;
			builtAt += (size_t)wroteBuilt;
		}

		char const *const release = av_version_info();
		snprintf(words, sizeof words, "FFmpeg %s on this system: %s (the video library was built for %s)", release ? release : "of no stated release", found, built);
		made.store(true);
		return words;
	}

	OiVideoSystemTable const kTable =
	{
		OI_VIDEO_SYSTEM_ABI,
		(uint32_t)sizeof(OiVideoSystemTable),
		Check,
		Open,
		Info,
		Frame,
		Sound,
		Close,
		VersionWords,
	};
}

extern "C" __attribute__((visibility("default"))) OiVideoSystemTable const *oi_video_system_table(uint32_t abiWanted)
{
	return abiWanted == OI_VIDEO_SYSTEM_ABI ? &kTable : nullptr;
}

#endif
