// See anim_front.h. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "anim_front.h"

namespace host
{
	bool AnimRowWrapsFirst(int32_t command)
	{
		switch (command)
		{
		case 0xa2:   // Play
		case 0xa6:   // Sequence: Next
		case 0xa7:   // Sequence: Previous
		case 0xa8:   // Sequence: Add
		case 0xaa:   // Sequence: Copy
		case 0xad:   // Frame: Next
		case 0xae:   // Frame: Previous
		case 0xaf:   // Frame: Add
			return true;

		default:
			return false;
		}
	}
}
