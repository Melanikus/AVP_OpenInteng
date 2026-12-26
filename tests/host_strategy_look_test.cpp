// host_strategy_look_test: Strategy Data shows the level white only when it was entered by No Textures; entered any other way, and after leaving it by any way, the textures show
// (strategy_look.h). Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Each row plays what the editor does, in its order: a bar pick (EntryPicked, then the screen change if there is one, then PickDone), a mode's own Exit (a screen change with no pick)
// and a way in that shows Strategy Data at once (a screen change with no pick; the plain Tab from Object Placement is a bar pick of the hub's Normal row).

#include <stdio.h>

#include <string>

#include "strategy_look.h"

using namespace host;

static int checks = 0;
static int failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

// The editor's screen, as far as the look cares: whether Strategy Data is shown
struct Editor
{
	StrategyLook look;
	bool onStrategy = false;

	// A bar pick of the hub's Strategy Data Normal or No Textures row (the only way in by a pick: no row of Strategy Data's own bar goes to Strategy Data)
	void PickStrategy(bool noTextures)
	{
		StrategyLook_EntryPicked(look, noTextures);
		StrategyLook_ScreenChanged(look, false, true);
		onStrategy = true;
		StrategyLook_PickDone(look);
	}

	// A bar pick made on Strategy Data that stays on it (a flag page, a find, a save): its pick ends, no screen change comes
	void PickStayingOnScreen()
	{
		StrategyLook_PickDone(look);
	}

	// A bar pick of a row that goes to another screen (the hub, Object Placement)
	void PickOtherScreen()
	{
		if (onStrategy)
		{
			StrategyLook_ScreenChanged(look, true, false);
			onStrategy = false;
		}

		StrategyLook_PickDone(look);
	}

	// The mode's own Exit: a screen change with no pick before it
	void Exit()
	{
		if (onStrategy)
		{
			StrategyLook_ScreenChanged(look, true, false);
			onStrategy = false;
		}
	}

	// A way into Strategy Data that shows the screen at once: a screen change with no pick before it
	void TabIn()
	{
		if (!onStrategy)
		{
			StrategyLook_ScreenChanged(look, false, true);
			onStrategy = true;
		}
	}

	bool White() const
	{
		return StrategyLook_White(look);
	}
};

int main()
{
	puts("1. entered by a pick");
	{
		Editor e;
		e.PickStrategy(true);
		Check(e.White(), "No Textures in: white");
	}
	{
		Editor e;
		e.PickStrategy(false);
		Check(!e.White(), "Normal in: the textures show");
	}

	puts("2. left by any door");
	{
		Editor e;
		e.PickStrategy(true);
		e.Exit();
		Check(!e.White(), "No Textures, out by Exit: not white");
		e.PickStrategy(false);
		Check(!e.White(), "No Textures, Exit, Normal in: the textures show (the fault: it stayed white)");
	}
	{
		Editor e;
		e.PickStrategy(true);
		e.PickOtherScreen();
		Check(!e.White(), "No Textures, out by another bar pick: not white");
	}

	puts("3. entered with no pick");
	{
		Editor e;
		e.PickStrategy(true);
		e.Exit();
		e.TabIn();
		Check(!e.White(), "No Textures, out, in with no pick: the textures show");
	}
	{
		Editor e;
		e.TabIn();
		Check(!e.White(), "in with no pick from a fresh start: the textures show");
	}

	puts("4. the look stays while the screen stays");
	{
		Editor e;
		e.PickStrategy(true);
		e.PickStayingOnScreen();
		Check(e.White(), "No Textures, then a pick that stays on the screen: still white");
		StrategyLook_ScreenChanged(e.look, true, true);
		Check(e.White(), "a screen change from Strategy Data to Strategy Data: still white");
	}
	{
		Editor e;
		e.PickStrategy(false);
		e.PickStayingOnScreen();
		Check(!e.White(), "Normal, then a pick that stays on the screen: the textures show");
	}

	puts("5. a pick whose screen change never came leaves nothing behind");
	{
		Editor e;
		StrategyLook_EntryPicked(e.look, true);
		StrategyLook_PickDone(e.look);
		Check(!e.look.asked, "the answer of a pick that did not arrive is dropped");
		e.TabIn();
		Check(!e.White(), "a later arrival with no pick of its own: the textures show");
	}

	puts("6. a screen change between two other screens changes nothing");
	{
		Editor e;
		StrategyLook_ScreenChanged(e.look, false, false);
		Check(!e.White() && !e.look.asked, "hub to Object Placement: not white, nothing asked");
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
