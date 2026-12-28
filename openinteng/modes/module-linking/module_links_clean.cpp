// module_links_clean.cpp: FUN_004c90c0, the links that name no module taken out at Module Linking's start (module_links_clean.h says what inteng does).
// Written 2026-11-16 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "module_links_clean.h"

#include <new>
#include <string.h>
#include <set>
#include <stdexcept>

#include "level_chunks.h"
#include "level_file.h"
#include "object_edit.h"

namespace host
{
	bool ModuleLinks_DropDangling(std::vector<LinkItem> *items, std::function<bool(int32_t)> const &isModule, size_t *dropped)
	{
		if (dropped)
		{
			*dropped = 0;
		}

		if (!items || !isModule)
		{
			return false;
		}

		// ONE WALK OF THE LIST. inteng lowers every branch_no above the number kept so far, in the whole array, each time an item is dropped (0x4c9244-0x4c925e); what that comes to is: an
		// item's branch_no, a place in the list, becomes the number of items KEPT among the places up to it (a branch number that names a dropped place falls back to the last kept
		// one before it; one past the end is held to the number kept, 0x4c928e-0x4c92a2; zero or less stays as it is). So the kept items are counted once, and each branch_no is
		// read from that count. The list is packed where it stands: a kept item goes to a slot at or before its own, and its number is read from the count, never from another item.
		std::vector<LinkItem> &a = *items;
		size_t const count = a.size();

		if (count >= 0x7fffffffu)
		{
			throw std::length_error("a list of links this long");
		}

		std::vector<uint32_t> keptUpTo(count + 1, 0);   // keptUpTo[p]: the items kept among places 1 to p (whether item i is kept: keptUpTo[i + 1] != keptUpTo[i])

		for (size_t i = 0; i < count; i++)
		{
			keptUpTo[i + 1] = keptUpTo[i] + (isModule(a[i].objectIndex) ? 1u : 0u);
		}

		size_t const kept = keptUpTo[count];
		size_t const gone = count - kept;
		bool changed = gone > 0;

		for (size_t i = 0; i < count; i++)
		{
			if (keptUpTo[i + 1] == keptUpTo[i])
			{
				continue;   // 0x4c9244-0x4c925e: dropped
			}

			LinkItem item = a[i];   // 0x4c92c8-0x4c92df: packed down to the next free slot

			if (item.branchNo > 0)
			{
				size_t const place = (size_t)item.branchNo;

				if (place > count)
				{
					changed = true;   // held to the number kept (0x4c928e-0x4c92a2)
				}

				item.branchNo = place > count ? (int32_t)kept : (int32_t)keptUpTo[place];
			}

			a[keptUpTo[i]] = item;
		}

		a.resize(kept);   // 0x4c92ab-0x4c92f5: the count, or none kept: the VMDARRAY goes

		if (dropped)
		{
			*dropped = gone;
		}

		return changed;
	}

	bool ModuleLinks_CleanLevel(OpenLevelFile *open, ModuleLinksCleaned *done, std::string *why)
	{
		ModuleLinksCleaned ignored;
		std::string ignoredWhy;

		done = done ? done : &ignored;
		why = why ? why : &ignoredWhy;
		*done = ModuleLinksCleaned();

		if (!open || !open->Level())
		{
			*why = "no level is open";
			return false;
		}

		// What is made for each module that changed: the edit (a list to write) or the module to take the links of altogether (every link named no module), and how many links were taken out.
		// A module is counted only when its list is written (or taken away): a list the writer will not take is said, by its number, and left as it was.
		std::vector<ModuleLinksFor> edits;
		std::vector<int32_t> editModules;
		std::vector<size_t> editDropped;
		std::vector<int32_t> emptied;
		std::vector<size_t> emptiedDropped;
		std::vector<int32_t> left;   // modules whose list was not written

		// Everything that makes a list or an edit comes before the first write: running out of memory in it is a no, in words, and nothing of the level has changed.
		// (The writes below each take the level whole or leave it as it was; they say so themselves.)
		try
		{
			// FUN_004be4f0 less the placed objects (+0x2c & 0x400, 0x4c9141): the modules
			std::set<int32_t> modules;

			ModuleIndexes(open->Level(), &modules);

			auto const isModule = [&modules](int32_t index) { return modules.count(index) != 0; };
			ModuleTable const table(open->Level());   // one walk of the level's objects for every module below

			for (int32_t const module : modules)
			{
				std::vector<LinkItem> items;
				size_t dropped = 0;

				if (!table.LinksOf(module, &items) || !ModuleLinks_DropDangling(&items, isModule, &dropped))
				{
					continue;
				}

				if (items.empty())
				{
					emptied.push_back(module);
					emptiedDropped.push_back(dropped);
					continue;
				}

				ModuleLinksFor edit;

				if (items.size() > kModuleLinksMostItems || !table.IdOf(module, edit.id))
				{
					left.push_back(module);
					continue;
				}

				for (LinkItem const &item : items)
				{
					ModuleLinkItem const one = { item.objectIndex, item.branchNo, item.flags, item.spare };

					edit.items.push_back(one);
				}

				edits.push_back(edit);
				editModules.push_back(module);
				editDropped.push_back(dropped);
			}
		}
		catch (std::length_error const &)
		{
			*done = ModuleLinksCleaned();
			*why = "a list of links too long to take the links that name no module out of (nothing was changed)";
			return false;
		}
		catch (std::bad_alloc const &)
		{
			*done = ModuleLinksCleaned();
			*why = "not enough memory to take out the links that name no module (nothing was changed)";
			return false;
		}
		catch (std::exception const &)
		{
			*done = ModuleLinksCleaned();
			*why = "the links that name no module could not be taken out (nothing was changed)";
			return false;
		}

		// THE WRITES: two swaps of the level, the lists to write first, the lists to take away second (each of them one swap for all of its modules). If the second gives a no after the
		// first was made, the pass says so and still counts what the first wrote: the counts are of what was written, so the two are not one count. Everything the tail makes (a count, a word) can
		// run out of memory with the level already written: that is a no in words, with the counts as they stand.
		try
		{
			std::vector<int32_t> notTaken;   // modules whose list the writer found no module to take away from

			auto const named = [](std::vector<int32_t> const &modules)
			{
				return "module " + std::to_string((long long)modules[0]) + (modules.size() > 1 ? " and " + std::to_string((unsigned long long)modules.size() - 1) + " more" : std::string());
			};

			// what is left as it was, in words (empty when nothing is)
			auto const leftWords = [&]()
			{
				std::string words;

				if (!left.empty())
				{
					words = named(left) + ": the links that name no module were not taken out (the list could not be written back: more than " + std::to_string((unsigned long long)kModuleLinksMostItems) +
						" links, or no ID to write it by); left as it was";
				}

				if (!notTaken.empty())
				{
					words += (words.empty() ? std::string() : "; ") + named(notTaken) + ": the links that name no module were not taken out (no such module was found to take the list of links away from); left as it was";
				}

				return words;
			};

			if (!edits.empty())
			{
				std::vector<bool> written;
				ObjectEditResult const result = SetModuleLinksMany(open, edits, &written);

				if (result != ObjectEditResult::Done)
				{
					*why = ObjectEditWords(result);
					return false;
				}

				for (size_t k = 0; k < edits.size(); k++)
				{
					if (k < written.size() && written[k])
					{
						done->modules++;
						done->itemsDropped += editDropped[k];
					}
					else
					{
						left.push_back(editModules[k]);
					}
				}
			}

			if (!emptied.empty())
			{
				std::vector<ModuleChildEdit> removals;
				std::vector<bool> taken;

				for (int32_t const module : emptied)
				{
					ModuleChildEdit edit;

					edit.objectIndex = module;
					memset(edit.name, 0, sizeof(edit.name));
					memcpy(edit.name, "VMDARRAY", 8);
					edit.remove = true;
					removals.push_back(edit);
				}

				ObjectEditResult const result = SetModuleChildrenMany(open, removals, &taken);

				if (result != ObjectEditResult::Done)
				{
					// what the first write left is said too: its modules are counted, and the ones it left are named
					std::string const first = leftWords();

					*why = std::string(ObjectEditWords(result)) + (first.empty() ? std::string() : "; " + first);
					return false;
				}

				for (size_t k = 0; k < emptied.size(); k++)
				{
					if (k < taken.size() && taken[k])
					{
						done->modules++;
						done->itemsDropped += emptiedDropped[k];
						done->emptied++;
					}
					else
					{
						notTaken.push_back(emptied[k]);
					}
				}
			}

			*why = leftWords();

			if (!why->empty())
			{
				return false;
			}
		}
		catch (std::exception const &)
		{
			try
			{
				*why = "the links that name no module could not all be taken out: out of memory while they were written; what was written stays";
			}
			catch (std::exception const &)
			{
			}

			return false;
		}

		return true;
	}
}
