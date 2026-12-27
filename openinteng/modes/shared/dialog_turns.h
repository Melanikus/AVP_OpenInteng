// dialog_turns.h: WHOSE TURN IT IS among the windows the editor asks for. Written 2026-12-26 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code". Pure: no game header, no drawing; tests/host_dialog_turns_test.cpp runs every row of it.
//
// THE RULE: every window's answer is given exactly once, by the person. The editor shows one box at a time (a message, a question, a text window or a form) and
// one list. A window asked for while its kind of window is open WAITS, and is put up when the open one has been answered. Nothing is ever put up over an open
// window of its own kind, so no answer is ever dropped, and no answer is ever made up for the person.
// - A box and a list are two holders: a box asked for while only a list is open is put up at once, and so the other way round (the file picker asks over its list).
// - THE ORDER. Windows wait in the order they were asked for. When a window is answered its answer runs with its holder free, so the first window that answer
//   asks for is put up at once; any more it asks for go to the FRONT of the wait, in the order asked, before the windows that waited already: what one answer
//   starts is one conversation, and is not cut in two by an older wait.
// - LET GO. Only the asker of a window lets it go, by the number it was given: no caller takes away "the open window", which may be another's.
// - THE BOUND. At most kDialogTurnsMost windows wait. One more is refused: it is not kept, its number is 0, and its words are held for the caller to say.
//   Whoever keeps a mark that says "my question is up" sets it only when the number is not 0.
// This holds no window: the layer that draws them (dialogs.cpp) gives each window as a function that puts it up, and each answer as a function that runs it.
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <functional>
#include <string>
#include <vector>

namespace host
{
	size_t const kDialogTurnsMost = 16;

	enum class DialogHolder
	{
		Box,    // the one box: a message, a question, a text window or a form
		List,   // the one list
	};

	class DialogTurns
	{
	public:
		// A window is asked for. put puts it up: called at once when its holder is free, else when its turn comes (so it must hold all it needs by value). words name
		// the window in a refusal. Gives the window's number, never 0 and never given twice; or 0 when it was refused (the wait is full): then put is never called
		uint32_t Ask(DialogHolder holder, std::function<void()> const &put, std::string const &words);

		// The open window of this holder has been answered. answer runs the person's answer (the layer has closed the window already); it is called once, with the
		// holder free. Then the waiting windows whose holder is free are put up, in their order
		void Answered(DialogHolder holder, std::function<void()> const &answer);

		// A window is LET GO BY ITS OWN ASKER, by its holder and its number: it owes no answer (a list its asker answers in its own way). The open one: the layer has
		// closed it already, and the waiting windows whose holder is free are put up. A waiting one: it leaves the wait and is never put up. False, and nothing
		// changes, for 0, for a number that is not open or waiting (answered already, let go already, never given), and for a window of the other holder
		bool LetGo(DialogHolder holder, uint32_t number);

		// The number of the holder's open window; 0: none
		uint32_t Open(DialogHolder holder) const;

		// Whether this window is open or waiting: asked and not yet answered. False for 0
		bool IsMine(uint32_t number) const;

		// How many windows wait
		size_t Waiting() const;

		// Whether any window is open or waits: a level must not go while one does (a waiting window was asked for on the level open then)
		bool Busy() const;

		// The windows refused since this was last asked, once: the words of the FIRST of them, and how many there were (howMany may be null); false: none
		bool TakeRefused(std::string *words, size_t *howMany = nullptr);

	private:
		struct Asked
		{
			uint32_t number;
			DialogHolder holder;
			std::function<void()> put;
		};

		void PutTheNext();

		std::vector<Asked> waiting;
		uint32_t open[2] = { 0, 0 };
		uint32_t NextNumber();    // the next window's number: never 0, which means "refused"

		uint32_t lastNumber = 0;
		int answering = 0;        // inside an answer: how deep
		size_t frontAt = 0;       // where the next window asked for by the running answer goes in the wait
		std::string refused;      // the words of the first window refused since TakeRefused was last asked
		size_t refusedCount = 0;  // how many were refused since then
	};
}
