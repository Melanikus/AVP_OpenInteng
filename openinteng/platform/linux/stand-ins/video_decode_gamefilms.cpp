// video_decode_gamefilms.cpp: THE LINUX VIDEO DECODER FOR THE GAME'S OWN FILMS, .smk (Smacker) and .bik (Bink) (platform/linux/video_decode.h). Written 2026-12-20 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Built only with the CMake option OI_GAMEFILMS_DECODER; with it, video_decode_dispatch.cpp's four VideoDecode_ names use these
// (gamefilm::Open, TakesEnding, TakesBytes, EndingsWords). The parts are in gamefilm.h.
//
// WHICH KIND: by the name's ending first (limits.ending, ".smk" or ".bik"), and then by the file's own first four letters ("SMK2" or "SMK4"; "BIK" and f, g, h or i). When the name says one
// kind and the bytes are the other, or are neither, the film is refused in words and nothing is decoded: a name is only a claim.
#ifdef OI_GAMEFILMS_DECODER

#include "gamefilm.h"

#include <ctype.h>
#include <math.h>
#include <string.h>

#include <algorithm>
#include <new>

namespace host
{
	namespace gamefilm
	{
		VideoImportResult Refused(VideoImportResult result, std::string const &words, std::string *why)
		{
			// a refusal is made on the way out of a failed allocation too: it never throws itself (the sentence is then just empty)
			if (why)
			{
				try
				{
					*why = "Import video: " + words;
				}
				catch (...)
				{
					why->clear();
				}
			}

			return result;
		}

		std::unique_ptr<SoundMaker> SoundMaker::Make(uint32_t rate, uint32_t channels, uint32_t bits, int64_t most)
		{
			if (rate < 1 || rate > 192000 || channels < 1 || channels > 2 || (bits != 8 && bits != 16) || most < 0)
			{
				return nullptr;
			}

			std::unique_ptr<SoundMaker> maker(new (std::nothrow) SoundMaker());

			if (maker)
			{
				maker->rate = rate;
				maker->channels = channels;
				maker->bytesPerSample = bits / 8;
				maker->most = most;
			}

			return maker;
		}

		void SoundMaker::Add(uint8_t const *bytes, size_t count)
		{
			size_t const step = (size_t)channels * bytesPerSample;
			size_t const whole = count / step;

			for (size_t k = 0; k < whole && !tooLong; k++)
			{
				uint8_t const *at = bytes + k * step;
				int32_t sum = 0;

				for (uint32_t c = 0; c < channels; c++)
				{
					if (bytesPerSample == 1)
					{
						sum += ((int32_t)at[c] - 128) * 256;   // 8-bit sound is unsigned: 128 is the middle
					}
					else
					{
						sum += (int32_t)(int16_t)((uint16_t)at[c * 2] | ((uint16_t)at[c * 2 + 1] << 8));
					}
				}

				pending.push_back(sum / (int32_t)channels);
				inCount++;
			}

			Emit(false);
		}

		void SoundMaker::Finish()
		{
			Emit(true);
		}

		// Output sample j sits at input position j * rate / 22,050: its two neighbours are i = that, divided down, and i + 1, and it is the line between them by the part left over. All of it is
		// whole-number arithmetic, so the same rate gives back the same numbers.
		void SoundMaker::Emit(bool last)
		{
			int64_t const outRate = kVideoImportSoundRate;

			while (!tooLong)
			{
				int64_t const position = outCount * (int64_t)rate;
				int64_t const i = position / outRate;
				int64_t const part = position % outRate;

				if (i >= inCount)
				{
					break;
				}

				int32_t const a = pending[(size_t)(i - base)];
				int32_t value = a;

				if (part != 0)
				{
					if (i + 1 >= inCount)
					{
						if (!last)
						{
							break;   // waits for the next block
						}
					}
					else
					{
						int32_t const b = pending[(size_t)(i + 1 - base)];

						value = a + (int32_t)(((int64_t)(b - a) * part) / outRate);
					}
				}

				if ((int64_t)out.size() >= most)
				{
					tooLong = true;
					break;
				}

				out.push_back((int16_t)std::max<int32_t>(-32768, std::min<int32_t>(32767, value)));
				outCount++;

				// what the next sample can't need again is let go
				int64_t const nextFrom = std::min<int64_t>((outCount * (int64_t)rate) / outRate, inCount);

				if (nextFrom - base > 65536)
				{
					pending.erase(pending.begin(), pending.begin() + (ptrdiff_t)(nextFrom - base));
					base = nextFrom;
				}
			}
		}

		VideoImportResult CheckHeader(char const *kind, uint32_t width, uint32_t height, uint32_t frames, double rate, size_t fileSize, VideoDecodeLimits const &limits, VideoDecodeInfo *info, std::string *why)
		{
			std::string const name = kind;

			if (width < 1 || height < 1 || width > limits.mostSide || height > limits.mostSide)
			{
				return Refused(VideoImportResult::TooLarge, "its picture is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) + "; its sides are taken from 1 to " +
					std::to_string((unsigned long long)limits.mostSide), why);
			}

			if (frames < 1)
			{
				return Refused(VideoImportResult::NotAVideo, "the " + name + " film has no picture in it", why);
			}

			// every picture of the film has a place in the file: more pictures than the file has bytes is a lie (and a lie that would be believed in the allocation of a table)
			if ((uint64_t)frames > (uint64_t)fileSize)
			{
				return Refused(VideoImportResult::BadPicture, "the " + name + " film says it has " + std::to_string((unsigned long long)frames) + " pictures, more than it has bytes", why);
			}

			if (!(rate >= 1.0) || !(rate <= (double)kMostFramesPerSecond) || !std::isfinite(rate))
			{
				return Refused(VideoImportResult::BadPicture, "the " + name + " film's rate is not 1 to " + std::to_string((long long)kMostFramesPerSecond) + " pictures a second", why);
			}

			// the work: pixels in a picture, and in all of them (the open walks every picture once)
			if ((int64_t)width * (int64_t)height > kMostPixelsAPicture)
			{
				return Refused(VideoImportResult::TooLarge, "its picture is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) + ", which is more than " + std::to_string((long long)kMostPixelsAPicture) +
					" pixels (4096 x 4096)", why);
			}

			if ((int64_t)width * (int64_t)height * (int64_t)frames > kMostPixelsInAll)
			{
				return Refused(VideoImportResult::TooLong, "its " + std::to_string((unsigned long long)frames) + " pictures of " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) +
					" are more work than the reader takes: about " + std::to_string((long long)(((int64_t)width * height * frames) / kPixelsASecondMeasured)) + " seconds of waiting here, and at most " +
					std::to_string((long long)(kMostPixelsInAll / kPixelsASecondMeasured)) + " are taken", why);
			}

			double const seconds = (double)frames / rate;

			if (seconds > (double)limits.mostSeconds)
			{
				return Refused(VideoImportResult::TooLong, "the " + name + " film runs " + std::to_string((long long)seconds) + " s; at most " + std::to_string((long long)limits.mostSeconds) + " is taken", why);
			}

			info->width = width;
			info->height = height;
			info->parWidth = 1;
			info->parHeight = 1;
			info->frames = (int64_t)frames;
			info->framesPerSecond = rate;
			info->lengthMs = (int64_t)(seconds * 1000.0);
			return VideoImportResult::Done;
		}

		namespace
		{
			enum class Kind
			{
				None,
				Smacker,
				Bink,
				BinkOldRevision,
			};

			Kind KindOfBytes(uint8_t const *bytes, size_t size)
			{
				if (size < 4)
				{
					return Kind::None;
				}

				if (bytes[0] == 'S' && bytes[1] == 'M' && bytes[2] == 'K' && (bytes[3] == '2' || bytes[3] == '4'))
				{
					return Kind::Smacker;
				}

				if (bytes[0] == 'B' && bytes[1] == 'I' && bytes[2] == 'K')
				{
					return (bytes[3] == 'f' || bytes[3] == 'g' || bytes[3] == 'h' || bytes[3] == 'i') ? Kind::Bink : (bytes[3] >= 'a' && bytes[3] <= 'e' ? Kind::BinkOldRevision : Kind::None);
				}

				return Kind::None;
			}

			Kind KindOfEnding(std::string const &ending)
			{
				if (ending == ".smk")
				{
					return Kind::Smacker;
				}

				if (ending == ".bik")
				{
					return Kind::Bink;
				}

				return Kind::None;
			}

			std::string Lower(std::string const &name)
			{
				std::string lower;

				for (char const letter : name)
				{
					lower.push_back((char)tolower((unsigned char)letter));
				}

				return lower;
			}
		}

		char const *EndingsWords()
		{
			return ".smk, .bik";
		}

		bool TakesEnding(std::string const &name)
		{
			std::string const lower = Lower(name);

			return lower.size() > 4 && (lower.compare(lower.size() - 4, 4, ".smk") == 0 || lower.compare(lower.size() - 4, 4, ".bik") == 0);
		}

		bool TakesBytes(uint8_t const *bytes, size_t size)
		{
			Kind const kind = KindOfBytes(bytes, size);

			return kind == Kind::Smacker || kind == Kind::Bink || kind == Kind::BinkOldRevision;
		}

		VideoImportResult Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why)
		{
			if (out)
			{
				out->reset();
			}

			if (!out || (!bytes && size > 0))
			{
				return Refused(VideoImportResult::BadCall, "nothing to read", why);
			}

			if (size == 0)
			{
				return Refused(VideoImportResult::Empty, "the file is empty", why);
			}

			if ((uint64_t)size > limits.mostBytes)
			{
				return Refused(VideoImportResult::TooBig, "the file is too big", why);
			}

			Kind const byBytes = KindOfBytes(bytes, size);
			Kind const byEnding = KindOfEnding(Lower(limits.ending));

			if (byBytes == Kind::BinkOldRevision)
			{
				return Refused(VideoImportResult::NotAVideo, "this Bink film is of an old revision (BIK" + std::string(1, (char)bytes[3]) + "), which the reader doesn't take; the game's own films are BIKi", why);
			}

			if (byBytes == Kind::None)
			{
				return Refused(VideoImportResult::NotAVideo, "it is not a Smacker (.smk) or Bink (.bik) film: its first bytes are neither", why);
			}

			if (byEnding != Kind::None && byEnding != byBytes)
			{
				return Refused(VideoImportResult::NotAVideo, std::string("the name ends in ") + (byEnding == Kind::Smacker ? ".smk" : ".bik") + " but the film inside is " + (byBytes == Kind::Smacker ? "Smacker (.smk)" : "Bink (.bik)"), why);
			}

			return byBytes == Kind::Smacker ? OpenSmacker(bytes, size, limits, out, why) : OpenBink(bytes, size, limits, out, why);
		}
	}
}

#endif
