// The test for the search of new maps for object shapes, one map a frame (openinteng/engine/files/shapes_trigger.h): maps on the list skipped, new ones searched and put on
// it (a failed search too), a map that can't be read named and not listed, two copies of one map searched once, the list's most, the status line's words,
// hostile file names. The reading and the search are made-up here (a table of maps), so no file is touched. Written 2026-11-23 by Melanikus (Drake) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The program gives back a non-zero result if any check failed.

#include <stdint.h>
#include <stdio.h>

#include <map>
#include <set>
#include <string>
#include <vector>

#include "shapes_disclaimer_ui.h"   // kShapesDisclaimerContinue, kShapesDisclaimerDontLoad (and dialog_box.h's kDialogEscape)
#include "shapes_trigger.h"

using namespace host;

static int checksFailed = 0;
static int checksRun = 0;

static void Check(bool good, std::string const &what)
{
	checksRun++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

static std::string Sha(int k)
{
	std::string text(64, '0');

	for (int i = 0; i < 64; i++)
	{
		text[i] = "0123456789abcdef"[(k * 5 + i * 3 + (k >> (i % 12))) & 15];
	}

	return text;
}

// The made-up maps: path -> (its SHA-256 or why it can't be read, what its search gives)
struct FakeMap
{
	std::string sha256, unreadable;
	ShapesMapSearch search;
};

struct Fakes
{
	std::map<std::string, FakeMap> maps;
	std::vector<std::string> read, searched, scanned;
	std::set<std::string> notRebellions;              // SHA-256s of maps not by Rebellion (every other map is Rebellion's, as the older checks below have it)
	std::map<std::string, size_t> fresh;              // an opened map not by Rebellion: how many of its shapes shape_rifs lacks
	std::map<std::string, std::string> unscannable;   // ... or why it can't be scanned
	std::set<std::string> shortOfMemory;              // ... or its scan failed for want of the editor's memory (a passing reason: again)
	bool holding = false;                             // the bytes of the map just read are held (read holds them; the search and letGo let them go)
	size_t letGoes = 0;

	ShapesTriggerHooks Hooks()
	{
		ShapesTriggerHooks hooks;

		hooks.read = [this](std::string const &path, std::string *sha256)
		{
			read.push_back(path);
			FakeMap const &map = maps.at(path);
			*sha256 = map.sha256;
			holding = map.unreadable.empty();
			return map.unreadable;
		};
		hooks.search = [this](std::string const &path)
		{
			searched.push_back(path);
			holding = false;   // (the real search lets them go itself)
			return maps.at(path).search;
		};
		hooks.rebellions = [this](std::string const &sha256)
		{
			return notRebellions.count(sha256) == 0;
		};
		hooks.newShapes = [this](std::string const &path)
		{
			ShapesMapScan scan;
			auto const cannot = unscannable.find(path);
			auto const counted = fresh.find(path);

			scanned.push_back(path);
			scan.why = cannot == unscannable.end() ? std::string() : cannot->second;
			scan.fresh = counted == fresh.end() ? (size_t)0 : counted->second;

			if (shortOfMemory.count(path))
			{
				scan.fresh = 0;
				scan.why = "there is not the memory to scan it in the editor";
				scan.again = true;
			}

			return scan;
		};
		hooks.letGo = [this]()
		{
			letGoes++;
			holding = false;
		};
		return hooks;
	}
};

static ShapesScannedList ListOf(std::vector<ShapesScannedEntry> const &entries)
{
	ShapesScannedList list;

	list.present = true;
	list.entries = entries;
	return list;
}

static void TheNewMaps()
{
	Fakes fakes;
	std::string const rifs = "C:\\Games\\AvP\\avp_rifs\\";

	fakes.maps[rifs + "Genshd1.RIF"] = { Sha(1), "", { 0, false, "" } };
	fakes.maps[rifs + "Derelict.RIF"] = { Sha(2), "", { 0, false, "" } };
	fakes.maps[rifs + "Custom\\Mine.rif"] = { Sha(3), "", { 4, false, "" } };
	fakes.maps[rifs + "Custom\\Copy of Mine.rif"] = { Sha(3), "", { 4, false, "" } };            // the same map twice
	fakes.maps[rifs + "Custom\\Broken.rif"] = { Sha(4), "", { 0, true, "a chunk runs past its parent" } };
	fakes.maps[rifs + "Custom\\Link.rif"] = { "", "a link (a junction or a symbolic link)", { 0, false, "" } };
	fakes.maps["C:\\Games\\AvP\\avp_huds\\Marine.rif"] = { std::string(64, 'E'), "", { 3, false, "" } };   // upper case from the reader

	std::vector<std::string> const paths = { rifs + "Genshd1.RIF", rifs + "Derelict.RIF", rifs + "Custom\\Mine.rif", rifs + "Custom\\Copy of Mine.rif",
		rifs + "Custom\\Broken.rif", rifs + "Custom\\Link.rif", "C:\\Games\\AvP\\avp_huds\\Marine.rif" };

	ShapesTrigger trigger;
	trigger.Begin(ListOf({ { Sha(1), "Genshd1.RIF" }, { Sha(2), "Derelict.RIF" } }), ListOf({}), paths);
	ShapesTriggerHooks const hooks = fakes.Hooks();

	bool const first = trigger.Step(hooks);
	Check(first && !trigger.Done() && fakes.read.size() == 1 && fakes.searched.empty(), "one Step takes one map (Genshd1, on the list: read, not searched)");

	size_t steps = 1;
	while (trigger.Step(hooks))
	{
		steps++;
	}

	Check(steps == 7 && trigger.Done() && !trigger.Step(hooks) && fakes.read.size() == 7, "seven maps, seven Steps, then nothing more is read");
	Check(fakes.searched == std::vector<std::string>({ rifs + "Custom\\Mine.rif", rifs + "Custom\\Broken.rif", "C:\\Games\\AvP\\avp_huds\\Marine.rif" }),
		"searched: only the new maps, a map's second copy not again, the unreadable one not at all (" + std::to_string(fakes.searched.size()) + ")");

	std::vector<ShapesScannedEntry> const &list = trigger.List();
	Check(trigger.Changed() && list.size() == 5 && list[0].sha256 == Sha(1) && list[2].sha256 == Sha(3) && list[2].name == "Mine.rif" && list[3].sha256 == Sha(4) &&
		list[3].name == "Broken.rif" && list[4].sha256 == std::string(64, 'e') && list[4].name == "Marine.rif",
		"the list: the old two, then the new three in order, the failed search too, the SHA-256 in small letters, the file's name without its folders");
	Check(trigger.Scanned() == 3 && trigger.Written() == 7, "3 maps scanned, 7 shapes written");
	Check(trigger.Words() == "Shapes: 3 new maps scanned, 7 new shapes in shape_rifs; Broken.rif: a chunk runs past its parent, Link.rif: a link (a junction or a "
		"symbolic link)", "the status line: \"" + trigger.Words() + "\"");
}

static void NothingNew()
{
	Fakes fakes;
	fakes.maps["a.rif"] = { Sha(1), "", { 0, false, "" } };
	ShapesTrigger trigger;
	trigger.Begin(ListOf({ { Sha(1), "a.rif" } }), ListOf({}), { "a.rif" });
	ShapesTriggerHooks const hooks = fakes.Hooks();

	while (trigger.Step(hooks)) {}

	Check(!trigger.Changed() && trigger.Words().empty() && fakes.searched.empty(), "nothing new: no list to write, nothing said");

	ShapesTrigger empty;
	empty.Begin(ListOf({}), ListOf({}), {});
	Check(empty.Done() && !empty.Step(hooks) && !empty.Changed(), "no maps at all: done at once");
}

static void TheListsMost()
{
	std::vector<ShapesScannedEntry> full;
	for (int k = 0; k < (int)kShapesScannedMost; k++)
	{
		full.push_back({ Sha(10000 + k), "m.rif" });
	}

	Fakes fakes;
	fakes.maps["new.rif"] = { Sha(1), "", { 2, false, "" } };
	ShapesTrigger trigger;
	trigger.Begin(ListOf(full), ListOf({}), { "new.rif" });
	ShapesTriggerHooks const hooks = fakes.Hooks();

	while (trigger.Step(hooks)) {}

	Check(fakes.searched.empty() && !trigger.Changed() && trigger.List().size() == kShapesScannedMost &&
		trigger.Words().find("new.rif: the list of maps searched is full (4096)") != std::string::npos,
		"a full list (4,096): a new map named, not searched, the list not grown");
}

static void TheWordsAndNames()
{
	Fakes fakes;
	std::vector<std::string> paths;

	for (int k = 0; k < 5; k++)
	{
		std::string const path = "D:\\x\\bad" + std::to_string(k) + ".rif";
		fakes.maps[path] = { "", "missing", { 0, false, "" } };
		paths.push_back(path);
	}

	fakes.maps["D:\\x\\one.rif"] = { Sha(7), "", { 1, false, "" } };
	paths.push_back("D:\\x\\one.rif");
	fakes.maps["D:\\x\\evil\x1b[2J\n%s.rif"] = { Sha(8), "", { 0, true, "bad\r\nchunk" } };
	paths.push_back("D:\\x\\evil\x1b[2J\n%s.rif");
	fakes.maps["D:\\x\\short.rif"] = { "abc", "", { 0, false, "" } };   // a reader giving no proper SHA-256
	paths.push_back("D:\\x\\short.rif");

	ShapesTrigger trigger;
	trigger.Begin(ListOf({}), ListOf({}), paths);
	ShapesTriggerHooks const hooks = fakes.Hooks();

	while (trigger.Step(hooks)) {}

	std::string const words = trigger.Words();
	Check(words == "Shapes: 2 new maps scanned, 1 new shape in shape_rifs; bad0.rif: missing, bad1.rif: missing, bad2.rif: missing and 4 more",
		"one shape, two maps, the first three named and the rest counted: \"" + words + "\"");
	Check(trigger.List().size() == 2 && trigger.List()[1].name == "evil?[2J?%s.rif", "a hostile file name kept to the safe text rule on the list (\"" +
		(trigger.List().size() == 2 ? trigger.List()[1].name : std::string()) + "\")");
	Check(fakes.searched.size() == 2, "a reader giving a SHA-256 that isn't 64 hex letters: not searched, not listed");
}

// A LEVEL OPENED LATER (Add, Frost 11-23): the start's maps taken, then a level the editor opens joins them, by the same rules
static void TheLevelsOpenedLater()
{
	Fakes fakes;
	std::string const rifs = "C:\\Games\\AvP\\avp_rifs\\";

	fakes.maps[rifs + "Genshd1.RIF"] = { Sha(1), "", { 0, false, "" } };
	fakes.maps["D:\\Maps\\Mine.rif"] = { Sha(7), "", { 2, false, "" } };

	ShapesTrigger trigger;
	trigger.Begin(ListOf({}), ListOf({}), { rifs + "Genshd1.RIF" });
	ShapesTriggerHooks const hooks = fakes.Hooks();

	while (trigger.Step(hooks)) {}

	Check(trigger.Done() && fakes.searched.size() == 1, "the start's one map taken and searched");

	trigger.Add("D:\\Maps\\Mine.rif");
	trigger.Add("D:\\Maps\\Mine.rif");
	Check(!trigger.Done(), "a level opened later: not done until it is taken");

	size_t steps = 0;
	while (trigger.Step(hooks))
	{
		steps++;
	}

	Check(steps == 1 && fakes.read.size() == 2 && fakes.searched.size() == 2 && fakes.searched[1] == "D:\\Maps\\Mine.rif",
		"added twice while it waited: taken ONCE, read and searched (" + std::to_string(steps) + " steps)");
	Check(trigger.List().size() == 2 && trigger.List()[1].sha256 == Sha(7) && trigger.List()[1].name == "Mine.rif" && trigger.Written() == 2,
		"and on the list after the start's map, its 2 shapes counted");

	trigger.Add(rifs + "Genshd1.RIF");
	while (trigger.Step(hooks)) {}
	Check(fakes.read.size() == 3 && fakes.searched.size() == 2, "a level opened again, its bytes the same: read, never searched again");

	fakes.maps["D:\\Maps\\Mine.rif"].sha256 = Sha(8);   // saved since: other bytes
	trigger.Add("D:\\Maps\\Mine.rif");
	while (trigger.Step(hooks)) {}
	Check(fakes.searched.size() == 3 && trigger.List().size() == 3 && trigger.List()[2].sha256 == Sha(8), "the same level saved since (another SHA-256): searched again, "
		"and listed");
}

// THE OWNER'S DISCLAIMER (2026-11-28, director/spec-shapes-disclaimer.md): a map not by Rebellion is never searched at the start; opened, it is scanned, and asks
// only when it holds shapes shape_rifs lacks; the answer is kept per map (Continue on the list searched, Don't load on the list declined; Escape: nothing)
static void TheDisclaimer()
{
	std::string const rifs = "C:\\Games\\AvP\\avp_rifs\\";
	std::string const genshd1 = rifs + "Genshd1.RIF", derelict = rifs + "Derelict.RIF", fresh = rifs + "Custom\\New.rif", stockOnly = rifs + "Custom\\Stock only.rif",
		declinedBefore = rifs + "Custom\\Declined.rif", broken = rifs + "Custom\\Broken.rif";
	auto const made = [&]()
	{
		Fakes fakes;

		fakes.maps[genshd1] = { Sha(1), "", { 2, false, "" } };
		fakes.maps[derelict] = { Sha(2), "", { 1, false, "" } };
		fakes.maps[fresh] = { Sha(5), "", { 3, false, "" } };
		fakes.maps[stockOnly] = { Sha(6), "", { 0, false, "" } };
		fakes.maps[declinedBefore] = { Sha(7), "", { 9, false, "" } };
		fakes.maps[broken] = { Sha(9), "", { 0, false, "" } };
		fakes.notRebellions = { Sha(5), Sha(6), Sha(7), Sha(8), Sha(9) };
		fakes.fresh[fresh] = 3;
		fakes.fresh[stockOnly] = 0;
		fakes.unscannable[broken] = "a chunk runs past its parent";
		return fakes;
	};

	puts("The disclaimer:");
	{
		// AT THE START: only Rebellion's are searched; a map not by Rebellion isn't even scanned, nor listed (it waits until it is opened)
		Fakes fakes = made();
		ShapesTrigger trigger;
		ShapesTriggerHooks const hooks = fakes.Hooks();

		trigger.Begin(ListOf({}), ListOf({ { Sha(7), "Declined.rif" } }), { genshd1, fresh, stockOnly, declinedBefore });
		while (trigger.Step(hooks))
		{
		}

		Check(trigger.Done() && !trigger.Asking() && fakes.searched == std::vector<std::string>({ genshd1 }) && fakes.scanned.empty(),
			"at the start: Genshd1 (Rebellion's) searched; the custom maps neither searched nor scanned, and nothing asks");
		Check(trigger.List().size() == 1 && trigger.List()[0].sha256 == Sha(1) && trigger.LeftForOpening() == 2,
			"listed: Genshd1 alone; two maps not by Rebellion left until opened (the one declined before isn't counted: it is known)");

		// OPENED, NOTHING NEW: no question; it goes on the list, unsearched (nothing of it would be written)
		trigger.Add(stockOnly);
		trigger.Step(hooks);
		Check(!trigger.Asking() && trigger.Done() && fakes.scanned == std::vector<std::string>({ stockOnly }) && fakes.searched.size() == 1 &&
			trigger.List().size() == 2 && trigger.List()[1].name == "Stock only.rif", "a custom map placing only shapes shape_rifs has, opened: scanned, listed, no question");

		// OPENED, NEW SHAPES: Step stops at it and asks
		trigger.Add(fresh);
		trigger.Step(hooks);
		Check(trigger.Asking() && trigger.AskedFile() == "New.rif" && trigger.AskedNew() == 3 && !trigger.Done(), "a custom map with 3 new shapes, opened: it asks (New.rif, 3)");
		trigger.Add(derelict);   // a map opened while it asks waits behind it
		Check(!trigger.Step(hooks) && trigger.Asking() && fakes.read.size() == 6, "while it asks, Step takes nothing and reads nothing");

		// DON'T LOAD: nothing searched, kept on the list declined; the map waiting behind it is taken after
		trigger.Answer(kShapesDisclaimerDontLoad, hooks);
		Check(!trigger.Asking() && fakes.searched.size() == 1 && trigger.DeclinedChanged() && trigger.Declined().size() == 2 && trigger.Declined()[1].sha256 == Sha(5) &&
			trigger.Declined()[1].name == "New.rif", "Don't load: not searched; New.rif kept on [ShapesDeclined], after the one there before");
		trigger.Step(hooks);
		Check(fakes.searched == std::vector<std::string>({ genshd1, derelict }) && trigger.Done(), "then Derelict (Rebellion's, opened) searched, no question");

		// REMEMBERED: opened again in this run, a map declined asks no more; one declined before this run neither
		trigger.Add(fresh);
		trigger.Add(declinedBefore);
		while (trigger.Step(hooks))
		{
		}

		Check(!trigger.Asking() && trigger.Done() && fakes.searched.size() == 2, "New.rif and Declined.rif opened again: no question, no search");
		Check(trigger.Words() == "Shapes: 3 new maps scanned, 3 new shapes in shape_rifs; 1 map's shapes not loaded, as you chose", "the words: \"" + trigger.Words() + "\"");

		// A CHANGED MAP: other bytes, another SHA-256, so it asks again
		fakes.maps[fresh].sha256 = Sha(8);
		trigger.Add(fresh);
		trigger.Step(hooks);
		Check(trigger.Asking() && trigger.AskedFile() == "New.rif", "New.rif changed (another SHA-256): it asks again");
	}
	{
		// CONTINUE: searched and listed, as a map of Rebellion's is
		Fakes fakes = made();
		ShapesTrigger trigger;
		ShapesTriggerHooks const hooks = fakes.Hooks();

		trigger.Begin(ListOf({}), ListOf({}), {});
		trigger.Add(fresh);
		trigger.Step(hooks);
		trigger.Answer(kShapesDisclaimerContinue, hooks);
		Check(!trigger.Asking() && fakes.searched == std::vector<std::string>({ fresh }) && trigger.List().size() == 1 && trigger.List()[0].sha256 == Sha(5) &&
			trigger.Written() == 3 && trigger.Declined().empty() && !trigger.DeclinedChanged(), "Continue: New.rif searched (3 shapes written), on the list searched");
		trigger.Add(fresh);
		trigger.Step(hooks);
		Check(!trigger.Asking() && fakes.searched.size() == 1, "and opened again: no question, no search");
	}
	{
		// ESCAPE: nothing copied, nothing listed, nothing declined, the ini untouched; the map is known for the sitting, so opened again it asks no more
		Fakes fakes = made();
		ShapesTrigger trigger;
		ShapesTriggerHooks const hooks = fakes.Hooks();

		trigger.Begin(ListOf({}), ListOf({}), {});
		trigger.Add(fresh);
		trigger.Step(hooks);
		trigger.Answer(kDialogEscape, hooks);
		Check(!trigger.Asking() && trigger.Done() && fakes.searched.empty() && trigger.List().empty() && trigger.Declined().empty() && !trigger.Changed() && !trigger.DeclinedChanged(),
			"Escape: nothing searched, nothing listed, nothing declined, nothing to write");
		trigger.Add(fresh);
		trigger.Step(hooks);
		Check(!trigger.Asking() && trigger.Done() && trigger.List().empty() && trigger.Declined().empty(), "opened again in the sitting: it asks no more, and still nothing is kept");

		ShapesTrigger next;

		next.Begin(ListOf({}), ListOf({}), {});
		next.Add(fresh);
		next.Step(hooks);
		Check(next.Asking(), "the next start asks again: Escape kept nothing");
	}
	{
		// THE EDITOR'S OWN SAVE carries the answer over to the bytes it wrote
		std::string const saved = "C:\\Games\\AvP\\avp_rifs\\Custom\\New-saved.rif";
		auto const madeWithSaved = [&](std::string const &sha)
		{
			Fakes fakes = made();

			fakes.maps[saved] = { sha, "", { 3, false, "" } };
			fakes.notRebellions.insert(sha);
			fakes.fresh[saved] = 3;
			return fakes;
		};

		{
			// a declined map saved: its line on the declined list is REPLACED by the saved bytes', and the saved file asks no more
			Fakes fakes = madeWithSaved(Sha(20));
			ShapesTrigger trigger;
			ShapesTriggerHooks const hooks = fakes.Hooks();

			trigger.Begin(ListOf({}), ListOf({}), {});
			trigger.Add(fresh);
			trigger.Step(hooks);
			trigger.Answer(kShapesDisclaimerDontLoad, hooks);
			Check(trigger.Declined().size() == 1 && trigger.Declined()[0].sha256 == Sha(5), "Don't load: New.rif on the declined list");
			trigger.Saved(fresh, Sha(20), saved, true);
			Check(trigger.Declined().size() == 1 && trigger.Declined()[0].sha256 == Sha(20) && trigger.Declined()[0].name == "New.rif" && trigger.DeclinedChanged(),
				"saved: its line holds the saved bytes' SHA-256 instead (one line, the same name)");
			trigger.Add(saved);
			trigger.Step(hooks);
			Check(!trigger.Asking() && trigger.Done() && fakes.searched.empty(), "the saved file, opened: no question, no search");
		}
		{
			// three saves of one declined map: the list does not grow
			Fakes fakes = madeWithSaved(Sha(20));
			ShapesTrigger trigger;
			ShapesTriggerHooks const hooks = fakes.Hooks();

			trigger.Begin(ListOf({}), ListOf({ { Sha(7), "Declined.rif" } }), {});
			trigger.Add(fresh);
			trigger.Step(hooks);
			trigger.Answer(kShapesDisclaimerDontLoad, hooks);

			size_t const before = trigger.Declined().size();

			trigger.Saved(fresh, Sha(20), saved, true);
			trigger.Saved(fresh, Sha(21), saved, true);
			trigger.Saved(fresh, Sha(22), saved, true);
			Check(trigger.DeclinedReplaced() == 3, "each save replaced the line once: the host writes the list again though its length is the same");
			Check(before == 2 && trigger.Declined().size() == 2 && trigger.Declined()[1].sha256 == Sha(22) && trigger.Declined()[0].sha256 == Sha(7),
				"three saves: the list has the same two lines before and after, the map's holding the last save's SHA-256, the other untouched");
		}
		{
			// an Escaped map saved: the saved bytes are known for the sitting too
			Fakes fakes = madeWithSaved(Sha(20));
			ShapesTrigger trigger;
			ShapesTriggerHooks const hooks = fakes.Hooks();

			trigger.Begin(ListOf({}), ListOf({}), {});
			trigger.Add(fresh);
			trigger.Step(hooks);
			trigger.Answer(kDialogEscape, hooks);
			trigger.Saved(fresh, Sha(20), saved, true);
			trigger.Add(saved);
			trigger.Step(hooks);
			Check(!trigger.Asking() && trigger.Done() && trigger.Declined().empty() && trigger.List().empty() && !trigger.DeclinedChanged(),
				"Escape, save, open the saved file: no question, and still nothing is kept");
		}
		{
			// a declined map saved to ANOTHER file (a copy): it keeps its line, and the saved file has a line of its own
			Fakes fakes = madeWithSaved(Sha(20));
			ShapesTrigger trigger;
			ShapesTriggerHooks const hooks = fakes.Hooks();

			trigger.Begin(ListOf({}), ListOf({}), {});
			trigger.Add(fresh);
			trigger.Step(hooks);
			trigger.Answer(kShapesDisclaimerDontLoad, hooks);
			trigger.Saved(fresh, Sha(20), saved, false);
			Check(trigger.Declined().size() == 2 && trigger.Declined()[0].sha256 == Sha(5) && trigger.Declined()[1].sha256 == Sha(20) && trigger.Declined()[1].name == "New-saved.rif" && trigger.Declined()[0].name == "New.rif" && trigger.DeclinedChanged(),
				"saved to another file: the opened map keeps its line and the saved file has one of its own, named by the saved file");
			trigger.Add(saved);
			trigger.Step(hooks);
			Check(!trigger.Asking() && trigger.Done() && fakes.searched.empty(), "the saved copy, opened: no question, no search");
		}
		{
			// three saves to the SAME other path: the list does not grow past the one line for that path
			Fakes fakes = madeWithSaved(Sha(20));
			ShapesTrigger trigger;
			ShapesTriggerHooks const hooks = fakes.Hooks();

			trigger.Begin(ListOf({}), ListOf({ { Sha(7), "Declined.rif" } }), {});
			trigger.Add(fresh);
			trigger.Step(hooks);
			trigger.Answer(kShapesDisclaimerDontLoad, hooks);

			size_t const before = trigger.Declined().size();

			trigger.Saved(fresh, Sha(20), saved, false);
			size_t const afterOne = trigger.Declined().size();

			trigger.Saved(fresh, Sha(21), saved, false);
			trigger.Saved(fresh, Sha(22), saved, false);
			Check(before == 2 && afterOne == 3 && trigger.Declined().size() == 3 && trigger.Declined()[1].sha256 == Sha(5) && trigger.Declined()[2].sha256 == Sha(22) && trigger.Declined()[2].name == "New-saved.rif",
				"three saves to one other path: that path's line is replaced by each, the list is two lines before, three after one save, and three after three");
		}
		{
			// a map searched (Continue) saved: the declined list gets no line
			Fakes fakes = madeWithSaved(Sha(20));
			ShapesTrigger trigger;
			ShapesTriggerHooks const hooks = fakes.Hooks();

			trigger.Begin(ListOf({}), ListOf({}), {});
			trigger.Add(fresh);
			trigger.Step(hooks);
			trigger.Answer(kShapesDisclaimerContinue, hooks);
			trigger.Saved(fresh, Sha(20), saved, true);
			Check(trigger.List().size() == 1 && trigger.Declined().empty() && !trigger.DeclinedChanged(), "a map searched, then saved: no line added to the declined list");
		}
		{
			// HOSTILE: a path never read, or a SHA-256 that is not 64 hex letters, changes nothing
			Fakes fakes = madeWithSaved(Sha(20));
			ShapesTrigger trigger;
			ShapesTriggerHooks const hooks = fakes.Hooks();

			trigger.Begin(ListOf({}), ListOf({}), {});
			trigger.Add(fresh);
			trigger.Step(hooks);
			trigger.Answer(kShapesDisclaimerDontLoad, hooks);
			trigger.Saved("C:\\nowhere.rif", Sha(20), saved, true);
			trigger.Saved(fresh, "not a sha", saved, true);
			trigger.Saved(fresh, std::string(64, 'z'), saved, true);
			trigger.Saved("", "", "", true);
			Check(trigger.Declined().size() == 1 && trigger.Declined()[0].sha256 == Sha(5), "a path never read, a short or a not-hex SHA-256, nothing at all: the declined list is as it was");
		}
	}
	{
		// A MAP FOUND AT THE START AND OPENED before it is taken: taken as opened, so it asks (not passed over as a start-up map would be)
		Fakes fakes = made();
		ShapesTrigger trigger;
		ShapesTriggerHooks const hooks = fakes.Hooks();

		trigger.Begin(ListOf({}), ListOf({}), { fresh });
		trigger.Add(fresh);
		trigger.Step(hooks);
		Check(trigger.Asking() && trigger.LeftForOpening() == 0, "New.rif found at the start and opened before its turn: it asks");

		// a map not by Rebellion that can't be scanned: nothing of it to copy, so no question; listed with why, as a failed search is
		trigger.Answer(kShapesDisclaimerDontLoad, hooks);
		trigger.Add(broken);
		trigger.Step(hooks);
		Check(!trigger.Asking() && fakes.searched.empty() && trigger.List().size() == 1 && trigger.List()[0].name == "Broken.rif" &&
			trigger.Words().find("Broken.rif: a chunk runs past its parent") != std::string::npos, "Broken.rif, unscannable: no question, listed, named with why");

		// and no answer is taken when nothing asks
		trigger.Answer(kShapesDisclaimerContinue, hooks);
		Check(fakes.searched.empty(), "an answer with no question waiting does nothing");
	}
}

// VASQUEZ'S NITs ON 5fcbb844 (Drake 2026-11-29): (1) a scan that fails for want of the editor's memory is NOT listed, so the map is scanned again when it is
// next opened (a map whose bytes can't be scanned still is listed); (2) the bytes of the map just read are let go whenever its turn ends without a question,
// and after every answer: never left held until the next read, which may be the next open
static void TheBytesAndAgain()
{
	std::string const rifs = "C:\\Games\\AvP\\avp_rifs\\";
	std::string const genshd1 = rifs + "Genshd1.RIF", mine = rifs + "Custom\\Mine.rif", same = rifs + "Custom\\Same.rif", big = rifs + "Custom\\Big.rif",
		broken = rifs + "Custom\\Broken.rif", unread = rifs + "Custom\\Unread.rif", other = rifs + "Custom\\Other.rif";
	Fakes fakes;

	fakes.maps[genshd1] = { Sha(1), "", { 2, false, "" } };
	fakes.maps[mine] = { Sha(5), "", { 3, false, "" } };
	fakes.maps[same] = { Sha(6), "", { 0, false, "" } };
	fakes.maps[big] = { Sha(7), "", { 0, false, "" } };
	fakes.maps[broken] = { Sha(9), "", { 0, false, "" } };
	fakes.maps[unread] = { "", "it isn't a plain file", { 0, false, "" } };
	fakes.maps[other] = { Sha(10), "", { 0, false, "" } };
	fakes.notRebellions = { Sha(5), Sha(6), Sha(7), Sha(9), Sha(10) };
	fakes.fresh[other] = 3;
	fakes.fresh[mine] = 3;
	fakes.fresh[same] = 0;
	fakes.fresh[big] = 4;
	fakes.shortOfMemory = { big };
	fakes.unscannable[broken] = "a chunk runs past its parent";

	ShapesTrigger trigger;
	ShapesTriggerHooks const hooks = fakes.Hooks();

	puts("The bytes let go, and a scan short of memory (Vasquez's NITs on 5fcbb844):");
	trigger.Begin(ListOf({}), ListOf({}), { genshd1, mine });
	trigger.Step(hooks);
	Check(!fakes.holding && fakes.searched.size() == 1, "Rebellion's map searched: its bytes gone with the search");
	trigger.Step(hooks);
	Check(!fakes.holding && trigger.LeftForOpening() == 1, "a map not by Rebellion found at the start, left until opened: its bytes let go at once");

	trigger.Add(same);
	trigger.Step(hooks);
	Check(!fakes.holding && !trigger.Asking() && trigger.List().size() == 2, "opened, nothing new: listed, no question, its bytes let go");

	trigger.Add(mine);
	trigger.Step(hooks);
	Check(trigger.Asking() && fakes.holding, "opened with new shapes: it asks, and its bytes stay held while it asks (Continue searches exactly those)");
	trigger.Answer(kDialogEscape, hooks);
	Check(!fakes.holding, "Escape: its bytes let go");

	trigger.Add(other);
	trigger.Step(hooks);
	trigger.Answer(kShapesDisclaimerDontLoad, hooks);
	Check(!fakes.holding && trigger.Declined().size() == 1, "Don't load: its bytes let go");

	trigger.Add(broken);
	trigger.Step(hooks);
	Check(!fakes.holding && trigger.List().size() == 3 && trigger.List()[2].name == "Broken.rif", "a map whose bytes can't be scanned: listed, as before, and its bytes let go (listed " + std::to_string(trigger.List().size()) + ", the last " + (trigger.List().empty() ? std::string("none") : trigger.List().back().name) +", held " + (fakes.holding ? "yes" : "no") + ")");

	// (1) SHORT OF MEMORY: named, not listed, not known, so the next open scans it again (and asks, if the memory is there then)
	trigger.Add(big);
	trigger.Step(hooks);
	Check(!fakes.holding && !trigger.Asking() && trigger.List().size() == 3 && trigger.Declined().size() == 1,
		"Big.rif, scanned short of memory: no question, on neither list, its bytes let go");
	Check(trigger.Words().find("Big.rif: there is not the memory to scan it in the editor (it is scanned again when next opened)") != std::string::npos,
		"... and named, saying it is scanned again when next opened");

	fakes.shortOfMemory.clear();
	trigger.Add(big);
	trigger.Step(hooks);
	Check(trigger.Asking() && trigger.AskedFile() == "Big.rif" && trigger.AskedNew() == 4, "opened again with the memory there: scanned again, and it asks (4 new shapes): asks " + std::string(trigger.Asking() ? "yes " : "no ") + trigger.AskedFile() + " " + std::to_string(trigger.AskedNew()) + "; " + trigger.Words());
	trigger.Answer(kShapesDisclaimerContinue, hooks);
	Check(!fakes.holding && fakes.searched.back() == big && trigger.List().size() == 4, "Continue: searched and listed, its bytes gone with the search");

	// a map that can't be read holds nothing; the turn still ends with a let-go (harmless)
	size_t const letGoesBefore = fakes.letGoes;

	trigger.Add(unread);
	trigger.Step(hooks);
	Check(!fakes.holding && fakes.letGoes == letGoesBefore + 1 && trigger.Done(), "an unreadable map: nothing held, the turn over");
}

int main()
{
	TheNewMaps();
	NothingNew();
	TheListsMost();
	TheWordsAndNames();
	TheLevelsOpenedLater();
	TheDisclaimer();
	TheBytesAndAgain();

	printf("checks %d; failed %d\n", checksRun, checksFailed);
	return checksFailed ? 1 : 0;
}
