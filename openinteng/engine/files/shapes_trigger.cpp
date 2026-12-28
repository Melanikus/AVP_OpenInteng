// shapes_trigger.cpp: the search of new maps for object shapes, one map a frame (shapes_trigger.h says what and why). Written 2026-11-23 by Melanikus (Drake)
// for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "shapes_trigger.h"

#include <ctype.h>

#include "panel_paint.h"           // PanelPaint_SafeText: the editor's one rule for safe text
#include "shapes_disclaimer_ui.h"  // kShapesDisclaimerContinue, kShapesDisclaimerDontLoad: the disclaimer's answers

namespace host
{
	namespace
	{
		std::string Lower(std::string text)
		{
			for (char &letter : text)
			{
				letter = (char)tolower((unsigned char)letter);
			}

			return text;
		}

		bool IsSha256(std::string const &text)
		{
			if (text.size() != 64)
			{
				return false;
			}

			for (char const letter : text)
			{
				if (!isxdigit((unsigned char)letter))
				{
					return false;
				}
			}

			return true;
		}

		// "Genshd1.RIF" from "C:\...\avp_rifs\Genshd1.RIF": the name the lists and the words keep (a path stays out of the ini and off the screen)
		std::string FileOf(std::string const &path)
		{
			size_t const cut = path.find_last_of("\\/");

			return ShapesScanned_Name(cut == std::string::npos ? path : path.substr(cut + 1));
		}
	}

	void ShapesTrigger::Begin(ShapesScannedList const &kept, ShapesScannedList const &keptDeclined, std::vector<std::string> const &found)
	{
		*this = ShapesTrigger();
		list = kept.entries;
		declined = keptDeclined.entries;

		for (std::string const &path : found)
		{
			paths.push_back({ path, false });
		}

		for (ShapesScannedEntry const &entry : list)
		{
			known.insert(Lower(entry.sha256));
		}

		for (ShapesScannedEntry const &entry : declined)
		{
			known.insert(Lower(entry.sha256));
		}
	}

	void ShapesTrigger::Add(std::string const &path)
	{
		for (size_t k = next; k < paths.size(); k++)
		{
			if (paths[k].path == path)
			{
				paths[k].opened = true;   // still waiting to be taken: now as a map the player opened
				return;
			}
		}

		paths.push_back({ path, true });
	}

	void ShapesTrigger::Search(std::string const &path, std::string const &key, std::string const &file, ShapesTriggerHooks const &hooks)
	{
		ShapesMapSearch const search = hooks.search ? hooks.search(path) : ShapesMapSearch{ 0, true, "nothing searches it" };

		known.insert(key);
		list.push_back({ key, file });
		changed = true;
		scanned++;
		written += search.written;

		if (search.failed)
		{
			named.push_back(file + ": " + PanelPaint_SafeText(search.why.empty() ? "the search failed" : search.why));
		}
	}

	bool ShapesTrigger::Step(ShapesTriggerHooks const &hooks)
	{
		if (asking || next >= paths.size())
		{
			return false;
		}

		Take(paths[next++], hooks);

		// the map's bytes let go unless it now waits for the answer (Continue searches exactly those bytes); after a search this lets go of nothing
		if (!asking && hooks.letGo)
		{
			hooks.letGo();
		}

		return true;
	}

	void ShapesTrigger::Take(Waiting const taken, ShapesTriggerHooks const &hooks)
	{
		std::string const file = FileOf(taken.path);
		std::string sha256;
		std::string const why = hooks.read ? hooks.read(taken.path, &sha256) : std::string("nothing reads it");

		if (!why.empty() || !IsSha256(sha256))
		{
			named.push_back(file + ": " + PanelPaint_SafeText(why.empty() ? "no SHA-256" : why));
			return;
		}

		std::string const key = Lower(sha256);

		keyOfPath[Lower(taken.path)] = key;   // what the path held when it was read: the editor's save of it is told by the path (Saved)

		if (known.count(key))
		{
			return;   // searched or declined before (on a list), or a copy of a map met earlier in this run
		}

		if (list.size() >= kShapesScannedMost || declined.size() >= kShapesScannedMost)
		{
			named.push_back(file + ": the list of maps searched is full (" + std::to_string(kShapesScannedMost) + ")");
			return;
		}

		if (hooks.rebellions && hooks.rebellions(key))
		{
			Search(taken.path, key, file, hooks);
			return;
		}

		// NOT BY REBELLION: at the start it waits until the player opens it (the owner: "Only when I open it")
		if (!taken.opened)
		{
			leftForOpening++;
			return;
		}

		// opened: scanned in memory first; nothing new, no question (it goes on the list, as a search that wrote nothing would)
		if (!hooks.newShapes)
		{
			named.push_back(file + ": nothing scans it");
			return;   // (not listed: a host that gives no scan has decided nothing about the map)
		}

		ShapesMapScan const scan = hooks.newShapes(taken.path);

		if (!scan.why.empty() && scan.again)
		{
			// a passing failure (the editor short of memory): named, NOT listed, so the map is scanned again when it is next opened (Vasquez's NIT 1 on 5fcbb844)
			named.push_back(file + ": " + PanelPaint_SafeText(scan.why) + " (it is scanned again when next opened)");
			return;
		}

		if (!scan.why.empty())
		{
			// a map whose bytes can't be scanned gives no shape to copy: it is listed as a failed search is, so it isn't scanned again until its bytes change
			known.insert(key);
			list.push_back({ key, file });
			changed = true;
			named.push_back(file + ": " + PanelPaint_SafeText(scan.why));
			return;
		}

		if (scan.fresh == 0)
		{
			known.insert(key);
			list.push_back({ key, file });
			changed = true;
			scanned++;
			return;
		}

		asking = true;
		askedPath = taken.path;
		askedKey = key;
		askedFile = file;
		askedNew = scan.fresh;
	}

	void ShapesTrigger::Saved(std::string const &openedPath, std::string const &savedSha256, std::string const &savedPath, bool overTheOpenedFile)
	{
		auto const read = keyOfPath.find(Lower(openedPath));

		if (read == keyOfPath.end() || !IsSha256(savedSha256))
		{
			return;
		}

		std::string const was = read->second, now = Lower(savedSha256);

		if (was == now)
		{
			return;
		}

		if (overTheOpenedFile)
		{
			read->second = now;
		}

		// a declined map saved over itself: its line holds the saved bytes' SHA-256 instead of the old one, one line never two
		// saved to another file: it keeps its line, and the saved file has a line of its own (one for each saved path)
		for (ShapesScannedEntry &entry : declined)
		{
			if (entry.sha256 == was)
			{
				if (overTheOpenedFile)
				{
					entry.sha256 = now;
					declinedChanged = true;
					declinedReplaced++;
					known.insert(now);
					return;
				}

				std::string const name = FileOf(savedPath);   // the copy's line names the saved file, as the lists keep names
				auto const earlier = keyOfSavedPath.find(Lower(savedPath));

				known.insert(now);

				if (earlier != keyOfSavedPath.end())
				{
					for (ShapesScannedEntry &other : declined)
					{
						if (other.sha256 == earlier->second)
						{
							other.sha256 = now;
							declinedChanged = true;
							declinedReplaced++;
							earlier->second = now;
							return;
						}
					}
				}

				if (declined.size() >= kShapesScannedMost)
				{
					return;
				}

				declined.push_back({ now, name });
				keyOfSavedPath[Lower(savedPath)] = now;
				declinedChanged = true;
				declinedReplaced++;
				return;
			}
		}

		// an Escaped map is known for the sitting: its saved bytes are too
		if (known.count(was))
		{
			known.insert(now);
		}
	}

	bool ShapesTrigger::Asking() const
	{
		return asking;
	}

	std::string ShapesTrigger::AskedFile() const
	{
		return asking ? askedFile : std::string();
	}

	size_t ShapesTrigger::AskedNew() const
	{
		return asking ? askedNew : 0;
	}

	void ShapesTrigger::Answer(int32_t answer, ShapesTriggerHooks const &hooks)
	{
		if (!asking)
		{
			return;
		}

		asking = false;

		if (answer == kShapesDisclaimerContinue)
		{
			Search(askedPath, askedKey, askedFile, hooks);
		}
		else if (answer == kShapesDisclaimerDontLoad)
		{
			known.insert(askedKey);
			declined.push_back({ askedKey, askedFile });
			declinedChanged = true;
			declinedNow++;
		}
		else
		{
			// Escape: nothing copied, nothing listed, nothing declined (the ini is untouched, so the next start asks again); the map is known for this sitting, so it is not asked again
			known.insert(askedKey);
		}

		// Every answer: the map's bytes let go (a search let them go already: then this is nothing)
		if (hooks.letGo)
		{
			hooks.letGo();
		}

		askedPath.clear();
		askedKey.clear();
		askedFile.clear();
		askedNew = 0;
	}

	bool ShapesTrigger::Done() const
	{
		return !asking && next >= paths.size();
	}

	bool ShapesTrigger::Changed() const
	{
		return changed;
	}

	bool ShapesTrigger::Knows(std::string const &path) const
	{
		return keyOfPath.count(Lower(path)) != 0;
	}

	size_t ShapesTrigger::DeclinedReplaced() const
	{
		return declinedReplaced;
	}

	bool ShapesTrigger::DeclinedChanged() const
	{
		return declinedChanged;
	}

	std::vector<ShapesScannedEntry> const &ShapesTrigger::List() const
	{
		return list;
	}

	std::vector<ShapesScannedEntry> const &ShapesTrigger::Declined() const
	{
		return declined;
	}

	size_t ShapesTrigger::Scanned() const
	{
		return scanned;
	}

	size_t ShapesTrigger::Written() const
	{
		return written;
	}

	size_t ShapesTrigger::LeftForOpening() const
	{
		return leftForOpening;
	}

	std::string ShapesTrigger::Words() const
	{
		if (scanned == 0 && named.empty() && declinedNow == 0)
		{
			return std::string();
		}

		std::string words = "Shapes: " + std::to_string((unsigned long long)scanned) + (scanned == 1 ? " new map" : " new maps") + " scanned, " +
			std::to_string((unsigned long long)written) + (written == 1 ? " new shape" : " new shapes") + " in shape_rifs";

		if (declinedNow)
		{
			words += "; " + std::to_string((unsigned long long)declinedNow) + (declinedNow == 1 ? " map's" : " maps'") + " shapes not loaded, as you chose";
		}

		// the maps it couldn't search, or that failed: the first three named, the rest counted (the log has them all from the host)
		for (size_t k = 0; k < named.size() && k < 3; k++)
		{
			words += (k == 0 ? "; " : ", ") + named[k];
		}

		if (named.size() > 3)
		{
			words += " and " + std::to_string((unsigned long long)(named.size() - 3)) + " more";
		}

		return words;
	}
}
