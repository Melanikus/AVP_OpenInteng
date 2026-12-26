// See star_draft.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "star_draft.h"

void host::StarDraft::Set(StarSystem::System const &system, OpenLevelFile const *file)
{
	draft = system;
	held = true;
	madeFor = file;
}

void host::StarDraft::Clear()
{
	draft = StarSystem::System{};
	held = false;
	madeFor = nullptr;
}

StarSystem::System const *host::StarDraft::For(OpenLevelFile const *file) const
{
	return held && madeFor == file ? &draft : nullptr;
}
