// The test of whose turn it is among the editor's windows (openinteng/modes/shared/dialog_turns.h). Written 2026-12-26 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT TESTS: every window's answer is given exactly once, by the person.
// - a window asked for while one of its kind is open WAITS: the open one stays, its answer is not run, and the new one is put up only after it;
// - a box and a list are two holders: each is put up at once while only the other is open;
// - the order: windows wait in the order asked; what an ANSWER asks for goes first, in the order asked, before the windows that waited already;
// - a window is "mine" from the asking to its answer, open or waiting;
// - the wait holds 16; one more is refused with number 0, never put up, and its words are told once; the turns work on after it;
// - a window closed with no answer owed lets the next one up;
// - while any window is open or waits, the turns are busy (a level must not go then).
// HOW: the windows are stand-ins that write their name in a list when they are put up and when their answer runs.

#include <stdio.h>

#include <string>
#include <vector>

#include "dialog_turns.h"

using namespace host;

static int checks = 0, failures = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
	checks++;
	failures += good ? 0 : 1;
}

static std::vector<std::string> said;   // what happened, in order: "put X", "answer X"

static std::function<void()> Put(std::string const &name)
{
	return [name]() { said.push_back("put " + name); };
}

static std::function<void()> Answer(std::string const &name)
{
	return [name]() { said.push_back("answer " + name); };
}

static std::string Said()
{
	std::string all;

	for (std::string const &one : said)
	{
		all += (all.empty() ? "" : ", ") + one;
	}

	return all;
}

static bool SaidIs(std::vector<std::string> const &wanted)
{
	return said == wanted;
}

int main()
{
	puts("1. a question, then a message asked for while it is up");
	{
		DialogTurns turns;
		said.clear();

		uint32_t const question = turns.Ask(DialogHolder::Box, Put("question"), "Save changes?");
		uint32_t const message = turns.Ask(DialogHolder::Box, Put("message"), "a message");

		Check(question != 0 && message != 0 && question != message, "each has a number of its own, neither 0");
		Check(SaidIs({ "put question" }), "the question is up and the message is NOT put up over it (" + Said() + ")");
		Check(turns.Open(DialogHolder::Box) == question && turns.Waiting() == 1, "the question is the open box, and one window waits");
		Check(turns.IsMine(question) && turns.IsMine(message) && !turns.IsMine(0) && !turns.IsMine(message + 1000), "both are asked and not yet answered: the open one and the waiting one");

		turns.Answered(DialogHolder::Box, Answer("question"));
		Check(SaidIs({ "put question", "answer question", "put message" }), "the question's answer runs once, and only then is the message put up (" + Said() + ")");
		Check(turns.Open(DialogHolder::Box) == message && turns.Waiting() == 0 && !turns.IsMine(question) && turns.IsMine(message), "the message is the open box; the question is answered and no one's any more");

		turns.Answered(DialogHolder::Box, Answer("message"));
		Check(SaidIs({ "put question", "answer question", "put message", "answer message" }), "the message's answer runs once; the question's was not run again (" + Said() + ")");
		Check(turns.Open(DialogHolder::Box) == 0 && !turns.Busy(), "no window open, none waiting");
	}

	puts("2. a box and a list are two holders");
	{
		DialogTurns turns;
		said.clear();

		uint32_t const list = turns.Ask(DialogHolder::List, Put("list"), "a list");
		uint32_t const box = turns.Ask(DialogHolder::Box, Put("box"), "a box");
		Check(SaidIs({ "put list", "put box" }) && turns.Open(DialogHolder::List) == list && turns.Open(DialogHolder::Box) == box && turns.Waiting() == 0,
			"a box asked for while only a list is open is put up at once: both are open (" + Said() + ")");

		uint32_t const list2 = turns.Ask(DialogHolder::List, Put("list2"), "a second list");
		uint32_t const box2 = turns.Ask(DialogHolder::Box, Put("box2"), "a second box");
		Check(SaidIs({ "put list", "put box" }) && turns.Waiting() == 2 && turns.IsMine(list2) && turns.IsMine(box2), "a second list and a second box both wait (" + Said() + ")");

		turns.Answered(DialogHolder::Box, Answer("box"));
		Check(SaidIs({ "put list", "put box", "answer box", "put box2" }) && turns.Open(DialogHolder::List) == list, "the box answered: the second box goes up; the list is as it was, and the second list still waits (" + Said() + ")");

		turns.Closed(DialogHolder::List);
		Check(SaidIs({ "put list", "put box", "answer box", "put box2", "put list2" }) && turns.Open(DialogHolder::List) == list2 && turns.Waiting() == 0,
			"the list closed with no answer owed: the second list goes up, and no answer was run for the first (" + Said() + ")");
	}

	puts("3. what an answer asks for goes first");
	{
		DialogTurns turns;
		said.clear();

		turns.Ask(DialogHolder::Box, Put("first"), "first");
		turns.Ask(DialogHolder::Box, Put("V"), "V");   // waits

		// the first window's answer asks for two more
		turns.Answered(DialogHolder::Box, [&turns]()
		{
			said.push_back("answer first");
			turns.Ask(DialogHolder::Box, Put("W1"), "W1");
			turns.Ask(DialogHolder::Box, Put("W2"), "W2");
		});
		Check(SaidIs({ "put first", "answer first", "put W1" }) && turns.Waiting() == 2, "the first window the answer asks for is put up at once: no box was open while the answer ran (" + Said() + ")");

		turns.Answered(DialogHolder::Box, Answer("W1"));
		turns.Answered(DialogHolder::Box, Answer("W2"));
		turns.Answered(DialogHolder::Box, Answer("V"));
		Check(SaidIs({ "put first", "answer first", "put W1", "answer W1", "put W2", "answer W2", "put V", "answer V" }),
			"shown W1, W2, then V: the answer's own windows before the one that waited already (" + Said() + ")");
		Check(!turns.Busy(), "and nothing is left");
	}

	puts("4. the wait holds sixteen");
	{
		DialogTurns turns;
		said.clear();

		uint32_t const open = turns.Ask(DialogHolder::Box, Put("open"), "the open one");
		size_t taken = 0;

		for (int i = 0; i < 16; i++)
		{
			taken += turns.Ask(DialogHolder::Box, Put("waits"), "one that waits") != 0 ? 1 : 0;
		}

		Check(open != 0 && taken == 16 && turns.Waiting() == 16 && SaidIs({ "put open" }), "sixteen windows wait behind the open one, none put up");

		std::string words;
		uint32_t const seventeenth = turns.Ask(DialogHolder::Box, Put("refused"), "the seventeenth");
		Check(seventeenth == 0 && turns.Waiting() == 16 && !turns.IsMine(seventeenth), "a seventeenth is refused: its number is 0 and it does not wait");
		Check(turns.TakeRefused(&words) && words == "the seventeenth" && !turns.TakeRefused(&words), "its words are told, once");

		for (int i = 0; i < 17; i++)
		{
			turns.Answered(DialogHolder::Box, nullptr);
		}

		size_t refusedPut = 0, put = 0;

		for (std::string const &one : said)
		{
			refusedPut += one == "put refused" ? 1 : 0;
			put += one == "put waits" ? 1 : 0;
		}

		Check(put == 16 && refusedPut == 0 && !turns.Busy(), "the sixteen were each put up in their turn; the refused one never was; nothing is left");
		Check(turns.Ask(DialogHolder::Box, Put("after"), "after") != 0 && turns.Open(DialogHolder::Box) != 0, "and the turns work on after it");
	}

	puts("5. busy while anything is open or waits");
	{
		DialogTurns turns;
		said.clear();

		Check(!turns.Busy(), "nothing asked: not busy");
		turns.Ask(DialogHolder::List, Put("list"), "a list");
		Check(turns.Busy(), "a list open: busy");
		turns.Ask(DialogHolder::List, Put("list2"), "a second list");
		turns.Closed(DialogHolder::List);
		Check(turns.Busy() && turns.Waiting() == 0, "the waiting one is up now: still busy");
		turns.Answered(DialogHolder::List, nullptr);
		Check(!turns.Busy(), "answered: not busy");
	}

	printf("%d checks, %d failed\n", checks, failures);
	return failures == 0 ? 0 : 1;
}
