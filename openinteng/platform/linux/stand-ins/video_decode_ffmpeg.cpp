// video_decode_ffmpeg.cpp: THE FFMPEG DECODER (platform/linux/video_decode.h). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// WHERE IT IS BUILT (2026-12-21): into the video library oi_video_system.so (OI_VIDEO_SYSTEM_LIBRARY, with stand-ins/oi_video_system_library.cpp), linked against the FFmpeg of the user's own
// Linux, never one we ship (the user's ruling of 2026-12-21: "we leave for user to decide"). It is built and run against FFmpeg 6.1 (Ubuntu 24.04's packages) and compiles against 9.1 as well. THE SYSTEM'S FFMPEG HOLDS
// EVERYTHING (every protocol, container and codec its packager built): what this file asks for is held to the tier by its own locks, said where each is made (the memory reader, io_open,
// the whitelists, the decoders taken by name). Its three calls are in the namespace host::ffmpeg (ffmpeg_decoder.h), and video_decode_dispatch.cpp chooses between it and the game's films decoder.
//
// WHAT IT IS. Only this file includes an FFmpeg header. The editor's import path asks four things of a decoder (video_decode.h): Open, Info, Frame, Sound. Here they are made from libavformat
// (the container), libavcodec (the pictures and the sound) and libswresample (the sound to 22,050 Hz mono, 16 bits). libswscale is NOT used: the picture to B, G, R, A is our own sums
// (ConvertToBgra below), for the pixel shapes a film of the tier has, and any other shape is refused in words.
//
// THE FILE IS HOSTILE INPUT (Tao 3). Nothing is read from the file's own numbers without a check against the limits and the bytes there are:
//   - FFmpeg reads the bytes through a memory reader that never reads or seeks past `size` and never opens a path or a socket (no protocol is allowed, and io_open refuses every open);
//   - the containers and the codecs it may use are named (format_whitelist, codec_whitelist: the tier of docs plan, section 2), and the two decoders are taken by name;
//   - probesize and analyzeduration are small, one thread, max_pixels is the limits' side squared;
//   - the open reads every packet once WITHOUT decoding (the scan) to count the pictures, find the length and the sound's length: every one of those numbers is bounded by the limits before
//     anything is decoded; the scan itself stops at kMostPackets, and at the first packet whose time is past the limits' seconds;
//   - a picture's size, pixel shape and every plane's rows are checked at each picture (sizes that change in the film are refused), and the sound's format at each frame of sound.
// The picture and the sound are made by OUR code from numbers we checked. FFmpeg's own structures are never read after the open for a number we hold in VideoDecodeInfo.
//
// TWO DEMUXERS, ONE FILE. The picture and the sound are each read through a demuxer of their own over the same bytes, so the walk for pictures never has to hold the sound's packets (a film
// is interleaved) and the other way round. The price is parsing the container's header twice and a scan for each; the packets of the other stream are skipped unread.
#ifdef OI_VIDEO_SYSTEM_LIBRARY

#include "ffmpeg_decoder.h"
#include "video_decode.h"
#include "yuv_to_bgra.h"

#include <errno.h>
#include <stdarg.h>
#include <string.h>

#include <algorithm>
#include <atomic>
#include <mutex>
#include <new>

extern "C"
{
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>
#include <libavutil/channel_layout.h>
#include <libavutil/imgutils.h>
#include <libavutil/mathematics.h>
#include <libavutil/opt.h>
#include <libavutil/pixdesc.h>
#include <libavutil/samplefmt.h>
#include <libswresample/swresample.h>
}

namespace host
{
	namespace
	{
		// The bounds this file holds itself to, over the limits the editor gave
		int64_t const kMostPackets = 4000000;          // packets the scan reads, of both streams: a film of an hour at 120 pictures a second and its sound is under this
		int const kIoBufferBytes = 32768;              // the memory reader's own buffer
		int64_t const kScanProbeBytes = 8 * 1024 * 1024;   // how far FFmpeg may read to find the streams (probesize)
		int64_t const kScanAnalyzeMicroseconds = 5000000;  // and how much film (analyzeduration)
		int const kMostStreams = 64;                   // streams a file may hold (a real film has a handful); more is refused before any is probed
		int const kMostChannels = 8;
		size_t const kMostCodecNameLetters = 15;     // the room of a codec's short name that crosses the seam (oi_video_system.h OI_VIDEO_SYSTEM_CODEC_ROOM, with its NUL)
		int const kMostSoundRate = 192000;
		int64_t const kMostSamplesOneFrame = 1 << 20;   // one frame of sound, as the codec gives it (a hostile one may claim a great deal)
		double const kMostFramesPerSecond = 120.0;

		// THE LIBRARY'S OWN ERRORS, COUNTED (added 2026-12-21). FFmpeg says nothing to the person (its words are off), but whether it met damage while it opened and walked a file tells a
		// cut file from a whole one: a file whose own tables hold more than could be read is a LOSS only when the library also met damage on the way (a table that only claims more, with
		// nothing damaged, is a lie the reader did not follow, and nothing was lost). Counted on the one import thread; nothing of the message is read, formatted or kept.
		thread_local int64_t libraryErrors = 0;

		void CountLibraryErrors(void *, int level, char const *, va_list)
		{
			if (level <= AV_LOG_ERROR)
			{
				libraryErrors++;
			}
		}

		// The containers and codecs of the tier (the plan's section 2). The names are FFmpeg's: a demuxer's name list, and a codec's name.
		char const *const kFormatWhitelist = "mov,mp4,m4a,3gp,3g2,mj2";   // the working tier (2026-12-21): MP4 and the MOV family, h264 + aac; the system's FFmpeg holds many more, so this list is the lock
		char const *const kCodecWhitelist = "h264,aac";   // (check: the names the whitelist matches are the codecs' short names)
		int64_t const kMostTimeUnits = INT64_C(1) << 61;   // the file's own pts, dts and duration are int64: past this they are not times, and adding two of them could overflow   // (check: the names the whitelist matches are the codecs' short names)
		// THE ENDINGS, in one place: the words the status line says are made from this list (with their dots, as the game's films decoder's ".smk, .bik" has them, so the two lists join as one)
		char const *const kEndings[] = { ".mp4", ".m4v", ".mov" };   // the tier (the MOV reader, H.264 and AAC); .mkv, .webm and .avi are not read on Linux

		// ONE LOCK FOR EVERY CALL INTO FFMPEG (a recursive one: Open frees its film, whose destructor takes it again). A system's FFmpeg may be built with or without threads, and a build without them is not safe to call from two threads at once (FFmpeg's configure warns of it:
		// its one-time set-ups, the codec registry and the log level are then not guarded); the lock makes either safe. The editor's import runs on one worker, but a thread that is not that one (a Still or a Probe asked for by the screen) must never be in the
		// library with it, so Open, Frame, Sound and the destructor each hold this lock for the whole of their call.
		std::recursive_mutex &FfmpegLock()
		{
			static std::recursive_mutex lock;

			return lock;
		}

		VideoImportResult Refused(VideoImportResult result, std::string const &words, std::string *why)
		{
			if (why)
			{
				*why = "Import video: " + words;
			}

			return result;
		}

		// ---- the memory reader: FFmpeg's IO over the caller's bytes, never past them
		struct MemoryReader
		{
			uint8_t const *bytes = nullptr;
			size_t size = 0;
			size_t at = 0;
		};

		// THE LIBRARY OPENS NO SECOND FILE, EVER (found by reading 9.1: libavformat/mov.c 5490 and 5496 open a MOV's "data reference" -- a file name inside the file -- through AVFormatContext.io_open
		// (avformat.h 2024), which by default goes to the protocol layer). The protocol whitelist is empty, and this is the second lock: the callback refuses every open, so a hostile file naming another
		// file reads nothing of the disk, though the system's FFmpeg holds every protocol.
		int RefuseEveryOpen(AVFormatContext *, AVIOContext **, char const *, int, AVDictionary **)
		{
			return AVERROR(EACCES);
		}

		int ReadBytes(void *opaque, uint8_t *buffer, int wanted)
		{
			MemoryReader *const reader = static_cast<MemoryReader *>(opaque);

			if (wanted <= 0)
			{
				return 0;
			}

			if (reader->at >= reader->size)
			{
				return AVERROR_EOF;
			}

			size_t const left = reader->size - reader->at;
			size_t const now = left < (size_t)wanted ? left : (size_t)wanted;

			memcpy(buffer, reader->bytes + reader->at, now);
			reader->at += now;
			return (int)now;
		}

		int64_t SeekBytes(void *opaque, int64_t offset, int whence)
		{
			MemoryReader *const reader = static_cast<MemoryReader *>(opaque);

			if (whence & AVSEEK_SIZE)
			{
				return (int64_t)reader->size;
			}

			whence &= ~AVSEEK_FORCE;

			int64_t target = -1;

			if (whence == SEEK_SET)
			{
				target = offset;
			}
			else if (whence == SEEK_CUR)
			{
				if (offset > INT64_MAX - (int64_t)reader->at)   // (a sum that would pass the biggest number is no place: signed overflow is undefined)
				{
					return -1;
				}

				target = (int64_t)reader->at + offset;
			}
			else if (whence == SEEK_END)
			{
				if (offset > INT64_MAX - (int64_t)reader->size)
				{
					return -1;
				}

				target = (int64_t)reader->size + offset;
			}

			if (target < 0 || target > (int64_t)reader->size)
			{
				return -1;
			}

			reader->at = (size_t)target;
			return target;
		}

		// ---- what a track found at its open, before any decoding
		struct ScanResult
		{
			int64_t packets = 0;         // packets of this stream
			int64_t firstPts = INT64_MIN;   // the least time seen, in the stream's time base
			int64_t endPts = INT64_MIN;     // the greatest time + duration seen
			int64_t durationSum = 0;     // the packets' durations added, in the stream's time base (0 when the container gives none)
		};

		// One demuxer over the bytes, and the decoder of one stream of it. Opened for the picture or for the sound; closed in the destructor on every path.
		class Track
		{
		public:
			Track() {}
			~Track() { Close(); }

			Track(Track const &) = delete;
			Track &operator=(Track const &) = delete;

			// result/why filled on a refusal. kind: AVMEDIA_TYPE_VIDEO or AVMEDIA_TYPE_AUDIO. A sound track that is not there is not a refusal: found is false.
			// The short name of the file's first sound stream when it has one and this track did not take it ("mp3"); "" otherwise. Set by Open, read once after it
			std::string const &OtherCodec() const { return otherCodec; }

			VideoImportResult Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, AVMediaType wantedKind, bool decode, bool *found, std::string *why)
			{
				Close();
				otherCodec.clear();
				*found = false;
				kind = wantedKind;
				reader.bytes = bytes;
				reader.size = size;
				reader.at = 0;

				unsigned char *const buffer = static_cast<unsigned char *>(av_malloc(kIoBufferBytes));

				if (!buffer)
				{
					return Refused(VideoImportResult::CantRead, "there was no memory to read it", why);
				}

				io = avio_alloc_context(buffer, kIoBufferBytes, 0, &reader, ReadBytes, nullptr, SeekBytes);

				if (!io)
				{
					av_free(buffer);
					return Refused(VideoImportResult::CantRead, "there was no memory to read it", why);
				}

				format = avformat_alloc_context();

				if (!format)
				{
					Close();
					return Refused(VideoImportResult::CantRead, "there was no memory to read it", why);
				}

				format->pb = io;
				format->io_open = RefuseEveryOpen;   // (see above: no second file is ever opened)
				format->flags |= AVFMT_FLAG_CUSTOM_IO;

				AVDictionary *options = nullptr;

				// every one of these is checked: an option that did not get in would leave a lock open (a whitelist missing) without a word
				bool const optionsSet = av_dict_set(&options, "format_whitelist", kFormatWhitelist, 0) >= 0 && av_dict_set(&options, "codec_whitelist", kCodecWhitelist, 0) >= 0 &&
					av_dict_set(&options, "protocol_whitelist", "", 0) >= 0 &&   // no protocol at all (io_open refuses too)
					av_dict_set_int(&options, "probesize", kScanProbeBytes, 0) >= 0 && av_dict_set_int(&options, "analyzeduration", kScanAnalyzeMicroseconds, 0) >= 0;

				if (!optionsSet)
				{
					av_dict_free(&options);
					Close();
					return Refused(VideoImportResult::CantRead, "there was no memory to read it", why);
				}

				int const opened = avformat_open_input(&format, nullptr, nullptr, &options);   // (on a failure it frees `format` and sets it to null; the IO is ours to free)

				av_dict_free(&options);

				if (opened < 0)
				{
					Close();
					return Refused(VideoImportResult::NotAVideo, "it is not a film of a kind this editor reads on Linux (mp4, mov or m4v, H.264 picture, AAC sound)", why);
				}

				// THE PROBE RUNS THE DECODERS TOO (avformat_find_stream_info opens each stream's codec and decodes the first pictures to learn their shape: demux.c, try_decode_frame). They must be held to the
				// same rules as the decoder opened below, or a hostile file's picture size is allocated and its film grain applied before any limit of ours is looked at: for every stream, the most pixels
				// (the limit's side squared), the film grain asked as side data (so the grain code never runs), one thread, and the codec whitelist said to each one by name (h264, aac), so that
				// no decoder but those two is opened by the probe, whatever the file names and whatever the system's FFmpeg holds. A file with more streams than any film has is refused first.
				if (format->nb_streams > (unsigned)kMostStreams)
				{
					Close();
					return Refused(VideoImportResult::NotAVideo, "it has more streams in it than this editor takes", why);
				}

				unsigned const streamCount = format->nb_streams;
				AVDictionary **const perStream = static_cast<AVDictionary **>(av_calloc(streamCount > 0 ? streamCount : 1, sizeof(AVDictionary *)));
				bool probeOptions = perStream != nullptr;

				for (unsigned i = 0; probeOptions && i < streamCount; i++)
				{
					probeOptions = av_dict_set_int(&perStream[i], "max_pixels", (int64_t)limits.mostSide * (int64_t)limits.mostSide, 0) >= 0 && av_dict_set(&perStream[i], "export_side_data", "film_grain", 0) >= 0 &&
						av_dict_set_int(&perStream[i], "threads", 1, 0) >= 0 && av_dict_set(&perStream[i], "codec_whitelist", kCodecWhitelist, 0) >= 0 &&
						av_dict_set_int(&perStream[i], "ec", 0, 0) >= 0;   // ("ec": no repair of damaged pictures in the probe's own decoding either; said where the decoder is opened below)
				}

				int const probed = probeOptions ? avformat_find_stream_info(format, perStream) : AVERROR(ENOMEM);

				for (unsigned i = 0; perStream && i < streamCount; i++)
				{
					av_dict_free(&perStream[i]);
				}

				av_free(perStream);

				if (!probeOptions)
				{
					Close();
					return Refused(VideoImportResult::CantRead, "there was no memory to read it", why);
				}

				if (probed < 0)
				{
					Close();
					return Refused(VideoImportResult::NotAVideo, "its streams could not be read", why);
				}

				// THE DECODER IS NAMED, NEVER LOOKED UP BY WHAT THE FILE SAYS (added 2026-12-21, for the system's FFmpeg). The FFmpeg of the user's Linux holds hundreds of decoders, and a MOV
				// file names its streams' codecs itself: the decoder FFmpeg would look up for a stream (av_find_best_stream's) could be any of them. So the one decoder of the tier is taken by its
				// name (h264 for the picture, aac for the sound), and only a stream whose codec is that one is used: the stream FFmpeg thinks best when it is one, else the first that is. A file
				// whose pictures are another codec is refused in words, and a sound of another codec is no sound. The codec whitelist is given to the open of the decoder too (below), a third lock.
				AVCodec const *codec = avcodec_find_decoder_by_name(kind == AVMEDIA_TYPE_VIDEO ? "h264" : "aac");
				int best = -1;

				if (codec && codec->type == kind)
				{
					int const preferred = av_find_best_stream(format, kind, -1, -1, nullptr, 0);

					if (preferred >= 0 && (unsigned)preferred < format->nb_streams && format->streams[preferred]->codecpar->codec_id == codec->id)
					{
						best = preferred;
					}

					for (unsigned i = 0; best < 0 && i < format->nb_streams; i++)
					{
						AVCodecParameters const *const each = format->streams[i]->codecpar;

						if (each->codec_type == kind && each->codec_id == codec->id)
						{
							best = (int)i;
						}
					}
				}

				if (best < 0 || !codec)
				{
					// A SOUND OF ANOTHER KIND IS NOT NOTHING: the file's first sound stream, whatever it is, is named before the tracks are closed, so the import can say why the clip is silent
					// (otherCodec). The name is FFmpeg's own short name, cut to plain letters: it comes from the library, and the library from a file
					std::string otherName;

					if (kind == AVMEDIA_TYPE_AUDIO)
					{
						for (unsigned i = 0; otherName.empty() && i < format->nb_streams; i++)
						{
							if (format->streams[i]->codecpar->codec_type == AVMEDIA_TYPE_AUDIO)
							{
								char const *const name = avcodec_get_name(format->streams[i]->codecpar->codec_id);

								for (size_t k = 0; name && name[k] != 0 && otherName.size() < kMostCodecNameLetters; k++)
								{
									char const letter = name[k];
									bool const plain = (letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9') || letter == '.' || letter == '_' || letter == '-';

									otherName.push_back(plain ? letter : '_');
								}

								if (otherName.empty())
								{
									otherName = "unknown";
								}
							}
						}
					}

					Close();
					otherCodec = otherName;

					if (kind == AVMEDIA_TYPE_VIDEO)
					{
						return Refused(VideoImportResult::NotAVideo, "there is no picture in it that this editor reads", why);
					}

					return VideoImportResult::Done;   // no sound the editor takes: not a refusal (found stays false), and otherCodec says what the file has instead
				}

				stream = format->streams[best];
				streamIndex = best;

				AVCodecParameters const *const parameters = stream->codecpar;

				if (kind == AVMEDIA_TYPE_VIDEO)
				{
					if (parameters->width < 1 || parameters->height < 1 || (uint32_t)parameters->width > limits.mostSide || (uint32_t)parameters->height > limits.mostSide)
					{
						std::string const sides = std::to_string((long long)parameters->width) + " x " + std::to_string((long long)parameters->height);

						Close();
						return Refused(VideoImportResult::TooLarge, "its picture is " + sides + "; at most " + std::to_string((unsigned long long)limits.mostSide) + " a side is taken", why);
					}
				}
				else
				{
					if (parameters->sample_rate < 1 || parameters->sample_rate > kMostSoundRate || parameters->ch_layout.nb_channels < 1 || parameters->ch_layout.nb_channels > kMostChannels)
					{
						Close();
						return Refused(VideoImportResult::BadSound, "its sound has a rate or a number of channels this editor does not take", why);
					}
				}

				if (decode)
				{
					codecContext = avcodec_alloc_context3(codec);

					if (!codecContext || avcodec_parameters_to_context(codecContext, parameters) < 0)
					{
						Close();
						return Refused(VideoImportResult::CantRead, "there was no memory to decode it", why);
					}

					codecContext->thread_count = 1;
					// FILM GRAIN IS NOT RUN: the H.264 decoder always compiles libavcodec/h274.c and applies the file's film-grain SEI itself (h264_picture.c:218) unless the caller asks for the grain as side data.
					// With this flag the decoder only keeps the values (h264_slice.c:533 applies the grain only when the flag is missing; h264dec.c:980 keeps the side data for the caller instead): that code, about
					// 1000 lines of a hostile file's input path, never runs, and a game film is not missed its grain (read in 9.1, 2026-12-21).
					codecContext->export_side_data |= AV_CODEC_EXPORT_DATA_FILM_GRAIN;
					// ONE THREAD ONLY: the decoder starts no threads of its own, so a hostile file's decode stays on the calling thread, held by the lock (FfmpegLock).
					codecContext->max_pixels = (int64_t)limits.mostSide * (int64_t)limits.mostSide;
					// DAMAGED PICTURES ARE NOT REPAIRED BY THE DECODER (added 2026-12-21). When a picture's data is damaged, FFmpeg by default guesses the lost blocks from their neighbours and from the pictures
					// before ("error concealment": error_concealment, the option "ec", is 3 by default). On a hostile film that claims 4096 x 4084 over broken data, FFmpeg 6.1 spent about 90 ms a picture in that
					// guessing: 16 to 20 s for its 180 pictures, measured, against 0.13 s with it off, and the import of a 104 KB file took 98 s under the sanitizers. It is also a large piece of code that
					// runs only on damaged input. With 0 the decoder leaves a damaged block as it decoded it; a sound film has no damaged block, so its pictures are the same to the byte.
					codecContext->error_concealment = 0;

					AVDictionary *decoderOptions = nullptr;

					if (av_dict_set(&decoderOptions, "codec_whitelist", kCodecWhitelist, 0) < 0)
					{
						av_dict_free(&decoderOptions);
						Close();
						return Refused(VideoImportResult::CantRead, "there was no memory to decode it", why);
					}

					int const started = avcodec_open2(codecContext, codec, &decoderOptions);

					av_dict_free(&decoderOptions);

					if (started < 0)
					{
						Close();
						return Refused(kind == AVMEDIA_TYPE_VIDEO ? VideoImportResult::BadPicture : VideoImportResult::BadSound, "its codec could not be started", why);
					}

					frame = av_frame_alloc();
				}

				packet = av_packet_alloc();

				if (!packet || (decode && !frame))
				{
					Close();
					return Refused(VideoImportResult::CantRead, "there was no memory to read it", why);
				}

				*found = true;
				return VideoImportResult::Done;
			}

			void Close()
			{
				av_frame_free(&frame);
				av_packet_free(&packet);
				avcodec_free_context(&codecContext);

				if (format)
				{
					avformat_close_input(&format);   // frees the format and sets it to null; the custom IO is not freed by it
				}

				if (io)
				{
					av_freep(&io->buffer);   // the buffer may have been swapped by FFmpeg: the one the IO holds now is the one to free
					avio_context_free(&io);
				}

				stream = nullptr;
				streamIndex = -1;
				ended = false;
				flushed = false;
				packetsRead = 0;
			}

			// The whole stream's packets read once, nothing decoded. Bounds: kMostPackets, and the limits' seconds by the packets' own times (a film that claims longer is refused: TooLong).
			VideoImportResult Scan(VideoDecodeLimits const &limits, ScanResult *scan, std::string *why)
			{
				AVRational const microseconds = { 1, 1000000 };
				int64_t seen = 0;

				for (;;)
				{
					int const got = av_read_frame(format, packet);

					if (got < 0)
					{
						break;   // the end (or a damaged end: what was counted is what there is)
					}

					seen++;

					if (seen > kMostPackets)
					{
						av_packet_unref(packet);
						return Refused(VideoImportResult::TooLong, "it has more than " + std::to_string((long long)kMostPackets) + " packets in it", why);
					}

					if (packet->stream_index == streamIndex)
					{
						scan->packets++;

						int64_t const time = packet->pts != AV_NOPTS_VALUE ? packet->pts : packet->dts;

						// a time or a duration that is not a number of this size is refused before any sum is made of it (signed overflow is undefined)
						if ((time != AV_NOPTS_VALUE && (time > kMostTimeUnits || time < -kMostTimeUnits)) || packet->duration > kMostTimeUnits || packet->duration < -kMostTimeUnits)
						{
							av_packet_unref(packet);
							return Refused(VideoImportResult::NotAVideo, "its times are not numbers this editor takes", why);
						}

						if (time != AV_NOPTS_VALUE)
						{
							if (scan->firstPts == INT64_MIN || time < scan->firstPts)
							{
								scan->firstPts = time;
							}

							int64_t const end = time + (packet->duration > 0 ? packet->duration : 0);

							if (scan->endPts == INT64_MIN || end > scan->endPts)
							{
								scan->endPts = end;
							}

							// a time past the limits' seconds is a film that is too long, said now, before anything is decoded
							int64_t const micro = av_rescale_q(time - (scan->firstPts == INT64_MIN ? 0 : scan->firstPts), stream->time_base, microseconds);

							if (micro == INT64_MIN || micro > limits.mostSeconds * 1000000 + 1000000)   // (INT64_MIN: av_rescale_q's word for "it does not fit")
							{
								av_packet_unref(packet);
								return Refused(VideoImportResult::TooLong, "it is longer than " + std::to_string((long long)limits.mostSeconds) + " s, the most that is taken", why);
							}
						}

						if (packet->duration > 0)
						{
							// the sum is held under the bound before it is made: each duration may be up to 2^61 (above), and a few of them would pass the biggest number (signed overflow is undefined)
							// WHAT THIS STANDS ON: a MOV's durations are 32-bit, so at most 2^32 each, and the packets are held to kMostPackets (4,000,000, checked above before any is used): 4e6 x 2^32 is about 1.7e16, below 2^63,
							// so for a MOV this check cannot fire, and the sum cannot overflow with or without it. Nobody should raise kMostPackets (or take a container with 64-bit durations) without looking here first.
							if (packet->duration > kMostTimeUnits - scan->durationSum)
							{
								av_packet_unref(packet);
								return Refused(VideoImportResult::NotAVideo, "its times are not numbers this editor takes", why);
							}

							scan->durationSum += packet->duration;
						}
					}

					av_packet_unref(packet);
				}

				return VideoImportResult::Done;
			}

			// The next decoded frame of this stream into `frame`. Done with *got true: one is there (unref it after use); *got false: the end of the stream. Else the result and why.
			VideoImportResult NextFrame(bool *got, std::string *why)
			{
				*got = false;

				for (;;)
				{
					int const received = avcodec_receive_frame(codecContext, frame);

					if (received == 0)
					{
						*got = true;
						return VideoImportResult::Done;
					}

					if (received == AVERROR_EOF)
					{
						return VideoImportResult::Done;
					}

					if (received != AVERROR(EAGAIN))
					{
						return Refused(kind == AVMEDIA_TYPE_VIDEO ? VideoImportResult::BadPicture : VideoImportResult::BadSound, "its codec could not decode a " + std::string(kind == AVMEDIA_TYPE_VIDEO ? "picture" : "piece of the sound"), why);
					}

					// the codec wants more: the next packet of this stream, or the end (sent once, to let it give back what it still holds)
					if (ended)
					{
						return Refused(VideoImportResult::NotAVideo, "its stream ended before the codec gave back what it held", why);
					}

					bool sent = false;

					while (!sent)
					{
						int const read = av_read_frame(format, packet);

						if (read < 0)
						{
							ended = true;

							int const flushResult = avcodec_send_packet(codecContext, nullptr);   // the end, sent once, to let the codec give back what it still holds

							if (flushResult < 0 && flushResult != AVERROR_EOF)
							{
								return Refused(kind == AVMEDIA_TYPE_VIDEO ? VideoImportResult::BadPicture : VideoImportResult::BadSound, "its codec could not be told the film has ended", why);
							}

							sent = true;
						}
						else if (packet->stream_index == streamIndex)
						{
							packetsRead++;

							if (packetsRead > kMostPackets)
							{
								av_packet_unref(packet);
								return Refused(VideoImportResult::TooLong, "it has more packets than are taken", why);
							}

							int const sentResult = avcodec_send_packet(codecContext, packet);

							av_packet_unref(packet);

							if (sentResult < 0 && sentResult != AVERROR(EAGAIN))
							{
								return Refused(kind == AVMEDIA_TYPE_VIDEO ? VideoImportResult::BadPicture : VideoImportResult::BadSound, "a packet of its " + std::string(kind == AVMEDIA_TYPE_VIDEO ? "picture" : "sound") + " is damaged", why);
							}

							sent = true;
						}
						else
						{
							av_packet_unref(packet);   // another stream's packet: skipped unread
						}
					}
				}
			}

			AVFrame *Frame() { return frame; }
			AVStream *Stream() { return stream; }
			AVCodecContext *Codec() { return codecContext; }

		private:
			MemoryReader reader;
			std::string otherCodec;
			AVMediaType kind = AVMEDIA_TYPE_UNKNOWN;
			AVIOContext *io = nullptr;
			AVFormatContext *format = nullptr;
			AVStream *stream = nullptr;
			int streamIndex = -1;
			AVCodecContext *codecContext = nullptr;
			AVFrame *frame = nullptr;
			AVPacket *packet = nullptr;
			bool ended = false;
			bool flushed = false;
			int64_t packetsRead = 0;
		};

		// ---- the picture to B, G, R, A: the pixel shapes of the tier, handed to our own sums in yuv_to_bgra.h (no libswscale)

		// false, with *why, for a shape not taken or a frame whose planes do not hold what the size says
		bool ConvertToBgra(AVFrame const *frame, uint32_t width, uint32_t height, std::vector<uint8_t> *bgra, std::string *why)
		{
			int const format = frame->format;
			YuvPicture picture;

			picture.fullRange = frame->color_range == AVCOL_RANGE_JPEG;

			switch (format)
			{
				case AV_PIX_FMT_YUV420P:
					break;
				case AV_PIX_FMT_YUVJ420P:
					picture.fullRange = true;
					break;
				case AV_PIX_FMT_YUV422P:
					picture.chromaShiftY = 0;
					break;
				case AV_PIX_FMT_YUVJ422P:
					picture.chromaShiftY = 0;
					picture.fullRange = true;
					break;
				case AV_PIX_FMT_YUV444P:
					picture.chromaShiftX = 0;
					picture.chromaShiftY = 0;
					break;
				case AV_PIX_FMT_YUVJ444P:
					picture.chromaShiftX = 0;
					picture.chromaShiftY = 0;
					picture.fullRange = true;
					break;
				case AV_PIX_FMT_GRAY8:
					picture.gray = true;
					break;
				default:
				{
					char const *const name = av_get_pix_fmt_name((AVPixelFormat)format);

					*why = std::string("Import video: its picture is made in a pixel shape (") + (name ? name : "unknown") + ") that this editor does not take";
					return false;
				}
			}

			if ((uint32_t)frame->width != width || (uint32_t)frame->height != height)
			{
				*why = "Import video: the size of its pictures changes inside the film (" + std::to_string((long long)frame->width) + " x " + std::to_string((long long)frame->height) + ")";
				return false;
			}

			picture.width = width;
			picture.height = height;

			// the matrix: the frame's own colour space where it says one, else the picture's size decides
			picture.matrix = YuvMatrix_For(frame->colorspace == AVCOL_SPC_BT709, frame->colorspace == AVCOL_SPC_SMPTE170M || frame->colorspace == AVCOL_SPC_BT470BG, height);

			// each plane with the bytes that are really there: from the plane's start to the end of the buffer FFmpeg holds it in. A row step below one (a picture stored
			// bottom row first) is not taken; yuv_to_bgra.h then checks every row the picture needs fits inside those bytes before it reads one.
			int const planeCount = picture.gray ? 1 : 3;

			for (int i = 0; i < planeCount; i++)
			{
				AVBufferRef const *const buffer = av_frame_get_plane_buffer(frame, i);
				uint8_t const *const start = frame->data[i];

				if (!buffer || !buffer->data || !start || frame->linesize[i] < 1 || start < buffer->data || (size_t)(start - buffer->data) >= buffer->size)
				{
					*why = "Import video: a picture's rows are not the size it says (or turned over: not taken)";
					return false;
				}

				picture.planes[i] = start;
				picture.strides[i] = (size_t)frame->linesize[i];
				picture.planeBytes[i] = buffer->size - (size_t)(start - buffer->data);
			}

			return YuvToBgra(picture, bgra, why);
		}

		// ---- the decoder
		class FfmpegFilm : public VideoDecoder
		{
		public:
			FfmpegFilm() {}

			~FfmpegFilm()
			{
				std::lock_guard<std::recursive_mutex> guard(FfmpegLock());

				// the tracks are closed here, inside the lock (their own destructors run after this body, and close nothing twice)
				videoTrack.Close();
				soundTrack.Close();
				swr_free(&resampler);
				av_channel_layout_uninit(&inLayout);
			}

			// Opens, scans and checks; the result and its words. Everything the Info says comes from here.
			VideoImportResult Start(uint8_t const *bytesGiven, size_t sizeGiven, VideoDecodeLimits const &limitsGiven, std::string *why)
			{
				bytes = bytesGiven;
				size = sizeGiven;
				limits = limitsGiven;
				libraryErrors = 0;   // the damage met from here on is this file's (what could not be read, below)

				bool found = false;
				VideoImportResult result = videoTrack.Open(bytes, size, limits, AVMEDIA_TYPE_VIDEO, false, &found, why);

				if (result != VideoImportResult::Done)
				{
					return result;
				}

				AVStream const *const videoStream = videoTrack.Stream();
				AVCodecParameters const *const parameters = videoStream->codecpar;

				info.width = (uint32_t)parameters->width;
				info.height = (uint32_t)parameters->height;

				// the pixel's shape: a number we hold, checked (a file may say 0 : 0 or a million : 1)
				int const sarNumber = videoStream->sample_aspect_ratio.num > 0 ? videoStream->sample_aspect_ratio.num : parameters->sample_aspect_ratio.num;
				int const sarDenominator = videoStream->sample_aspect_ratio.num > 0 ? videoStream->sample_aspect_ratio.den : parameters->sample_aspect_ratio.den;

				if (sarNumber > 0 && sarDenominator > 0 && sarNumber <= 65535 && sarDenominator <= 65535 && (int64_t)sarNumber <= 1000 * (int64_t)sarDenominator && (int64_t)sarDenominator <= 1000 * (int64_t)sarNumber)
				{
					info.parWidth = (uint32_t)sarNumber;
					info.parHeight = (uint32_t)sarDenominator;
				}

				ScanResult scan;

				result = videoTrack.Scan(limits, &scan, why);

				if (result != VideoImportResult::Done)
				{
					return result;
				}

				if (scan.packets < 1)
				{
					return Refused(VideoImportResult::NotAVideo, "its picture has no pictures in it", why);
				}

				AVRational const time = videoStream->time_base;

				if (time.num <= 0 || time.den <= 0)
				{
					return Refused(VideoImportResult::NotAVideo, "its picture's time is not a number", why);
				}

				timeBase = time;
				firstPts = scan.firstPts == INT64_MIN ? 0 : scan.firstPts;
				info.frames = scan.packets;

				int64_t const pictureTable = videoStream->nb_frames;   // the pictures the file's own table counts (what could not be read, below)

				AVRational const milliseconds = { 1, 1000 };
				int64_t lengthMs = 0;

				if (scan.endPts != INT64_MIN && scan.firstPts != INT64_MIN)
				{
					lengthMs = av_rescale_q(scan.endPts - scan.firstPts, time, milliseconds);

					if (lengthMs == INT64_MIN)   // (av_rescale_q's word for "it does not fit")
					{
						return Refused(VideoImportResult::TooLong, "its length is more than a number this editor takes", why);
					}
				}

				// the pictures a second: the container's average if it is a number in bounds, else the pictures over the length
				double fps = 0.0;

				if (videoStream->avg_frame_rate.num > 0 && videoStream->avg_frame_rate.den > 0)
				{
					fps = av_q2d(videoStream->avg_frame_rate);
				}

				if ((fps < 1.0 || fps > kMostFramesPerSecond) && lengthMs > 0)
				{
					fps = (double)scan.packets * 1000.0 / (double)lengthMs;
				}

				if (!(fps >= 1.0) || fps > kMostFramesPerSecond)
				{
					return Refused(VideoImportResult::BadPicture, "its pictures come at a rate this editor does not take (1 to 120 a second)", why);
				}

				if (lengthMs <= 0)
				{
					lengthMs = (int64_t)((double)scan.packets * 1000.0 / fps);
				}

				if (lengthMs > limits.mostSeconds * 1000)
				{
					return Refused(VideoImportResult::TooLong, "it is " + std::to_string((long long)(lengthMs / 1000)) + " s long; at most " + std::to_string((long long)limits.mostSeconds) + " s is taken", why);
				}

				info.lengthMs = lengthMs;
				info.framesPerSecond = fps;

				// the sound: found or not; its length from the container's own packets (and bounded)
				Track scanSound;
				bool soundFound = false;
				int64_t soundTable = 0;     // the samples the sound's own table counts (the container's), and the packets of it the walk could read
				int64_t soundPacketsRead = 0;

				result = scanSound.Open(bytes, size, limits, AVMEDIA_TYPE_AUDIO, false, &soundFound, why);

				if (result != VideoImportResult::Done)
				{
					return result;
				}

				if (!soundFound)
				{
					info.soundCodec = scanSound.OtherCodec();   // a sound of another kind: the clip is silent, and says why (video_decode.h)
				}

				if (soundFound && !limits.needSound)
				{
					// A LOOK AT THE FILM (Probe) or ONE PICTURE OF IT (Still) needs no sound: its length would take a second walk over every packet of the file. The sound is found to be
					// there and one the editor takes (its rate and channels, checked by the Open above), not walked: its length stays 0, no sound decoder is opened, and Sound() gives
					// silence (as the game's films do, gamefilm_smk.cpp). A sound track with no packets says hasSound here and not on a full open; what is imported is the full open's.
					info.hasSound = true;
					info.soundRate = (uint32_t)kVideoImportSoundRate;
					info.soundChannels = 1;
				}
				else if (soundFound)
				{
					ScanResult soundScan;

					result = scanSound.Scan(limits, &soundScan, why);

					if (result != VideoImportResult::Done)
					{
						return result;
					}

					AVStream const *const soundStream = scanSound.Stream();
					AVRational const soundTime = soundStream->time_base;

					soundTable = soundStream->nb_frames;
					soundPacketsRead = soundScan.packets;

					if (soundScan.packets > 0 && soundTime.num > 0 && soundTime.den > 0)
					{
						// the sound's length is the LARGER of the packets' durations summed and the span from the first packet's time to the last one's end. Both are held to the bound
						// already (the scan above). Why both: FFmpeg 6.1's MOV reader (the system library of Ubuntu 24.04) gives an AAC film's first packet a duration of 0, so the sum alone came
						// out one packet short (512 samples at 22,050 Hz) of the sound the decoder gives, and the last 23 ms were made silence. The span gives the whole of it; a sum larger than
						// the span (packets that overlap) is still taken whole. A span past the sound the decoder gives is silence at the end (Sound's rule), never a shift
						int64_t const span = soundScan.endPts != INT64_MIN && soundScan.firstPts != INT64_MIN ? soundScan.endPts - soundScan.firstPts : 0;
						int64_t const ticks = std::max<int64_t>(soundScan.durationSum, span);
						int64_t const samples = ticks > 0 ? av_rescale_q(ticks, soundTime, AVRational{ 1, kVideoImportSoundRate }) : 0;

						if (samples == INT64_MIN)   // (av_rescale_q's word for "it does not fit")
						{
							return Refused(VideoImportResult::TooLong, "its sound is longer than a number this editor takes", why);
						}

						if (samples > 0)
						{
							info.hasSound = true;
							info.soundRate = (uint32_t)kVideoImportSoundRate;
							info.soundChannels = 1;
							info.soundSamples = std::min<int64_t>(samples, limits.mostSeconds * kVideoImportSoundRate);
						}
					}
				}

				scanSound.Close();

				// WHAT COULD NOT BE READ (video_decode.h): the file's own tables (nb_frames: an MP4's sample table) hold more than the walk read, and the library met damage on the way. The
				// length it should have is the length read stretched by the pictures it should hold, held to the bound; the sound likewise. The import says so in words (VideoDecode_LostWords).
				if (libraryErrors > 0)
				{
					if (pictureTable > scan.packets && scan.packets > 0)
					{
						double const stretched = (double)info.lengthMs * (double)pictureTable / (double)scan.packets;
						double const most = (double)limits.mostSeconds * 1000.0;
						int64_t const declared = stretched >= most ? (int64_t)most : (int64_t)stretched;

						info.declaredLengthMs = declared > info.lengthMs ? declared : 0;
					}

					if (soundFound && limits.needSound && soundTable > soundPacketsRead)
					{
						if (!info.hasSound)
						{
							info.soundUnread = true;   // a sound with samples in its table, and none of them could be read
						}
						else if (soundPacketsRead > 0)
						{
							double const stretched = (double)info.soundSamples * (double)soundTable / (double)soundPacketsRead;
							double const most = (double)limits.mostSeconds * (double)kVideoImportSoundRate;
							int64_t const declared = stretched >= most ? (int64_t)most : (int64_t)stretched;

							info.declaredSoundSamples = declared > info.soundSamples ? declared : 0;
						}
					}
				}

				// the decoding tracks: fresh ones, opened now that the numbers are held
				result = OpenDecoders(why);

				return result;
			}

			VideoDecodeInfo const &Info() const override { return info; }

			bool Frame(int64_t n, std::vector<uint8_t> *bgra, int64_t *timeUnits, std::string *why) override
			{
				std::lock_guard<std::recursive_mutex> guard(FfmpegLock());

				if (why)
				{
					why->clear();
				}

				if (!bgra || !timeUnits || n < 0)
				{
					SetWhy(why, "Import video: a picture was asked for by a number that is not one");
					return false;
				}

				if (n < nextFrame)
				{
					std::string reopenWhy;

					if (OpenDecoders(&reopenWhy) != VideoImportResult::Done)
					{
						SetWhy(why, reopenWhy);
						return false;
					}
				}

				AVRational const hundredNanoseconds = { 1, 10000000 };

				for (;;)
				{
					bool got = false;
					std::string nextWhy;
					VideoImportResult const result = videoTrack.NextFrame(&got, &nextWhy);

					if (result != VideoImportResult::Done)
					{
						SetWhy(why, nextWhy);
						return false;
					}

					if (!got)
					{
						return false;   // the end of the film: an EMPTY why
					}

					AVFrame *const frame = videoTrack.Frame();
					int64_t const index = nextFrame++;

					if (index == n)
					{
						bool const converted = ConvertToBgra(frame, info.width, info.height, bgra, &convertWhy);
						int64_t const stamp = frame->best_effort_timestamp != AV_NOPTS_VALUE ? frame->best_effort_timestamp : frame->pts;

						if (stamp != AV_NOPTS_VALUE && stamp <= kMostTimeUnits && stamp >= -kMostTimeUnits)   // (a time past the bound is no time: the picture's place by its number is used)
						{
							*timeUnits = av_rescale_q(stamp - firstPts, timeBase, hundredNanoseconds);

							if (*timeUnits == INT64_MIN)   // (av_rescale_q's word for "it does not fit": the picture's place by its number is used)
							{
								*timeUnits = (int64_t)((double)index * 10000000.0 / info.framesPerSecond);
							}
						}
						else
						{
							*timeUnits = (int64_t)((double)index * 10000000.0 / info.framesPerSecond);
						}

						if (*timeUnits < 0)
						{
							*timeUnits = 0;
						}

						av_frame_unref(frame);

						if (!converted)
						{
							SetWhy(why, convertWhy);
							return false;
						}

						return true;
					}

					av_frame_unref(frame);   // a picture before the one asked for: decoded and dropped
				}
			}

			bool Sound(int64_t from, int64_t count, std::vector<int16_t> *samples, std::string *why) override
			{
				std::lock_guard<std::recursive_mutex> guard(FfmpegLock());

				if (why)
				{
					why->clear();
				}

				if (!samples || from < 0 || count < 0 || count > kVideoDecodeMostSoundCall)
				{
					SetWhy(why, "Import video: the sound was asked for by numbers that are not allowed");
					return false;
				}

				if (!info.hasSound || !limits.needSound)
				{
					samples->insert(samples->end(), (size_t)count, 0);   // no sound, or a sound not asked for at the open: silence
					return true;
				}

				if (from < soundPosition)
				{
					std::string reopenWhy;

					if (OpenSoundDecoder(&reopenWhy) != VideoImportResult::Done)
					{
						SetWhy(why, reopenWhy);
						return false;
					}
				}

				std::string soundWhy;

				// what comes before `from` is made and dropped, then the samples asked for are made into *samples
				if (!MakeSamples(from - soundPosition, nullptr, &soundWhy) || !MakeSamples(count, samples, &soundWhy))
				{
					SetWhy(why, soundWhy);
					return false;
				}

				return true;
			}

		private:
			static void SetWhy(std::string *why, std::string const &words)
			{
				if (why)
				{
					*why = words;
				}
			}

			// the picture track and the sound track, made again from the start (also what a backwards Frame or Sound does)
			VideoImportResult OpenDecoders(std::string *why)
			{
				bool found = false;
				VideoImportResult result = videoTrack.Open(bytes, size, limits, AVMEDIA_TYPE_VIDEO, true, &found, why);

				if (result != VideoImportResult::Done)
				{
					return result;
				}

				nextFrame = 0;

				if (info.hasSound && limits.needSound)
				{
					return OpenSoundDecoder(why);
				}

				return VideoImportResult::Done;
			}

			VideoImportResult OpenSoundDecoder(std::string *why)
			{
				swr_free(&resampler);
				av_channel_layout_uninit(&inLayout);
				carry.clear();
				carryAt = 0;
				soundPosition = 0;
				soundEnded = false;
				flushedResampler = false;
				resamplerReady = false;

				bool found = false;
				VideoImportResult const result = soundTrack.Open(bytes, size, limits, AVMEDIA_TYPE_AUDIO, true, &found, why);

				if (result != VideoImportResult::Done)
				{
					return result;
				}

				if (!found)
				{
					info.hasSound = false;
				}

				return VideoImportResult::Done;
			}

			// The sound's samples, `count` of them: into *out (appended) or dropped when out is null. After the sound's end: zeros. False with *why when the sound is damaged.
			bool MakeSamples(int64_t count, std::vector<int16_t> *out, std::string *why)
			{
				int64_t left = count;

				while (left > 0)
				{
					if (carryAt >= carry.size())
					{
						carry.clear();
						carryAt = 0;

						if (soundEnded || !FillCarry(why))
						{
							if (!why->empty())
							{
								return false;
							}

							// the end of the sound: the rest is silence
							if (out)
							{
								out->insert(out->end(), (size_t)left, 0);
							}

							soundPosition += left;
							return true;
						}
					}

					size_t const available = carry.size() - carryAt;
					size_t const now = available < (size_t)left ? available : (size_t)left;

					if (out)
					{
						out->insert(out->end(), carry.begin() + (std::ptrdiff_t)carryAt, carry.begin() + (std::ptrdiff_t)(carryAt + now));
					}

					carryAt += now;
					soundPosition += (int64_t)now;
					left -= (int64_t)now;
				}

				return true;
			}

			// One more frame of the sound decoded and resampled into `carry`. False with an empty *why at the end, with words when damaged.
			bool FillCarry(std::string *why)
			{
				why->clear();

				for (;;)
				{
					bool got = false;
					VideoImportResult const result = soundTrack.NextFrame(&got, why);

					if (result != VideoImportResult::Done)
					{
						return false;
					}

					if (!got)
					{
						soundEnded = true;

						if (resamplerReady && !flushedResampler)
						{
							flushedResampler = true;
							return Resample(nullptr, why) && !carry.empty();
						}

						return false;
					}

					AVFrame *const frame = soundTrack.Frame();
					bool const made = Resample(frame, why);

					av_frame_unref(frame);

					if (!made)
					{
						return false;
					}

					if (!carry.empty())
					{
						return true;
					}
				}
			}

			// A frame of the sound (or null: the resampler's tail) to mono 22,050 Hz 16 bits, appended to `carry`
			bool Resample(AVFrame const *frame, std::string *why)
			{
				if (frame)
				{
					if (frame->nb_samples < 1 || frame->nb_samples > kMostSamplesOneFrame || frame->sample_rate < 1 || frame->sample_rate > kMostSoundRate ||
						frame->ch_layout.nb_channels < 1 || frame->ch_layout.nb_channels > kMostChannels)
					{
						*why = "Import video: a piece of its sound has a size, a rate or a number of channels that is not allowed";
						return false;
					}

					// the sample format is the codec's own number: only one that FFmpeg knows (a size above 0) goes on to be cast and used, and the sample planes it names must be there
					if (av_get_bytes_per_sample((AVSampleFormat)frame->format) <= 0 || !frame->extended_data || !frame->extended_data[0])
					{
						*why = "Import video: a piece of its sound is in a form this editor does not take";
						return false;
					}

					if (av_sample_fmt_is_planar((AVSampleFormat)frame->format))
					{
						for (int plane = 1; plane < frame->ch_layout.nb_channels; plane++)
						{
							if (!frame->extended_data[plane])
							{
								*why = "Import video: a piece of its sound is missing a channel";
								return false;
							}
						}
					}

					if (!resamplerReady)
					{
						AVChannelLayout layout = {};   // zeroed: av_channel_layout_copy uninits its destination first (channel_layout.h 599, channel_layout.c 454)
						AVChannelLayout mono = AV_CHANNEL_LAYOUT_MONO;

						if (frame->ch_layout.order == AV_CHANNEL_ORDER_UNSPEC)
						{
							av_channel_layout_default(&layout, frame->ch_layout.nb_channels);
						}
						else if (av_channel_layout_copy(&layout, &frame->ch_layout) < 0)
						{
							*why = "Import video: there was no memory for its sound";
							return false;
						}

						int const made = swr_alloc_set_opts2(&resampler, &mono, AV_SAMPLE_FMT_S16, kVideoImportSoundRate, &layout, (AVSampleFormat)frame->format, frame->sample_rate, 0, nullptr);

						if (made < 0 || !resampler || swr_init(resampler) < 0)
						{
							av_channel_layout_uninit(&layout);
							*why = "Import video: its sound could not be resampled";
							return false;
						}

						int const keptLayout = av_channel_layout_copy(&inLayout, &layout);

						av_channel_layout_uninit(&layout);

						if (keptLayout < 0)
						{
							*why = "Import video: there was no memory for its sound";
							return false;
						}

						inRate = frame->sample_rate;
						inFormat = frame->format;
						resamplerReady = true;
					}
					else if (frame->sample_rate != inRate || frame->format != inFormat || frame->ch_layout.nb_channels != inLayout.nb_channels)
					{
						*why = "Import video: its sound changes its format inside the film";
						return false;
					}
				}

				if (!resamplerReady)
				{
					return true;   // nothing was ever given: no tail
				}

				int64_t const inCount = frame ? frame->nb_samples : 0;
				int64_t const outCount = av_rescale_rnd(swr_get_delay(resampler, inRate) + inCount, kVideoImportSoundRate, inRate, AV_ROUND_UP) + 32;

				if (outCount < 1 || outCount > kMostSamplesOneFrame * 4)
				{
					*why = "Import video: a piece of its sound would be longer than is allowed";
					return false;
				}

				std::vector<int16_t> made((size_t)outCount);
				uint8_t *outPlanes[1] = { reinterpret_cast<uint8_t *>(made.data()) };
				int const got = swr_convert(resampler, outPlanes, (int)outCount, frame ? const_cast<uint8_t const **>(frame->extended_data) : nullptr, (int)inCount);

				if (got < 0)
				{
					*why = "Import video: its sound could not be resampled";
					return false;
				}

				carry.insert(carry.end(), made.begin(), made.begin() + got);
				return true;
			}

			uint8_t const *bytes = nullptr;
			size_t size = 0;
			VideoDecodeLimits limits;
			VideoDecodeInfo info;
			AVRational timeBase = { 1, 1000 };
			int64_t firstPts = 0;

			Track videoTrack;
			int64_t nextFrame = 0;
			std::string convertWhy;

			Track soundTrack;
			SwrContext *resampler = nullptr;
			AVChannelLayout inLayout = {};
			int inRate = 0;
			int inFormat = 0;
			bool resamplerReady = false;
			bool flushedResampler = false;
			bool soundEnded = false;
			std::vector<int16_t> carry;
			size_t carryAt = 0;
			int64_t soundPosition = 0;
		};
	}

	namespace ffmpeg
	{
	VideoImportResult Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why)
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

		if (size > (size_t)INT64_MAX / 2)
		{
			return Refused(VideoImportResult::TooBig, "the file is larger than this editor can read", why);
		}

		std::lock_guard<std::recursive_mutex> guard(FfmpegLock());   // held for the whole open (declared before the film, so the film is freed while it is still held)

		static std::atomic<bool> loudnessSet(false);

		if (!loudnessSet.exchange(true))
		{
			av_log_set_level(AV_LOG_QUIET);   // the library says nothing of its own: the words for the person are this file's
			av_log_set_callback(CountLibraryErrors);   // and its errors are only counted (see CountLibraryErrors)
		}

		std::unique_ptr<FfmpegFilm> film(new (std::nothrow) FfmpegFilm);

		if (!film)
		{
			return Refused(VideoImportResult::CantRead, "there was no memory to open it", why);
		}

		VideoImportResult const result = film->Start(bytes, size, limits, why);

		if (result != VideoImportResult::Done)
		{
			return result;
		}

		out->reset(film.release());
		return VideoImportResult::Done;
	}

	char const *EndingsWords()
	{
		// ".mp4, .m4v, .mov, .3gp, .mkv, .webm, .avi": made once from kEndings, so the words and the list cannot drift
		static std::string const words = []()
		{
			std::string made;

			for (char const *const ending : kEndings)
			{
				made += made.empty() ? "" : ", ";
				made += ending;
			}

			return made;
		}();

		return words.c_str();
	}

	bool TakesEnding(std::string const &name)
	{
		for (char const *const ending : kEndings)
		{
			size_t const length = strlen(ending);

			if (name.size() >= length)
			{
				bool same = true;

				for (size_t i = 0; i < length; i++)
				{
					char letter = name[name.size() - length + i];

					if (letter >= 'A' && letter <= 'Z')
					{
						letter = (char)(letter - 'A' + 'a');
					}

					same = same && letter == ending[i];
				}

				if (same)
				{
					return true;
				}
			}
		}

		return false;
	}
	}
}

#endif
