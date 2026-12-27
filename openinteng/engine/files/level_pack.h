// level_pack.h: A LEVEL PACKED. Written 2026-12-26 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The package (REBCRIF1) the game's own packer makes of a whole level (REBINFF2 and its chunks), which the game's loader and LevelFile_Unpack (level_file.h) read back
// to the same bytes. THE ONE PLACE A LEVEL IS PACKED: every level the editor writes is packed with it, a save's (SaveAs) and an exported map's (export_map.cpp), as the
// old editor packs every level it saves; and a packed file the picture-0 repair word mends is packed again with it (picture_zero_file.cpp). A PLAIN file that
// word mends stays plain, on purpose: it mends a file where it lies, and a shape file is known to the shapes cache by its plain bytes (shapes_start.cpp).
// The rule that every level is packed is for the editor's own saves and exports.
//
// WHY IT HAS A HEADER OF ITS OWN: it needs only the game's packer (avpx engine/files/huffman.cpp) and the game's rule for a level file's size. level_file.h includes it, so
// whoever has a level file has it; and a small unit that only mends a file's bytes can pack without linking the level file's whole chunk library.
#pragma once

#include <limits.h>
#include <stdlib.h>

#include <memory>
#include <vector>

#include "huffman.hpp"          // the game's own packer (HuffmanCompression, HuffmanPackage)
#include "level_file_sum.h"     // LevelFile_SizeIsUsable: the sizes a level file may be

// False, with *out emptied, when there is no level to pack, when it is longer than the packer counts (INT_MAX bytes), when the packer gives no package, or when the package
// is no size a level file may be. The package is the packer's own memory (malloc's), held here so it is freed on every way out.
inline bool LevelFile_Pack(std::vector<char> const & level, std::vector<char> * out)
{
	if (!out)
	{
		return false;
	}

	out->clear();

	if (level.empty() || level.size() > (size_t)INT_MAX)
	{
		return false;
	}

	std::unique_ptr<HuffmanPackage, void (*)(void *)> const package(HuffmanCompression((unsigned char *)level.data(), (int)level.size()), free);

	if (!package || package->CompressedDataSize < 0)
	{
		return false;
	}

	size_t const packageBytes = (size_t)package->CompressedDataSize + sizeof(HuffmanPackage);

	if (!LevelFile_SizeIsUsable((long long)packageBytes))
	{
		return false;
	}

	out->assign((char const *)package.get(), (char const *)package.get() + packageBytes);
	return true;
}
