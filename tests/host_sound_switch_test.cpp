// The test for -sound (sound_switch.h): refused without -picture, and a hidden run is silent unless it was given. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". It runs none of the editor; each check's words say what it proves. A non-zero result when any check failed.
#include <stdio.h>
#include <string.h>

#include <string>

#include "sound_switch.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("%s %s\n", good ? "  ok" : "FAIL", what.c_str());
	checksFailed += good ? 0 : 1;
}

int main()
{
	Check(SoundSwitch_Refusal(true, false) != nullptr && strstr(SoundSwitch_Refusal(true, false), "only for a -picture run") != nullptr, "-sound without -picture is refused, and the words say what it is for");
	Check(SoundSwitch_Refusal(true, true) == nullptr, "-sound with -picture is taken");
	Check(SoundSwitch_Refusal(false, true) == nullptr && SoundSwitch_Refusal(false, false) == nullptr, "no -sound: nothing to refuse, with or without -picture");
	Check(SoundSwitch_Silent(true, false), "a hidden run (-picture) is silent without -sound: the harness's runs stay silent");
	Check(!SoundSwitch_Silent(true, true), "a hidden run with -sound is NOT silent");
	Check(!SoundSwitch_Silent(false, false) && !SoundSwitch_Silent(false, true), "a run with someone at the screen is never silent");
	Check(strstr(SoundSwitch_LogWords(), "-sound") != nullptr && strstr(SoundSwitch_LogWords(), "played aloud") != nullptr, "the log's line says -sound and that the sounds are played aloud");

	if (checksFailed)
	{
		printf("%d CHECK(S) FAILED\n", checksFailed);
		return 1;
	}

	printf("all checks passed\n");
	return 0;
}
