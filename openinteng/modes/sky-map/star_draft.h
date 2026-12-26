// star_draft.h: THE DRAFT of a star system that is not in a level yet, and which level it is for. Written 2026-12-26 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Sky Map holds a system as a draft while the level has none the game takes (star_edit.h, A STAR ALONE IS A DRAFT). A draft belongs to ONE open of a
// level: it was made looking at that level, and it is written into that level with the first planet. So whoever asks for the draft says which level is
// open now, and gets it only when that is the level it was made on. A draft made on another level is not shown on this one and never written into it.
// No editor state here: tests/host_star_draft_test.cpp runs every row of it on levels it opens itself.
#pragma once

#include "level_file.h"
#include "star_system.h"

namespace host
{
	class StarDraft
	{
	public:
		// The draft is this system, made on the level this file holds now
		void Set(StarSystem::System const &system, OpenLevelFile const *file);

		// No draft
		void Clear();

		// The draft, when one is held for the level this file holds now; null otherwise
		StarSystem::System const *For(OpenLevelFile const *file) const;

	private:
		StarSystem::System draft = {};
		bool held = false;
		OpenLevelFile const *madeFor = nullptr;
	};
}
