// The test for the "Alien auto waypoint" menu's typed words (host::AlienAutoWaypoint_Parse / _StartWords, openinteng/modes/waypoint/alien_auto_waypoint.cpp). Written 2026-11-20 by Melanikus (Vasquez) for
// AVP_OpenInteng (the owner's ask through Bishop: "a drop down with environment or modules and accept a string of multiple modules"). AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// CHECKS: several names (spaces, commas, semicolons, tabs between), each to its module's object index in the order typed, once; a name with the case changed when only one object
// has it so; an exact name beats a near one; an unknown name, an object that is not a module, a name two objects share, a too-long word: each NAMED, and nothing plotted (the list
// empty) even when the other words are good; nothing typed; quoted names with a space; an open quote; the refusals named at most 8 and counted after; the start words (in order,
// quoted when needed, names missing or empty left out, the letters' limit kept whole). HOSTILE: bytes that are not letters, a line over the limit.
// THE AIRDUCT TICK BOX (11-20 night): in both dialogs one check box, UNTICKED as it opens (the owner 11-20 19:06 through Bishop, after playing his gold path with it off ("It was perfect"): "Let's not auto set it anymore"), under the two counts with its label to its right, above Ok; the form read on Ok
// (the tick both ways, a form that lost a part refused); the tick and the counts to the planner's AutoPlotVolumeCounts (a count out of range named).

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include <map>
#include <string>
#include <vector>

#include "alien_auto_waypoint.h"

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static host::AlienAutoWaypointObject One(char const *name, int32_t index, bool module)
{
	host::AlienAutoWaypointObject o;
	o.name = name;
	o.index = index;
	o.module = module;
	return o;
}

int main()
{
	std::vector<host::AlienAutoWaypointObject> const level = { One("SHED05", 212, true), One("SHED01", 213, true), One("gencor01", 228, true), One("Object 16", 286, true),
		One("chair1", 900, false), One("twin", 40, true), One("TWIN", 41, true), One("Same", 50, true), One("Same", 51, true), One("near", 60, true), One("Near", 61, true),
		One("", 70, true) };
	std::vector<int32_t> got;
	std::string why;

	// several names, any gap, the order kept, each once
	bool ok = host::AlienAutoWaypoint_Parse("SHED05 gencor01,SHED01;\tSHED05", level, &got, &why);
	Check(ok && got == std::vector<int32_t>({ 212, 228, 213 }) && why.empty(), "several names, spaces / commas / semicolons / tabs between, in the order typed, each once");

	ok = host::AlienAutoWaypoint_Parse("  shed05  ", level, &got, &why);
	Check(ok && got == std::vector<int32_t>({ 212 }), "a name with its case changed, when one object has it so");

	ok = host::AlienAutoWaypoint_Parse("near", level, &got, &why);
	Check(ok && got == std::vector<int32_t>({ 60 }), "an exact name beats a near one (near, not Near)");

	ok = host::AlienAutoWaypoint_Parse("Twin", level, &got, &why);
	Check(!ok && got.empty() && why == "Twin names 2 objects", "two objects with the case ignored and none exact: named, nothing plotted: " + why);

	ok = host::AlienAutoWaypoint_Parse("Same", level, &got, &why);
	Check(!ok && got.empty() && why == "Same names 2 objects", "two objects of the very same name: named, never a guess: " + why);

	// refusals: named, and nothing plotted though other words are good
	ok = host::AlienAutoWaypoint_Parse("SHED05 nosuchmodule gencor01", level, &got, &why);
	Check(!ok && got.empty() && why == "no module named nosuchmodule", "an unknown name among good ones: named, NOTHING plotted: " + why);

	ok = host::AlienAutoWaypoint_Parse("chair1 SHED01", level, &got, &why);
	Check(!ok && got.empty() && why == "chair1 is not a module", "an object that is not a module: named, nothing plotted: " + why);

	ok = host::AlienAutoWaypoint_Parse("bad1 chair1 bad2", level, &got, &why);
	Check(!ok && why == "no module named bad1; chair1 is not a module; no module named bad2", "every refused word named, in order: " + why);

	ok = host::AlienAutoWaypoint_Parse("", level, &got, &why);
	Check(!ok && got.empty() && why == "no module names typed", "nothing typed: said: " + why);

	ok = host::AlienAutoWaypoint_Parse(" ,; \t", level, &got, &why);
	Check(!ok && why == "no module names typed", "only gaps typed: said");

	// quotes
	ok = host::AlienAutoWaypoint_Parse("\"Object 16\" SHED05", level, &got, &why);
	Check(ok && got == std::vector<int32_t>({ 286, 212 }), "a quoted name with a space");

	ok = host::AlienAutoWaypoint_Parse("SHED05 \"Object 16", level, &got, &why);
	Check(ok && got == std::vector<int32_t>({ 212, 286 }), "an open quote runs to the end of the line");

	ok = host::AlienAutoWaypoint_Parse("Object 16", level, &got, &why);
	Check(!ok && why == "no module named Object; no module named 16", "a name with a space, not quoted: its words refused by name: " + why);

	// HOSTILE
	std::string const longWord(200, 'x');
	ok = host::AlienAutoWaypoint_Parse(longWord, level, &got, &why);
	Check(!ok && got.empty() && why == std::string(24, 'x') + "... is too long", "a word over 64 letters: refused, cut in the words: " + why);

	ok = host::AlienAutoWaypoint_Parse(std::string("SHED05 \x01\x7f\xff"), level, &got, &why);
	Check(!ok && why == "no module named ???", "bytes that are not letters are shown as ?: " + why);

	std::string many;
	for (int i = 0; i < 11; i++)
	{
		many += "bad" + std::to_string(i) + " ";
	}
	ok = host::AlienAutoWaypoint_Parse(many, level, &got, &why);
	Check(!ok && why.find("no module named bad7") != std::string::npos && why.find("bad8") == std::string::npos && why.size() > 9 &&
			why.compare(why.size() - 10, 10, "and 3 more") == 0, "at most 8 refusals named, the rest counted: " + why);

	std::string longLine(host::kAlienAutoWaypointMostLetters, ' ');
	longLine += "SHED05";
	ok = host::AlienAutoWaypoint_Parse(longLine, level, &got, &why);
	Check(!ok && why == "no module names typed", "the line is read up to its 2000 letters only (a name past them is not read)");

	ok = host::AlienAutoWaypoint_Parse("SHED05", level, nullptr, &why);
	Check(!ok, "no list given: false");

	// the start words
	std::map<int32_t, std::string> const names = { { 212, "SHED05" }, { 286, "Object 16" }, { 70, "" }, { 300, "say\"q\"" }, { 301, "a,b" } };
	Check(host::AlienAutoWaypoint_StartWords({ 212, 286, 70, 999 }, names) == "SHED05 \"Object 16\"", "the start words: in order, a name with a space quoted, empty and unknown ones left out");
	Check(host::AlienAutoWaypoint_StartWords({ 300, 301 }, names) == "sayq \"a,b\"", "a double quote in a name is left out, a comma quoted");
	Check(host::AlienAutoWaypoint_StartWords({}, names).empty(), "no modules: no words");

	std::map<int32_t, std::string> big;
	std::vector<int32_t> all;
	for (int32_t i = 0; i < 400; i++)
	{
		big[i] = "module" + std::to_string(1000 + i);
		all.push_back(i);
	}
	std::string const start = host::AlienAutoWaypoint_StartWords(all, big);
	Check(start.size() <= host::kAlienAutoWaypointMostLetters && start.size() > host::kAlienAutoWaypointMostLetters - 12 && start.compare(start.size() - 4, 4, start.substr(start.size() - 4)) == 0 &&
			start[start.size() - 1] != ' ', "the start words keep to the 2000 letters, whole names only (" + std::to_string(start.size()) + " letters)");

	// the round trip: the start words parse back to the same modules
	std::vector<host::AlienAutoWaypointObject> const named = { One("SHED05", 212, true), One("Object 16", 286, true), One("a,b", 301, true) };
	ok = host::AlienAutoWaypoint_Parse(host::AlienAutoWaypoint_StartWords({ 286, 301, 212 }, { { 212, "SHED05" }, { 286, "Object 16" }, { 301, "a,b" } }), named, &got, &why);
	Check(ok && got == std::vector<int32_t>({ 286, 301, 212 }), "the start words parse back to the same modules, in order");

	// the counts (the owner's "climb-ins and get-outs", the plot dialog's tunable counts): a whole number in its range, empty is the default, anything else NAMED
	int32_t n = -7;
	Check(host::AlienAutoWaypoint_ParseCount("3", 1, 16, 2, "Climb-ins", &n, &why) && n == 3 && why.empty(), "a count typed: 3");
	n = -7;
	Check(host::AlienAutoWaypoint_ParseCount("  12 \t", 1, 16, 2, "Climb-ins", &n, &why) && n == 12, "spaces round a count are fine");
	n = -7;
	Check(host::AlienAutoWaypoint_ParseCount("", 1, 16, 2, "Climb-ins", &n, &why) && n == 2, "nothing typed: the planner's default");
	n = -7;
	Check(host::AlienAutoWaypoint_ParseCount("   ", 0, 16, 4, "Get-outs", &n, &why) && n == 4, "only spaces: the default");
	Check(host::AlienAutoWaypoint_ParseCount("1", 1, 16, 2, "Climb-ins", &n, &why) && n == 1 && host::AlienAutoWaypoint_ParseCount("16", 1, 16, 2, "Climb-ins", &n, &why) && n == 16,
		"the range's two ends are taken");
	n = -7;
	ok = host::AlienAutoWaypoint_ParseCount("0", 1, 16, 2, "Climb-ins", &n, &why);
	Check(!ok && n == -7 && why == "Climb-ins: '0' is not a whole number from 1 to 16", "under the range: named, nothing set: " + why);
	ok = host::AlienAutoWaypoint_ParseCount("17", 1, 16, 2, "Climb-ins", &n, &why);
	Check(!ok && why == "Climb-ins: '17' is not a whole number from 1 to 16", "over the range: named: " + why);
	ok = host::AlienAutoWaypoint_ParseCount("-3", 0, 16, 2, "Get-outs", &n, &why);
	Check(!ok && why == "Get-outs: '-3' is not a whole number from 0 to 16", "a sign: refused, named: " + why);
	ok = host::AlienAutoWaypoint_ParseCount("2.5", 0, 16, 2, "Get-outs", &n, &why);
	Check(!ok && why.find("'2.5'") != std::string::npos, "a fraction: refused");
	ok = host::AlienAutoWaypoint_ParseCount("three", 0, 16, 2, "Get-outs", &n, &why);
	Check(!ok && why.find("'three'") != std::string::npos, "letters: refused");
	ok = host::AlienAutoWaypoint_ParseCount("1 2", 0, 16, 2, "Get-outs", &n, &why);
	Check(!ok, "two numbers: refused");
	ok = host::AlienAutoWaypoint_ParseCount("99999999999999999999", 0, 16, 2, "Get-outs", &n, &why);
	Check(!ok && why == "Get-outs: '99999999999999999999' is not a whole number from 0 to 16", "HOSTILE: twenty digits refused (more than 9: never read as a number, no overflow): " + why);
	ok = host::AlienAutoWaypoint_ParseCount(std::string(30, '9'), 0, 16, 2, "Get-outs", &n, &why);
	Check(!ok && why == "Get-outs: '" + std::string(24, '9') + "...' is not a whole number from 0 to 16", "HOSTILE: thirty digits: the words cut at 24: " + why);
	ok = host::AlienAutoWaypoint_ParseCount("000000004", 0, 16, 2, "Get-outs", &n, &why);
	Check(ok && n == 4, "nine digits with leading zeros: read");
	ok = host::AlienAutoWaypoint_ParseCount(std::string("4\x01"), 0, 16, 2, "Get-outs", &n, &why);
	Check(!ok && why == "Get-outs: '4?' is not a whole number from 0 to 16", "a byte that is no letter: shown as ?, refused: " + why);
	Check(!host::AlienAutoWaypoint_ParseCount("3", 0, 16, 2, "Get-outs", nullptr, &why), "no value given: false");

	// THE PLOT DIALOG'S PARTS, in both dialogs and in this order: [Modules' names], Climb-ins, Get-outs, the AIRDUCT TICK BOX (the owner 11-20 night; unticked by default
	// since the owner 11-20 19:06 through Bishop, after playing his gold path with it off ("It was perfect"): "Let's not auto set it anymore"; inteng's own check box,
	// FUN_0057d670, 12 x 12, with its label to its right), then THE OWNER'S SIZES (11-21, through Bishop: "If we could make these boxes sizes as variables on the auto link
	// page with defaults, that would help me understand a lot"; "explaining what increasing or decreasing means expected behavior is with caveats"): corridor aim along,
	// upper-face aim up and under (autoplot_volumes.h). Each count and size field starts with its default, has its label to its right naming its range and its default,
	// and plain help lines under it (a size's say what more and what less do); every part inside the window and above Ok
	struct Field
	{
		char const *name;
		char const *first;
		char const *range;
	};

	Field const fields[] = { { "Climb-ins", "1", "0 to 8, default 1" }, { "Get-outs", "1", "0 to 8, default 1" },
		{ "Corridor aim along (mm)", "2500", "2500 to 10000, default 2500" }, { "Upper-face aim, up (mm)", "1000", "1000 to 1200, default 1000" },
		{ "Upper-face aim, under (mm)", "300", "300 to 550, default 300" } };
	size_t const fieldCount = sizeof(fields) / sizeof(fields[0]);
	auto const lower = [](std::string words) { for (char &c : words) { c = (char)tolower((unsigned char)c); } return words; };

	for (int withNames = 0; withNames < 2; withNames++)
	{
		std::string const which = withNames ? "Modules" : "Environment";
		host::DialogFormSpec const form = host::AlienAutoWaypoint_PlotForm(withNames == 1, "SHED05 gencor01");
		std::vector<size_t> editsAt;
		size_t boxAt = (size_t)-1, okAt = (size_t)-1;
		std::vector<size_t> boxesAt;   // the check boxes in order: the Airduct box, then the Overwrite box (the owner 11-21)
		int boxes = 0;

		for (size_t i = 0; i < form.widgets.size(); i++)
		{
			host::DialogWidget const &w = form.widgets[i];

			if (w.type == host::DialogWidgetType::Edit)
			{
				editsAt.push_back(i);
			}
			else if (w.type == host::DialogWidgetType::Check)
			{
				boxes++;
				boxesAt.push_back(i);
				boxAt = boxesAt.front();   // the Airduct box, the first
			}
			else if (w.type == host::DialogWidgetType::Button && w.text == "Ok")
			{
				okAt = i;
			}
		}

		size_t const first = withNames ? 1 : 0;

		Check(editsAt.size() == first + fieldCount, which + ": its fields, the names (Modules), the two counts and the three sizes (" + std::to_string(editsAt.size()) + ")");
		Check(boxes == 2 && boxesAt.size() == 2 && !form.widgets[boxesAt[0]].checked && !form.widgets[boxesAt[1]].checked && form.widgets[boxesAt[0]].group < 0 &&
			form.widgets[boxesAt[1]].group < 0, which + ": two check boxes, Airduct then Overwrite already linked modules, both unticked as it opens, in no radio group (" +
			std::to_string(boxes) + ")");
		Check(okAt != (size_t)-1, which + ": an Ok button");

		if (editsAt.size() != first + fieldCount || boxAt == (size_t)-1 || boxesAt.size() != 2 || okAt == (size_t)-1)
		{
			continue;
		}

		host::DialogRect const ok = form.widgets[okAt].box;
		int32_t helpBottom[fieldCount] = {};

		for (size_t f = 0; f < fieldCount; f++)
		{
			size_t const at = editsAt[first + f];
			host::DialogWidget const &edit = form.widgets[at];
			bool const labelled = at + 1 < form.widgets.size() && form.widgets[at + 1].type == host::DialogWidgetType::Label;
			host::DialogWidget const &label = form.widgets[labelled ? at + 1 : at];
			std::string helps;
			int helpLines = 0;
			bool helpsUnder = true, helpsFit = true;
			int32_t bottom = edit.box.y + edit.box.height;

			Check(edit.text == fields[f].first, which + ": " + fields[f].name + " starts with its default " + fields[f].first + " ('" + edit.text + "')");
			Check(labelled && label.box.y == edit.box.y && label.box.x >= edit.box.x + edit.box.width && label.text.compare(0, strlen(fields[f].name), fields[f].name) == 0 &&
				label.text.find(fields[f].range) != std::string::npos, which + ": " + fields[f].name + "'s label to its right names its range and default ('" + label.text + "')");

			// its help lines: the labels after its own, down to the next field, box or button, each at the field's x, under the one before, at most kAlienAutoWaypointHelpLetters
			for (size_t h = at + 2; h < form.widgets.size() && form.widgets[h].type == host::DialogWidgetType::Label; h++)
			{
				host::DialogWidget const &help = form.widgets[h];

				helpsUnder = helpsUnder && help.box.x == edit.box.x && help.box.y >= bottom;
				helpsFit = helpsFit && !help.text.empty() && help.text.size() <= host::kAlienAutoWaypointHelpLetters && help.text.find('\n') == std::string::npos;
				bottom = help.box.y + help.box.height;
				helps += (helps.empty() ? "" : " ") + help.text;
				helpLines++;
			}

			helpBottom[f] = bottom;
			Check(helpLines >= 1 && helpsUnder && helpsFit, which + ": " + fields[f].name + " has its help under it, a line at most " + std::to_string((unsigned long long)host::kAlienAutoWaypointHelpLetters) +
				" letters each (" + std::to_string(helpLines) + " lines: '" + helps + "')");

			if (f >= 2)
			{
				// (what LESS does is not said: each size's least is its default, so less cannot be typed; the along size says why in the refusal for a number under it)
				Check(lower(helps).find("more") != std::string::npos, which + ": " + fields[f].name + "'s help says what more does ('" + helps + "')");
			}

			if (f + 1 < fieldCount)
			{
				int32_t const next = form.widgets[f == 1 ? boxAt : editsAt[first + f + 1]].box.y;

				Check(bottom <= next, which + ": " + fields[f].name + "'s help ends before the next part (" + std::to_string(bottom) + " <= " + std::to_string(next) + ")");
			}
		}

		host::DialogRect const box = form.widgets[boxAt].box;
		bool const boxLabelled = boxAt + 1 < form.widgets.size() && form.widgets[boxAt + 1].type == host::DialogWidgetType::Label;
		std::string const boxWords = boxLabelled ? form.widgets[boxAt + 1].text : std::string();

		Check(box.x == 0x1e && box.width == 12 && box.height == 12 && box.y >= helpBottom[1] && box.y + box.height <= form.widgets[editsAt[first + 2]].box.y, which + ": the box under the "
			"two counts' help and over the sizes, at the fields' x, 12 x 12 (at " + std::to_string(box.x) + ", " + std::to_string(box.y) + ")");
		Check(boxWords.compare(0, 7, "Airduct") == 0 && form.widgets[boxAt + 1].box.x == box.x + 0x10 && form.widgets[boxAt + 1].box.y == box.y, which + ": its label to its right: '" +
			boxWords + "'");

		// THE OWNER'S OVERWRITE BOX (11-21: "put a checkbox (default off) asking 'Overwrite already linked modules' (explaining these are likely hand made by Rebellion and
		// overwritting them is off by default)"): under the Airduct box at the fields' x, 12 x 12, its label to its right, its plain help lines under it, all over the sizes
		host::DialogRect const over = form.widgets[boxesAt[1]].box;
		bool const overLabelled = boxesAt[1] + 2 < form.widgets.size() && form.widgets[boxesAt[1] + 1].type == host::DialogWidgetType::Label &&
			form.widgets[boxesAt[1] + 2].type == host::DialogWidgetType::Label;
		host::DialogWidget const &overLabel = form.widgets[overLabelled ? boxesAt[1] + 1 : boxesAt[1]];
		host::DialogWidget const &overHelp = form.widgets[overLabelled ? boxesAt[1] + 2 : boxesAt[1]];

		// its plain help on its own row, right of its label (a line under it would take the Modules dialog past inteng's 480), a line at most kAlienAutoWaypointHelpLetters
		Check(over.x == 0x1e && over.width == 12 && over.height == 12 && over.y >= box.y + box.height && over.y + 0x12 <= form.widgets[editsAt[first + 2]].box.y, which +
			": the Overwrite box under the Airduct box, at the fields' x, 12 x 12, its row over the sizes (at " + std::to_string(over.x) + ", " + std::to_string(over.y) + ")");
		Check(overLabelled && overLabel.text == "Overwrite already linked modules" && overLabel.box.x == over.x + 0x10 && overLabel.box.y == over.y, which +
			": its label to its right: '" + overLabel.text + "'");
		Check(overLabelled && overHelp.box.y == over.y && overHelp.box.x >= overLabel.box.x + (int32_t)overLabel.text.size() * 7 && !overHelp.text.empty() &&
			overHelp.text.size() <= host::kAlienAutoWaypointHelpLetters && overHelp.text.find('\n') == std::string::npos && overHelp.text == "unticked: modules with alien waypoints are kept", which + ": its help on its row, past its label: "
			"unticked, the modules with alien waypoints are kept ('" + overHelp.text + "')");

		// inside the window: each part's box, and a label's longest line at inteng's ~7 px a letter (a label's words are drawn from its x on, not cut at its box)
		bool inside = true;
		std::string outside;

		for (host::DialogWidget const &w : form.widgets)
		{
			bool const button = w.type == host::DialogWidgetType::Button;
			size_t longest = 0, lineAt = 0;

			while (w.type == host::DialogWidgetType::Label && lineAt <= w.text.size())
			{
				size_t const newline = w.text.find('\n', lineAt);
				size_t const letters = (newline == std::string::npos ? w.text.size() : newline) - lineAt;

				longest = letters > longest ? letters : longest;

				if (newline == std::string::npos)
				{
					break;
				}

				lineAt = newline + 1;
			}

			bool const in = w.box.x >= 0 && w.box.x + w.box.width <= form.width && (button || w.box.y + w.box.height <= ok.y) && w.box.x + (int32_t)longest * 7 <= form.width;

			outside += in || !outside.empty() ? "" : " '" + w.text + "'";
			inside = inside && in;
		}

		Check(inside && ok.y + ok.height + 0x10 <= form.height && form.width <= 640 && form.height <= 480, which + ": every part inside the window (" + std::to_string(form.width) + " x " +
			std::to_string(form.height) + ", inteng's screen 640 x 480) and above Ok" + outside);
	}

	// the form read on Ok: the typed words and the tick; the tick to the planner's counts
	host::DialogFormSpec form = host::AlienAutoWaypoint_PlotForm(true, "SHED05 gencor01");
	host::AlienAutoWaypointPlotAnswers answers;
	ok = host::AlienAutoWaypoint_ReadPlotForm(true, form.widgets, &answers);
	Check(ok && answers.names == "SHED05 gencor01" && answers.climbIns == "1" && answers.getOuts == "1" && !answers.airduct, "Modules' form read as it opens: its names, 1 and 1, Airduct unticked");
	Check(ok && !answers.overwrite, "as it opens, Overwrite already linked modules is unticked: the modules that have alien waypoints are kept (the owner 11-21: off by default)");
	host::AutoPlotVolumeCounts counts;
	Check(!counts.airduct, "the planner's own default: no Airduct (set only when the box is ticked)");
	counts.airduct = true;
	Check(host::AlienAutoWaypoint_PlotCounts(answers, &counts, &why) && !counts.airduct && counts.climbIns == 1 && counts.getOuts == 1, "unticked: the planner's counts have no Airduct");

	for (host::DialogWidget &w : form.widgets)
	{
		if (w.type == host::DialogWidgetType::Check)
		{
			w.checked = true;
		}
	}

	ok = host::AlienAutoWaypoint_ReadPlotForm(true, form.widgets, &answers);
	Check(ok && answers.airduct, "ticked: read as Airduct on");
	Check(ok && answers.overwrite, "both ticked: read as Overwrite on too");

	// each box read as itself: the first is Airduct, the second Overwrite
	for (int only = 0; only < 2; only++)
	{
		int at = 0;

		for (host::DialogWidget &w : form.widgets)
		{
			if (w.type == host::DialogWidgetType::Check)
			{
				w.checked = at++ == only;
			}
		}

		host::AlienAutoWaypointPlotAnswers alone;

		ok = host::AlienAutoWaypoint_ReadPlotForm(true, form.widgets, &alone);
		Check(ok && alone.airduct == (only == 0) && alone.overwrite == (only == 1), only == 0 ? "only the first box ticked: Airduct on, Overwrite off" : "only the second box ticked: Overwrite on, Airduct off");
	}

	for (host::DialogWidget &w : form.widgets)
	{
		if (w.type == host::DialogWidgetType::Check)
		{
			w.checked = true;
		}
	}

	ok = host::AlienAutoWaypoint_ReadPlotForm(true, form.widgets, &answers);
	counts = host::AutoPlotVolumeCounts();
	Check(host::AlienAutoWaypoint_PlotCounts(answers, &counts, &why) && counts.airduct, "ticked: the planner's counts have Airduct");

	host::DialogFormSpec const environment = host::AlienAutoWaypoint_PlotForm(false, "SHED05");
	ok = host::AlienAutoWaypoint_ReadPlotForm(false, environment.widgets, &answers);
	Check(ok && answers.names.empty() && answers.climbIns == "1" && answers.getOuts == "1" && !answers.airduct, "Environment's form read: no names, 1 and 1, Airduct unticked");

	std::vector<host::DialogWidget> lost;

	for (host::DialogWidget const &w : environment.widgets)
	{
		if (w.type != host::DialogWidgetType::Check)
		{
			lost.push_back(w);
		}
	}

	Check(!host::AlienAutoWaypoint_ReadPlotForm(false, lost, &answers), "a form that lost its check boxes: not read (nothing plotted)");

	std::vector<host::DialogWidget> oneBox;
	int checksSeen = 0;

	for (host::DialogWidget const &w : environment.widgets)
	{
		if (w.type != host::DialogWidgetType::Check || checksSeen++ == 0)
		{
			oneBox.push_back(w);
		}
	}

	Check(!host::AlienAutoWaypoint_ReadPlotForm(false, oneBox, &answers), "a form with one check box (the Overwrite box lost): not read (nothing plotted)");

	// THE KEEP (the owner 11-21): with Overwrite off, an AI module that has alien waypoints is kept as it is and only the rest are plotted, in the order given; with it on,
	// every one is plotted (and the replace question asks, as before)
	{
		std::map<int32_t, size_t> const aliens = { { 7, 12 }, { 9, 0 }, { 11, 3 } };
		std::vector<int32_t> plot, kept;

		host::AlienAutoWaypoint_SplitLinked({ 5, 7, 9, 11 }, aliens, false, &plot, &kept);
		Check(plot == std::vector<int32_t>({ 5, 9 }) && kept == std::vector<int32_t>({ 7, 11 }), "Overwrite off: 7 and 11 (12 and 3 alien waypoints) kept; 5 (none counted) and 9 (0) plotted");
		host::AlienAutoWaypoint_SplitLinked({ 5, 7, 9, 11 }, aliens, true, &plot, &kept);
		Check(plot == std::vector<int32_t>({ 5, 7, 9, 11 }) && kept.empty(), "Overwrite on: every one plotted, none kept");
		host::AlienAutoWaypoint_SplitLinked({ 7, 11 }, aliens, false, &plot, &kept);
		Check(plot.empty() && kept.size() == 2, "Overwrite off, every one linked: nothing to plot, both kept");
		host::AlienAutoWaypoint_SplitLinked({ 7 }, aliens, false, nullptr, nullptr);
		Check(host::AlienAutoWaypoint_LinkedKeptWords(0).empty(), "none kept, already linked: nothing said (the end line as the scenarios read it)");
		Check(host::AlienAutoWaypoint_LinkedKeptWords(3) == ", 3 kept, already linked", "3 kept, already linked (" + host::AlienAutoWaypoint_LinkedKeptWords(3) + ")");
	}
	Check(!host::AlienAutoWaypoint_ReadPlotForm(true, environment.widgets, &answers), "Environment's parts read as Modules' (a field short): not read");
	Check(!host::AlienAutoWaypoint_ReadPlotForm(true, form.widgets, nullptr), "no answers given: false");

	answers.climbIns = "19";
	counts = host::AutoPlotVolumeCounts();
	Check(!host::AlienAutoWaypoint_PlotCounts(answers, &counts, &why) && why == "Climb-ins: '19' is not a whole number from 0 to 8", "a count out of range: named: " + why);
	answers.climbIns = "2";
	answers.getOuts = "x";
	Check(!host::AlienAutoWaypoint_PlotCounts(answers, &counts, &why) && why == "Get-outs: 'x' is not a whole number from 0 to 8", "a get-outs count refused: named: " + why);
	Check(!host::AlienAutoWaypoint_PlotCounts(answers, nullptr, &why), "no counts given: false");

	// THE OWNER'S SIZES read on Ok (autoplot_volumes.h): the fields as they open are the defaults; a number out of its range is REFUSED, named, with the reason (Vasquez's
	// dialog-knobs-2026-11-21.md: along: below 2500 a climbing alien can get stuck in the crease; up and under: only the ranges shown), and nothing is
	// changed; nothing typed is the default (-1)
	// EVERY WORD OF THE WINDOW, EXACTLY (#202): a map maker reads these, so no tuning note, score, test name or level name of ours can come back unseen. The labels in the window's order
	{
		std::vector<std::string> const expected = {
			"Every AI module of the level, plotted with these counts and sizes\n(each field starts with its default)",
			"Climb-ins (0 to 8, default 1)",
			"The most floor-to-ceiling climbs in each AI module. 0: it has none of its own.",
			"Get-outs (0 to 8, default 1)",
			"0: none, entries drop to the floor. 1 or more: one drop, in the biggest room.",
			"Airduct on the modules it plots (aliens crawl there)",
			"Overwrite already linked modules",
			"unticked: modules with alien waypoints are kept",
			"Corridor aim along (mm): 2500 to 10000, default 2500",
			"How far from the middle of the climb, along the corridor, the waypoint is put.",
			"More: farther. Kept 1 m from the ends; over the climb if the corridor passes it.",
			"Upper-face aim, up (mm): 1000 to 1200, default 1000",
			"How far up the sloped ceiling face, from the crease, the waypoint is put. More:",
			"the alien is turned into the face and backs off. A face shorter than up and",
			"under together, or an aim that misses the lower piece: the face's edge instead.",
			"Upper-face aim, under (mm): 300 to 550, default 300",
			"How far under that face the waypoint is put. More: a hanging alien's body may",
			"not hold it."
		};
		host::DialogFormSpec const plain = host::AlienAutoWaypoint_PlotForm(false, std::string());
		std::vector<std::string> got;

		for (host::DialogWidget const &w : plain.widgets)
		{
			if (w.type == host::DialogWidgetType::Label)
			{
				got.push_back(w.text);
			}
		}

		std::string firstDifference = "none";

		for (size_t i = 0; i < expected.size() || i < got.size(); i++)
		{
			if (i >= expected.size() || i >= got.size() || expected[i] != got[i])
			{
				firstDifference = "line " + std::to_string((unsigned long long)i) + ": '" + (i < got.size() ? got[i] : std::string("(none)")) + "'";
				break;
			}
		}

		Check(got == expected, "the window's words, every label and help line, are exactly the plain ones (first difference: " + firstDifference + ")");

		host::DialogFormSpec const named = host::AlienAutoWaypoint_PlotForm(true, "SHED05");
		std::string intro;

		for (host::DialogWidget const &w : named.widgets)
		{
			if (w.type == host::DialogWidgetType::Label)
			{
				intro = w.text;
				break;
			}
		}

		Check(intro == "Type the modules' names (spaces between them), then the counts and sizes\neach AI module is plotted with (each field starts with its default)", "the window with names: its first words are the plain ones");
	}

	form = host::AlienAutoWaypoint_PlotForm(false, std::string());
	ok = host::AlienAutoWaypoint_ReadPlotForm(false, form.widgets, &answers);
	Check(ok && answers.highAlong == "2500" && answers.highUp == "1000" && answers.highUnder == "300", "the sizes read as the form opens: 2500, 1000, 300 ('" + answers.highAlong + "', '" +
		answers.highUp + "', '" + answers.highUnder + "')");
	counts = host::AutoPlotVolumeCounts();
	Check(host::AlienAutoWaypoint_PlotCounts(answers, &counts, &why) && counts.highAlong == 2500 && counts.highUp == 1000 && counts.highUnder == 300, "as it opens: the planner's sizes "
		"are the defaults, 2500, 1000, 300");

	struct Refused
	{
		char const *along, *up, *under, *words;
	};

	Refused const refused[] = {
		{ "2499", "1000", "300", "Corridor aim along (mm): '2499' is not a whole number from 2500 to 10000 (under 2500 a climbing alien can get stuck in the crease)" },
		{ "600", "1000", "300", "Corridor aim along (mm): '600' is not a whole number from 2500 to 10000 (under 2500 a climbing alien can get stuck in the crease)" },
		{ "10001", "1000", "300", "Corridor aim along (mm): '10001' is not a whole number from 2500 to 10000" },
		{ "-5", "1000", "300", "Corridor aim along (mm): '-5' is not a whole number from 2500 to 10000 (under 2500 a climbing alien can get stuck in the crease)" },
		{ "abc", "1000", "300", "Corridor aim along (mm): 'abc' is not a whole number from 2500 to 10000" },
		{ "2500", "1300", "300", "Upper-face aim, up (mm): '1300' is not a whole number from 1000 to 1200" },
		{ "2500", "999", "300", "Upper-face aim, up (mm): '999' is not a whole number from 1000 to 1200" },
		{ "2500", "1000", "200", "Upper-face aim, under (mm): '200' is not a whole number from 300 to 550" },
		{ "2500", "1000", "-5", "Upper-face aim, under (mm): '-5' is not a whole number from 300 to 550" },
		{ "2500", "1000", "551", "Upper-face aim, under (mm): '551' is not a whole number from 300 to 550" },
	};

	for (Refused const &r : refused)
	{
		answers.climbIns = "1";
		answers.getOuts = "1";
		answers.highAlong = r.along;
		answers.highUp = r.up;
		answers.highUnder = r.under;
		counts = host::AutoPlotVolumeCounts();
		counts.highAlong = 7777;
		why.clear();
		Check(!host::AlienAutoWaypoint_PlotCounts(answers, &counts, &why) && why == r.words && counts.highAlong == 7777, std::string("out of range, refused by name with the reason, nothing "
			"changed: ") + r.along + " / " + r.up + " / " + r.under + ": '" + why + "'");
	}

	answers.highAlong = " 4000 ";
	answers.highUp = "1200";
	answers.highUnder = "";
	counts = host::AutoPlotVolumeCounts();
	Check(host::AlienAutoWaypoint_PlotCounts(answers, &counts, &why) && counts.highAlong == 4000 && counts.highUp == 1200 && counts.highUnder == -1, "in range: read (4000, 1200); nothing "
		"typed: the default (-1)");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
