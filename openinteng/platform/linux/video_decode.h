// video_decode.h: WHAT THE LINUX VIDEO IMPORT ASKS OF A DECODER. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// On Windows the video is read by Media Foundation (modes/video/video_import.cpp). On Linux the editor's import path (platform/linux/stand-ins/video_import_linux.cpp) stands on THIS: one small class, so
// that the decoder behind it can be changed without the rest knowing. Today's decoders:
//   - the PNG-film stand-in (stand-ins/video_decode_pngfilm.cpp): a film of numbered PNG pictures in one file, read with the editor's own PNG decoder (image_decode.h); a TEST BUILD option, so
//     the whole import path can be proved with no third-party library;
//   - FFmpeg's libraries behind a wrapper (video_decode_ffmpeg.cpp, planned): the formats a user has.
// Exactly one is built (CMake: OI_PNGFILM_STANDIN, or the FFmpeg one); with neither, VideoDecode_Open refuses in words (stand-ins/video_decode_none.cpp).
//
// THE FILE IS HOSTILE INPUT (Tao 3). The bytes are the whole file, read already by the editor's own plain-file rule (a regular file of one name, at most the limits' bytes). A decoder reads
// nothing past `size`, takes no number from the file without checking it against the limits and against the bytes there are, and refuses in words (a VideoImportResult and a sentence for the status
// line), never crashes. Every picture and every sound it gives back is made by OUR code from numbers WE checked.
//
// THE CONTRACT, as the FFmpeg wrapper's author fixed it (2026-12-20):
//   - `bytes` is owned by the caller and stays valid until the decoder is destroyed: a decoder may read straight through it and never copy.
//   - Frame(n) is the n-th decoded SOURCE picture in presentation order, decoded in sequence: a backwards n may cost a seek. The importer walks forward and picks its 15 a second with
//     VideoImport_PlacePicture on the times. At the end of the film Frame returns false with an EMPTY *why (a refusal always has words).
//   - Sound(from, count): `from` counts OUTPUT samples (22,050 Hz mono) from the stream's start; sequential, a backwards `from` may re-seek.
//   - Info().lengthMs may be 0 or wrong (containers lie): the importer's own bounds on seconds and frames stay the authority.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "video_import.h"

namespace host
{
	// The editor's bounds, given to the decoder at the open (video_import.h's kVideoImport... numbers, or the read's own)
	struct VideoDecodeLimits
	{
		uint64_t mostBytes = kVideoImportMostBytes;
		int64_t mostSeconds = kVideoImportMostSeconds;
		uint32_t mostSide = kVideoImportMostSide;
		// What the file's NAME ended in, in small letters with its dot (".smk"), or "" when it is not known. A decoder that takes more than one kind of film picks by it first, and then
		// holds it to the file's own first bytes: a name that says one kind over bytes of another is refused in words (added 2026-12-20 for the game's own films)
		std::string ending;
		// Asked now and then while a decoder does the work of the open (a film's sound comes with its pictures, so the open walks every picture once): false stops the open, which then gives
		// VideoImportResult::Stopped. Empty: never asked (added 2026-12-20, after the review of the game's films decoder)
		std::function<bool()> keepGoing;
		// Whether the sound is wanted: false for a LOOK at the film (VideoImport_Probe) and for ONE PICTURE of it (VideoImport_Still), which need no sound. A film's sound comes with its pictures, so decoding it walks
		// every picture of the film: a decoder that does so (the game's films) then leaves it undone, says only whether there is a sound it takes (Info().hasSound) and gives silence if asked (added 2026-12-20)
		bool needSound = true;
	};

	// What the file says about itself, copied out ONCE at the open: every number is checked and held by the decoder, and is never read from the file again
	struct VideoDecodeInfo
	{
		uint32_t width = 0;          // the picture's sides as the file has them, 1 to the limits' mostSide
		uint32_t height = 0;
		uint32_t parWidth = 1;       // the pixel's shape, parWidth : parHeight (1 : 1 square)
		uint32_t parHeight = 1;
		int64_t frames = 0;          // how many pictures there are, 1 or more; their times are Frame's
		int64_t lengthMs = 0;        // the film's length in milliseconds, within the limits' mostSeconds
		double framesPerSecond = 0;  // 1 or more, and at most 120
		bool hasSound = false;
		uint32_t soundRate = 0;      // of the sound Sound() gives: always kVideoImportSoundRate (22050) mono 16-bit when there is a sound
		uint32_t soundChannels = 0;
		int64_t soundSamples = 0;    // how many samples there are in all (0: none)
		// WHAT COULD NOT BE READ (added 2026-12-21): a file whose own tables hold more than could be read, and whose reader met damage on the way, is imported with what could be read, and
		// the import says what was lost (VideoDecode_LostWords). A decoder that reads all it is given, or refuses, leaves these at 0 and false (the game's films do)
		int64_t declaredLengthMs = 0;      // the length the file's own picture table gives, when it is more than lengthMs: some of its pictures could not be read. 0 otherwise
		bool soundUnread = false;          // the file has a sound whose own table holds samples, and none of them could be read (hasSound is then false)
		// A SOUND THE DECODER DOES NOT TAKE (added 2026-12-21): the file has a sound, of a kind this decoder does not read (the FFmpeg one takes AAC only), so the clip comes in silent. This is
		// the short name of that sound's codec as the decoder's library gives it ("mp3", "opus", "ac3": letters, digits, . _ and -, at most 15), "" when there is no such sound. The import says it
		// in words (video_words.h VideoWords_SoundNotTaken), the same field and place Windows uses for a sound Media Foundation does not take (VideoImportInfo::soundLeftOut)
		std::string soundCodec;
		int64_t declaredSoundSamples = 0;  // the samples (at kVideoImportSoundRate) the file's own sound table gives, when more than soundSamples: part of its sound could not be read. 0 otherwise
	};

	class VideoDecoder
	{
	public:
		virtual ~VideoDecoder() {}   // the close: everything is freed on every path, and a second close cannot be made (there is no way to make one)

		virtual VideoDecodeInfo const &Info() const = 0;

		// Picture n (0 to Info().frames - 1) as 32-bit B, G, R, A, the top row first (what VideoImport_Letterbox takes), with the time it starts at in 100 ns units
		// (VideoImport_PlacePicture's). False with *why (a sentence) when it cannot be decoded: the picture is cut short, lies about itself, or n is out of range.
		virtual bool Frame(int64_t n, std::vector<uint8_t> *bgra, int64_t *timeUnits, std::string *why) = 0;

		// `count` samples of the sound from sample `from`, as 16-bit signed mono at kVideoImportSoundRate, appended to *samples; past the sound's end the rest is silence (0). False with *why
		// on a request out of the bounds (a negative number, or a count over what one call may ask: kVideoDecodeMostSoundCall)
		virtual bool Sound(int64_t from, int64_t count, std::vector<int16_t> *samples, std::string *why) = 0;
	};

	int64_t const kVideoDecodeMostSoundCall = 1 << 20;   // samples one Sound() call may ask for (47 seconds at 22,050 Hz)

	// Opens bytes[0 .. size) as a film. Done with *out set, or the result that says why not with *why for the status line (TooBig, TooLong, TooLarge, NotAVideo, BadPicture, BadSound, ...).
	VideoImportResult VideoDecode_Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why);

	// The endings the decoder built in takes, in words for the status line ("" when none), and whether a name ends in one (capitals or not)
	char const *VideoDecode_EndingsWords();
	bool VideoDecode_TakesEnding(std::string const &name);

	// The words for what of a film could not be read (video_words.h VideoWords_ImportLost), for the clip of picturesTaken pictures at 15 a second the importer made of it; "" when nothing
	// was lost (stand-ins/video_import_linux.cpp). The pictures there: the declared length at 15 a second. The sound: none of it (soundUnread), or part of it (what was read ends more than one
	// picture before the clip does)
	std::string VideoDecode_LostWords(VideoDecodeInfo const &film, int64_t picturesTaken);
}
