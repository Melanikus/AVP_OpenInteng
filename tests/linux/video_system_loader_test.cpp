// video_system_loader_test.cpp: THE EDITOR'S SIDE OF THE VIDEO LIBRARY (platform/linux/stand-ins/video_system_loader.h, video_decode_system.cpp, oi_video_system.h), against STAND-IN LIBRARIES made by CMake
// from tests/linux/video_system_stub.cpp: a good one and one for each way a library can be wrong, real files that dlopen really loads or refuses. No FFmpeg is built or needed. Written 2026-12-21 for
// AVP_OpenInteng. It is a program of its own and opens no window: CMakeLists.txt builds it with the editor, and "ctest --test-dir <build folder>" runs it (the folder of the stand-in libraries is given at build time).
//
// WHAT IT CHECKS: (1) the load's refusals, each in words: no file, a folder, a link, a file others may write, a file that is no library, a library that needs a system library this computer does not have
// (named), a library with no entry, none or another ABI number, a short table, a missing call, a failing version check (its words cut to plain characters); (2) a good library: a film opens, its numbers
// are held to the limits, a picture and a sound come across in the room the editor made, the end of the film is a refusal with no words, a refused picture's long words are cut, keepGoing is asked and a
// stop gives Stopped, the ending crosses, each result number maps to the editor's, a film keeps the library loaded after its handle is dropped, and every film is closed; (3) the three ffmpeg:: names the
// dispatcher calls: there is NO SWITCH (an MP4 always tries the library), so with no library they say where it looked, with the good library a film decodes, with one that is wrong its words come through.
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <memory>
#include <string>
#include <vector>

#include "ffmpeg_decoder.h"
#include "video_decode.h"
#include "video_system_loader.h"
#include "video_system_test_path.h"

using namespace host;

static int checks = 0, checksFailed = 0;

// `shown` is read when Check runs, after the whole condition has been worked out, so it shows what the call just said (an argument built with + would be read before the call)
static std::string const nothingShown;

static void Check(bool passed, std::string const &what, std::string const &shown = nothingShown)
{
	checks++;

	if (!passed)
	{
		checksFailed++;
	}

	printf("  %s %s%s%s\n", passed ? "ok" : "FAILED", what.c_str(), shown.empty() ? "" : ": ", shown.c_str());
}

static bool Has(std::string const &text, char const *part)
{
	return text.find(part) != std::string::npos;
}

// EXACT WORDS: the text is `start` and then only the letter `fill` (at least one). Words that only "contain" a part can pass when a letter of them is lost, as "found" was (a hex escape in the
// stub took its f: the words came out "FFmpeg 7  ound" and still passed Has(words, "FFmpeg 7"))
static bool IsCut(std::string const &text, std::string const &start, char fill)
{
	return text.size() > start.size() && text.compare(0, start.size(), start) == 0 && text.find_first_not_of(fill, start.size()) == std::string::npos;
}

static bool IsPlain(std::string const &text)
{
	for (char const letter : text)
	{
		if ((unsigned char)letter < 0x20 || (unsigned char)letter > 0x7e)
		{
			return false;
		}
	}

	return true;
}

static std::vector<uint8_t> Bytes(char const *text)
{
	return std::vector<uint8_t>(text, text + strlen(text));
}

// the load of one stand-in library: null with the words, or the library
static std::shared_ptr<VideoSystem> Load(std::string const &path, std::string *words)
{
	words->clear();
	return VideoSystem_Load(path, words);
}

static std::string WriteStandInFile(std::string const &path, char const *text, mode_t mode)
{
	FILE *const file = fopen(path.c_str(), "wb");

	if (file)
	{
		fwrite(text, 1, strlen(text), file);
		fclose(file);
		chmod(path.c_str(), mode);
	}

	return path;
}

int main()
{
	// THE FOLDER OF THE STAND-IN LIBRARIES is given at BUILD time (CMake: the folder the stand-ins are built into), not on the command line: this program takes no path from outside
	std::string const stubs = std::string(OI_STUB_FOLDER) + "/";
	struct stat stubFolder;

	if (stat(OI_STUB_FOLDER, &stubFolder) != 0 || !S_ISDIR(stubFolder.st_mode))
	{
		printf("video_system_loader_test needs the folder of the stand-in libraries (%s): build the stand-ins first\n", OI_STUB_FOLDER);
		return 2;
	}

	char madeFolder[] = "/tmp/oi_video_system_test_XXXXXX";

	if (!mkdtemp(madeFolder))
	{
		printf("no folder to work in\n");
		return 2;
	}

	std::string const work = std::string(madeFolder) + "/";
	std::string words;

	if (sizeof(void *) < 8)
	{
		// THE 32-BIT EDITOR: the video library is 64-bit only, so a load is refused in words before any file is looked at, and so is an MP4 through the three names
		printf("the 32-bit editor:\n");
		Check(!Load(stubs + "stub_good.so", &words) && Has(words, "32-bit editor") && Has(words, "64-bit"), "no library is loaded", words);

		std::vector<uint8_t> const file = Bytes("FAKE");
		VideoDecodeLimits limits;
		std::unique_ptr<VideoDecoder> film;

		VideoSystem_UsePathForTests(stubs + "stub_good.so");
		Check(ffmpeg::Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::NotAVideo && Has(words, "32-bit editor") && !film, "an MP4 is refused in words, whatever library is there", words);

		unlink((work + "x").c_str());
		rmdir(madeFolder);
		printf("%d checks, %d failed\n", checks, checksFailed);
		return checksFailed == 0 ? 0 : 1;
	}

	printf("the load's refusals:\n");
	{
		std::shared_ptr<VideoSystem> const none = Load(work + "nothing.so", &words);

		Check(!none && Has(words, "oi_video_system.so") && Has(words, "not beside the editor") && Has(words, madeFolder), "no file: says what is missing and where it looked", words);
	}
	{
		Check(!Load("", &words) && Has(words, "not beside the editor"), "an empty path is no file either");
	}
	{
		Check(!Load(work, &words) && Has(words, "not a plain file"), "a folder is refused", words);
	}
	{
		symlink((stubs + "stub_good.so").c_str(), (work + "link.so").c_str());
		Check(!Load(work + "link.so", &words) && Has(words, "a link"), "a link to a good library is refused", words);
	}
	{
		std::string const loose = work + "loose.so";
		FILE *const from = fopen((stubs + "stub_good.so").c_str(), "rb");
		FILE *const to = fopen(loose.c_str(), "wb");
		char block[4096];
		size_t got;

		while (from && to && (got = fread(block, 1, sizeof(block), from)) > 0)
		{
			fwrite(block, 1, got, to);
		}

		if (from) fclose(from);
		if (to) fclose(to);

		// the rule is a function of the mode bits: tried on VALUES, so no file this test makes is ever writable by everyone
		Check(VideoSystem_ModeMayBeChangedByOthers(0666) && VideoSystem_ModeMayBeChangedByOthers(0664) && VideoSystem_ModeMayBeChangedByOthers(0662) && VideoSystem_ModeMayBeChangedByOthers(0775) && VideoSystem_ModeMayBeChangedByOthers(0777) &&
			VideoSystem_ModeMayBeChangedByOthers(0460) && VideoSystem_ModeMayBeChangedByOthers(0602) && VideoSystem_ModeMayBeChangedByOthers(0100666), "a mode that the group or anyone may write is one others may change (0666 0664 0662 0775 0777 0460 0602, with a file's type bits)");
		Check(!VideoSystem_ModeMayBeChangedByOthers(0644) && !VideoSystem_ModeMayBeChangedByOthers(0755) && !VideoSystem_ModeMayBeChangedByOthers(0600) && !VideoSystem_ModeMayBeChangedByOthers(0555) && !VideoSystem_ModeMayBeChangedByOthers(0100644), "a mode that only the file's user may write is not (0644 0755 0600 0555)");

		// and the same refusal on a real file, with the mode a group-writable file has
		chmod(loose.c_str(), 0664);
		Check(!Load(loose, &words) && Has(words, "other users may write"), "a good library that its group may write is refused", words);

		chmod(loose.c_str(), 0644);
		Check(Load(loose, &words) != nullptr, "the same file with the writes taken off loads", words);
	}
	{
		std::string const text = WriteStandInFile(work + "text.so", "this is a letter, not a library", 0644);

		Check(!Load(text, &words) && Has(words, "could not be loaded") && IsPlain(words), "a text file is no library", words);
	}
	{
		Check(!Load(stubs + "stub_missingdep.so", &words) && Has(words, "libvs_nothere.so.99") && Has(words, "libraries are missing") && Has(words, "sudo apt install libavformat60 libavcodec60 libavutil58 libswresample4") && words.size() < 190, "a library that needs a system library this computer lacks: the missing file is named", words);
	}
	{
		Check(!Load(stubs + "stub_noentry.so", &words) && Has(words, "not a video library of this editor") && Has(words, "oi_video_system_table"), "a library with no entry", words);
		Check(!Load(stubs + "stub_nulltable.so", &words) && Has(words, "does not speak"), "an entry that gives no table", words);
		Check(!Load(stubs + "stub_abi2.so", &words) && Has(words, "number 3") && Has(words, "needs number 2"), "a table of another ABI number", words);
		Check(!Load(stubs + "stub_short.so", &words) && Has(words, "incomplete") && Has(words, "16 bytes"), "a table that says it is 16 bytes", words);
		Check(!Load(stubs + "stub_nullcall.so", &words) && Has(words, "incomplete"), "a table with a call missing", words);
		Check(!Load(stubs + "stub_checkfails.so", &words) && IsCut(words, "Import video: FFmpeg 7  found, built against 6 ", 'x') && IsPlain(words) && words.size() < 400, "a failing version check: its words come cut to plain characters, exactly", words);
	}

	printf("a good library:\n");
	{
		// the film alone keeps the library loaded: the handle is dropped before the first picture is asked for (a library unloaded under its film would crash here)
		std::shared_ptr<VideoSystem> only = Load(stubs + "stub_good.so", &words);
		std::unique_ptr<VideoDecoder> film;
		std::vector<uint8_t> const file = Bytes("FAKE");
		VideoDecodeLimits limits;

		Check(only != nullptr && only->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done, "a film opens from a library nothing else holds");
		only.reset();

		std::vector<uint8_t> picture;
		int64_t when = 0;

		Check(film && film->Frame(1, &picture, &when, &words) && picture.size() == 256 && picture[0] == 2, "the film still works with its library\x27s handle dropped, and closes it with the film");
		film.reset();
	}
	std::shared_ptr<VideoSystem> good = Load(stubs + "stub_good.so", &words);

	Check(good != nullptr, "loads", words);
	Check(good && good->LoadNote().empty(), "a load that went as it should has no note (the never-unload flag took)");

	if (!good)
	{
		printf("%d checks, %d failed\n", checks, checksFailed);
		return 1;
	}

	std::string const versionNow = good->VersionWords();

	// the library the keep-alive block above loaded and closed one film of is STILL IN MEMORY (a loaded library is never unloaded in a run: FFmpeg's tree is not made to be), so its count carries over: 1 here
	Check(versionNow == "stub library, closed 1", "its version words, and the library was still loaded after its last handle went (the count of closed films carries over)", versionNow);

	{
		std::vector<uint8_t> const file = Bytes("FAKE film");
		VideoDecodeLimits limits;
		std::unique_ptr<VideoDecoder> film;

		limits.ending = ".mp4";
		VideoImportResult const result = good->Open(file.data(), file.size(), limits, &film, &words);

		Check(result == VideoImportResult::Done && film != nullptr, "a film opens");

		if (film)
		{
			VideoDecodeInfo const &info = film->Info();

			Check(info.width == 8 && info.height == 8 && info.frames == 2 && info.framesPerSecond == 15 && info.hasSound && info.soundRate == 22050 && info.soundChannels == 1 && info.soundSamples == 1000, "its numbers are the library's");
			Check(info.lengthMs == 104, "the ending crossed (length 100 + 4 letters of .mp4 = 104)", std::to_string((long long)info.lengthMs));

			std::vector<uint8_t> picture;
			int64_t when = -1;

			Check(film->Frame(0, &picture, &when, &words) && picture.size() == 8 * 8 * 4 && picture[0] == 1 && picture.back() == 1 && when == 0, "picture 0 comes across whole, with its time");
			Check(film->Frame(1, &picture, &when, &words) && picture.size() == 256 && picture[255] == 2 && when == 666666, "picture 1 too, and its time");

			words = "x";
			Check(!film->Frame(2, &picture, &when, &words) && words.empty(), "picture 2 is the film's end: false with NO words, as the importer walks forward until it gets that");
			Check(!film->Frame(1000000, &picture, &when, &words) && words.empty(), "far past the end is the end too");
			Check(!film->Frame(-1, &picture, &when, &words) && !words.empty(), "picture -1 is refused in words");

			std::vector<int16_t> sound(3, 42);

			Check(film->Sound(5, 10, &sound, &words) && sound.size() == 13 && sound[0] == 42 && sound[3] == 5 && sound[12] == 14, "sound is appended after what was there");
			Check(!film->Sound(777, 4, &sound, &words) && sound.size() == 13 && Has(words, "no sound at 777"), "a sound the library refuses leaves the samples as they were", words);
			Check(!film->Sound(0, kVideoDecodeMostSoundCall + 1, &sound, &words) && !film->Sound(-1, 4, &sound, &words) && sound.size() == 13, "a sound call over the most, or from before the start, is refused by the editor");
			Check(film->Sound(0, 0, &sound, &words) && sound.size() == 13, "a sound of nothing is nothing");
		}

		film.reset();
	}

	std::string const closedWords = good ? good->VersionWords() : std::string("-");

	Check(closedWords == "stub library, closed 2", "the film was closed, once more", closedWords);

	if (!good)
	{
		return 1;
	}

	{
		// found by this test: a second library loaded while the first is still loaded must be the second (the system names a loaded library by the text it was asked for)
		std::shared_ptr<VideoSystem> const other = Load(stubs + "stub_checkfails.so", &words);

		Check(!other && IsCut(words, "Import video: FFmpeg 7  found, built against 6 ", 'x'), "a second, different library is not mistaken for the first one that is still loaded", words);
	}

	printf("the library's results and numbers:\n");
	{
		VideoDecodeLimits limits;
		std::unique_ptr<VideoDecoder> film;
		std::vector<uint8_t> file = Bytes("hello");

		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::NotAVideo && Has(words, "found no film in it") && !film, "not a video: its words come through", words);

		file = Bytes("FAKX");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::TooLong, "TOO_LONG maps to TooLong");

		file = Bytes("FAKR");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::CantRead && Has(words, "could not read"), "CANT_READ maps to CantRead", words);

		file = Bytes("FAKB");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::BadPicture && Has(words, "outside this editor's limits") && !film, "a film bigger than the limits is refused, whatever the library said", words);

		file = Bytes("FAKE");
		limits.mostSide = 4;
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::BadPicture && !film, "the same film under a limit of 4 is too big: its 8-wide picture is refused");

		limits = VideoDecodeLimits();
		limits.mostSeconds = 0;
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::BadPicture && !film, "a film longer than the seconds the limits give is refused (0.1 s over 0)");

		limits = VideoDecodeLimits();
		int asked = 0;

		limits.keepGoing = [&asked]() { return ++asked < 4; };
		file = Bytes("FAKS");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Stopped && asked == 4, "keepGoing is asked 4 times, and its no gives Stopped", std::to_string(asked));

		// a LOOK at a film (needSound false) leaves the sound unwalked: it says there is a sound and counts none, and that is allowed; asked for the sound, a count of none is not
		limits = VideoDecodeLimits();
		limits.needSound = false;
		file = Bytes("FAKE");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done && film && film->Info().hasSound && film->Info().soundSamples == 0, "a look at a film (no sound wanted): a sound that is counted as none is taken", words);
		film.reset();

		// the most pictures a film may have is 4,000,000, the library's own cap (its packet limit): at it is taken, one over is refused in words
		limits = VideoDecodeLimits();
		limits.mostSeconds = 1000000;
		file = Bytes("FAKN");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done && film && film->Info().frames == 4000000, "a film of exactly 4,000,000 pictures is taken", words);
		film.reset();
		file = Bytes("FAKM");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::TooLong && !film && Has(words, "4,000,000"), "a film of 4,000,001 pictures is refused in words that say the number", words);

		// A SOUND THE LIBRARY DOES NOT TAKE: its codec's short name crosses the seam and reaches the info (2026-12-21); a name that does not end inside its room is no name, and a name's
		// other letters are dropped
		limits = VideoDecodeLimits();
		file = Bytes("FAKA");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done && film && !film->Info().hasSound && film->Info().soundCodec == "mp3", "a film with a sound of another kind: no sound, and the library's name for it (mp3)", words);
		film.reset();
		file = Bytes("FAKH");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done && film && !film->Info().hasSound && film->Info().soundCodec.empty(), "a name that does not end inside its room is no name: the film imports, with none", words);
		film.reset();
		file = Bytes("FAKU");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done && film && film->Info().soundCodec == "p3b", "a name with capitals, control letters, a tag and a high byte keeps only its plain lower-case letters and digits", film ? film->Info().soundCodec : words);
		film.reset();

		limits = VideoDecodeLimits();
		file = Bytes("FAKZ");
		Check(good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::BadPicture && !film, "with the sound wanted, a sound counted as none is refused", words);

		limits = VideoDecodeLimits();
		file = Bytes("FAKW");

		if (good->Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done && film)
		{
			std::vector<uint8_t> picture;
			int64_t when = 0;

			Check(!film->Frame(0, &picture, &when, &words) && IsPlain(words) && words.size() <= 300 && IsCut(words, "bad    picture ", 'w'), "a very long picture refusal with control characters comes cut and plain, exactly", words);
		}
		else
		{
			Check(false, "FAKW opens");
		}

		film.reset();
	}

	printf("the three ffmpeg:: names:\n");
	{
		Check(std::string(ffmpeg::EndingsWords()) == ".mp4, .m4v, .mov", "the endings");
		Check(ffmpeg::TakesEnding("clip.MP4") && ffmpeg::TakesEnding("a.mov") && ffmpeg::TakesEnding("x.m4v") && !ffmpeg::TakesEnding("x.mkv") && !ffmpeg::TakesEnding("x.smk") && !ffmpeg::TakesEnding("mp4"), "the names taken");

		std::vector<uint8_t> const file = Bytes("FAKE");
		VideoDecodeLimits limits;
		std::unique_ptr<VideoDecoder> film;

		VideoSystem_UsePathForTests(work + "nothing.so");
		Check(ffmpeg::Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::NotAVideo && Has(words, "not beside the editor"), "no library: says it is not there (and there is no switch to look for first)", words);

		VideoSystem_UsePathForTests(stubs + "stub_good.so");
		Check(ffmpeg::Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done && film && film->Info().frames == 2, "the good library: a film decodes through the three names, with nothing turned on");
		film.reset();

		VideoSystem_UsePathForTests(stubs + "stub_checkfails.so");
		VideoImportResult const checkResult = ffmpeg::Open(file.data(), file.size(), limits, &film, &words);

		Check(checkResult == VideoImportResult::NotAVideo && IsCut(words, "Import video: FFmpeg 7  found, built against 6 ", 'x'), "a library whose FFmpeg check fails: its words reach the status line", words);

		VideoSystem_UsePathForTests(work + "later.so");
		Check(ffmpeg::Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::NotAVideo, "a library that is not there yet");
		FILE *const from = fopen((stubs + "stub_good.so").c_str(), "rb");
		FILE *const to = fopen((work + "later.so").c_str(), "wb");
		char block[4096];
		size_t got;

		while (from && to && (got = fread(block, 1, sizeof(block), from)) > 0)
		{
			fwrite(block, 1, got, to);
		}

		if (from) fclose(from);
		if (to) fclose(to);
		chmod((work + "later.so").c_str(), 0644);
		Check(ffmpeg::Open(file.data(), file.size(), limits, &film, &words) == VideoImportResult::Done, "put there later, the next MP4 loads it (a failed load is tried again)");
		film.reset();
		VideoSystem_UsePathForTests("");
	}

	// the files made for the test go, then its folder
	{
		char const *const made[] = { "link.so", "loose.so", "text.so", "later.so" };

		for (char const *const name : made)
		{
			unlink((work + name).c_str());
		}

		if (rmdir(madeFolder) != 0)
		{
			printf("the test's folder %s was not removed\n", madeFolder);
		}
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
