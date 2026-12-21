/* oi_video_system.h: THE SEAM BETWEEN THE EDITOR AND ITS VIDEO LIBRARY (oi_video_system.so). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
 *
 * WHAT IT IS. The editor ships no FFmpeg. A film that is an MP4 (.mp4, .m4v, .mov) is read by a small library of OUR code, oi_video_system.so, which is linked against the FFmpeg the user's own
 * Linux has (its signed packages), and which the editor loads with dlopen the first time an MP4 is opened. This file is the whole of what the two sides know of each other: plain C
 * types, no C++ standard library, no FFmpeg header, so that a library built by another compiler, or years from now, is read the same way. It is the C form of platform/linux/video_decode.h
 * (VideoDecodeLimits, VideoDecodeInfo, VideoDecoder: read that file for what each number means; this one only fixes how it crosses).
 *
 * THE RULES OF THE SEAM:
 *   - The library exports ONE function, oi_video_system_table(abiWanted). It gives back a table of calls (OiVideoSystemTable), or NULL when it does not speak the ABI asked for. The editor
 *     checks the table's abi and size before it calls anything in it, and calls only the entries that lie inside the size the library says it has.
 *   - Every error comes back as WORDS in the caller's buffer (a NUL-terminated sentence of at most whyRoom bytes, cut at whyRoom - 1), with a result number for the editor's own decision. The
 *     library never writes past a buffer's room, and the editor never reads a word buffer without finding its NUL inside the room.
 *   - THE FILE IS HOSTILE INPUT (Tao 3), and so is everything this library says: the editor takes no size from the library without checking it against the limits it gave, and a picture or
 *     sound the library fills is counted in the room the editor made for it, never in a number the library gives back.
 *   - Memory crosses in ONE direction only: the editor owns every buffer it passes (the file's bytes, the picture, the sound, the words); the library owns its films (OiVideoSystemFilm) and frees them in
 *     close. The file's bytes stay valid until close, and the library may read straight through them.
 *   - The library takes its own lock (FFmpeg's one-time set-ups are not guarded in every build): the editor may call from any thread, but never two calls on ONE film at once.
 *   - ABI 1 is final once a release carries it: a change to any struct, call or number is a new ABI number, and the editor refuses a library of another number in words.
 */
#ifndef OI_VIDEO_SYSTEM_H
#define OI_VIDEO_SYSTEM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

#define OI_VIDEO_SYSTEM_ABI 2u   /* 2: OiVideoSystemInfo has soundCodec (2026-12-21, before any release carried ABI 1) */
#define OI_VIDEO_SYSTEM_LIBRARY_NAME "oi_video_system.so"   /* the file's name, beside the editor's own file: the editor looks at that one full path and never searches */
#define OI_VIDEO_SYSTEM_ENTRY_NAME "oi_video_system_table"
#define OI_VIDEO_SYSTEM_ENDING_ROOM 16                         /* the room of OiVideoSystemLimits.ending, the NUL included */
#define OI_VIDEO_SYSTEM_CODEC_ROOM 16                          /* the room of OiVideoSystemInfo.soundCodec, the NUL included */

/* What a call says about itself. The numbers are THE ABI'S OWN, in this order and never reused: the editor maps each to its VideoImportResult by name, and a number it does not know is a refusal. */
enum
{
	OI_VIDEO_SYSTEM_DONE = 0,
	OI_VIDEO_SYSTEM_BAD_CALL = 1,
	OI_VIDEO_SYSTEM_NOT_A_FILE = 2,
	OI_VIDEO_SYSTEM_EMPTY = 3,
	OI_VIDEO_SYSTEM_TOO_BIG = 4,
	OI_VIDEO_SYSTEM_TOO_LONG = 5,
	OI_VIDEO_SYSTEM_TOO_LARGE = 6,
	OI_VIDEO_SYSTEM_NOT_A_VIDEO = 7,
	OI_VIDEO_SYSTEM_BAD_PICTURE = 8,
	OI_VIDEO_SYSTEM_BAD_SOUND = 9,
	OI_VIDEO_SYSTEM_STOPPED = 10,
	OI_VIDEO_SYSTEM_CANT_READ = 11   /* no memory, or a read the library refused: the editor says CantRead */
};

/* The one exported name is marked visible, so a library built with hidden visibility (-fvisibility=hidden) shows nothing else. */
#define OI_VIDEO_SYSTEM_EXPORT __attribute__((visibility("default")))

typedef struct OiVideoSystemFilm OiVideoSystemFilm;   /* the library's own open film; the editor never looks inside it */

/* VideoDecodeLimits as plain C. keepGoing may be NULL (never asked); asked now and then during open, it answers 0 to stop (the open then gives OI_VIDEO_SYSTEM_STOPPED). */
typedef struct OiVideoSystemLimits
{
	uint64_t mostBytes;
	int64_t mostSeconds;
	uint32_t mostSide;
	uint32_t needSound;                                  /* 0 or 1 */
	char ending[OI_VIDEO_SYSTEM_ENDING_ROOM];            /* the name's ending in small letters with its dot (".mp4"), NUL-ended, or "" when not known */
	int (*keepGoing)(void *data);
	void *keepGoingData;
} OiVideoSystemLimits;

/* VideoDecodeInfo as plain C, the lost-words fields included. The 8-byte numbers come first so that no compiler pads one differently. */
typedef struct OiVideoSystemInfo
{
	int64_t frames;
	int64_t lengthMs;
	double framesPerSecond;
	int64_t soundSamples;
	int64_t declaredLengthMs;
	int64_t declaredSoundSamples;
	uint32_t width;
	uint32_t height;
	uint32_t parWidth;
	uint32_t parHeight;
	uint32_t soundRate;
	uint32_t soundChannels;
	uint32_t hasSound;                                   /* 0 or 1 */
	uint32_t soundUnread;                                /* 0 or 1 */
	char soundCodec[OI_VIDEO_SYSTEM_CODEC_ROOM];         /* the short name ("mp3", "opus") of a sound the file has and the library does not take, NUL-ended, or "" when there is none: the clip is then silent, and the editor says why */
} OiVideoSystemInfo;

/* THE TABLE. Every call returns 1 for done and 0 for not done (the words are then in why), except the two noted. */
typedef struct OiVideoSystemTable
{
	uint32_t abi;                                        /* OI_VIDEO_SYSTEM_ABI, the one this table is */
	uint32_t size;                                       /* sizeof (OiVideoSystemTable) as the library was built: the editor uses no entry that lies past it */

	/* THE VERSION CHECK, called once by the editor right after it has the table and before any film is opened: 1 when the FFmpeg this library finds at run time is a major version it was built against
	   (every one of its libraries), 0 with the sentence in why when it is not (naming the library, the number found and the number built against). A library that says 0 is never used for a film. */
	int (*check)(char *why, size_t whyRoom);

	/* Opens bytes[0 .. size) as a film. 1: *film is set and *result is OI_VIDEO_SYSTEM_DONE. 0: *film is NULL, *result says why in the ABI's own numbers, and why has the sentence. */
	int (*open)(uint8_t const *bytes, size_t size, OiVideoSystemLimits const *limits, OiVideoSystemFilm **film, int32_t *result, char *why, size_t whyRoom);

	/* The film's numbers, copied once into *info. */
	int (*info)(OiVideoSystemFilm *film, OiVideoSystemInfo *info);

	/* Picture n as 32-bit B, G, R, A, the top row first, written into bgra: info.width * info.height * 4 bytes, and bgraRoom is what the editor made (the library writes nothing past it, and 0 is
	   returned when the room is less than the picture). *timeUnits is the time it starts at in 100 ns units. At the film's end it returns 0 with an EMPTY why (a refusal always has words). */
	int (*frame)(OiVideoSystemFilm *film, int64_t n, uint8_t *bgra, size_t bgraRoom, int64_t *timeUnits, char *why, size_t whyRoom);

	/* `count` 16-bit signed mono samples at 22,050 Hz from sample `from`, written into out (outRoom is how many samples there is room for: less than count returns 0); past the sound's end the rest is silence */
	int (*sound)(OiVideoSystemFilm *film, int64_t from, int64_t count, int16_t *out, size_t outRoom, char *why, size_t whyRoom);

	/* Closes the film and frees all of it; the film is never used again. Returns nothing. */
	void (*close)(OiVideoSystemFilm *film);

	/* The library's own words about what it runs on, for a log line ("FFmpeg 6.1.1: libavformat 60.16, libavcodec 60.31, ..."), a NUL-ended string that lives as long as the library is loaded. */
	char const *(*versionWords)(void);
} OiVideoSystemTable;

/* The one exported name. Returns the table when abiWanted is a number this library speaks, otherwise NULL. The table lives as long as the library is loaded. */
typedef OiVideoSystemTable const *(*OiVideoSystemTableFunction)(uint32_t abiWanted);
OI_VIDEO_SYSTEM_EXPORT OiVideoSystemTable const *oi_video_system_table(uint32_t abiWanted);

#ifdef __cplusplus
}
#endif

#endif
