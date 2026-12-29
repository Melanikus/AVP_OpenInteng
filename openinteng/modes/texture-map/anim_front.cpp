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

	bool AnimRowNeedsAPicture(int32_t command)
	{
		switch (command)
		{
		case 0x9d:   // Select
		case 0x9e:   // Create
		case 0x9f:   // Destroy
		case 0xa2:   // Play
		case 0xa3:   // Play All
		case 0xa4:   // Set Anim Number
		case 0xa6:   // Sequence: Next
		case 0xa7:   // Sequence: Previous
		case 0xa8:   // Sequence: Add
		case 0xa9:   // Sequence: Remove
		case 0xaa:   // Sequence: Copy
		case 0xab:   // Properties
		case 0xad:   // Frame: Next
		case 0xae:   // Frame: Previous
		case 0xaf:   // Frame: Add
		case 0xb0:   // Frame: Remove
		case 0xb1:   // Add Polys
		case 0xb2:   // Remove Polys
		case 0xb3:   // Get Anim
			return true;

		default:
			return false;
		}
	}

	bool AnimLevelHasAPicture(AnimPicture const *pictures, size_t count)
	{
		if (!pictures)
		{
			return false;
		}

		for (size_t i = 0; i < count; i++)
		{
			if (pictures[i].texture >= 0 && pictures[i].width > 0 && pictures[i].height > 0)
			{
				return true;
			}
		}

		return false;
	}
}
