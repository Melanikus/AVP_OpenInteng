// The test of the table of what each screen holds of the open level (openinteng/engine/core/level_holders.h). Written 2026-12-27 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT TESTS:
// - nothing held: the close lists nothing, a reopen waits on nothing, and the question's words are today's;
// - the close lists the rows that hold work, in the table's order, with their words; it leaves out a row that asks itself and a row that only holds the
//   level (no write); a row that only tells is listed;
// - a reopen waits on the first row that holds anything, work or not;
// - the words: "Not written yet:", a line for each thing held in order, the level's own line last and only when its bytes changed, then the answers;
// - Yes goes by what holds at the answer, taken again (a row that began to hold while the question was up is written, one let go of is not);
// - Yes: each write once, in the table's order, the next only after the one before has called back (a write may wait for its own question); a row that
//   holds nothing any more by its turn is passed by, a row that only tells is never written; the first refusal stops the chain with its words; done comes
//   exactly once, also when a write calls back twice; the rows are the chain's own copies, so the caller's table may be gone before a callback comes.
// HOW: rows made of counters and stand-in writes that keep their callback, to call it when the test says.

#include <stdio.h>

#include <memory>
#include <string>
#include <vector>

#include "level_holders.h"

using namespace host;

static int checks = 0, failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

// One stand-in holder: whether it holds, its words, how often it was written, and the callback of its last write (kept, to be called when the test says)
struct StandIn
{
	bool holds = false;
	std::string words;
	int written = 0;
	LevelHolderDone then;
};

static LevelHolder Row(char const *who, std::shared_ptr<StandIn> const &s, bool canWrite = true, bool tellsOnly = false, bool asksItself = false)
{
	LevelHolder row;

	row.who = who;
	row.holds = [s](std::string *what)
	{
		if (what)
		{
			*what = s->words;
		}

		return s->holds;
	};

	if (canWrite)
	{
		row.write = [s](LevelHolderDone const &then)
		{
			s->written++;
			s->then = then;
		};
	}

	row.tellsOnly = tellsOnly;
	row.asksItself = asksItself;
	return row;
}

// A kept callback called, when there is one (none: the write was never asked for, which the checks say)
static void CallBack(std::shared_ptr<StandIn> const &s, bool ok, std::string const &words)
{
	if (s->then)
	{
		LevelHolderDone const then = s->then;

		then(ok, words);
	}
}

static std::shared_ptr<StandIn> Holding(std::string const &words)
{
	std::shared_ptr<StandIn> const s = std::make_shared<StandIn>();

	s->holds = true;
	s->words = words;
	return s;
}

static std::string WhatOf(std::vector<LevelHeld> const &held)
{
	std::string all;

	for (LevelHeld const &one : held)
	{
		all += (all.empty() ? "" : "; ") + std::to_string((unsigned long long)one.row) + " " + one.what;
	}

	return all;
}

int main()
{
	setvbuf(stdout, NULL, _IONBF, 0);

	puts("1. nothing held");
	{
		std::shared_ptr<StandIn> const flight = std::make_shared<StandIn>(), track = std::make_shared<StandIn>();
		std::vector<LevelHolder> const rows = { Row("flight", flight), Row("track", track) };
		std::string who, what;

		Check(LevelHolders_Unwritten(rows).empty(), "the close lists nothing");
		Check(!LevelHolders_First(rows, &who, &what), "a reopen waits on nothing");
		Check(LevelHolders_Words(LevelHolders_Unwritten(rows), true, "Save changes?", "ANSWERS") == "Save changes?", "the question is today's, word for word");
		Check(LevelHolders_Unwritten({}).empty() && !LevelHolders_First({}, &who, &what), "an empty table holds nothing");
	}

	puts("2. what the close lists");
	{
		std::shared_ptr<StandIn> const shape = Holding("cut pieces"), flight = Holding("the place of the object you are flying"), run = Holding("a plot is being worked out"),
			track = Holding("the track you are editing"), draft = Holding("the stars added on Sky Map are not kept"), idle = std::make_shared<StandIn>();
		std::vector<LevelHolder> const rows = { Row("Shape Mode", shape, true, false, true), Row("flight", flight), Row("a plot", run, false), Row("idle", idle),
			Row("track", track), Row("Sky Map's draft", draft, false, true) };
		std::vector<LevelHeld> const held = LevelHolders_Unwritten(rows);

		Check(WhatOf(held) == "1 the place of the object you are flying; 4 the track you are editing; 5 the stars added on Sky Map are not kept",
			"the rows that hold work, in the table's order, with their words; the row that asks itself, the run and the idle row left out (" + WhatOf(held) + ")");

		std::string who, what;

		Check(LevelHolders_First(rows, &who, &what) && who == "Shape Mode" && what == "cut pieces", "a reopen waits on the first that holds anything (" + who + ": " + what + ")");

		shape->holds = false;
		flight->holds = false;
		Check(LevelHolders_First(rows, &who, &what) && who == "a plot" && what == "a plot is being worked out", "a row with no write holds the level too (" + who + ")");

		std::shared_ptr<StandIn> const unnamed = Holding("");

		Check(WhatOf(LevelHolders_Unwritten({ Row("Adjacent Modules", unnamed) })) == "0 Adjacent Modules", "a row that gives no words is listed by its name");
	}

	puts("3. the question's words");
	{
		std::vector<LevelHeld> const held = { { 1, "the place of the object you are flying" }, { 4, "the track you are editing" } };

		Check(LevelHolders_Words(held, true, "Save changes?", "Yes writes and saves.") ==
			"Not written yet:\n- the place of the object you are flying\n- the track you are editing\n- the changes to the level since it was last saved\nYes writes and saves.",
			"each thing held on its line, in order, the level's own line last, then the answers");
		Check(LevelHolders_Words(held, false, "Save changes?", "A.") == "Not written yet:\n- the place of the object you are flying\n- the track you are editing\nA.",
			"no line for the level when its bytes did not change");
	}

	puts("4. Yes: the writes in order, each after the one before has called back");
	{
		std::shared_ptr<StandIn> const flight = Holding("flight"), gravity = Holding("gravity"), track = Holding("track");
		std::vector<LevelHolder> rows = { Row("flight", flight), Row("gravity", gravity), Row("track", track) };
		std::vector<LevelHeld> const held = LevelHolders_Unwritten(rows);
		int dones = 0;
		bool doneOk = false;

		// (each callback's parameters are written const first: Snyk Code cannot read "std::string const &" in such a [&] lambda handed to a call, and leaves the whole file out)
		LevelHolders_WriteAll(rows, held, [&](bool ok, const std::string &words) { dones++; doneOk = ok; });
		rows.clear();   // the caller's table is gone: the chain has its own copies

		Check(flight->written == 1 && gravity->written == 0 && track->written == 0 && dones == 0, "the first is written; the second waits for its callback");
		CallBack(flight, true, "");
		Check(gravity->written == 1 && track->written == 0 && dones == 0, "then the second");
		{
			// the first write calls back AGAIN while the second waits: the chain does not move on twice (two writes would be under way at once)
			std::shared_ptr<StandIn> const firstAgain = std::make_shared<StandIn>();

			firstAgain->then = flight->then;
			CallBack(firstAgain, true, "");
		}
		Check(gravity->written == 1 && track->written == 0 && dones == 0, "a callback called twice moves the chain on once: the third waits still");
		gravity->holds = false;   // (already written: it holds no more)
		CallBack(gravity, true, "");
		Check(track->written == 1 && dones == 0, "then the third");
		CallBack(track, true, "");
		Check(dones == 1 && doneOk && flight->written == 1 && gravity->written == 1 && track->written == 1, "done once, all written, each once");
		CallBack(track, true, "");
		CallBack(flight, true, "");
		Check(dones == 1 && track->written == 1, "a callback called again changes nothing");
	}

	puts("5. the first refusal stops the chain");
	{
		std::shared_ptr<StandIn> const flight = Holding("flight"), track = Holding("track"), adjacent = Holding("adjacent");
		std::vector<LevelHolder> const rows = { Row("flight", flight), Row("track", track), Row("adjacent", adjacent) };
		int dones = 0;
		bool doneOk = true;
		std::string doneWords;

		LevelHolders_WriteAll(rows, LevelHolders_Unwritten(rows), [&](bool ok, const std::string &words) { dones++; doneOk = ok; doneWords = words; });
		CallBack(flight, true, "");
		CallBack(track, false, "Stop Track Edit: the track could not be written, the editing goes on");
		Check(dones == 1 && !doneOk && doneWords == "Stop Track Edit: the track could not be written, the editing goes on" && adjacent->written == 0,
			"done once, refused with the track's words, and the third is never written");
		CallBack(track, true, "");
		Check(dones == 1 && adjacent->written == 0, "the refused write calling back again changes nothing");
	}

	puts("6. passed by: a row that holds no more by its turn, a row that only tells");
	{
		std::shared_ptr<StandIn> const flight = Holding("flight"), draft = Holding("draft"), track = Holding("track");
		std::vector<LevelHolder> const rows = { Row("flight", flight), Row("draft", draft, false, true), Row("track", track) };
		std::vector<LevelHeld> const held = LevelHolders_Unwritten(rows);
		int dones = 0;
		bool doneOk = false;

		Check(held.size() == 3, "the three are listed (the draft only tells)");
		LevelHolders_WriteAll(rows, held, [&](bool ok, const std::string &words) { dones++; doneOk = ok; });
		track->holds = false;   // the flight's write ended the track as well, say
		CallBack(flight, true, "");
		Check(track->written == 0 && draft->written == 0 && dones == 1 && doneOk, "the track, holding no more, and the draft are passed by; done once, ok");
	}

	puts("7. a write that calls back at once, and nothing held");
	{
		std::shared_ptr<StandIn> const a = Holding("a"), b = Holding("b");
		std::vector<LevelHolder> rows = { Row("a", a), Row("b", b) };
		int dones = 0;

		rows[0].write = [a](LevelHolderDone const &then) { a->written++; then(true, ""); };
		rows[1].write = [b](LevelHolderDone const &then) { b->written++; then(true, ""); };
		LevelHolders_WriteAll(rows, LevelHolders_Unwritten(rows), [&](bool ok, const std::string &words) { dones++; });
		Check(a->written == 1 && b->written == 1 && dones == 1, "writes that call back at once run in order, done once");

		dones = 0;
		std::vector<LevelHeld> const nothingHeld;

		LevelHolders_WriteAll(rows, nothingHeld, [&](bool ok, const std::string &words) { dones += ok ? 1 : 100; });
		Check(dones == 1, "nothing held: done at once, ok");

		dones = 0;
		std::vector<LevelHeld> const noSuchRow = { { 7, "no such row" } };

		LevelHolders_WriteAll(rows, noSuchRow, [&](bool ok, const std::string &words) { dones += ok ? 1 : 100; });
		Check(dones == 1 && a->written == 1 && b->written == 1, "a place that is no row is passed by");
	}

	puts("8. Yes goes by what holds at the answer (LevelHolders_WriteWhatHolds)");
	{
		// at the ask, the flight held and Gravity did not; while the question was up an object began to fall, and the flight was let go of
		std::shared_ptr<StandIn> const flight = Holding("flight"), gravity = std::make_shared<StandIn>(), track = Holding("track");
		std::vector<LevelHolder> const rows = { Row("flight", flight), Row("gravity", gravity), Row("track", track) };
		std::vector<LevelHeld> const atTheAsk = LevelHolders_Unwritten(rows);
		int dones = 0;

		Check(WhatOf(atTheAsk) == "0 flight; 2 track", "at the ask: the flight and the track hold, Gravity not yet (" + WhatOf(atTheAsk) + ")");

		gravity->holds = true;
		gravity->words = "gravity";
		flight->holds = false;
		LevelHolders_WriteWhatHolds(rows, [&](bool ok, const std::string &words) { dones += ok ? 1 : 100; });

		Check(flight->written == 0 && gravity->written == 1 && track->written == 0, "at the answer: Gravity, which began to hold under the question, is written first; the flight, let go of, is not");
		CallBack(gravity, true, "");
		Check(track->written == 1 && dones == 0, "then the track");
		CallBack(track, true, "");
		Check(dones == 1, "and done once, ok");
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
