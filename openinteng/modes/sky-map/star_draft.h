// star_draft.h: THE DRAFT of a star system that is not in a level yet, and which level it is for. Written 2026-12-26 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Sky Map holds a system as a draft while the level has none the game takes (star_edit.h, A STAR ALONE IS A DRAFT). A draft belongs to ONE open of a
// level: it was made looking at that level, and it is written into that level with the first planet. So whoever asks for the draft says which level is
// open now, and gets it only when that is the level it was made on. A draft made on another level is not shown on this one and never written into it.
// WHICH LEVEL is the level's identity (level_file.h LevelIdentity), never the address of its file object: the next level opened can stand where the last
// one stood. An edit swaps the level in memory and it is still the same open, so the draft lives through the edits of its own level (Sky Map's own mode
// changes swap it).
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

		// The draft, when one is held and this file holds the level it was made on; null otherwise. A draft made on ANOTHER open of a level is let go here,
		// for good: that open never comes back, so it can never be the draft of a level again (TakeLetGo says it was). While no level is open at all the draft
		// is kept and not given; one made with no level open is the draft only while none is
		StarSystem::System const *For(OpenLevelFile const *file);

		// Whether For has let a draft go since this was last asked, and the draft it was: so the star editor can say so, once
		bool TakeLetGo(StarSystem::System *was);

	private:
		StarSystem::System draft = {};
		bool held = false;
		LevelIdentity madeOn;                // the level it was made on; no level: { 0, 0 }
		StarSystem::System letGo = {};       // the last draft For let go, until TakeLetGo takes it
		bool letGoWaits = false;
	};
}
