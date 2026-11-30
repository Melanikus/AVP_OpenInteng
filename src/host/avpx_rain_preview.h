// avpx_rain_preview.h: THE RAIN'S ROOF PREVIEW in Strategy Data's Module flags page (the owner, 2026-11-29, through Bishop: AvPx works out where its rain falls at load,
// "and Open Inteng previews with the same rule"). While View Flag > Rain (AvPx) is on, every module a rain record ticks shows where its drops land: the edges of the
// area its rain falls on, at the height it lands (a roof's top, the ground), from the same rule AvPx's roof map uses (avpx_rain_roofrule.h) over the same box AvPx takes
// for the module (its m_world plus m_minx .. m_maxz) and the same list of the level's polygons (the alien ways', AlienWaysLevel_List). Under a roof, where AvPx's rain
// never falls, nothing is drawn. Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// The lines: between a cell that rains and one that doesn't (or the module's edge), and between two that rain but land more than kRainPreviewStep apart (a roof's
// edge seen from outside), each at the height its own cell's drops land, a little above it so it isn't hidden in the face. On the editor's main thread, with the level
// open in the view; made again only when the level changes (the caller keeps them by the level's Generation).
#pragma once

#include <stddef.h>
#include <stdint.h>

#include <string>
#include <vector>

class OpenLevelFile;

namespace host
{
	struct TrackLine;   // track_view.h

	uint32_t const kRainPreviewColour = 0xFF40B0FFu;   // ours: a rain blue
	int32_t const kRainPreviewStep = 500;              // two raining cells whose drops land this much apart or more get an edge between them
	int32_t const kRainPreviewLift = 30;               // the lines are drawn this far above where the drops land
	size_t const kRainPreviewMostLines = 200000;       // every module's together: past this the rest of the modules are left out, and the words say so

	// The preview's lines for the open level, and its words for the state line ("modules N, cells C, open O, lines L", or why none). False when the level's
	// polygons can't be listed (the words say why)
	bool RainPreview_Lines(OpenLevelFile *open, std::vector<TrackLine> *lines, std::string *words);
}
