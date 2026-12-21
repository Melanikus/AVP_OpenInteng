// video_import_linux.cpp: Video mode's import (openinteng/modes/video/video_import.h) on Linux. Written 2026-12-20 for AVP_OpenInteng, in the place of the stand-in that refused every call
// ("video import isn't on Linux yet", written 2026-12-19). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// The Windows file (openinteng/modes/video/video_import.cpp, in the videomake_static library) reads a video through Media Foundation. This one stands the same calls on a DECODER
// (openinteng/platform/linux/video_decode.h): the PNG-film stand-in in a test build, FFmpeg's libraries behind a wrapper later, nothing (a plain refusal) when none is built.
//
// WHAT IS THE SAME AS WINDOWS: the plain sums (video_import_plain.cpp, one copy for both: the stream's bounds, the letterbox, the ticks, the sound's sums) and the words of the status line where
// they do not name Windows; the file read (VideoImport_ReadPlainFile, the editor's own rule for a file a user names: stand-ins/read_plain_file.cpp); the shape of the clip (128 x 96 pictures at 15 a
// second, 22,050 Hz 8-bit mono sound, exactly 1470 samples a picture) and the way a decoded picture takes its ticks (VideoImport_PlacePicture), so the written film is the same function of the same pictures.
// WHAT IS NOT: the decoder, and with it the words about it; and no check of "whose code reads the file" (Windows' media_parsers): on Linux the protection is that the decoder is code WE build and review.
#include <ctype.h>
#include <math.h>
#include <wchar.h>
#include <string.h>

#include <algorithm>
#include <chrono>
#include <mutex>
#include <new>
#include <set>
#include <string>
#include <vector>

#include "video_import.h"
#include "video_import_plain.h"

#include "video_decode.h"
#include "video_words.h"

namespace
{
	using namespace host;

	char const kNoDecoder[] = "video import isn't on Linux yet";

	bool NoEndingTaken()
	{
		char const *const endings = VideoDecode_EndingsWords();

		return !endings || !*endings;
	}

	// the most a still may take to reach its picture (VideoImport_Still has no stop of the editor's). Only video_import_linux_test can change it (OI_VIDEO_IMPORT_TEST, a test build of its own), to show
	// the give-up for a film that makes the walk long without making such a film: in the editor it is a constant.
#ifdef OI_VIDEO_IMPORT_TEST
	int64_t kStillMostSeconds = 15;
#else
	int64_t const kStillMostSeconds = 15;
#endif
	VideoImportResult Refuse(VideoImportResult result, std::string const &words, std::string *why)
	{
		if (why)
		{
			*why = words;
		}

		return result;
	}

	// The most sound kept before the fit to the frames: the read's most seconds and two more (a sound a little longer than its picture is cut later), as Windows keeps it
	size_t MostSoundSamples(int64_t mostSeconds)
	{
		return (size_t)(mostSeconds + 2) * kVideoImportSoundRate;
	}

	std::string Narrow(std::wstring const &wide)
	{
		std::string narrow;

		for (wchar_t const letter : wide)
		{
			narrow.push_back(letter >= 32 && letter < 127 ? (char)letter : '?');   // the status line's letters only
		}

		return narrow;
	}

	// The film opened and its stream judged by the same bounds as Windows' (VideoImport_CheckStream: its picture's sides and its length), nothing decoded. The decoder's own refusals come with their words.
	// The ending a content type carries: what VideoImport_ContentType below makes is "video/taken" and then the name's ending with its dot ("video/taken.smk"); a decoder that takes more than one
	// kind of film picks by it. Any other type (one with no ending) gives "": the decoder then looks at the bytes alone.
	std::string EndingOfContentType(wchar_t const *contentType)
	{
		std::string ending;
		std::wstring const type = contentType ? contentType : L"";
		size_t const prefix = wcslen(L"video/taken");

		if (type.size() > prefix + 1 && type.size() <= prefix + 17 && type.compare(0, prefix, L"video/taken") == 0 && type[prefix] == L'.')
		{
			for (size_t k = prefix; k < type.size(); k++)
			{
				ending.push_back(type[k] >= 32 && type[k] < 127 ? (char)type[k] : '?');
			}
		}

		return ending;
	}

	VideoImportResult OpenForRead(std::vector<uint8_t> const &bytes, wchar_t const *contentType, int64_t mostSeconds, std::unique_ptr<VideoDecoder> *decoder, std::string *why, std::function<bool()> const &keepGoing = std::function<bool()>(), bool needSound = true)
	{
		if (bytes.empty())
		{
			return Refuse(VideoImportResult::BadCall, "Import video: nothing to read", why);
		}

		if ((uint64_t)bytes.size() > kVideoImportLongestBytes)
		{
			return Refuse(VideoImportResult::TooBig, "Import video: the file is too big", why);
		}

		if (mostSeconds < 1 || mostSeconds > kVideoImportLongestSeconds)
		{
			return Refuse(VideoImportResult::BadCall, "Import video: the most seconds asked, " + std::to_string((long long)mostSeconds) + ", is not 1 to " + std::to_string((long long)kVideoImportLongestSeconds), why);
		}

		VideoDecodeLimits limits;

		limits.mostBytes = kVideoImportLongestBytes;
		limits.mostSeconds = mostSeconds;
		limits.mostSide = kVideoImportMostSide;
		limits.ending = EndingOfContentType(contentType);
		limits.keepGoing = keepGoing;
		limits.needSound = needSound;

		VideoImportResult const opened = VideoDecode_Open(bytes.data(), bytes.size(), limits, decoder, why);

		if (opened != VideoImportResult::Done)
		{
			return opened;
		}

		VideoDecodeInfo const &info = (*decoder)->Info();

		return VideoImport_CheckStream(info.width, info.height, info.lengthMs > 0 ? info.lengthMs * (kVideoImportTimeUnitsPerSecond / 1000) : -1, why, mostSeconds);
	}
}

char const *host::VideoImport_Words(VideoImportResult result)
{
	switch (result)
	{
	case VideoImportResult::Done: return "done";
	case VideoImportResult::BadCall: return "bad call";
	case VideoImportResult::NotAFile: return "not a plain file";
	case VideoImportResult::NotAVideoName:
	{
		static std::string const words = NoEndingTaken() ? std::string("a video can't be read on Linux yet") : std::string("not a video's name (") + VideoImport_EndingsWords() + ")";

		return words.c_str();
	}
	case VideoImportResult::Empty: return "the file is empty";
	case VideoImportResult::TooBig: return "the file is too big";
	case VideoImportResult::CantRead: return "the file couldn't be read";
	case VideoImportResult::TooLong: return "the video is too long";
	case VideoImportResult::TooLarge: return "the video's picture is too large";
	case VideoImportResult::NotAVideo: return "there's no picture in it";
	case VideoImportResult::BadPicture: return "its picture can't be decoded";
	case VideoImportResult::BadSound: return "its sound can't be decoded";
	case VideoImportResult::NoMediaFoundation: return "the video decoder isn't there";
	case VideoImportResult::Stopped: return "the read was stopped";
	case VideoImportResult::NotWindowsCode: return "the decoder isn't the editor's own";
	}

	return "unknown";
}

// With NO decoder built the list of endings is empty, and a sentence that lists them would have nothing to list: VideoImport_NameRefusedWords says one plain sentence then
bool host::VideoImport_TakesAnyEnding()
{
	return !NoEndingTaken();
}

// The endings the decoder built in takes; with none built, the old words ("video import isn't on Linux yet"), which the drop says after "Not taken: <name> is not a video the editor takes ("
char const *host::VideoImport_EndingsWords()
{
	char const *const words = VideoDecode_EndingsWords();

	return words && *words ? words : kNoDecoder;
}

// What Windows hands Media Foundation as the container's type; here a name only says "taken" (the decoder looks at the bytes, never at the name): a fixed word when the ending is one the decoder
// takes, null when it is not (capitals or not)
wchar_t const *host::VideoImport_ContentType(std::wstring const &path)
{
	std::string const name = Narrow(path);

	if (!VideoDecode_TakesEnding(name))
	{
		return nullptr;
	}

	// "video/taken" and the name's ending in small letters: one fixed string for each ending there is, kept for good so the pointer stays good (a decoder's endings are a short list)
	size_t const dot = name.rfind('.');
	std::wstring type = L"video/taken";

	for (size_t k = dot; k < name.size(); k++)
	{
		type.push_back((wchar_t)tolower((unsigned char)name[k]));
	}

	static std::mutex mutex;
	static std::set<std::wstring> kept;
	std::lock_guard<std::mutex> lock(mutex);

	return kept.insert(type).first->c_str();
}

host::VideoImportResult host::VideoImport_ReadFile(std::wstring const &path, std::vector<uint8_t> *bytes, std::string *why, uint64_t mostBytes)
{
	if (!bytes)
	{
		return Refuse(VideoImportResult::BadCall, "no place for the file's bytes", why);
	}

	if (mostBytes < 1 || mostBytes > kVideoImportLongestBytes)
	{
		return Refuse(VideoImportResult::BadCall, "Import video: the most bytes asked is not 1 to " + std::to_string((unsigned long long)(kVideoImportLongestBytes >> 20)) + " MB", why);
	}

	if (!VideoImport_ContentType(path))
	{
		return Refuse(VideoImportResult::NotAVideoName, "Import video: " + VideoImport_NameRefusedWords(path), why);   // the sentence a drop gives too (video_import.h)
	}

	return VideoImport_ReadPlainFile(path, bytes, why, mostBytes, "Import video", "the video");
}

host::VideoImportResult host::VideoImport_Probe(std::vector<uint8_t> const &bytes, wchar_t const *contentType, VideoImportInfo *info, std::string *why, int64_t mostSeconds)
{
	if (!info || !contentType)
	{
		return Refuse(VideoImportResult::BadCall, "Import video: nothing to read", why);
	}

	std::unique_ptr<VideoDecoder> decoder;
	// a look at the film wants no sound decoded (it would walk every picture: a hostile film could hold the editor a minute, with no stop on this path)
	VideoImportResult const opened = OpenForRead(bytes, contentType, mostSeconds, &decoder, why, std::function<bool()>(), false);

	if (opened != VideoImportResult::Done)
	{
		return opened;
	}

	VideoDecodeInfo const &film = decoder->Info();

	*info = VideoImportInfo();
	info->width = film.width;
	info->height = film.height;
	info->parWidth = film.parWidth;
	info->parHeight = film.parHeight;
	info->length = film.lengthMs > 0 ? film.lengthMs * (kVideoImportTimeUnitsPerSecond / 1000) : -1;
	info->hasSound = film.hasSound;
	info->soundLeftOut = film.hasSound || film.soundCodec.empty() ? std::string() : VideoWords_SoundNotTaken(film.soundCodec);   // a sound there that is not taken: Video mode says "silent: ..."

	if (why)
	{
		why->clear();
	}

	return VideoImportResult::Done;
}

// WHAT COULD NOT BE READ, in words (video_decode.h): the decoder says how long the file's own tables make it and whether its sound could be read; the clip holds what could be read
std::string host::VideoDecode_LostWords(VideoDecodeInfo const &film, int64_t picturesTaken)
{
	// the pictures there: the declared length at 15 a second, rounded to the nearest (held to the longest read, so no sum here can overflow whatever a decoder gives)
	int64_t picturesThere = 0;

	if (film.declaredLengthMs > film.lengthMs && film.declaredLengthMs > 0)
	{
		int64_t const declared = std::min<int64_t>(film.declaredLengthMs, kVideoImportLongestSeconds * 1000);

		picturesThere = (declared * kVideoImportFramesPerSecond + 500) / 1000;
	}

	// the sound: none of it read; or part of it, when what was read ends more than one picture before the clip does (a sound read in full, or one that covers the pictures read, is not "part")
	VideoSoundLost sound = VideoSoundLost::Nothing;
	int64_t const taken = std::max<int64_t>(0, std::min<int64_t>(picturesTaken, kVideoImportLongestSeconds * kVideoImportFramesPerSecond));

	if (film.soundUnread)
	{
		sound = VideoSoundLost::All;
	}
	else if (film.hasSound && film.declaredSoundSamples > film.soundSamples && film.soundSamples >= 0 && film.soundSamples + kVideoImportSamplesPerFrame < taken * kVideoImportSamplesPerFrame)
	{
		sound = VideoSoundLost::Part;
	}

	return VideoWords_ImportLost((long long)picturesTaken, (long long)picturesThere, sound);
}

host::VideoImportResult host::VideoImport_ReadBytes(std::vector<uint8_t> const &bytes, wchar_t const *contentType, VideoImportFit fit, VideoImportClip *clip, std::string *why, int64_t mostSeconds,
	VideoImportProgress const &progress)
{
	if (!clip || !contentType)
	{
		return Refuse(VideoImportResult::BadCall, "Import video: nothing to read", why);
	}

	std::unique_ptr<VideoDecoder> decoder;
	VideoImportResult const opened = OpenForRead(bytes, contentType, mostSeconds, &decoder, why, [&progress]() { return !progress || progress(0); });

	if (opened != VideoImportResult::Done)
	{
		return opened;
	}

	VideoDecodeInfo const &film = decoder->Info();
	VideoImportClip read;

	read.length = film.lengthMs > 0 ? film.lengthMs * (kVideoImportTimeUnitsPerSecond / 1000) : -1;
	read.sourceWidth = film.width;
	read.sourceHeight = film.height;

	size_t const mostSamples = MostSoundSamples(mostSeconds);

	// the sound's length is held before a picture is decoded (Windows holds it as the samples come)
	if (film.hasSound && (film.soundSamples < 0 || (uint64_t)film.soundSamples > (uint64_t)mostSamples))
	{
		return Refuse(VideoImportResult::TooLong, "Import video: its sound runs too long", why);
	}

	std::vector<uint8_t> pending;
	std::vector<uint8_t> fitted;
	std::vector<uint8_t> picture;
	bool havePending = false;
	int64_t nextTick = 0;
	int64_t lastStart = 0;
	int64_t const pictureLength = kVideoImportTimeUnitsPerSecond / (int64_t)film.framesPerSecond;
	int32_t toldPercent = -1;

	auto addFrames = [&read](std::vector<uint8_t> const &frame, int64_t count)
	{
		for (int64_t i = 0; i < count; i++)
		{
			read.frames.insert(read.frames.end(), frame.begin(), frame.end());
			read.frameCount++;
		}
	};

	try
	{
		pending.assign((size_t)kVideoImportFrameBytes, 0);
		fitted.assign((size_t)kVideoImportFrameBytes, 0);

		if (read.length > 0)
		{
			read.frames.reserve((size_t)((read.length * kVideoImportFramesPerSecond) / kVideoImportTimeUnitsPerSecond + 2) * kVideoImportFrameBytes);   // the room taken at once (a 32-bit program)
		}

		for (int64_t n = 0;; n++)
		{
			std::string reason;
			int64_t start = 0;

			if (!decoder->Frame(n, &picture, &start, &reason))
			{
				if (!reason.empty())
				{
					return Refuse(VideoImportResult::BadPicture, reason, why);
				}

				break;   // the end of the film
			}

			if (picture.size() < (size_t)film.width * film.height * 4 || !VideoImport_Letterbox(picture.data(), film.width, film.height, (int64_t)film.width * 4, film.parWidth, film.parHeight, fit, fitted.data()))
			{
				return Refuse(VideoImportResult::BadPicture, "Import video: a decoded picture is shorter than its size says", why);
			}

			// how far: this picture's time over the film's length, told when it moves on (never going back); a "stop" ends the read here
			if (progress)
			{
				int32_t const percent = read.length > 0 ? (int32_t)((start < 0 ? 0 : (start > read.length ? read.length : start)) * 100 / read.length) : 0;

				if (percent > toldPercent || toldPercent < 0)
				{
					toldPercent = percent > toldPercent ? percent : toldPercent;

					if (!progress(toldPercent))
					{
						return Refuse(VideoImportResult::Stopped, "Import video: the read was stopped", why);
					}
				}
			}

			// the ticks before this picture: the one before it fills them (the first picture fills those before itself); its time held to the read's bound
			int64_t count = 0;

			if (VideoImport_PlacePicture(&nextTick, start, mostSeconds, &count) != VideoImportResult::Done)
			{
				return Refuse(VideoImportResult::TooLong, "Import video: a picture in it is timed past " + std::to_string((long long)mostSeconds) + " s; at most that is taken", why);
			}

			addFrames(havePending ? pending : fitted, count);
			pending.swap(fitted);
			havePending = true;
			lastStart = start;
		}

		if (!havePending)
		{
			return Refuse(VideoImportResult::NotAVideo, "Import video: no picture could be decoded", why);
		}

		// the last picture fills the ticks to its own end
		addFrames(pending, VideoImport_TicksBefore(&nextTick, lastStart + pictureLength));

		// the sound, all of it, in steps of what one call may ask; then fitted to the frames: 1470 samples each, silence put in at the end or the rest cut; then its 8 bits
		if (film.hasSound)
		{
			for (int64_t from = 0; from < film.soundSamples;)
			{
				int64_t const step = std::min<int64_t>(film.soundSamples - from, kVideoDecodeMostSoundCall);
				std::string reason;

				if (!decoder->Sound(from, step, &read.sound16, &reason))
				{
					return Refuse(VideoImportResult::BadSound, reason.empty() ? std::string("Import video: its sound couldn't be decoded") : reason, why);
				}

				from += step;
			}

			read.sound16.resize((size_t)read.frameCount * kVideoImportSamplesPerFrame, 0);
			VideoImport_SoundTo8(read.sound16.data(), read.sound16.size(), &read.sound);
		}
	}
	catch (std::bad_alloc const &)
	{
		return Refuse(VideoImportResult::CantRead, "Import video: no memory for the clip", why);
	}

	if (progress && toldPercent < 100 && !progress(100))
	{
		return Refuse(VideoImportResult::Stopped, "Import video: the read was stopped", why);
	}

	// a cut or damaged file: imported with what could be read, and said so (Video mode puts these words after the clip's own)
	read.lostWords = VideoDecode_LostWords(film, read.frameCount);
	read.soundLeftOut = film.hasSound || film.soundCodec.empty() ? std::string() : VideoWords_SoundNotTaken(film.soundCodec);
	*clip = std::move(read);

	if (why)
	{
		why->clear();
	}

	return VideoImportResult::Done;
}

#ifdef OI_VIDEO_IMPORT_TEST
namespace host
{
	void VideoImport_StillMostSecondsForTest(int64_t seconds);
}

void host::VideoImport_StillMostSecondsForTest(int64_t seconds)   // video_import_linux_test only (see kStillMostSeconds)
{
	kStillMostSeconds = seconds;
}
#endif

host::VideoImportResult host::VideoImport_Still(std::vector<uint8_t> const &bytes, wchar_t const *contentType, int64_t at, uint32_t mostSide, std::vector<uint8_t> *rgb, uint32_t *width,
	uint32_t *height, std::string *why)
{
	if (!rgb || !width || !height || mostSide == 0 || at < 0 || !contentType)
	{
		return Refuse(VideoImportResult::BadCall, "Import video: a still needs a place, a size and a time from the start", why);
	}

	std::unique_ptr<VideoDecoder> decoder;
	// a still wants no sound either, and its walk to the picture is bounded by time (this call has no stop of the editor's): kStillMostSeconds
	VideoImportResult const opened = OpenForRead(bytes, contentType, kVideoImportLongestSeconds, &decoder, why, std::function<bool()>(), false);

	if (opened != VideoImportResult::Done)
	{
		return opened;
	}

	std::chrono::steady_clock::time_point const began = std::chrono::steady_clock::now();
	VideoDecodeInfo const &film = decoder->Info();
	int64_t const length = film.lengthMs > 0 ? film.lengthMs * (kVideoImportTimeUnitsPerSecond / 1000) : -1;

	if (length > 0 && at >= length)
	{
		return Refuse(VideoImportResult::NotAVideo, "Import video: there is no picture that late in it", why);
	}

	std::vector<uint8_t> picture;

	try
	{
		// the first picture at or after the time (half a tick early counts, as Windows' does)
		for (int64_t n = 0;; n++)
		{
			std::string reason;
			int64_t start = 0;

			// the walk decodes every picture before the one asked for: a film that makes it long is let go, in words (every 8 pictures the clock is read)
			if ((n & 7) == 0 && std::chrono::steady_clock::now() - began > std::chrono::seconds(kStillMostSeconds))
			{
				return Refuse(VideoImportResult::TooLong, "Import video: its picture at that time is too far into the film to reach in " + std::to_string((long long)kStillMostSeconds) + " seconds, so it is not shown", why);
			}

			if (!decoder->Frame(n, &picture, &start, &reason))
			{
				return reason.empty() ? Refuse(VideoImportResult::NotAVideo, "Import video: there is no picture that late in it", why) : Refuse(VideoImportResult::BadPicture, reason, why);
			}

			if (start + kVideoImportTimeUnitsPerSecond / (2 * kVideoImportFramesPerSecond) >= at)
			{
				break;
			}
		}

		if (picture.size() < (size_t)film.width * film.height * 4)
		{
			return Refuse(VideoImportResult::BadPicture, "Import video: a decoded picture is shorter than its size says", why);
		}

		// as it is seen (its pixels' shape counted), at most mostSide a side (never larger): each pixel the average of the part of the picture it covers (the letterbox's own sharing, Shares)
		double const seenWidth = (double)film.width * film.parWidth / film.parHeight;
		double const seenHeight = (double)film.height;
		double const larger = seenWidth > seenHeight ? seenWidth : seenHeight;
		double const scale = larger > (double)mostSide ? (double)mostSide / larger : 1.0;
		int32_t const across = (int32_t)floor(seenWidth * scale + 0.5) < 1 ? 1 : (int32_t)floor(seenWidth * scale + 0.5);
		int32_t const down = (int32_t)floor(seenHeight * scale + 0.5) < 1 ? 1 : (int32_t)floor(seenHeight * scale + 0.5);
		int64_t const pitch = (int64_t)film.width * 4;
		std::vector<Share> const columns = Shares(0.0, (double)film.width, film.width, across);
		std::vector<Share> const rows = Shares(0.0, (double)film.height, film.height, down);

		rgb->assign((size_t)across * down * 3, 0);

		for (int32_t y = 0; y < down; y++)
		{
			for (int32_t x = 0; x < across; x++)
			{
				double sums[3] = { 0.0, 0.0, 0.0 };
				Share const &row = rows[(size_t)y];
				Share const &column = columns[(size_t)x];

				for (size_t j = 0; j < row.weights.size(); j++)
				{
					uint8_t const *const line = picture.data() + (int64_t)(row.first + j) * pitch;

					for (size_t i = 0; i < column.weights.size(); i++)
					{
						uint8_t const *const pixel = line + (size_t)(column.first + i) * 4;
						double const weight = row.weights[j] * column.weights[i];

						sums[0] += weight * pixel[0];
						sums[1] += weight * pixel[1];
						sums[2] += weight * pixel[2];
					}
				}

				uint8_t *const out = &(*rgb)[((size_t)y * across + x) * 3];

				out[0] = Byte(sums[2]);   // R
				out[1] = Byte(sums[1]);   // G
				out[2] = Byte(sums[0]);   // B
			}
		}

		*width = (uint32_t)across;
		*height = (uint32_t)down;
	}
	catch (std::bad_alloc const &)
	{
		return Refuse(VideoImportResult::CantRead, "Import video: no memory for the picture", why);
	}

	if (why)
	{
		why->clear();
	}

	return VideoImportResult::Done;
}

host::VideoImportResult host::VideoImport_Read(std::wstring const &path, VideoImportFit fit, VideoImportClip *clip, std::string *why, int64_t mostSeconds)
{
	if (!clip)
	{
		return Refuse(VideoImportResult::BadCall, "Import video: no place for the clip", why);
	}

	std::vector<uint8_t> bytes;
	VideoImportResult const read = VideoImport_ReadFile(path, &bytes, why);

	if (read != VideoImportResult::Done)
	{
		return read;
	}

	return VideoImport_ReadBytes(bytes, VideoImport_ContentType(path), fit, clip, why, mostSeconds);
}
