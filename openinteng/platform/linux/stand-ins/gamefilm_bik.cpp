// gamefilm_bik.cpp: BINK FILMS (.bik) FOR THE LINUX VIDEO DECODER (gamefilm.h), read through the game's libbinkdec. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// The film is opened from the caller's bytes (Bink_OpenMemory, the game's patch BK-P30: the library reads through a reader that never goes past the size, and never copies). At the open the picture's
// sides, its rate and its number of pictures are held to the limits (CheckHeader), and the sound (the film's first track, the one the game plays) is decoded once, whole, into 22,050 Hz mono and kept.
// Then the film is opened again for the pictures, which are decoded in order when asked for.
//
// THE COLOURS: the library gives three planes (Y whole size, U and V half of it each way). The game's own shader (shaders/hlsl/fmvPixel.psh) turns them into red, green and blue with these numbers, and
// so does this, in whole-number arithmetic, so a Bink film looks here as it does in the game: the same coefficients, the same offsets (Y less 16/256 of full, U and V less 128/256 of full), each chroma
// sample used for the 2 x 2 pixels it covers (the game's chroma is stretched by the video card; here it is the nearest sample).
#ifdef OI_GAMEFILMS_DECODER

#include "gamefilm.h"

#include <algorithm>
#include <new>

#include "BinkDecoder.h"

namespace host
{
	namespace gamefilm
	{
		namespace
		{
			uint32_t const kMostSoundBytesAFrame = 4u * 1024 * 1024;

			// the shader's numbers (each times 255), as 16.16 whole numbers
			int64_t const kYFor = (int64_t)(0.00456621 * 255.0 * 65536.0 + 0.5);
			int64_t const kVForRed = (int64_t)(0.00625893 * 255.0 * 65536.0 + 0.5);
			int64_t const kUForGreen = (int64_t)(0.00153632 * 255.0 * 65536.0 + 0.5);     // taken away
			int64_t const kVForGreen = (int64_t)(0.00318811 * 255.0 * 65536.0 + 0.5);     // taken away
			int64_t const kUForBlue = (int64_t)(0.00791071 * 255.0 * 65536.0 + 0.5);

			uint8_t Clamp8(int64_t value)
			{
				return (uint8_t)(value < 0 ? 0 : (value > 255 ? 255 : value));
			}

			class BinkFilm : public VideoDecoder
			{
			public:
				BinkFilm(uint8_t const *bytes, size_t size) : bytes(bytes), size(size) { handle.isValid = false; handle.instanceIndex = -1; }

				~BinkFilm() override
				{
					Close();
				}

				bool OpenPictures()
				{
					Close();
					handle = Bink_OpenMemory(bytes, size);
					decoded = 0;
					haveFrame = -1;
					return handle.isValid;
				}

				void Close()
				{
					if (handle.isValid)
					{
						Bink_Close(handle);
					}
				}

				VideoDecodeInfo const &Info() const override
				{
					return info;
				}

				bool Frame(int64_t n, std::vector<uint8_t> *bgra, int64_t *timeUnits, std::string *why) override
				{
					if (!bgra || !timeUnits)
					{
						return Fail("no place for the picture", why);
					}

					if (n < 0)
					{
						return Fail("a picture before the first was asked for", why);
					}

					if (n >= info.frames)
					{
						if (why)
						{
							why->clear();
						}

						return false;   // the end of the film
					}

					if (n < haveFrame && !OpenPictures())
					{
						return Fail("the Bink film can't be opened again for an earlier picture", why);
					}

					if (n != haveFrame)
					{
						while (decoded <= n)
						{
							Bink_GetNextFrame(handle, planes);
							decoded++;
						}

						haveFrame = n;
					}

					// the planes the library gave must be what they are said to be: three of them, the right sides, a row at least as long as the picture's
					uint32_t const chromaWidth = info.width / 2;
					uint32_t const chromaHeight = info.height / 2;

					if (!planes[0].data || !planes[1].data || !planes[2].data || planes[0].width < info.width || planes[0].height < info.height || planes[0].pitch < info.width ||
						planes[1].width < chromaWidth || planes[1].height < chromaHeight || planes[1].pitch < chromaWidth || planes[2].width < chromaWidth || planes[2].height < chromaHeight ||
						planes[2].pitch < chromaWidth || chromaWidth < 1 || chromaHeight < 1)
					{
						return Fail("the Bink film's picture is not made of the planes its size needs", why);
					}

					try
					{
						bgra->resize((size_t)info.width * info.height * 4);
					}
					catch (std::bad_alloc const &)
					{
						return Fail("there was no memory for a picture", why);
					}

					uint8_t *to = bgra->data();

					for (uint32_t y = 0; y < info.height; y++)
					{
						uint32_t const cy = std::min(y / 2, chromaHeight - 1);
						uint8_t const *const lumaRow = planes[0].data + (size_t)y * planes[0].pitch;
						uint8_t const *const uRow = planes[1].data + (size_t)cy * planes[1].pitch;
						uint8_t const *const vRow = planes[2].data + (size_t)cy * planes[2].pitch;

						for (uint32_t x = 0; x < info.width; x++)
						{
							uint32_t const cx = std::min(x / 2, chromaWidth - 1);
							// the shader's own offsets: Y less 16/256 of full scale, U and V less 128/256 (a value v of 0 to 255 is v / 255 there), all times 256 here
							int64_t const y256 = (int64_t)lumaRow[x] * 256 - 16 * 255;
							int64_t const u256 = (int64_t)uRow[cx] * 256 - 128 * 255;
							int64_t const v256 = (int64_t)vRow[cx] * 256 - 128 * 255;
							int64_t const scale = 65536 * 256;

							*to++ = Clamp8((kYFor * y256 + kUForBlue * u256 + scale / 2) / scale);                          // blue
							*to++ = Clamp8((kYFor * y256 - kUForGreen * u256 - kVForGreen * v256 + scale / 2) / scale);      // green
							*to++ = Clamp8((kYFor * y256 + kVForRed * v256 + scale / 2) / scale);                           // red
							*to++ = 255;
						}
					}

					*timeUnits = (int64_t)((double)n * (double)kVideoImportTimeUnitsPerSecond / info.framesPerSecond);

					if (why)
					{
						why->clear();
					}

					return true;
				}

				bool Sound(int64_t from, int64_t count, std::vector<int16_t> *samples, std::string *why) override
				{
					if (!samples || from < 0 || count < 0 || count > kVideoDecodeMostSoundCall)
					{
						return Fail("the sound was asked for out of its bounds", why);
					}

					try
					{
						for (int64_t k = 0; k < count; k++)
						{
							int64_t const at = from + k;

							samples->push_back(at < (int64_t)sound.size() ? sound[(size_t)at] : (int16_t)0);
						}
					}
					catch (std::bad_alloc const &)
					{
						return Fail("there was no memory for the sound", why);
					}

					return true;
				}

				VideoDecodeInfo info;
				std::vector<int16_t> sound;

				uint8_t const *bytes;
				size_t size;
				BinkHandle handle;
				YUVbuffer planes = {};
				int64_t decoded = 0;
				int64_t haveFrame = -1;

			private:
				static bool Fail(std::string const &words, std::string *why)
				{
					if (why)
					{
						*why = "Import video: " + words;
					}

					return false;
				}
			};
		}

		VideoImportResult OpenBink(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why)
		{
			std::unique_ptr<BinkFilm> film(new (std::nothrow) BinkFilm(bytes, size));

			if (!film)
			{
				return Refused(VideoImportResult::CantRead, "there was no memory to open it", why);
			}

			if (!film->OpenPictures())
			{
				return Refused(VideoImportResult::NotAVideo, "the Bink film can't be read: it is cut short or its headers are wrong", why);
			}

			uint32_t width = 0, height = 0;

			Bink_GetFrameSize(film->handle, width, height);

			VideoImportResult const header = CheckHeader("Bink", width, height, Bink_GetNumFrames(film->handle), (double)Bink_GetFrameRate(film->handle), size, limits, &film->info, why);

			if (header != VideoImportResult::Done)
			{
				return header;
			}

			if (width / 2 < 1 || height / 2 < 1)
			{
				return Refused(VideoImportResult::TooLarge, "its picture is " + std::to_string((unsigned long long)width) + " x " + std::to_string((unsigned long long)height) + ", too small for Bink's half-size colour planes", why);
			}

			if (Bink_GetNumAudioTracks(film->handle) > 0)
			{
				AudioInfo const sound = Bink_GetAudioTrackDetails(film->handle, 0);

				std::unique_ptr<SoundMaker> maker = SoundMaker::Make(sound.sampleRate, sound.nChannels, 16, (limits.mostSeconds + 2) * kVideoImportSoundRate);

				if (!maker)
				{
					return Refused(VideoImportResult::BadSound, "its sound is " + std::to_string((unsigned long long)sound.sampleRate) + " Hz, " + std::to_string((unsigned long long)sound.nChannels) +
						" channels, which the reader doesn't take (1 to 192,000 Hz, 1 or 2 channels)", why);
				}

				if (sound.idealBufferSize == 0 || sound.idealBufferSize > kMostSoundBytesAFrame)
				{
					return Refused(VideoImportResult::BadSound, "its sound's buffer is not a size the reader takes", why);
				}

				std::vector<uint8_t> block;

				try
				{
					block.assign((size_t)sound.idealBufferSize * 2 + 4096, 0);
				}
				catch (std::bad_alloc const &)
				{
					return Refused(VideoImportResult::CantRead, "there was no memory for its sound", why);
				}

				for (int64_t k = 0; k < film->info.frames && !maker->TooLong(); k++)
				{
					Bink_GetNextFrame(film->handle, film->planes);

					uint32_t const got = Bink_GetAudioData(film->handle, 0, (int16_t *)block.data());

					maker->Add(block.data(), got > block.size() ? block.size() : got);
				}

				maker->Finish();

				if (maker->TooLong())
				{
					return Refused(VideoImportResult::TooLong, "its sound runs longer than " + std::to_string((long long)limits.mostSeconds) + " s", why);
				}

				film->sound = std::move(maker->Samples());
				film->info.hasSound = !film->sound.empty();
				film->info.soundRate = film->info.hasSound ? (uint32_t)kVideoImportSoundRate : 0;
				film->info.soundChannels = film->info.hasSound ? 1 : 0;
				film->info.soundSamples = (int64_t)film->sound.size();

				if (!film->OpenPictures())
				{
					return Refused(VideoImportResult::NotAVideo, "the Bink film can't be opened again after its sound", why);
				}
			}

			*out = std::move(film);

			if (why)
			{
				why->clear();
			}

			return VideoImportResult::Done;
		}
	}
}

#endif
