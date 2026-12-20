// picture_keep.h: THE PICTURES THE TEXTURE PICKERS KEEP (a mapper's report, 2026-12-12: "Texture picker, across all modes, reloads the textures and locks
// everything up as I scroll up and down, instead of loading and keeping them cached"). Written 2026-12-12 for the AvP port. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// WHAT IT DOES: a picture the picker read from a file is kept, by that file's name, while the level is open: scrolled away and back, the picker closed and
// opened again from any mode, it is drawn at once and never read again. This list only says which pictures are kept and which go; the picker loads them and
// lets them go (host/water_picture_grid.cpp), so nothing here touches the game.
// WHAT BOUNDS IT (graphics\ can hold anything): the pictures kept together are at most `mostBytes`, each counted as the game's loader counts a picture
// against a tool's allowance (4 bytes a pixel, avpx RimLoader.h). Past that, the one used longest ago goes first, but never one used in the frame now (it is
// on the screen). A picture that can't fit even then isn't kept: it is given back to be let go at once.
#pragma once

#include <stdint.h>

#include <map>
#include <string>
#include <vector>

namespace model
{
	// A picture to let go: its file's name and the game's texture number for it
	struct PictureGone
	{
		std::string name;
		int32_t texture = -1;
	};

	class PictureKeep
	{
		public:
			explicit PictureKeep(uint64_t mostBytes) : most(mostBytes) {}

			// The texture kept for that name (-1: none), marked used in `frame`
			int32_t Find(std::string const &name, uint64_t frame);

			// Keeps a picture just read: its name, its texture, its size in bytes (4 a pixel), used in `frame`. Gives back the pictures to let go now: the ones
			// used longest ago, until it fits; or this one itself, when it can't fit beside the ones used in `frame` (and then nothing else goes)
			std::vector<PictureGone> Keep(std::string const &name, int32_t texture, uint64_t bytes, uint64_t frame);

			// Takes a picture out of the list WITHOUT letting it go: another holds it now (the level, after a pick it kept). False when it wasn't kept
			bool Hand(std::string const &name);

			// Forgets one name, or every one: gives back what to let go
			std::vector<PictureGone> Forget(std::string const &name);
			std::vector<PictureGone> ForgetAll();

			uint64_t Bytes() const { return bytes; }
			size_t Count() const { return kept.size(); }

		private:
			struct Kept
			{
				int32_t texture = -1;
				uint64_t bytes = 0;
				uint64_t used = 0;   // the frame it was last used in
			};

			std::map<std::string, Kept> kept;
			uint64_t most = 0;
			uint64_t bytes = 0;      // of every picture kept, together
	};
}
