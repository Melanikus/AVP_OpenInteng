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

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
