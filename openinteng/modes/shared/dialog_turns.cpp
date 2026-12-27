// See dialog_turns.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "dialog_turns.h"

#include <stddef.h>

namespace host
{
	// (after 2^32 windows the count comes round: 0 is passed over, as it is the number of a window that was refused)
	uint32_t DialogTurns::NextNumber()
	{
		if (++lastNumber == 0)
		{
			++lastNumber;
		}

		return lastNumber;
	}

	uint32_t DialogTurns::Ask(DialogHolder holder, std::function<void()> const &put, std::string const &words)
	{
		size_t const which = (size_t)holder;

		// its holder is free: put up at once
		if (open[which] == 0)
		{
			uint32_t const number = NextNumber();

			open[which] = number;

			if (put)
			{
				put();
			}

			return number;
		}

		// its holder is busy: it waits, unless the wait is full
		if (waiting.size() >= kDialogTurnsMost)
		{
			if (refusedCount == 0)
			{
				refused = words;   // the first is the one said; the others are counted
			}

			refusedCount++;
			return 0;
		}

		Asked const asked = { NextNumber(), holder, put };

		if (answering > 0 && frontAt <= waiting.size())
		{
			// asked for by the answer that is running: after what that answer asked for before, before what waited already
			waiting.insert(waiting.begin() + (std::ptrdiff_t)frontAt, asked);
			frontAt++;
		}
		else
		{
			waiting.push_back(asked);
		}

		return asked.number;
	}

	void DialogTurns::Answered(DialogHolder holder, std::function<void()> const &answer)
	{
		open[(size_t)holder] = 0;

		if (answer)
		{
			// (an answer that runs inside another answer starts its own front, and gives the outer one's back after)
			size_t const outerFront = frontAt;

			answering++;
			frontAt = 0;
			answer();
			answering--;
			frontAt = answering > 0 ? (outerFront <= waiting.size() ? outerFront : waiting.size()) : 0;
		}

		PutTheNext();
	}

	bool DialogTurns::LetGo(DialogHolder holder, uint32_t number)
	{
		if (number == 0)
		{
			return false;
		}

		// the open one: its holder is free, and the next goes up
		if (open[(size_t)holder] == number)
		{
			open[(size_t)holder] = 0;
			PutTheNext();
			return true;
		}

		// a waiting one: it leaves the wait. One that the running answer asked for stood before the place the answer's next window goes: that place moves up with it
		for (size_t i = 0; i < waiting.size(); i++)
		{
			if (waiting[i].number == number && waiting[i].holder == holder)
			{
				waiting.erase(waiting.begin() + (std::ptrdiff_t)i);

				if (answering > 0 && i < frontAt)
				{
					frontAt--;
				}

				return true;
			}
		}

		return false;
	}

	uint32_t DialogTurns::Open(DialogHolder holder) const
	{
		return open[(size_t)holder];
	}

	bool DialogTurns::IsMine(uint32_t number) const
	{
		if (number == 0)
		{
			return false;
		}

		if (open[0] == number || open[1] == number)
		{
			return true;
		}

		for (Asked const &asked : waiting)
		{
			if (asked.number == number)
			{
				return true;
			}
		}

		return false;
	}

	size_t DialogTurns::Waiting() const
	{
		return waiting.size();
	}

	bool DialogTurns::Busy() const
	{
		return open[0] != 0 || open[1] != 0 || !waiting.empty();
	}

	bool DialogTurns::TakeRefused(std::string *words, size_t *howMany)
	{
		if (refusedCount == 0)
		{
			return false;
		}

		if (words)
		{
			*words = refused;
		}

		if (howMany)
		{
			*howMany = refusedCount;
		}

		refused.clear();
		refusedCount = 0;
		return true;
	}

	// The waiting windows whose holder is free are put up, in their order: the first for each holder. A window put up may itself ask for another (it then waits, or
	// goes up, by the same rule), so the wait is looked through again from its start after each one
	void DialogTurns::PutTheNext()
	{
		bool put = true;

		while (put)
		{
			put = false;

			for (size_t i = 0; i < waiting.size(); i++)
			{
				size_t const which = (size_t)waiting[i].holder;

				if (open[which] != 0)
				{
					continue;
				}

				Asked const next = waiting[i];

				waiting.erase(waiting.begin() + (std::ptrdiff_t)i);
				open[which] = next.number;

				// (put up while an answer runs, from before the place that answer's next window goes: the place moves up with it)
				if (answering > 0 && i < frontAt)
				{
					frontAt--;
				}

				if (next.put)
				{
					next.put();
				}

				put = true;
				break;
			}
		}
	}
}
