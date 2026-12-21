// gamefilm_smk.cpp: SMACKER FILMS (.smk) FOR THE LINUX VIDEO DECODER (gamefilm.h), read through the game's libsmackerdec. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// The film is opened from the caller's bytes (Smacker_OpenMemory, the game's patch SM-P30: the library reads through a reader that never goes past the size, and never copies). At the open the picture's
// sides, its rate and its number of pictures are held to the limits (CheckHeader), and the sound (the film's first track, which is the one the game plays) is decoded once, whole, into 22,050 Hz mono, and
// kept: Smacker's sound comes with the pictures, frame by frame, so there is no other way to it. Then the film is opened again for the pictures, which are decoded in order when asked for.
// KNOWN LIMIT (to be fixed in the library): a film whose picture data is shorter than its header's count of pictures gives the LAST GOOD picture again after the data ends. The
// library's read fails and skips the picture and says nothing (Smacker_GetNextFrame gives only the number), so this decoder cannot tell it from a picture that did not change. No crash, no extra time; the clip
// then holds a repeated picture. A patch to the library that says "failed" (its stream's Is_Failed) would let this decoder refuse the film as cut short.
#ifdef OI_GAMEFILMS_DECODER

#include "gamefilm.h"

#include <new>

#include "SmackerDecoder.h"

namespace host
{
	namespace gamefilm
	{
		namespace
		{
			// the most one frame's sound may be: Smacker's own "ideal" size is a number the file gives, so it is held (a second of 16-bit stereo at 192,000 Hz is 768,000 bytes)
			uint32_t const kMostSoundBytesAFrame = 4u * 1024 * 1024;

			class SmackerFilm : public VideoDecoder
			{
			public:
				SmackerFilm(uint8_t const *bytes, size_t size) : bytes(bytes), size(size) { handle.isValid = false; handle.instanceIndex = -1; }

				~SmackerFilm() override
				{
					Close();
				}

				bool OpenPictures()
				{
					Close();
					handle = Smacker_OpenMemory(bytes, size);
					decoded = 0;
					haveFrame = -1;
					return handle.isValid;
				}

				void Close()
				{
					if (handle.isValid)
					{
						Smacker_Close(handle);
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
						return Fail("the Smacker film can't be opened again for an earlier picture", why);
					}

					if (n != haveFrame)
					{
						while (decoded <= n)
						{
							Smacker_GetNextFrame(handle);
							decoded++;
						}

						haveFrame = n;
					}

					try
					{
						palette.assign(768, 0);
						indexes.assign((size_t)info.width * info.height, 0);
						Smacker_GetPalette(handle, palette.data());
						Smacker_GetFrame(handle, indexes.data());

						bgra->resize((size_t)info.width * info.height * 4);
					}
					catch (std::bad_alloc const &)
					{
						return Fail("there was no memory for a picture", why);
					}

					uint8_t *to = bgra->data();

					for (size_t k = 0; k < indexes.size(); k++)
					{
						uint8_t const *const colour = &palette[(size_t)indexes[k] * 3];   // 256 colours of 3 bytes: an index of one byte is always inside

						*to++ = colour[2];
						*to++ = colour[1];
						*to++ = colour[0];
						*to++ = 255;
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
				SmackerHandle handle;
				int64_t decoded = 0;     // pictures decoded so far
				int64_t haveFrame = -1;  // the picture the library holds now
				std::vector<uint8_t> palette;
				std::vector<uint8_t> indexes;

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

		VideoImportResult OpenSmacker(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why)
		{
			std::unique_ptr<SmackerFilm> film(new (std::nothrow) SmackerFilm(bytes, size));

			if (!film)
			{
				return Refused(VideoImportResult::CantRead, "there was no memory to open it", why);
			}

			if (!film->OpenPictures())
			{
				return Refused(VideoImportResult::NotAVideo, "the Smacker film can't be read: it is cut short or its headers are wrong", why);
			}

			uint32_t width = 0, height = 0;

			Smacker_GetFrameSize(film->handle, width, height);

			VideoImportResult const header = CheckHeader("Smacker", width, height, Smacker_GetNumFrames(film->handle), (double)Smacker_GetFrameRate(film->handle), size, limits, &film->info, why);

			if (header != VideoImportResult::Done)
			{
				return header;
			}

			// the sound, if there is one: the first track, every frame's share, decoded whole
			if (Smacker_GetNumAudioTracks(film->handle) > 0)
			{
				SmackerAudioInfo const sound = Smacker_GetAudioTrackDetails(film->handle, 0);

				if (sound.sampleRate != 0 || sound.nChannels != 0)
				{
					std::unique_ptr<SoundMaker> maker = SoundMaker::Make(sound.sampleRate, sound.nChannels, sound.bitsPerSample, (limits.mostSeconds + 2) * kVideoImportSoundRate);

					if (!maker)
					{
						return Refused(VideoImportResult::BadSound, "its sound is " + std::to_string((unsigned long long)sound.sampleRate) + " Hz, " + std::to_string((unsigned long long)sound.nChannels) + " channels, " +
							std::to_string((unsigned long long)sound.bitsPerSample) + " bits, which the reader doesn't take (1 to 192,000 Hz, 1 or 2 channels, 8 or 16 bits)", why);
					}

					if (sound.idealBufferSize == 0 || sound.idealBufferSize > kMostSoundBytesAFrame)
					{
						return Refused(VideoImportResult::BadSound, "its sound's buffer is not a size the reader takes", why);
					}

					if (!limits.needSound)
					{
						// A LOOK AT THE FILM (Probe) or ONE PICTURE OF IT (Still) needs no sound: decoding it would walk every picture of the film. The sound is found to be there and one the reader takes (above), not decoded;
						// Sound() of this decoder gives silence, and nobody asks it (limits.needSound is false for those two only)
						film->info.hasSound = true;
						film->info.soundRate = (uint32_t)kVideoImportSoundRate;
						film->info.soundChannels = 1;
						*out = std::move(film);

						if (why)
						{
							why->clear();
						}

						return VideoImportResult::Done;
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

					// each frame's share is taken inside a try: the sound maker grows its vectors (up to 26 MB), and a memory that runs out is a refusal, never an exception out of the open
					try
					{
						for (int64_t k = 0; k < film->info.frames && !maker->TooLong(); k++)
						{
							// the open walks every picture once: the editor's stop is asked every 8 pictures
							if ((k & 7) == 0 && limits.keepGoing && !limits.keepGoing())
							{
								return Refused(VideoImportResult::Stopped, "the read was stopped", why);
							}

							Smacker_GetNextFrame(film->handle);

							uint32_t const got = Smacker_GetAudioData(film->handle, 0, (int16_t *)block.data());

							maker->Add(block.data(), SoundBytesToTake(got, sound.idealBufferSize));
						}

						maker->Finish();
					}
					catch (std::bad_alloc const &)
					{
						return Refused(VideoImportResult::CantRead, "there was no memory for its sound", why);
					}

					if (maker->TooLong())
					{
						return Refused(VideoImportResult::TooLong, "its sound runs longer than " + std::to_string((long long)limits.mostSeconds) + " s", why);
					}

					try
					{
						film->sound = std::move(maker->Samples());
					}
					catch (std::bad_alloc const &)
					{
						return Refused(VideoImportResult::CantRead, "there was no memory for its sound", why);
					}

					film->info.hasSound = !film->sound.empty();
					film->info.soundRate = film->info.hasSound ? (uint32_t)kVideoImportSoundRate : 0;
					film->info.soundChannels = film->info.hasSound ? 1 : 0;
					film->info.soundSamples = (int64_t)film->sound.size();

					// the film is opened again for the pictures, from its first
					if (!film->OpenPictures())
					{
						return Refused(VideoImportResult::NotAVideo, "the Smacker film can't be opened again after its sound", why);
					}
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
