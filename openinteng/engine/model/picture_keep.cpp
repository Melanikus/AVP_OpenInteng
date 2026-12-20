// picture_keep.cpp: see picture_keep.h. Written 2026-12-12 for the AvP port. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "picture_keep.h"

namespace model
{
	int32_t PictureKeep::Find(std::string const &name, uint64_t frame)
	{
		auto const found = kept.find(name);

		if (found == kept.end())
		{
			return -1;
		}

		found->second.used = frame;
		return found->second.texture;
	}

	std::vector<PictureGone> PictureKeep::Keep(std::string const &name, int32_t texture, uint64_t size, uint64_t frame)
	{
		std::vector<PictureGone> gone = Forget(name);   // a name kept already is kept again with this texture (its old one goes)
		PictureGone const self = {name, texture};

		if (texture < 0)
		{
			return gone;
		}

		// what has to stay: the pictures used in this frame (they are on the screen). If this one can't fit beside them, it isn't kept, and nothing else goes
		uint64_t staying = 0;

		for (auto const &one : kept)
		{
			staying += one.second.used >= frame ? one.second.bytes : 0;
		}

		if (size > most || staying > most - size)
		{
			gone.push_back(self);
			return gone;
		}

		// the ones used longest ago go first, until this one fits
		while (bytes > most - size)
		{
			auto oldest = kept.end();

			for (auto it = kept.begin(); it != kept.end(); ++it)
			{
				oldest = it->second.used < frame && (oldest == kept.end() || it->second.used < oldest->second.used) ? it : oldest;
			}

			if (oldest == kept.end())
			{
				break;   // can't happen (the ones staying fit, above): never loops
			}

			gone.push_back({oldest->first, oldest->second.texture});
			bytes -= oldest->second.bytes;
			kept.erase(oldest);
		}

		Kept one;

		one.texture = texture;
		one.bytes = size;
		one.used = frame;
		kept[name] = one;
		bytes += size;
		return gone;
	}

	bool PictureKeep::Hand(std::string const &name)
	{
		auto const found = kept.find(name);

		if (found == kept.end())
		{
			return false;
		}

		bytes -= found->second.bytes;
		kept.erase(found);
		return true;
	}

	std::vector<PictureGone> PictureKeep::Forget(std::string const &name)
	{
		std::vector<PictureGone> gone;
		auto const found = kept.find(name);

		if (found != kept.end())
		{
			gone.push_back({found->first, found->second.texture});
			bytes -= found->second.bytes;
			kept.erase(found);
		}

		return gone;
	}

	std::vector<PictureGone> PictureKeep::ForgetAll()
	{
		std::vector<PictureGone> gone;

		for (auto const &one : kept)
		{
			gone.push_back({one.first, one.second.texture});
		}

		kept.clear();
		bytes = 0;
		return gone;
	}
}
