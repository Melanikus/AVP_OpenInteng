// avpx_rain_preview.h: THE RAIN'S ROOF PREVIEW in Strategy Data's Module flags page (the owner, 2026-11-29, through Bishop: AvPx works out where its rain falls at load,
// "and Open Inteng previews with the same rule"). While View Flag > Rain (AvPx) is on, every module a rain record ticks shows where its drops land: the edges of the
// area its rain falls on, at the height it lands (a roof's top, the ground), from AvPx's own rule through the editor's avpx pin: its roof maps from the sky
// (avpx_rain_roofs.h, AvPxRoofs_MakeAll) over the same box AvPx takes for the module (its m_world plus m_minx .. m_maxz) and the same list of the level's polygons (the
// alien ways', AlienWaysLevel_List), then its overlap rule (avpx_rain_world.h): a cell wholly another room's is left to it, and a kept cell is drawn at the one
// landing every room agrees on there. Where AvPx's rain never falls, nothing is drawn. Written 2026-11-29 by Melanikus (Drake) for AVP_OpenInteng; AvPx's own rule
// in place of the editor's copy at the avpx pin move to AvP #329's merge, 2026-12-01 (Frost). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code".
//
// The lines: between a cell that rains and one that doesn't (or the module's edge), and between two that rain but land more than kRainPreviewStep apart (a roof's
// edge seen from outside), each at the height its own cell's drops land, a little above it so it isn't hidden in the face. On the editor's main thread, with the level
// open in the view; made again only when the level changes (the caller keeps them by the level's Generation).
//
// THE DROPS' LEAN (Vasquez, 2026-12-01; the owner's wind per room, Bishop's order: "the preview draws the drops' lean"): on every kRainPreviewLeanEvery-th cell
// that rains, across and along, one line more, along a drop's path over the last kRainPreviewLeanRise of its fall: from where it lands, up and back the way the
// wind came, by AvPx's own Drift (avpx_rain_world.h) at its mean slant (kStockMeanSlant). So a room with no wind of its own leans toward +x at about 15 degrees,
// as AvPx's drops do, and a room with a wind leans its way, as far as its lean. Only the lean is shown: where an upwind roof's edge stops a drop on its way down
// (AvPx's WalkFromSky) isn't.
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
	int32_t const kRainPreviewLeanEvery = 3;           // a lean line on every 3rd cell that rains, across and along (cells are AvPx's 1 m), in its middle
	int32_t const kRainPreviewLeanRise = 3000;         // a lean line shows the last 3 m of a drop's fall

	// The preview's lines for the open level, and its words for the state line ("modules N, cells C, open O, lines L", how many cells the overlap rule left to
	// another room, then "lean lines K" and the first's lean, "the first leans dx X dz Z over 3000": how far a drop moves in x and in z over its last 3 m; or why
	// none). O counts the cells that rain after the overlap rule. L counts every line, the lean lines too. False when the level's polygons can't be listed (the
	// words say why)
	bool RainPreview_Lines(OpenLevelFile *open, std::vector<TrackLine> *lines, std::string *words);
}
