// host_rider_words_test.cpp: the sentences of why a rider's copy was not made (openinteng/modes/shared/rider_words.h, card 14). Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code". The function is pure, so each sentence is said here, with the numbers it names, without a level or a view; the Play Track log line puts the sentence in
// brackets after the rider's name. The program gives back a non-zero result if any check failed.
#include <stdio.h>

#include <string>

#include "rider_words.h"

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

int main()
{
	using host::RiderRefusal;
	using host::RiderRefusal_Words;

	Check(RiderRefusal_Words(RiderRefusal::None, 3, 8, 10, 100).empty(), "no refusal is no words");
	Check(RiderRefusal_Words(RiderRefusal::NoObject, 0, 8, 0, 0) == "no object", "no object given");
	Check(RiderRefusal_Words(RiderRefusal::TooManyRiders, 8, 8, 0, 0) == "the most riders are up already (8 of 8)", "the most riders up: names how many and the most");
	Check(RiderRefusal_Words(RiderRefusal::NoBlock, 0, 8, 0, 0) == "the object has no display block in play", "no display block in play (a light has none)");
	Check(RiderRefusal_Words(RiderRefusal::Hierarchy, 0, 8, 0, 0) == "the object is a hierarchy", "a hierarchy");
	Check(RiderRefusal_Words(RiderRefusal::NoShape, 0, 8, 0, 0) == "the object has no shape", "no shape");
	Check(RiderRefusal_Words(RiderRefusal::NoFreeBlock, 0, 8, 1023, 1024) == "the game has no free display block (1023 in play, 1024 at most)", "no free display block: names the blocks in play and the most (the game's own count)");
	Check(RiderRefusal_Words(RiderRefusal::NoFreeBlock, 0, 8, 0x7FFFFFFF, 0x7FFFFFFF) == "the game has no free display block (2147483647 in play, 2147483647 at most)", "the largest numbers are said whole");
	Check(RiderRefusal_Words((RiderRefusal)99, 0, 8, 0, 0).empty(), "a reason that is none of these is no words, never a crash");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
