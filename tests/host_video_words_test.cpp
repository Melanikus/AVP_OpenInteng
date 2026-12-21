// host_video_words_test.cpp: the words Video mode says to a person (openinteng/modes/video/video_words.h). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". The functions are pure, so each sentence is said here with no screen and no decoder. The program gives back a non-zero result if any check failed.
#include <stdio.h>

#include <string>

#include "video_words.h"

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

int main()
{
	using host::VideoWords_ForThePerson;
	using host::VideoWords_NoDecoder;
	using host::VideoWords_NotPreviewed;

	Check(VideoWords_ForThePerson("Not loaded: Import video: it is 601 s long; at most 600 s is taken") == "Not loaded: it is 601 s long; at most 600 s is taken", "the inside label is taken out of a load refusal");
	Check(VideoWords_ForThePerson("Import video: its picture is 5000 x 10") == "its picture is 5000 x 10", "...also at the very start");
	Check(VideoWords_ForThePerson("Not saved: Import video: a; Import video: b") == "Not saved: a; b", "...every time it stands");
	Check(VideoWords_ForThePerson("Not taken: x.mp4 is not a video the editor takes (.smk, .bik)") == "Not taken: x.mp4 is not a video the editor takes (.smk, .bik)", "words without it are as they were");
	Check(VideoWords_ForThePerson("") == "" && VideoWords_ForThePerson("Import video") == "Import video", "an empty text and the label's name with no colon are left alone");

	// what an import could not read (2026-12-21): a cut or damaged file is imported with what could be read, and says what it lost
	Check(host::VideoWords_ImportLost(90, 90, host::VideoSoundLost::Nothing).empty(), "all read: no words");
	Check(host::VideoWords_ImportLost(90, 0, host::VideoSoundLost::Nothing).empty(), "no count of pictures there, nothing lost: no words");
	Check(host::VideoWords_ImportLost(16, 90, host::VideoSoundLost::Nothing) == "Imported 16 of 90 pictures: the rest of the file could not be read", "pictures lost: how many of how many");
	Check(host::VideoWords_ImportLost(16, 90, host::VideoSoundLost::All) == "Imported 16 of 90 pictures, without its sound: the rest of the file could not be read", "pictures and the sound lost");
	Check(host::VideoWords_ImportLost(16, 90, host::VideoSoundLost::Part) == "Imported 16 of 90 pictures, with only part of its sound: the rest of the file could not be read", "pictures and part of the sound lost");
	Check(host::VideoWords_ImportLost(90, 90, host::VideoSoundLost::All) == "Imported without its sound: the sound could not be read", "only the sound lost");
	Check(host::VideoWords_ImportLost(90, 90, host::VideoSoundLost::Part) == "Imported with only part of its sound: the rest of the sound could not be read", "only part of the sound lost");
	Check(host::VideoWords_ImportLost(100, 90, host::VideoSoundLost::Nothing).empty(), "more taken than the tables say (a table that undercounts): nothing said lost");

	Check(VideoWords_NotPreviewed("the decoder would not open FMVs\\x.smk", true) == "Not previewed: the decoder would not open FMVs\\x.smk", "a reason the decoder gave is the reason said");
	Check(VideoWords_NotPreviewed("", true) == "Not previewed: the decoder gave no reason", "no words from the decoder: said so, never an empty reason");
	Check(VideoWords_NotPreviewed("", false) == "Not previewed: the screen has no place to show it", "no place to show it: said so");
	Check(VideoWords_NotPreviewed("", true).back() != ' ' && VideoWords_NotPreviewed("", false).back() != ' ', "no refusal ends in the front of a sentence");

	Check(VideoWords_NoDecoder("") == "Not played: the game's film decoder could not be started", "a decoder that could not start and said nothing: said");
	Check(VideoWords_NoDecoder("its own words") == "its own words", "its own words when it had them");

	// WHERE THE PREVIEW'S FILM IS (2026-12-21): the words name the film where it really is. A game film keeps its words byte for byte (the Strategy Message window's
	// scenarios expect them: acceptance-strategy-message-fmv-play.txt); Video mode's Preview film is in the temp folder, never in FMVs, and no folder's path is said
	using host::VideoFilmFrom;
	using host::VideoWords_Film;
	using host::VideoWords_FilmMissing;

	std::string const previewFilm = VideoWords_Film(VideoFilmFrom::PreviewTemp, "preview-5421.smk");
	std::string const previewGone = VideoWords_FilmMissing(VideoFilmFrom::PreviewTemp, "preview-5421.smk");

	Check(VideoWords_Film(VideoFilmFrom::GameFmvs, "message47.smk") == "FMVs\\message47.smk", "a game film is named FMVs\\message47.smk, as before");
	Check(VideoWords_FilmMissing(VideoFilmFrom::GameFmvs, "message48.smk") == "No FMVs\\message48.smk to play: copy it into the game folder's FMVs",
		"a game film not there: the words of before, byte for byte");
	Check(previewFilm == "the preview film preview-5421.smk in the temp folder", "Preview's own film is named in the temp folder (said: \"" + previewFilm + "\")");
	Check(previewFilm.find("FMVs") == std::string::npos, "...and never in FMVs, where it never is");
	Check(previewGone == "Not played: the preview film preview-5421.smk in the temp folder is not there any more", "Preview's own film not there: said where it was (said: \"" +
		previewGone + "\")");
	Check(previewGone.find("FMVs") == std::string::npos && previewGone.find("copy it") == std::string::npos, "...with no word of FMVs and no copying into it");

	// HOSTILE: a name that comes with a folder in front of it (a temp folder's path holds the user's own name) is said by its own name only, either separator
	std::string const fromWindowsPath = VideoWords_Film(VideoFilmFrom::PreviewTemp, "C:\\Users\\someone\\Temp\\AVP_OpenInteng-video-preview\\preview-1.smk");
	std::string const fromLinuxPath = VideoWords_Film(VideoFilmFrom::PreviewTemp, "/home/someone/tmp/AVP_OpenInteng-video-preview/preview-1.smk");
	std::string const gameFromPath = VideoWords_FilmMissing(VideoFilmFrom::GameFmvs, "D:\\Games\\someone\\FMVs\\message9.smk");

	Check(fromWindowsPath == "the preview film preview-1.smk in the temp folder", "a Windows path: only the film's own name is said (said: \"" + fromWindowsPath + "\")");
	Check(fromLinuxPath == "the preview film preview-1.smk in the temp folder", "a Linux path: only the film's own name is said (said: \"" + fromLinuxPath + "\")");
	Check(gameFromPath == "No FMVs\\message9.smk to play: copy it into the game folder's FMVs", "a game film given with a path: FMVs and its own name only");
	Check(VideoWords_Film(VideoFilmFrom::PreviewTemp, "folder\\") == "the preview film  in the temp folder" && VideoWords_Film(VideoFilmFrom::GameFmvs, "") == "FMVs\\",
		"a name that is all folder, or none: no folder is said, nothing is read past its end");

	// A FILE OVER THE MOST (2026-12-21): one byte over the 256 MB a read takes said "is 256 MB; at most 256 MB is taken"
	using host::VideoWords_FileTooBig;

	Check(VideoWords_FileTooBig(256ull * 1024 * 1024 + 1, 256ull * 1024 * 1024) == "is more than 256 MB; at most 256 MB is taken", "one byte over the most: \"is more than 256 MB\"");
	Check(VideoWords_FileTooBig(257ull * 1024 * 1024 - 1, 256ull * 1024 * 1024) == "is more than 256 MB; at most 256 MB is taken", "just under the next megabyte: still more than the most");
	Check(VideoWords_FileTooBig(257ull * 1024 * 1024, 256ull * 1024 * 1024) == "is 257 MB; at most 256 MB is taken", "a whole megabyte over: its own size, as before");
	Check(VideoWords_FileTooBig(300ull * 1024 * 1024, 256ull * 1024 * 1024) == "is 300 MB; at most 256 MB is taken", "300 MB: its own size, as before");
	Check(VideoWords_FileTooBig(0, 0) == "is more than 0 MB; at most 0 MB is taken" && VideoWords_FileTooBig(~0ull, 1) == "is 17592186044415 MB; at most 0 MB is taken", "the extremes give words and never read past anything");

	// THE EMPTY SCREEN'S WORDS (2026-12-21): Windows says its words as they were, byte for byte; Linux says the same sentence with the endings it reads, the game's own films last, and never one it refuses (.mkv)
	using host::VideoWords_EmptyScreen;

	std::string const windowsEmpty = VideoWords_EmptyScreen(false, true, "ignored: Windows says its own list");
	std::string const linuxEmpty = VideoWords_EmptyScreen(true, true, ".smk, .bik, .mp4, .m4v, .mov");

	Check(windowsEmpty == "Drag and drop a video (.mp4, .mkv, .mov, ...) or use Load -> Browse", "Windows: its words, unchanged (said: \"" + windowsEmpty + "\")");
	Check(linuxEmpty == "Drag and drop a video (.mp4, .m4v, .mov, .smk, .bik) or use Load -> Browse", "Linux: only what it reads, the game's own films last (said: \"" + linuxEmpty + "\")");
	Check(linuxEmpty.find(".mkv") == std::string::npos && linuxEmpty.find("...") == std::string::npos, "...no .mkv, and no \"...\" that promises more");
	Check(VideoWords_EmptyScreen(true, true, ".mp4") == "Drag and drop a video (.mp4) or use Load -> Browse", "one ending: one ending");
	Check(VideoWords_EmptyScreen(true, true, ".smk, .bik") == "Drag and drop a video (.smk, .bik) or use Load -> Browse", "only the game's films: as they come");
	Check(VideoWords_EmptyScreen(true, false, "video import isn't on Linux yet") == "Video import isn't on Linux yet: this build has no video decoder", "no decoder built: it says so, and names no ending");
	Check(VideoWords_EmptyScreen(true, true, "").find("Load -> Browse") != std::string::npos, "an empty list still gives words that end in Load -> Browse");

	// A SOUND THE EDITOR DOES NOT TAKE (2026-12-21): the film imports silent and says what its sound is, in the words Video mode puts after "silent: "
	Check(host::VideoWords_SoundNotTaken("mp3") == "its sound (mp3) is left out: the Linux editor reads only AAC sound", "a sound that is not AAC: its codec is named");
	Check(host::VideoWords_SoundNotTaken("") == "its sound (of a kind not known) is left out: the Linux editor reads only AAC sound", "a sound whose codec has no name: still said");
	Check(host::VideoWords_SoundNotTaken("aac") == "its sound (aac) is left out: the FFmpeg on this computer has no AAC decoder", "AAC itself left out: it is the computer's FFmpeg that cannot, and the words say so, not 'only AAC is read'");
	Check(host::VideoWords_SoundNotTaken("aac").find("reads only AAC") == std::string::npos, "and they do not contradict themselves");
	Check(host::VideoWords_ForThePerson(host::VideoWords_SoundNotTaken("opus")).find("Import video") == std::string::npos, "and the words hold no inside label");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
