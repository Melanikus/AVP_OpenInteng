// See star_draft.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "star_draft.h"

void host::StarDraft::Set(StarSystem::System const &system, OpenLevelFile const *file)
{
	draft = system;
	held = true;
	madeOn = file ? file->Identity() : LevelIdentity();
}

void host::StarDraft::Clear()
{
	draft = StarSystem::System{};
	held = false;
	madeOn = LevelIdentity();
}

StarSystem::System const *host::StarDraft::For(OpenLevelFile const *file)
{
	if (!held)
	{
		return nullptr;
	}

	LevelIdentity const now = file ? file->Identity() : LevelIdentity();

	if (SameOpen(madeOn, now) || (madeOn.open == 0 && now.open == 0))
	{
		return &draft;
	}

	if (now.open != 0)
	{
		// another level is open: the one this draft was made on has gone, and no open ever comes back
		letGo = draft;
		letGoWaits = true;
		Clear();
	}

	return nullptr;
}

bool host::StarDraft::TakeLetGo(StarSystem::System *was)
{
	if (!letGoWaits)
	{
		return false;
	}

	if (was)
	{
		*was = letGo;
	}

	letGo = StarSystem::System{};
	letGoWaits = false;
	return true;
}
