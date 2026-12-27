// See merge_numbers.h. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "merge_numbers.h"

namespace host
{
	bool MergeNumbersAreSound(std::vector<int32_t> const &numbers, size_t polygonCount)
	{
		if (numbers.size() != polygonCount)
		{
			return false;
		}

		for (size_t i = 0; i < polygonCount; i++)
		{
			int32_t const partner = numbers[i];

			if (partner == -1)
			{
				continue;
			}

			if (partner < 0 || (size_t)partner >= polygonCount || (size_t)partner == i || numbers[(size_t)partner] != (int32_t)i)
			{
				return false;
			}
		}

		return true;
	}

	int32_t MergePartnerOf(std::vector<int32_t> const &numbers, int32_t polygon)
	{
		if (polygon < 0 || (size_t)polygon >= numbers.size())
		{
			return -1;
		}

		int32_t const partner = numbers[(size_t)polygon];

		return partner >= 0 && (size_t)partner < numbers.size() ? partner : -1;
	}
}
