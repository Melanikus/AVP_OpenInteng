// close_work.cpp: see close_work.h. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "close_work.h"

namespace host
{
	std::string TextureMap_CloseWords(bool wrapMoves, bool flagged)
	{
		if (!wrapMoves && !flagged)
		{
			return std::string();
		}

		// one line, the wrap first as the leave does it first
		std::string words = "Texture Map: ";

		if (wrapMoves)
		{
			words += "the selected polygons brought onto their picture";
		}

		if (wrapMoves && flagged)
		{
			words += ", and ";
		}

		if (flagged)
		{
			words += "the polygons marked to be taken out";
		}

		return words;
	}
}
