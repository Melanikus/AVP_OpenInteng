// video_system_versions_test.cpp: the test of the video library's version rule (openinteng/platform/linux/stand-ins/oi_video_system_versions.h): which FFmpeg, found at run time, a library
// built against another may use. Added 2026-12-21 for the AVP port. It is a program of its own, has no FFmpeg in it and opens no window: CMakeLists.txt builds it with the editor, and
// "ctest --test-dir <build folder>" runs it.
//
// WHAT IT CHECKS, on numbers (the built-against versions are the ones of Ubuntu 24.04's FFmpeg 6.1.1, which the library is built with: libavformat 60.16.100, libavcodec 60.31.102):
// 1. the same version, a newer micro and a newer minor of the same major are taken, with no words;
// 2. AN OLDER MINOR OF THE SAME MAJOR IS REFUSED (FFmpeg 6.0's libavformat 60.3.100 under a library built for 60.16.100): its structs are shorter than the ones the library reads, so
//    the library would read past them. The words name the library and both versions. An older micro is refused the same way;
// 3. another major, newer or older, is refused, and the words name the major built for;
// 4. the words are cut to the room given and always end, and nothing is written when there is no room.
#include <stdio.h>
#include <string.h>

#include <string>

#include "../../openinteng/platform/linux/stand-ins/oi_video_system_versions.h"

static int checksRun = 0, checksFailed = 0;

static void Check(bool good, std::string const &what, std::string const &said = "")
{
	checksRun++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s%s%s\n", good ? "ok" : "FAILED", what.c_str(), said.empty() ? "" : ": ", said.c_str());
}

static bool Has(char const *words, char const *part)
{
	return strstr(words, part) != nullptr;
}

int main()
{
	using namespace oi_video_system;

	unsigned const built = VersionNumber(60, 16, 100);
	char why[200];
	int fits = 0;   // each row calls VersionFits FIRST and reads its words after: the order a call's own arguments are worked out in is the compiler's choice

	// 1. taken
	strcpy(why, "untouched");
	fits = VersionFits("libavformat", VersionNumber(60, 16, 100), built, why, sizeof why);
	Check(fits == 1 && why[0] == '\0', "the version it was built for is taken, with no words");
	fits = VersionFits("libavformat", VersionNumber(60, 16, 101), built, why, sizeof why);
	Check(fits == 1, "a newer micro is taken");
	fits = VersionFits("libavformat", VersionNumber(60, 22, 100), built, why, sizeof why);
	Check(fits == 1, "a newer minor of the same major is taken");
	fits = VersionFits("libavformat", VersionNumber(60, 17, 0), built, why, sizeof why);
	Check(fits == 1, "a newer minor with a smaller micro is taken (the minor counts first)");

	// 2. older, same major: refused
	strcpy(why, "untouched");
	fits = VersionFits("libavformat", VersionNumber(60, 3, 100), built, why, sizeof why);
	Check(fits == 0 && Has(why, "libavformat") && Has(why, "60.3.100") && Has(why, "older than the 60.16.100") && Has(why, "not used"),
		"AN OLDER MINOR OF THE SAME MAJOR IS REFUSED, naming the library and both versions (FFmpeg 6.0 under a library built for 6.1)", why);
	strcpy(why, "untouched");
	fits = VersionFits("libavcodec", VersionNumber(60, 31, 101), VersionNumber(60, 31, 102), why, sizeof why);
	Check(fits == 0 && Has(why, "libavcodec") && Has(why, "60.31.101") && Has(why, "60.31.102"),
		"an older micro is refused the same way", why);
	fits = VersionFits("libavutil", VersionNumber(58, 2, 100), VersionNumber(58, 29, 100), why, sizeof why);
	Check(fits == 0 && Has(why, "libavutil"), "and so is libavutil 58.2 under 58.29", why);

	// 3. another major: refused
	strcpy(why, "untouched");
	fits = VersionFits("libavformat", VersionNumber(61, 1, 100), built, why, sizeof why);
	Check(fits == 0 && Has(why, "61.1.100") && Has(why, "built for version 60"), "a newer major is refused, and the major built for is named", why);
	fits = VersionFits("libavformat", VersionNumber(59, 27, 100), built, why, sizeof why);
	Check(fits == 0 && Has(why, "59.27.100") && Has(why, "built for version 60"), "an older major is refused", why);

	// 4. the words and the room
	char small[20];

	memset(small, '#', sizeof small);
	fits = VersionFits("libavformat", VersionNumber(60, 3, 100), built, small, 12);
	Check(fits == 0 && strlen(small) == 11 && small[12] == '#', "the words are cut to the room and end inside it; nothing past it is written", small);
	memset(small, '#', sizeof small);
	fits = VersionFits("libavformat", VersionNumber(60, 3, 100), built, small, 0);
	Check(fits == 0 && small[0] == '#', "with no room nothing is written, and it is still refused");
	Check(VersionFits("libavformat", VersionNumber(60, 3, 100), built, nullptr, 50) == 0 && VersionFits("libavformat", built, built, nullptr, 50) == 1, "with no place for the words the answer is the same");
	Check(!Has(why, "Import video"), "the words have no \"Import video: \" of their own: the loader puts it first");

	printf("%d checks, %d failed\n", checksRun, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
