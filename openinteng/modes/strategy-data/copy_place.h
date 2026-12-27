// copy_place.h: where an object stands in Copy Strategy's list of targets. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// THE RULE: the list of targets can change while a question is open (the object list is loaded again), so an answer finds its object again by its ID, and a place is tested against the list
// before it is read. This finds the first place that holds the ID; false when none does (an empty list too).
//
// List is any sequence of things that have an 8-byte ID (CopyTarget in editor_shared.h).
#pragma once

#include <stddef.h>
#include <stdint.h>
#include <string.h>

namespace host
{
	template <typename List>
	bool CopyPlaceOf(List const &list, uint8_t const *id, size_t *place)
	{
		if (!id || !place)
		{
			return false;
		}

		for (size_t at = 0; at < list.size(); at++)
		{
			if (memcmp(list[at].id, id, 8) == 0)
			{
				*place = at;
				return true;
			}
		}

		return false;
	}
}
