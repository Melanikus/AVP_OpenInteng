// close_work.cpp: see close_work.h. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "close_work.h"

#include <vector>

namespace host
{
	std::string TextureMap_CloseWords(bool wrapMoves, bool removed, bool splitModule, bool splitPlaced)
	{
		// one line, each piece in the order the leave does it
		std::vector<char const *> pieces;

		if (wrapMoves)
		{
			pieces.push_back("the selected polygons brought onto their picture");
		}

		if (removed)
		{
			pieces.push_back("the polygons marked to be taken out");
		}

		if (splitModule)
		{
			pieces.push_back("the polygons marked to become a new module");
		}

		if (splitPlaced)
		{
			pieces.push_back("the polygons marked to become a new placed object");
		}

		if (pieces.empty())
		{
			return std::string();
		}

		std::string words = "Texture Map: ";

		for (size_t i = 0; i < pieces.size(); i++)
		{
			if (i > 0)
			{
				words += i + 1 == pieces.size() ? ", and " : ", ";
			}

			words += pieces[i];
		}

		return words;
	}
}
