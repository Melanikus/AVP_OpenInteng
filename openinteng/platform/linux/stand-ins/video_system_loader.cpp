// video_system_loader.cpp: THE EDITOR'S SIDE OF THE VIDEO LIBRARY (video_system_loader.h, oi_video_system.h). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". Built with the editor whether or not a library exists: it has no FFmpeg header and links no FFmpeg.
//
// THE LIBRARY'S WORDS AND NUMBERS ARE INPUT TOO (Tao 3): it is our own code, but it is loaded from a file on the user's disk, so every sentence it gives is cut to plain characters before it
// reaches the status line, every number it gives is checked against the limits the editor gave before the editor trusts it, and a picture or sound it fills is counted in the room the editor made.
#ifdef OI_VIDEO_SYSTEM_LOADER

#include "video_system_loader.h"

#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <algorithm>
#include <atomic>
#include <functional>
#include <new>
#include <vector>

namespace host
{
	namespace
	{
		int64_t const kMostFrames = 4000000;                  // the most pictures a film may have: the library's own cap on the packets it reads (kMostPackets in its wrapper), the same number here, so a library that says more is refused
		unsigned const kMostLoads = 3000;                     // loads in one run (each is asked for by a name of its own: see VideoSystem_Load)
		size_t const kWordsRoom = 512;                        // the room of a sentence the library writes
		size_t const kMostWordsShown = 300;                   // the most characters of a library's or the system's text that reach a sentence of ours
		uint64_t const kMostPictureBytes = 1ull << 30;        // a picture the editor makes room for: more than any side the limits allow (4096 x 4096 x 4 is 64 MB)

		// A text from outside made safe for the status line: the printable plain characters only (a control character, a byte over 126 or a newline becomes a space), cut at the most
		std::string Plain(char const *text, size_t room)
		{
			std::string made;

			for (size_t k = 0; k < room && text[k] != 0 && made.size() < kMostWordsShown; k++)
			{
				unsigned char const letter = (unsigned char)text[k];
				made.push_back(letter >= 0x20 && letter <= 0x7e ? (char)letter : ' ');
			}

			return made;
		}

		std::string PlainString(std::string const &text)
		{
			return Plain(text.c_str(), text.size());
		}

		// Whether `file` is a library's file name as the system writes it: letters, digits and . _ + - , not long. Only such a name goes into our own sentence about a missing file.
		bool IsPlainFileName(std::string const &file)
		{
			if (file.empty() || file.size() > 80)
			{
				return false;
			}

			for (char const letter : file)
			{
				bool const plain = (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') || letter == '.' || letter == '_' || letter == '+' || letter == '-';

				if (!plain)
				{
					return false;
				}
			}

			return true;
		}

		// What the system says when a library cannot be found is "<file>: cannot open shared object file: No such file or directory", and the <file> is the one that is missing (a dependency's own
		// name, or the path of the library asked for). The last part of it, when plain, is the file to name.
		std::string MissingFileOf(std::string const &error)
		{
			char const *const marker = ": cannot open shared object file";
			size_t const at = error.find(marker);

			if (at == std::string::npos)
			{
				return "";
			}

			std::string file = error.substr(0, at);
			size_t const slash = file.find_last_of('/');

			if (slash != std::string::npos)
			{
				file = file.substr(slash + 1);
			}

			return IsPlainFileName(file) ? file : "";
		}

		VideoImportResult ResultOf(int32_t number)
		{
			switch (number)
			{
			case OI_VIDEO_SYSTEM_BAD_CALL: return VideoImportResult::BadCall;
			case OI_VIDEO_SYSTEM_NOT_A_FILE: return VideoImportResult::NotAFile;
			case OI_VIDEO_SYSTEM_EMPTY: return VideoImportResult::Empty;
			case OI_VIDEO_SYSTEM_TOO_BIG: return VideoImportResult::TooBig;
			case OI_VIDEO_SYSTEM_TOO_LONG: return VideoImportResult::TooLong;
			case OI_VIDEO_SYSTEM_TOO_LARGE: return VideoImportResult::TooLarge;
			case OI_VIDEO_SYSTEM_NOT_A_VIDEO: return VideoImportResult::NotAVideo;
			case OI_VIDEO_SYSTEM_BAD_PICTURE: return VideoImportResult::BadPicture;
			case OI_VIDEO_SYSTEM_BAD_SOUND: return VideoImportResult::BadSound;
			case OI_VIDEO_SYSTEM_STOPPED: return VideoImportResult::Stopped;
			case OI_VIDEO_SYSTEM_CANT_READ: return VideoImportResult::CantRead;
			default: return VideoImportResult::BadCall;   // DONE is never mapped here, and a number the editor does not know is a refusal
			}
		}

		// keepGoing across the seam: the editor's std::function behind a plain C pointer
		int KeepGoingAcross(void *data)
		{
			std::function<bool()> const *const keepGoing = static_cast<std::function<bool()> const *>(data);

			return (*keepGoing)() ? 1 : 0;
		}
	}

	// ---- the words
	std::string VideoSystem_WordsNotThere(std::string const &folder)
	{
		return "Import video: an MP4 is read by the video library " OI_VIDEO_SYSTEM_LIBRARY_NAME ", and it is not beside the editor (looked for it in " + PlainString(folder) + ")";
	}

	std::string VideoSystem_WordsNotSafe(std::string const &why)
	{
		return "Import video: the video library " OI_VIDEO_SYSTEM_LIBRARY_NAME " is not loaded, because " + PlainString(why) + ": the editor loads no code that someone else may change";
	}

	std::string VideoSystem_WordsMissingFile(std::string const &file)
	{
		// SHORT ON PURPOSE: the status line is one line, and at 1280 x 720 it holds about 185 letters, the "Not loaded: " the screen puts first among them; a longer sentence is cut off at its end, where the command is
		return "Import video: FFmpeg's libraries are missing (" + PlainString(file) + "). Install them (Ubuntu 24.04): sudo apt install libavformat60 libavcodec60 libavutil58 libswresample4 (README.txt)";
	}

	std::string VideoSystem_WordsNotLoadable(std::string const &text)
	{
		return "Import video: the video library " OI_VIDEO_SYSTEM_LIBRARY_NAME " could not be loaded: " + PlainString(text);
	}

	std::string VideoSystem_WordsNoEntry()
	{
		return "Import video: " OI_VIDEO_SYSTEM_LIBRARY_NAME " is not a video library of this editor (it has no " OI_VIDEO_SYSTEM_ENTRY_NAME ")";
	}

	std::string VideoSystem_WordsWrongAbi(uint32_t found, uint32_t wanted)
	{
		std::string const asked = std::to_string((unsigned)wanted);

		if (found == 0)
		{
			return "Import video: " OI_VIDEO_SYSTEM_LIBRARY_NAME " does not speak this editor's video library number (" + asked + "): it is from another version of the editor, and the matching one is needed";
		}

		return "Import video: " OI_VIDEO_SYSTEM_LIBRARY_NAME " is of the video library number " + std::to_string((unsigned)found) + ", and this editor needs number " + asked + ": the matching one is needed";
	}

	std::string VideoSystem_WordsShortTable(uint32_t size)
	{
		return "Import video: " OI_VIDEO_SYSTEM_LIBRARY_NAME " is incomplete (its table of calls is " + std::to_string((unsigned)size) + " bytes, or one of its calls is missing)";
	}

	std::string VideoSystem_WordsSmallEditor()
	{
		return "Import video: this is the 32-bit editor, and an MP4 is read only by the 64-bit editor (its video library is 64-bit only)";
	}

	std::string VideoSystem_WordsWrongFfmpeg(std::string const &librarysWords)
	{
		return "Import video: " + PlainString(librarysWords);
	}

	// ---- the film made of one the library opened
	class SystemFilm : public VideoDecoder
	{
	public:
		SystemFilm(std::shared_ptr<VideoSystem> const &system, OiVideoSystemFilm *film) : system(system), film(film) {}

		~SystemFilm() override
		{
			if (film)
			{
				system->table->close(film);
			}
		}

		// The library's numbers, held to what the editor asked for. False with *why when one is outside.
		bool TakeInfo(VideoDecodeLimits const &limits, std::string *why, VideoImportResult *result)
		{
			*result = VideoImportResult::BadPicture;
			OiVideoSystemInfo raw;

			memset(&raw, 0, sizeof(raw));

			if (!system->table->info(film, &raw))
			{
				*why = "Import video: the video library gave no numbers for the film";
				return false;
			}

			if (raw.frames > kMostFrames)
			{
				*why = "Import video: the film has more than 4,000,000 pictures, more than this editor takes";
				*result = VideoImportResult::TooLong;
				return false;
			}

			bool const sideOk = raw.width >= 1 && raw.height >= 1 && raw.width <= limits.mostSide && raw.height <= limits.mostSide && (uint64_t)raw.width * raw.height * 4 <= kMostPictureBytes;
			bool const shapeOk = raw.parWidth >= 1 && raw.parHeight >= 1;
			bool const timeOk = raw.frames >= 1 && limits.mostSeconds >= 0 && limits.mostSeconds <= INT64_MAX / 1000 && raw.lengthMs >= 0 && raw.lengthMs <= limits.mostSeconds * 1000 && raw.framesPerSecond >= 1.0 && raw.framesPerSecond <= 120.0;
			bool const soundOk = raw.hasSound <= 1 && raw.soundUnread <= 1 && raw.soundSamples >= 0 && raw.declaredLengthMs >= 0 && raw.declaredSoundSamples >= 0 &&
				(raw.hasSound == 0 || (raw.soundRate == (uint32_t)kVideoImportSoundRate && raw.soundChannels == 1 && (raw.soundSamples >= 1 || !limits.needSound)));   // a LOOK at the film (needSound false) leaves its sound unwalked: hasSound with 0 samples is allowed then (video_decode.h)

			if (!sideOk || !shapeOk || !timeOk || !soundOk)
			{
				*why = "Import video: the video library gave numbers for the film that are outside this editor's limits";
				return false;
			}

			info.width = raw.width;
			info.height = raw.height;
			info.parWidth = raw.parWidth;
			info.parHeight = raw.parHeight;
			info.frames = raw.frames;
			info.lengthMs = raw.lengthMs;
			info.framesPerSecond = raw.framesPerSecond;
			info.hasSound = raw.hasSound != 0;
			info.soundRate = raw.hasSound ? raw.soundRate : 0;
			info.soundChannels = raw.hasSound ? raw.soundChannels : 0;
			info.soundSamples = raw.hasSound ? raw.soundSamples : 0;
			info.declaredLengthMs = raw.declaredLengthMs;
			info.soundUnread = raw.soundUnread != 0;

			// THE NAME OF A SOUND NOT TAKEN is input too: it is taken only when it ends inside its room, and only its plain letters (a-z, 0-9, . _ -); anything else in it is dropped. A name that does not end
			// is no name (the film still imports, silent, with no word about its sound)
			info.soundCodec.clear();

			if (memchr(raw.soundCodec, 0, sizeof(raw.soundCodec)))
			{
				for (size_t k = 0; raw.soundCodec[k] != 0; k++)
				{
					char const letter = raw.soundCodec[k];

					if ((letter >= 'a' && letter <= 'z') || (letter >= '0' && letter <= '9') || letter == '.' || letter == '_' || letter == '-')
					{
						info.soundCodec.push_back(letter);
					}
				}
			}

			info.declaredSoundSamples = raw.declaredSoundSamples;
			return true;
		}

		VideoDecodeInfo const &Info() const override { return info; }

		bool Frame(int64_t n, std::vector<uint8_t> *bgra, int64_t *timeUnits, std::string *why) override
		{
			// THE FILM'S END (video_decode.h): a picture number at or past the count is the end, false with NO words (the importer walks forward until it gets exactly that), and the library is not called.
			// A number before the start is a refusal with words.
			if (n >= info.frames)
			{
				if (why)
				{
					why->clear();
				}

				return false;
			}

			if (n < 0)
			{
				if (why)
				{
					*why = "Import video: the picture asked for is before the start of the film";
				}

				return false;
			}

			size_t const room = (size_t)info.width * info.height * 4;
			char words[kWordsRoom];

			words[0] = 0;
			bgra->assign(room, 0);
			*timeUnits = 0;

			if (!system->table->frame(film, n, bgra->data(), room, timeUnits, words, sizeof(words)))
			{
				words[sizeof(words) - 1] = 0;
				bgra->clear();

				if (why)
				{
					*why = Plain(words, sizeof(words));   // the film's end is a refusal with NO words, and stays one
				}

				return false;
			}

			return true;
		}

		bool Sound(int64_t from, int64_t count, std::vector<int16_t> *samples, std::string *why) override
		{
			if (from < 0 || count < 0 || count > kVideoDecodeMostSoundCall)
			{
				if (why)
				{
					*why = "Import video: the sound asked for is outside what one call may ask";
				}

				return false;
			}

			if (count == 0)
			{
				return true;
			}

			size_t const before = samples->size();
			char words[kWordsRoom];

			words[0] = 0;
			samples->resize(before + (size_t)count, 0);

			if (!system->table->sound(film, from, count, samples->data() + before, (size_t)count, words, sizeof(words)))
			{
				words[sizeof(words) - 1] = 0;
				samples->resize(before);

				if (why)
				{
					*why = Plain(words, sizeof(words));
				}

				return false;
			}

			return true;
		}

	private:
		std::shared_ptr<VideoSystem> system;   // the library stays loaded while this film is open
		OiVideoSystemFilm *film;
		VideoDecodeInfo info;
	};

	// ---- the library
	VideoSystem::~VideoSystem()
	{
		if (handle)
		{
			dlclose(handle);
		}
	}

	std::string VideoSystem::LoadNote() const
	{
		return note;
	}

	std::string VideoSystem::VersionWords() const
	{
		char const *const words = table->versionWords();

		return words ? Plain(words, kWordsRoom) : "";
	}

	VideoImportResult VideoSystem::Open(uint8_t const *bytes, size_t size, VideoDecodeLimits const &limits, std::unique_ptr<VideoDecoder> *out, std::string *why)
	{
		if (out)
		{
			out->reset();
		}

		OiVideoSystemLimits raw;

		memset(&raw, 0, sizeof(raw));
		raw.mostBytes = limits.mostBytes;
		raw.mostSeconds = limits.mostSeconds;
		raw.mostSide = limits.mostSide;
		raw.needSound = limits.needSound ? 1 : 0;

		if (limits.ending.size() < sizeof(raw.ending))   // an ending of 16 characters or more is none we take: the library is told "not known"
		{
			memcpy(raw.ending, limits.ending.c_str(), limits.ending.size() + 1);
		}

		if (limits.keepGoing)
		{
			raw.keepGoing = KeepGoingAcross;
			raw.keepGoingData = const_cast<std::function<bool()> *>(&limits.keepGoing);
		}

		char words[kWordsRoom];
		int32_t result = OI_VIDEO_SYSTEM_DONE;
		OiVideoSystemFilm *film = nullptr;

		words[0] = 0;

		if (!table->open(bytes, size, &raw, &film, &result, words, sizeof(words)) || !film)
		{
			if (film)
			{
				table->close(film);
			}

			words[sizeof(words) - 1] = 0;

			if (why)
			{
				*why = Plain(words, sizeof(words));

				if (why->empty())
				{
					*why = "Import video: the video library refused the film without saying why";
				}
			}

			return ResultOf(result);
		}

		std::unique_ptr<SystemFilm> made(new (std::nothrow) SystemFilm(shared_from_this(), film));

		if (!made)
		{
			table->close(film);

			if (why)
			{
				*why = "Import video: no memory for the film";
			}

			return VideoImportResult::CantRead;
		}

		std::string numbers;
		VideoImportResult numbersResult = VideoImportResult::BadPicture;

		if (!made->TakeInfo(limits, &numbers, &numbersResult))
		{
			if (why)
			{
				*why = numbers;
			}

			return numbersResult;
		}

		if (out)
		{
			out->reset(made.release());
		}

		return VideoImportResult::Done;
	}

	// (The rule reads the permission bits ONLY: it does not read an ACL or an extended attribute, which a file system can use to let someone write a file whose bits say only its user may write it. The editor does not
	// look for them; a user who gave write access that way gave it on purpose.)
	bool VideoSystem_ModeMayBeChangedByOthers(uint32_t mode)
	{
		return (mode & 0022) != 0;   // 0020: the group may write, 0002: anyone else may
	}

	std::string VideoSystem_DefaultPath()
	{
		char path[PATH_MAX];
		ssize_t const length = readlink("/proc/self/exe", path, sizeof(path) - 1);

		if (length <= 0 || (size_t)length >= sizeof(path) - 1)
		{
			return "";
		}

		path[length] = 0;

		char *const slash = strrchr(path, '/');

		if (!slash)
		{
			return "";
		}

		slash[1] = 0;
		return std::string(path) + OI_VIDEO_SYSTEM_LIBRARY_NAME;
	}

	std::shared_ptr<VideoSystem> VideoSystem_Load(std::string const &path, std::string *why)
	{
		std::string ignored;

		if (!why)
		{
			why = &ignored;
		}

		if (sizeof(void *) < 8)
		{
			*why = VideoSystem_WordsSmallEditor();
			return nullptr;
		}

		std::string const folder = path.substr(0, path.find_last_of('/') == std::string::npos ? 0 : path.find_last_of('/') + 1);

		if (path.empty() || path.find('\0') != std::string::npos)
		{
			*why = VideoSystem_WordsNotThere(folder);
			return nullptr;
		}

		// 1. ONE open, no link followed; what is checked is what is loaded
		int const file = open(path.c_str(), O_RDONLY | O_CLOEXEC | O_NOFOLLOW);

		if (file < 0)
		{
			if (errno == ENOENT || errno == ENOTDIR)
			{
				*why = VideoSystem_WordsNotThere(folder);
			}
			else if (errno == ELOOP)
			{
				*why = VideoSystem_WordsNotSafe("it is a link, not the file itself");
			}
			else
			{
				*why = VideoSystem_WordsNotSafe("the editor may not open it");
			}

			return nullptr;
		}

		struct stat details;

		if (fstat(file, &details) != 0 || !S_ISREG(details.st_mode))
		{
			close(file);
			*why = VideoSystem_WordsNotSafe("it is not a plain file");
			return nullptr;
		}

		if (details.st_uid != geteuid() && details.st_uid != 0)
		{
			close(file);
			*why = VideoSystem_WordsNotSafe("it belongs to someone else than you or the system");
			return nullptr;
		}

		if (VideoSystem_ModeMayBeChangedByOthers((uint32_t)details.st_mode))
		{
			close(file);
			*why = VideoSystem_WordsNotSafe("other users may write to it");
			return nullptr;
		}

		// 2. the load, by the open file itself. THE NAME MUST BE NEW EACH TIME: the system remembers a loaded library by the very text it was asked for and gives the SAME library back for the same text, and a file number
		// is used again as soon as it is free, so "/proc/self/fd/5" asked a second time (for another file) would hand back the first file's library (found by this file's test). Slashes before the name do not
		// change where it goes, only the text, so each load has one more than the load before it.
		static std::atomic<unsigned> loadsMade(0);
		unsigned const loadNumber = loadsMade++;

		if (loadNumber >= kMostLoads)
		{
			close(file);
			*why = VideoSystem_WordsNotLoadable("the editor has tried to load the library too many times in this run: start it again");
			return nullptr;
		}

		std::string const byFile = std::string(1 + loadNumber, '/') + "proc/self/fd/" + std::to_string(file);

		dlerror();

		void *const handle = dlopen(byFile.c_str(), RTLD_NOW | RTLD_LOCAL);
		char const *const error = handle ? nullptr : dlerror();
		std::string const errorText = error ? std::string(error) : std::string();

		close(file);

		if (!handle)
		{
			std::string const missing = MissingFileOf(errorText);

			*why = missing.empty() ? VideoSystem_WordsNotLoadable(errorText) : VideoSystem_WordsMissingFile(missing);
			return nullptr;
		}

		std::shared_ptr<VideoSystem> system(new (std::nothrow) VideoSystem());

		if (!system)
		{
			dlclose(handle);
			*why = "Import video: no memory for the video library";
			return nullptr;
		}

		system->handle = handle;   // from here the destructor closes it on every way out

		// 3. the one name
		void *const entry = dlsym(handle, OI_VIDEO_SYSTEM_ENTRY_NAME);

		if (!entry)
		{
			*why = VideoSystem_WordsNoEntry();
			return nullptr;
		}

		// 4. the table
		OiVideoSystemTableFunction function;

		static_assert(sizeof(function) == sizeof(entry), "a function pointer and a data pointer are the same size where dlsym is used");
		memcpy(&function, &entry, sizeof(function));

		OiVideoSystemTable const *const table = function(OI_VIDEO_SYSTEM_ABI);

		if (!table)
		{
			*why = VideoSystem_WordsWrongAbi(0, OI_VIDEO_SYSTEM_ABI);
			return nullptr;
		}

		if (table->abi != OI_VIDEO_SYSTEM_ABI)
		{
			*why = VideoSystem_WordsWrongAbi(table->abi, OI_VIDEO_SYSTEM_ABI);
			return nullptr;
		}

		if (table->size < sizeof(OiVideoSystemTable) || !table->check || !table->open || !table->info || !table->frame || !table->sound || !table->close || !table->versionWords)
		{
			*why = VideoSystem_WordsShortTable(table->size);
			return nullptr;
		}

		// 5. the library's own look at the FFmpeg it found
		char words[kWordsRoom];

		words[0] = 0;

		if (!table->check(words, sizeof(words)))
		{
			words[sizeof(words) - 1] = 0;
			*why = VideoSystem_WordsWrongFfmpeg(Plain(words, sizeof(words)).empty() ? std::string("the FFmpeg on this computer is not one the video library was built against") : Plain(words, sizeof(words)));
			return nullptr;
		}

		// 6. THE LIBRARY STAYS IN MEMORY FOR THE REST OF THE RUN. FFmpeg's tree (about a hundred system libraries) was never made to be unloaded: its one-time set-ups are not undone cleanly, the memory they made is then
		// counted as lost by a leak checker at exit, and an unload while another thread is still in it would crash. So a library that has passed every check above is marked "never unload" (a library that is
		// refused is left to be unloaded as usual, so a user can fix the missing piece and try again). The same name asked for with RTLD_NOLOAD only changes the flag on what is loaded.
		void *const kept = dlopen(byFile.c_str(), RTLD_NOW | RTLD_NOLOAD | RTLD_NODELETE);

		if (kept)
		{
			dlclose(kept);   // the extra count that the call above took; the flag stays
		}
		else
		{
			// the library is used all the same, and unloaded at the end of the run as any library is; what is lost is only the quiet of a leak checker, so it is said, not refused
			system->note = "the library could not be marked never-unload (RTLD_NODELETE), so the system may count some of its memory as lost when the editor ends";
		}

		system->table = table;
		return system;
	}
}

#endif
