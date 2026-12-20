// gamefilm.h: THE GAME'S OWN FILMS (.smk Smacker and .bik Bink) AS A LINUX VIDEO DECODER'S PARTS. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// The decoder behind platform/linux/video_decode.h that reads the films the game itself ships (video_decode_gamefilms.cpp) is made of three files:
//   - video_decode_gamefilms.cpp: the four VideoDecode_ names; it picks the film's kind from its ending and then from its own first bytes, and holds the sound maker below;
//   - gamefilm_smk.cpp: Smacker films, read through the game's libsmackerdec (its SM-P30 open from memory);
//   - gamefilm_bik.cpp: Bink films, read through the game's libbinkdec (its BK-P30 open from memory).
// The two film files are two files because libsmackerdec and libbinkdec each have headers of the same names (FileStream.h, BitReader.h): no one file includes both.
//
// THE FILE IS HOSTILE INPUT (Tao 3). Nothing here takes a number from the film that it has not held to the limits and to the bytes there are: the picture's sides, the number of pictures, the rate, the
// sound's rate, channels and length. The two libraries read the bytes through a reader that never goes past `size`.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <memory>
#include <string>
#include <vector>

#include "video_decode.h"

namespace host
{
	namespace gamefilm
	{
		int64_t const kMostFramesPerSecond = 120;

		// THE WORK A FILM MAY ASK AT THE OPEN. A film's sound comes with its pictures, so the open decodes every picture once (and a read decodes them again): a small file may claim a picture of 4096 x 4096 and
		// 72,000 of them, and the editor would stand still for minutes. So the pixels of one picture, and the pixels of all of them, are held. Measured 2026-12-20 on the real films, in WSL on this PC: a
		// Bink film of 640 x 360 and 809 pictures (186 million pixels in all) opened in 6.8 s, about 27 million pixels a second; the bound is 1,500,000,000, about a minute on that PC.
		int64_t const kMostPixelsAPicture = 16777216;          // 4096 x 4096, the most the libraries make a picture of themselves (SM-P2)
		int64_t const kMostPixelsInAll = 1500000000;
		int64_t const kPixelsASecondMeasured = 27000000;

		// How many of the bytes a library counted for one frame's sound are the sound: the library copies at most its ideal buffer's size, whatever it counts, so a larger count is not more sound
		inline size_t SoundBytesToTake(uint32_t counted, uint32_t idealBufferSize)
		{
			return counted > idealBufferSize ? (size_t)idealBufferSize : (size_t)counted;
		}

		// A refusal: the result, and its sentence for the status line
		VideoImportResult Refused(VideoImportResult result, std::string const &words, std::string *why);

		// The film's sound made into what Video mode takes: 16-bit signed, mono, kVideoImportSoundRate (22,050 Hz). Each call of Add takes the next block of what the film's decoder gave (a whole number of
		// samples of all channels, 8-bit unsigned or 16-bit signed little-endian), mixes the channels to one by their average and moves the rate by a straight line between two neighbours
		// (the same rate passes untouched). Finish() puts out the last samples. The sound stops at `most` samples: a longer one is not kept (TooLong() says so).
		class SoundMaker
		{
		public:
			// rate: 1 to 192,000; channels: 1 or 2; bits: 8 or 16; most: the samples that may come out. False from Make when the numbers are not those.
			static std::unique_ptr<SoundMaker> Make(uint32_t rate, uint32_t channels, uint32_t bits, int64_t most);

			void Add(uint8_t const *bytes, size_t count);
			void Finish();

			bool TooLong() const { return tooLong; }
			std::vector<int16_t> &Samples() { return out; }

		private:
			SoundMaker() {}
			void Emit(bool last);

			uint32_t rate = 0;
			uint32_t channels = 0;
			uint32_t bytesPerSample = 0;
			int64_t most = 0;
			bool tooLong = false;
			std::vector<int32_t> pending;   // mono input samples not yet used up; pending[0] is input sample `base`
			int64_t base = 0;
			int64_t inCount = 0;            // mono input samples taken in all
			int64_t outCount = 0;           // samples put out in all
			std::vector<int16_t> out;
		};

		// The checks every kind makes of what the film says about itself, in one place: the picture's sides (1 to the limits' mostSide), its rate (1 to 120 a second) and how many pictures there are
		// against its length. Fills `info` (width, height, frames, framesPerSecond, lengthMs); the sound is the caller's.
		VideoImportResult CheckHeader(char const *kind, uint32_t width, uint32_t height, uint32_t frames, double rate, size_t fileSize, VideoDecodeLimits const &limits, VideoDecodeInfo *info, std::string *why);

		// Bink's three planes made BGRA with the game shader's own numbers (see gamefilm_bik.cpp): y is width x height (a row yPitch bytes on), u and v are chromaWidth x chromaHeight (a row uPitch
		// and vPitch on), each chroma sample taken for the 2 x 2 pixels it covers (the last one for any beyond the plane), out is width x height x 4 bytes (B, G, R, 255). The caller has held the planes to those sizes.
		void Yuv420ToBgra(uint8_t const *y, size_t yPitch, uint8_t const *u, size_t uPitch, uint8_t const *v, size_t vPitch, uint32_t width, uint32_t height, uint32_t chromaWidth, uint32_t chromaHeight, uint8_t *out);

		// THE GAME'S FILMS DECODER AS A WHOLE (video_decode_gamefilms.cpp): what video_decode_dispatch.cpp calls. The kind is the name's ending first (limits.ending), then held to the file's own first bytes.
		char const *EndingsWords();                                   // ".smk, .bik"
		bool TakesEnding(std::string const &name);                    // a name that ends in one of them (capitals or not)
		bool TakesBytes(uint8_t const *bytes, size_t size);           // the file's first bytes are a Smacker or Bink film's (old Bink revisions too: Open says why they are refused)
		VideoImportResult Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why);

		// Each kind's open: the bytes are of that kind already (their first four letters have been looked at)
		VideoImportResult OpenSmacker(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why);
		VideoImportResult OpenBink(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why);
	}
}
