// level_holders.cpp: see level_holders.h. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "level_holders.h"

#include <memory>

namespace host
{
	namespace
	{
		// The rows a Yes writes, as they were given, and how far the writing has come
		struct Chain
		{
			std::vector<LevelHolder> rows;
			std::vector<LevelHeld> held;
			LevelHolderDone done;
			size_t next = 0;
			bool ended = false;
		};

		void End(std::shared_ptr<Chain> const &chain, bool ok, std::string const &words)
		{
			if (chain->ended)
			{
				return;
			}

			chain->ended = true;

			if (chain->done)
			{
				chain->done(ok, words);
			}
		}

		// The next held row that still holds and has something to write; the chain ends when there is none
		void WriteTheNext(std::shared_ptr<Chain> const &chain)
		{
			while (!chain->ended && chain->next < chain->held.size())
			{
				LevelHeld const &one = chain->held[chain->next++];

				if (one.row >= chain->rows.size())
				{
					continue;   // (a place that is no row of the table: nothing to write)
				}

				LevelHolder const &row = chain->rows[one.row];
				std::string what;

				if (row.tellsOnly || !row.write || !row.holds || !row.holds(&what))
				{
					continue;   // only tells, cannot write, or holds nothing any more
				}

				// its callback is taken once; the chain goes on from it, never from here (the write may wait for its own question)
				std::shared_ptr<bool> const called = std::make_shared<bool>(false);

				row.write([chain, called](bool ok, std::string const &words)
				{
					if (*called)
					{
						return;
					}

					*called = true;

					if (!ok)
					{
						End(chain, false, words);
						return;
					}

					WriteTheNext(chain);
				});

				return;
			}

			End(chain, true, std::string());
		}
	}

	std::vector<LevelHeld> LevelHolders_Unwritten(std::vector<LevelHolder> const &rows)
	{
		std::vector<LevelHeld> held;

		for (size_t i = 0; i < rows.size(); i++)
		{
			LevelHolder const &row = rows[i];
			std::string what;

			if (row.asksItself || !row.holds || (!row.write && !row.tellsOnly) || !row.holds(&what))
			{
				continue;
			}

			held.push_back({ i, what.empty() ? std::string(row.who ? row.who : "") : what });
		}

		return held;
	}

	bool LevelHolders_First(std::vector<LevelHolder> const &rows, std::string *who, std::string *what)
	{
		for (LevelHolder const &row : rows)
		{
			std::string words;

			if (row.holds && row.holds(&words))
			{
				if (who)
				{
					*who = row.who ? row.who : "";
				}

				if (what)
				{
					*what = words.empty() ? std::string(row.who ? row.who : "") : words;
				}

				return true;
			}
		}

		return false;
	}

	std::string LevelHolders_Words(std::vector<LevelHeld> const &held, bool levelChanged, std::string const &plain, std::string const &answers)
	{
		if (held.empty())
		{
			return plain;
		}

		std::string words = "Not written yet:\n";

		for (LevelHeld const &one : held)
		{
			words += "- " + one.what + "\n";
		}

		if (levelChanged)
		{
			words += "- the changes to the level since it was last saved\n";
		}

		return words + answers;
	}

	void LevelHolders_WriteWhatHolds(std::vector<LevelHolder> const &rows, LevelHolderDone const &done)
	{
		LevelHolders_WriteAll(rows, LevelHolders_Unwritten(rows), done);
	}

	void LevelHolders_WriteAll(std::vector<LevelHolder> const &rows, std::vector<LevelHeld> const &held, LevelHolderDone const &done)
	{
		std::shared_ptr<Chain> const chain = std::make_shared<Chain>();

		chain->rows = rows;
		chain->held = held;
		chain->done = done;
		WriteTheNext(chain);
	}
}
