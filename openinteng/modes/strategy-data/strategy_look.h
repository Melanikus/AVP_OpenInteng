// strategy_look.h: how Strategy Data's level is drawn, white lines or textured, and who decides it. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// WHAT INTENG DOES. Mode > Strategy Data: Normal starts the screen with the level's textures loaded, and Mode > Strategy Data: No Textures starts it with none (load flag 0x80, FUN_00524cc0
// -> FUN_00522ab0 -> FUN_0046e700), which paints every shape white. Tab from Object Placement starts it with flag 0 (FUN_00524ce0 -> FUN_00522ab0). The level is loaded again at each start,
// so whatever look the last visit had is gone.
//
// OURS. The editor keeps the level loaded, so the look is a small piece of state kept by this unit, and it follows one rule: Strategy Data shows the level white only when it was entered
// by the No Textures pick; entered any other way, and after leaving it by any way, the textures show.
//   - A bar pick that goes to Strategy Data says which item it was (StrategyLook_EntryPicked). The screen change that follows it takes the answer (StrategyLook_ScreenChanged).
//   - Every screen change is told here, whichever door made it: a bar pick, a mode's own Exit, or a key such as Tab (StrategyLook_ScreenChanged). A change with no pick before it (Tab)
//     therefore arrives with nothing asked, and shows the textures.
//   - A pick whose screen change never came leaves nothing behind (StrategyLook_PickDone), so the next arrival is not given its answer.
//   - A pick of an item of the screen already shown has no change to wait for: it sets the look at once (the first call's onStrategyNow).
// The unit holds no game header, so a unit test can run every row of it.
#pragma once

namespace host
{
	// The look Strategy Data has now: white (No Textures) or not, and the answer of a pick that is still waiting for its screen change
	struct StrategyLook
	{
		bool white = false;   // true: the level is drawn as white lines (Strategy Data was entered by No Textures and not left since)
		bool asked = false;   // true: a pick of No Textures was made and the screen change it asked for has not come yet
	};

	// A bar item that goes to Strategy Data was picked: noTextures is true for No Textures, false for Normal; onStrategyNow is true when Strategy Data is the screen already shown
	void StrategyLook_EntryPicked(StrategyLook &look, bool noTextures, bool onStrategyNow);

	// The screen changed, by whatever door: wasStrategy and nowStrategy say whether the screen before and the screen after are Strategy Data
	void StrategyLook_ScreenChanged(StrategyLook &look, bool wasStrategy, bool nowStrategy);

	// The pick is over, its screen change came or not: nothing it asked is kept
	void StrategyLook_PickDone(StrategyLook &look);

	// True when the level is to be drawn white now
	bool StrategyLook_White(StrategyLook const &look);
}
