// picture_zero.cpp: see picture_zero.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "picture_zero.h"

namespace host
{
	PictureZeroResult PictureZero_Renumber(std::vector<char> *bytes, PictureZeroSpace const &space, PictureZeroDone *done, std::string *why)
	{
		(void)bytes;
		(void)space;

		if (done)
		{
			*done = PictureZeroDone();
		}

		if (why)
		{
			why->clear();
		}

		return PictureZeroResult::NothingToDo;
	}
}
