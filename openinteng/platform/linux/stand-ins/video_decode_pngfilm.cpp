// video_decode_pngfilm.cpp: THE PNG-FILM STAND-IN DECODER (platform/linux/video_decode.h). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". Built only with the CMake option OI_PNGFILM_STANDIN (a TEST build: the whole Linux video import path is proved end to end with no third-party library); a
// release build has video_decode_none.cpp's refusal instead, until the FFmpeg wrapper is there.
//
// A PNG FILM is ONE FILE (the decoder's contract passes the file's bytes, never a folder, so no path can leak through it): numbered PNG pictures and, if wanted, a sound.
//
//   offset  0   "PNGF"             the file's first four letters
//           4   version, 1 byte    1
//           5   3 bytes            zero
//           8   frames, 4 bytes    1 to the most there may be (below), little-endian
//          12   rate, 4 bytes      pictures a second, 1 to 120
//          16   samples, 4 bytes   the sound's samples: 0 (no sound), or up to the limits' seconds at 22,050 Hz
//          20   the pictures: for each, its length (4 bytes) and then that many bytes, a PNG file
//        then   the sound: `samples` signed 16-bit mono samples at 22,050 Hz, little-endian, and the file ends there
//
// EVERY NUMBER IN IT IS HOSTILE INPUT (Tao 3): the counts are held to the limits and to the bytes there are BEFORE anything is made from them; a length that goes past the end, a picture of 0 or
// of a different size than the first, a PNG that does not decode (image_decode.h: its header is read first, and what it makes is bounded by its own sides) and a sound whose length is not what the
// file's end leaves are each refused in words with the picture's number. The pictures' sizes are all read at the open (headers only); a picture is decoded when it is asked for.
#ifdef OI_PNGFILM_STANDIN

#include "video_decode.h"

#include <string.h>

#include <algorithm>

#include "image_decode.h"

namespace host
{
	namespace
	{
		uint32_t const kPngFilmHeaderBytes = 20;
		uint32_t const kPngFilmMostRate = 120;
		int64_t const kPngFilmMostFrames = 200000;   // however long the limits allow, never more pictures than this

		uint32_t ReadLittle32(uint8_t const *at)
		{
			return (uint32_t)at[0] | ((uint32_t)at[1] << 8) | ((uint32_t)at[2] << 16) | ((uint32_t)at[3] << 24);
		}

		VideoImportResult Refused(VideoImportResult result, std::string const &words, std::string *why)
		{
			if (why)
			{
				*why = "Import video: " + words;
			}

			return result;
		}

		struct FramePlace
		{
			uint64_t offset;   // where the PNG's bytes start in the file
			uint32_t length;
		};

		class PngFilm : public VideoDecoder
		{
		public:
			VideoDecodeInfo const &Info() const override
			{
				return info;
			}

			bool Frame(int64_t n, std::vector<uint8_t> *bgra, int64_t *timeUnits, std::string *why) override
			{
				if (why)
				{
					why->clear();   // at the end of the film the words stay empty
				}

				if (n < 0)
				{
					if (why)
					{
						*why = "Import video: a picture before the first was asked for";
					}

					return false;
				}

				if (n >= info.frames)
				{
					return false;   // the end: no words
				}

				if (!bgra || !timeUnits)
				{
					if (why)
					{
						*why = "Import video: no place was given for the picture";
					}

					return false;
				}

				FramePlace const place = places[(size_t)n];
				ImagePixels pixels;
				std::string reason;
				uint64_t const mostPixels = (uint64_t)info.width * (uint64_t)info.height;
				ImageDecodeResult const done = ImageDecode_Png(bytes + place.offset, place.length, std::max(info.width, info.height), mostPixels, &pixels, &reason);

				if (done != ImageDecodeResult::Done || pixels.width != info.width || pixels.height != info.height)
				{
					if (why)
					{
						*why = "Import video: picture " + std::to_string((long long)n + 1) + " can't be decoded" + (reason.empty() ? std::string() : " (" + reason + ")");
					}

					return false;
				}

				bgra->swap(pixels.bgra);
				*timeUnits = n * kVideoImportTimeUnitsPerSecond / (int64_t)info.framesPerSecond;
				return true;
			}

			bool Sound(int64_t from, int64_t count, std::vector<int16_t> *samples, std::string *why) override
			{
				if (from < 0 || count < 0 || count > kVideoDecodeMostSoundCall || !samples)
				{
					if (why)
					{
						*why = "Import video: the sound was asked for outside its bounds";
					}

					return false;
				}

				for (int64_t i = 0; i < count; i++)
				{
					int64_t const at = from + i;
					int16_t value = 0;   // past the end, silence

					if (info.hasSound && at < info.soundSamples)
					{
						uint8_t const *const sample = bytes + soundOffset + (uint64_t)at * 2;

						value = (int16_t)(uint16_t)((uint16_t)sample[0] | ((uint16_t)sample[1] << 8));
					}

					samples->push_back(value);
				}

				return true;
			}

			uint8_t const *bytes = nullptr;   // the caller's, valid until this is destroyed (video_decode.h)
			uint64_t soundOffset = 0;
			VideoDecodeInfo info;
			std::vector<FramePlace> places;
		};
	}

	char const *VideoDecode_EndingsWords()
	{
		return ".pngfilm";
	}

	bool VideoDecode_TakesEnding(std::string const &name)
	{
		static char const kEnding[] = ".pngfilm";
		size_t const length = sizeof(kEnding) - 1;

		if (name.size() < length)
		{
			return false;
		}

		for (size_t i = 0; i < length; i++)
		{
			char letter = name[name.size() - length + i];

			if (letter >= 'A' && letter <= 'Z')
			{
				letter = (char)(letter - 'A' + 'a');
			}

			if (letter != kEnding[i])
			{
				return false;
			}
		}

		return true;
	}

	VideoImportResult VideoDecode_Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why)
	{
		if (out)
		{
			out->reset();
		}

		if (!bytes || !out || limits.mostSeconds < 1 || limits.mostSeconds > kVideoImportLongestSeconds || limits.mostSide < 1 || limits.mostSide > kVideoImportMostSide || limits.mostBytes < 1)
		{
			return Refused(VideoImportResult::BadCall, "the decoder was asked to open with no bytes, no place for the film, or limits out of bounds", why);
		}

		if (size == 0)
		{
			return Refused(VideoImportResult::Empty, "the file is empty", why);
		}

		if ((uint64_t)size > limits.mostBytes)
		{
			return Refused(VideoImportResult::TooBig, "the file is " + std::to_string((unsigned long long)size) + " bytes; at most " + std::to_string((unsigned long long)limits.mostBytes) + " are taken", why);
		}

		if (size < kPngFilmHeaderBytes || memcmp(bytes, "PNGF", 4) != 0)
		{
			return Refused(VideoImportResult::NotAVideo, "it is not a PNG film (its first four letters are not PNGF)", why);
		}

		if (bytes[4] != 1 || bytes[5] != 0 || bytes[6] != 0 || bytes[7] != 0)
		{
			return Refused(VideoImportResult::NotAVideo, "it is a PNG film of a kind this editor does not know (version " + std::to_string((int)bytes[4]) + ")", why);
		}

		uint32_t const frames = ReadLittle32(bytes + 8);
		uint32_t const rate = ReadLittle32(bytes + 12);
		uint32_t const soundSamples = ReadLittle32(bytes + 16);

		if (rate < 1 || rate > kPngFilmMostRate)
		{
			return Refused(VideoImportResult::NotAVideo, "its rate is " + std::to_string((unsigned long long)rate) + " pictures a second; 1 to " + std::to_string((unsigned long long)kPngFilmMostRate) + " are taken", why);
		}

		if (frames < 1 || (int64_t)frames > kPngFilmMostFrames)
		{
			return Refused(VideoImportResult::NotAVideo, "it says it has " + std::to_string((unsigned long long)frames) + " pictures; 1 to " + std::to_string((long long)kPngFilmMostFrames) + " are taken", why);
		}

		// the length from the numbers, before any picture is looked at (a film that claims hours is refused here, by the limits and not by what the file would need to hold them)
		int64_t const lengthMs = (int64_t)frames * 1000 / (int64_t)rate;

		if (lengthMs > limits.mostSeconds * 1000)
		{
			return Refused(VideoImportResult::TooLong, "it is " + std::to_string((long long)(lengthMs / 1000)) + " s long; at most " + std::to_string((long long)limits.mostSeconds) + " s is taken", why);
		}

		if ((int64_t)soundSamples > limits.mostSeconds * kVideoImportSoundRate)
		{
			return Refused(VideoImportResult::TooLong, "its sound is " + std::to_string((unsigned long long)soundSamples) + " samples; at most " + std::to_string((long long)(limits.mostSeconds * kVideoImportSoundRate)) + " are taken", why);
		}

		std::unique_ptr<PngFilm> film(new (std::nothrow) PngFilm);

		if (!film)
		{
			return Refused(VideoImportResult::CantRead, "there was no memory to open it", why);
		}

		try
		{
			film->places.reserve(frames);
		}
		catch (std::bad_alloc const &)
		{
			return Refused(VideoImportResult::CantRead, "there was no memory to open it", why);
		}

		// each picture's place, its sides from its header only, every one held to the first's
		uint64_t at = kPngFilmHeaderBytes;

		for (uint32_t k = 0; k < frames; k++)
		{
			if ((uint64_t)size - at < 4)
			{
				return Refused(VideoImportResult::BadPicture, "picture " + std::to_string((unsigned long long)k + 1) + " is missing: the file ends before its length", why);
			}

			uint32_t const length = ReadLittle32(bytes + at);

			at += 4;

			if (length == 0)
			{
				return Refused(VideoImportResult::BadPicture, "picture " + std::to_string((unsigned long long)k + 1) + " is empty", why);
			}

			if ((uint64_t)length > (uint64_t)size - at)
			{
				return Refused(VideoImportResult::BadPicture, "picture " + std::to_string((unsigned long long)k + 1) + " is " + std::to_string((unsigned long long)length) + " bytes long, which goes past the file's end", why);
			}

			uint32_t width = 0, height = 0;
			std::string reason;

			if (!ImageDecode_PngSides(bytes + at, length, &width, &height, &reason))
			{
				return Refused(VideoImportResult::BadPicture, "picture " + std::to_string((unsigned long long)k + 1) + " is not a PNG picture" + (reason.empty() ? std::string() : " (" + reason + ")"), why);
			}

			if (width < 1 || height < 1 || width > limits.mostSide || height > limits.mostSide)
			{
				return Refused(VideoImportResult::TooLarge, "picture " + std::to_string((unsigned long long)k + 1) + " is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) +
					"; its sides are taken from 1 to " + std::to_string((unsigned long long)limits.mostSide), why);
			}

			if (k == 0)
			{
				film->info.width = width;
				film->info.height = height;
			}
			else if (width != film->info.width || height != film->info.height)
			{
				return Refused(VideoImportResult::BadPicture, "picture " + std::to_string((unsigned long long)k + 1) + " is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) +
					", but picture 1 is " + std::to_string((unsigned long long)film->info.width) + " x " + std::to_string((unsigned long long)film->info.height) + ": every picture must be the same size", why);
			}

			FramePlace place;

			place.offset = at;
			place.length = length;
			film->places.push_back(place);
			at += length;
		}

		// the sound is what is left, exactly
		uint64_t const soundBytes = (uint64_t)soundSamples * 2;

		if ((uint64_t)size - at != soundBytes)
		{
			return Refused(VideoImportResult::BadSound, "its sound is " + std::to_string((unsigned long long)soundSamples) + " samples, which is not what is left of the file after the pictures (" +
				std::to_string((unsigned long long)((uint64_t)size - at)) + " bytes)", why);
		}

		film->bytes = bytes;
		film->soundOffset = at;
		film->info.frames = (int64_t)frames;
		film->info.framesPerSecond = (double)rate;
		film->info.lengthMs = lengthMs;
		film->info.hasSound = soundSamples > 0;
		film->info.soundRate = soundSamples > 0 ? (uint32_t)kVideoImportSoundRate : 0;
		film->info.soundChannels = soundSamples > 0 ? 1 : 0;
		film->info.soundSamples = (int64_t)soundSamples;

		*out = std::move(film);

		if (why)
		{
			why->clear();
		}

		return VideoImportResult::Done;
	}
}

#endif
