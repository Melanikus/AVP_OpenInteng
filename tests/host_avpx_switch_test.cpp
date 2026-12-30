// host_avpx_switch_test.cpp: THE AVPX SWITCH (openinteng/engine/level/avpx_switch.h), AvPx= under [Editor] in AVP_OpenInteng.ini. Two parts:
// 1. the value read: no line is 1, "0" is 0, "1" is 1, and anything else is read as 1 and named in words for the log (input is hostile, Tao 3);
// 2. every item of every real menu table (kIntengScreens: each screen's bar, its second row and its pages) walked with the switch off and on: with it on
//    nothing is hidden; with it off exactly the AvPx-only kinds are, and Shape Mode and Fast Files stay (they are stock AvP's too).
// Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>
#include <string.h>

#include <string>

#include "avpx_switch.h"
#include "inteng_menus.h"

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

// One value read as the ini gives it: what the switch becomes, and whether the log gets words naming the value
static void CheckValue(char const *text, bool absent, bool shown, bool named, std::string const &what)
{
	std::string why = "left over";
	bool const got = host::AvPx_FromText(text, absent, &why);

	Check(got == shown && why.empty() != named, what + (named ? ": \"" + why + "\"" : std::string()));
}

// The kinds an item of the tables is hidden for, with the switch off; every other kind stays
static bool AvpxOnlyWork(host::IntengWork work, int32_t command)
{
	switch (work)
	{
		case host::IntengWork::SkyMapEnter:
		case host::IntengWork::WeatherEnter:
		case host::IntengWork::Weather:
		case host::IntengWork::SkyMap:
		case host::IntengWork::SkyClock:
		case host::IntengWork::WaterSurface:
		case host::IntengWork::Waterfall:
		case host::IntengWork::WaterSource:
		case host::IntengWork::WaterDrain:
		case host::IntengWork::WaterOptions:
		case host::IntengWork::PredatorPickup:
			return true;
		case host::IntengWork::Strategy:
			return command >= 0x7342 && command <= 0x7349;   // the five Rain items (avpx_rain.h) and the three Lighting looks (view_toggles.h)
		default:
			return false;
	}
}

struct Walked
{
	int items = 0, hidden = 0, wrong = 0, shownWithOn = 0;
	int shapeModeKept = 0, fastFilesKept = 0, skyMapHidden = 0, waterHidden = 0, pickupHidden = 0, rainAndLightHidden = 0, weatherHidden = 0, tapsHidden = 0;
};

static void WalkMenus(char const *screen, host::IntengMenu const *menus, size_t count, Walked *walked)
{
	for (size_t m = 0; menus && m < count; m++)
	{
		for (size_t i = 0; i < menus[m].count; i++)
		{
			host::IntengItem const &item = menus[m].items[i];
			bool const off = host::AvPx_ItemHidden(item.work, item.command, false);
			bool const on = host::AvPx_ItemHidden(item.work, item.command, true);

			walked->items++;
			walked->hidden += off ? 1 : 0;
			walked->shownWithOn += on ? 0 : 1;

			if (off != AvpxOnlyWork(item.work, item.command))
			{
				walked->wrong++;
				printf("  (wrong: %s > %s > %s, command 0x%x)\n", screen, menus[m].title, item.name, (unsigned)item.command);
			}

			switch (item.work)
			{
				case host::IntengWork::ShapeModeEnter:
				case host::IntengWork::ShapeMode:
					walked->shapeModeKept += off ? 0 : 1;
					break;
				case host::IntengWork::FastUnpackLevel:
				case host::IntengWork::FastUnpackAll:
					walked->fastFilesKept += off ? 0 : 1;
					break;
				case host::IntengWork::SkyMapEnter:
					walked->skyMapHidden += off ? 1 : 0;
					break;
				case host::IntengWork::WeatherEnter:
					walked->weatherHidden += off ? 1 : 0;
					break;
				case host::IntengWork::WaterSource:
				case host::IntengWork::WaterDrain:
					walked->tapsHidden += off ? 1 : 0;
					break;
				case host::IntengWork::WaterSurface:
				case host::IntengWork::Waterfall:
					walked->waterHidden += off ? 1 : 0;
					break;
				case host::IntengWork::PredatorPickup:
					walked->pickupHidden += off ? 1 : 0;
					break;
				case host::IntengWork::Strategy:
					walked->rainAndLightHidden += off ? 1 : 0;
					break;
				default:
					break;
			}

			// an item named as AvPx's own that the switch leaves shown is listed, so a new one can't slip by unseen
			if (!off && strstr(item.name, "AvPx"))
			{
				printf("  (named AvPx, kept shown: %s > %s > %s)\n", screen, menus[m].title, item.name);
			}
		}
	}
}

int main()
{
	// 1. THE VALUE READ
	Check(host::AvPx_Shown(), "the switch starts on (a settings file with no AvPx= line changes nothing)");
	CheckValue(nullptr, true, true, false, "no AvPx= line: on, nothing said");
	CheckValue("whatever", true, true, false, "no AvPx= line, whatever the buffer holds: on, nothing said");
	CheckValue("0", false, false, false, "AvPx=0: off, nothing said");
	CheckValue("1", false, true, false, "AvPx=1: on, nothing said");
	CheckValue("", false, true, true, "AvPx= with nothing after it: refused by name, read as 1");
	CheckValue("2", false, true, true, "AvPx=2: refused by name, read as 1");
	CheckValue("00", false, true, true, "AvPx=00: refused by name (only exactly 0 or 1), read as 1");
	CheckValue(" 0", false, true, true, "AvPx= 0 with a space kept: refused by name, read as 1");
	CheckValue("off", false, true, true, "AvPx=off: refused by name, read as 1");
	CheckValue("0\x01", false, true, true, "AvPx=0 and a control letter: refused by name, read as 1");

	{
		std::string why;

		host::AvPx_FromText("0\x01", false, &why);
		Check(why.find("'0?'") != std::string::npos, "a letter the log can't show is written as ?: \"" + why + "\"");
		host::AvPx_FromText("0123456789012345678901234567890", false, &why);
		Check(why.find("'012345678901234567890123...'") != std::string::npos, "a long value is cut at 24 letters with ...: \"" + why + "\"");
		Check(host::AvPx_FromText("0", false, nullptr) == false && host::AvPx_FromText("x", false, nullptr) == true, "no words asked for: the value is still read");
	}

	host::AvPx_SetShown(false);
	Check(!host::AvPx_Shown(), "the switch holds AvPx=0");
	host::AvPx_SetShown(true);
	Check(host::AvPx_Shown(), "and 1 again");

	// 2. EVERY ITEM OF EVERY REAL MENU TABLE
	Walked walked;

	for (size_t s = 0; s < host::kIntengScreenCount; s++)
	{
		host::IntengScreen const &screen = host::kIntengScreens[s];

		WalkMenus(screen.name, screen.menus, screen.count, &walked);
		WalkMenus(screen.name, screen.secondRow, screen.secondRowCount, &walked);

		for (size_t p = 0; screen.pages && p < screen.pageCount; p++)
		{
			WalkMenus(screen.name, screen.pages[p].menus, screen.pages[p].count, &walked);
		}
	}

	printf("  (%d items walked, %d hidden with AvPx=0)\n", walked.items, walked.hidden);
	Check(walked.items > 0 && walked.shownWithOn == walked.items, "with AvPx=1 no item of any table is hidden");
	Check(walked.wrong == 0, "with AvPx=0 an item is hidden exactly when it is AvPx's own (Sky Map, Weather, the sky's clock, water, waterfall, water sources and drains, Water Options, "
		"Predator Pick-up, Rain, Lighting looks)");
	Check(walked.shapeModeKept > 0, "with AvPx=0 Shape Mode stays: Mode > Shape Mode and the Shape menu's items (" + std::to_string(walked.shapeModeKept) + " kept)");
	Check(walked.fastFilesKept >= 2, "with AvPx=0 Fast Files stays: both Unpack Textures items (" + std::to_string(walked.fastFilesKept) + " kept)");
	Check(walked.skyMapHidden > 0, "with AvPx=0 Mode > Sky Map is hidden (" + std::to_string(walked.skyMapHidden) + ")");
	Check(walked.weatherHidden > 0, "with AvPx=0 Mode > Weather and Water (AvPx) is hidden (" + std::to_string(walked.weatherHidden) + ")");
	Check(walked.tapsHidden >= 2, "with AvPx=0 Create > Water Source and Water Drain are hidden (" + std::to_string(walked.tapsHidden) + ")");
	Check(walked.waterHidden >= 2, "with AvPx=0 Create > Water Surface and Waterfall are hidden (" + std::to_string(walked.waterHidden) + ")");
	Check(walked.pickupHidden > 0, "with AvPx=0 Create > Predator Pick-up is hidden (" + std::to_string(walked.pickupHidden) + ")");
	Check(walked.rainAndLightHidden >= 5, "with AvPx=0 Weather and Water's Every room... and Wind on every rain room... and Strategy Data's three Lighting looks are hidden (" + std::to_string(walked.rainAndLightHidden) + ")");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
