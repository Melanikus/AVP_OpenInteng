// sound_switch.h: -sound, a -picture run that keeps its sound ON. Written 2026-12-20 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A -picture run is a hidden run: nobody is at the screen, so every sound of it is silent (the sound system's volume is 0: editorHiddenRun). That is right for the test harness and wrong for ONE job: showing that
// the editor's sound really leaves the program (a recording of the sound card, made by a script with nobody at the PC). -sound is for that and nothing else: with -picture, the sounds are played aloud as in a run
// with someone at the screen, and everything else of the hidden run stays as it is (no keyboard taken, the copies' folders, the pictures). Without -picture it is refused in words: a run with someone at the screen has
// its sound on already. Said in the log when it is on, so a recording can be matched with it.
#pragma once

namespace host
{
	// The refusal's words, or null when the switches go together
	inline char const *SoundSwitch_Refusal(bool soundAsked, bool pictureRun)
	{
		return soundAsked && !pictureRun ? "-sound is only for a -picture run (a run with someone at the screen has its sound on already)" : nullptr;
	}

	// Whether the run's sounds are silent: a hidden run is, unless -sound was given
	inline bool SoundSwitch_Silent(bool hiddenRun, bool soundOn)
	{
		return hiddenRun && !soundOn;
	}

	inline char const *SoundSwitch_LogWords()
	{
		return "sound: ON in this picture run (-sound): its sounds are played aloud, as in a run with someone at the screen (when the machine has a sound device)";
	}
}
