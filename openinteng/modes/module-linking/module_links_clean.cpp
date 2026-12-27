// module_links_clean.cpp: FUN_004c90c0, the links that name no module taken out at Module Linking's start (module_links_clean.h says what inteng does).
// Written 2026-11-16 by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "module_links_clean.h"

#include <set>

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
		// read from that count.
		std::vector<LinkItem> const &a = *items;
		size_t const count = a.size();
		std::vector<size_t> keptUpTo(count + 1, 0);   // keptUpTo[p]: the items kept among places 1 to p
		std::vector<char> keeps(count, 0);            // whether each item names a module (asked once)

		for (size_t i = 0; i < count; i++)
		{
			keeps[i] = isModule(a[i].objectIndex) ? 1 : 0;
			keptUpTo[i + 1] = keptUpTo[i] + keeps[i];
		}

		size_t const kept = keptUpTo[count];
		size_t const gone = count - kept;
		bool changed = gone > 0;
		std::vector<LinkItem> packed;

		packed.reserve(kept);

		for (size_t i = 0; i < count; i++)
		{
			if (!keeps[i])
			{
				continue;   // 0x4c9244-0x4c925e: dropped
			}

			LinkItem item = a[i];   // 0x4c92c8-0x4c92df: packed down to the next free slot

			if (item.branchNo > 0)
			{
				size_t const place = (size_t)item.branchNo;
				int32_t const now = place > count ? (int32_t)kept : (int32_t)keptUpTo[place];

				if (place > count)
				{
					changed = true;   // held to the number kept (0x4c928e-0x4c92a2)
				}

				item.branchNo = now;
			}

			packed.push_back(item);
		}

		*items = std::move(packed);   // 0x4c92ab-0x4c92f5: the count, or none kept: the VMDARRAY goes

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

		// FUN_004be4f0 less the placed objects (+0x2c & 0x400, 0x4c9141): the modules
		std::set<int32_t> modules;

		ModuleIndexes(open->Level(), &modules);

		auto const isModule = [&modules](int32_t index) { return modules.count(index) != 0; };
		std::vector<ModuleLinksFor> edits;
		std::vector<int32_t> emptied;

		for (int32_t const module : modules)
		{
			std::vector<LinkItem> items;
			size_t dropped = 0;

			if (!ReadModuleLinks(open->Level(), module, &items) || !ModuleLinks_DropDangling(&items, isModule, &dropped))
			{
				continue;
			}

			done->modules++;
			done->itemsDropped += dropped;

			if (items.empty())
			{
				emptied.push_back(module);
				continue;
			}

			ModuleLinksFor edit;

			if (!ModuleIdOfIndex(open->Level(), module, edit.id))
			{
				continue;
			}

			for (LinkItem const &item : items)
			{
				ModuleLinkItem const one = { item.objectIndex, item.branchNo, item.flags, item.spare };

				edit.items.push_back(one);
			}

			edits.push_back(edit);
		}

		if (!edits.empty())
		{
			ObjectEditResult const result = SetModuleLinksMany(open, edits, nullptr);

			if (result != ObjectEditResult::Done)
			{
				*why = ObjectEditWords(result);
				return false;
			}
		}

		for (int32_t const module : emptied)
		{
			bool had = false;
			ObjectEditResult const result = DropModuleLinks(open, module, &had);

			if (result != ObjectEditResult::Done)
			{
				*why = ObjectEditWords(result);
				return false;
			}

			done->emptied += had ? 1 : 0;
		}

		return true;
	}
}
