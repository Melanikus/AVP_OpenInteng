// See find_rules.h. Written 2026-12-28 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "find_rules.h"

#include "merge_numbers.h"

namespace host
{
	bool FindListsPolygon(std::vector<int32_t> const &merge, int32_t polygon)
	{
		int32_t const partner = MergePartnerOf(merge, polygon);

		return partner < 0 || partner < polygon;
	}

	bool FindLooksIntoShape(int32_t kind, bool shapeHasExternalFile, bool showImported)
	{
		return !shapeHasExternalFile || (kind == kFindCurrentTexture && showImported);
	}
}
