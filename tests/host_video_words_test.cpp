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

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
