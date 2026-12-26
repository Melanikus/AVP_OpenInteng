// See dialog_turns.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "dialog_turns.h"

namespace host
{
	uint32_t DialogTurns::Ask(DialogHolder holder, std::function<void()> const &put, std::string const &)
	{
		// as the layer did it until now: every window asked for is put up at once, over whatever is open
		uint32_t const number = ++lastNumber;

		open[(size_t)holder] = number;

		if (put)
		{
			put();
		}

		return number;
	}

	void DialogTurns::Answered(DialogHolder holder, std::function<void()> const &answer)
	{
		open[(size_t)holder] = 0;

		if (answer)
		{
			answer();
		}
	}

	void DialogTurns::Closed(DialogHolder holder)
	{
		open[(size_t)holder] = 0;
	}

	uint32_t DialogTurns::Open(DialogHolder holder) const
	{
		return open[(size_t)holder];
	}

	bool DialogTurns::IsMine(uint32_t number) const
	{
		return number != 0 && (open[0] == number || open[1] == number);
	}

	size_t DialogTurns::Waiting() const
	{
		return waiting.size();
	}

	bool DialogTurns::Busy() const
	{
		return open[0] != 0 || open[1] != 0 || !waiting.empty();
	}

	bool DialogTurns::TakeRefused(std::string *words)
	{
		if (!refusedWaits)
		{
			return false;
		}

		if (words)
		{
			*words = refused;
		}

		refused.clear();
		refusedWaits = false;
		return true;
	}

	void DialogTurns::PutTheNext()
	{
	}
}
