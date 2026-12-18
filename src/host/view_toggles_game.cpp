// See view_toggles_game.h. Written 2026-11-14 by Melanikus (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code". (Modified 2026-11-14 by Melanikus (Frost): the headlight; R-DRAWMODES-1's three outline switches; the
// flat shade mode taken out again, as inteng's own modes have none (view-state-table.md).)
// Modified 2026-12-06 for the AvP port: the marks' look under AvPx's lighting is asked of the game each frame (R_SetEditorTintLook).

#include "3dc.h"
#include "inline.h"
#include "gamedef.h"        // Player
#include "gammacontrol.h"   // InitialiseGammaSettings
#include "renderer.h"       // R_SetEditorTintLook

#include "view_toggles_game.h"
#include "ground_proof_view.h"   // Sky Map's ground inset asks for the lit look itself
#include "view_switches.h"   // LightingCommand, ShadowsCommand, kLightingPerPixel: the game's own LIGHTING and SHADOWS (avpx/avpx)

// The game's own switches and lists, declared as the game's files declare them for themselves: no header has them (DrawFullBright at
// kshape.cpp:147, WireFrameMode at d3d_render.cpp:183, and the list of every block in play at object.cpp, which bh_death_volume.cpp
// declares the same way)
extern int DrawFullBright;
extern int WireFrameMode;
extern int NumActiveBlocks;
extern DISPLAYBLOCK *ActiveBlockList[];

// R-DRAWMODES-1's three switches (d3d_render.cpp, declared in its d3d_render.h, which needs more of the game than this file includes):
// the outlines over the solid polygons, their colour (0xRRGGBB, only the low 24 bits read) and whether that colour is in the level's own
// light. Added 2026-11-14 by Melanikus (Frost), now the editor's avpx carries them.
extern int DrawFilledOutlines;
extern int DrawFilledOutlinesColour;
extern int DrawFilledOutlinesLit;
extern float DrawFilledOutlinesDepthBias;   // how far toward the camera the outlines are pulled (d3d_render.cpp)

namespace
{
	// The gamma last given to the game, or -1 for none yet, so the first frame sets it
	int appliedGamma = -1;

	// Whether the player's block is in play now: one of the game's active blocks. The game never clears Player when a level closes, but
	// closing takes the block out of the active list and its lights with it (DestroyActiveObject, object.cpp:172), so this is the game's
	// own record of whether Player is a live block.
	bool PlayerIsInPlay()
	{
		if (!Player)
		{
			return false;
		}

		for (int i = 0; i < NumActiveBlocks; i++)
		{
			if (ActiveBlockList[i] == Player)
			{
				return true;
			}
		}

		return false;
	}

	// The headlight for this frame: a light of the same kind as the game's own muzzle flash (LFX_MUZZLEFLASH, lighting.cpp:40), lighting
	// all round (Omni) and lighting each corner (PerVertex), put on the player, whose eyes the camera is. The game itself puts it where
	// the player is (UpdateObjectLights(Player), view.cpp:767) and takes it away when the frame is finished (LightBlockDeallocation,
	// d3d_render.cpp:3235, for every light marked Deallocate on an active block). So it's made again each frame, nothing here keeps hold
	// of it, and there's never more than the game's own limits allow: AddLightBlock gives nothing when the player's 50 lights
	// (MaxObjectLights) or the game's store of lights are full.
	void AddTheHeadlight()
	{
		if (!PlayerIsInPlay())
		{
			return;
		}

		LIGHTBLOCK *const light = AddLightBlock(Player, NULL);

		if (!light)
		{
			return;
		}

		// A new light comes cleared (AllocateLightBlock, object.cpp:368), so only these are set, as the muzzle flash sets them
		light->LightBright = host::kHeadlightBrightness;
		light->LightFlags = LFlag_Omni | LFlag_Deallocate;
		light->LightType = LightType_PerVertex;
		light->LightRange = host::kHeadlightRange;
		light->RedScale = host::kHeadlightColour;
		light->GreenScale = host::kHeadlightColour;
		light->BlueScale = host::kHeadlightColour;
	}
}

extern void R_SetEditorUntextured(bool on, unsigned int colour);   // avpx renderer.h (RenderList.cpp): the editor's Untextured
extern void R_SetEditorFillUntextured(bool on, unsigned int lineColour);   // avpx renderer.h (RenderList.cpp): No Textures' filled untextured polygons
extern void R_SetEditorPlainWhite(bool on);   // avpx renderer.h (RenderList.cpp): the level's plain polygons painted white

static bool paintWhite = false;
static bool mixed = false;
extern void R_SetEditorMixed(bool on);   // avpx renderer.h (d3d_render.cpp)

void ViewToggles_SetMixed(bool on)
{
	mixed = on;
}

void ViewToggles_SetPaintWhite(bool on)
{
	paintWhite = on;
}

static bool moduleWire = false;

void ViewToggles_SetModuleWire(bool on)
{
	moduleWire = on;
}

static bool screenNoTextures = false;

void ViewToggles_SetScreenNoTextures(bool on)
{
	screenNoTextures = on;
}

static bool strategyData = false;

void ViewToggles_SetStrategyData(bool on)
{
	strategyData = on;
}

// AVPX LIGHTING (view_toggles.h): what the game was last asked for, lit per pixel with shadows (true) or its Gouraud with none (false).
// The game starts in Gouraud with no shadows (d3d_render.cpp: LightingNow, ShadowVolumesOn), and the editor never asks it otherwise
// until this does, so false is what it holds before the first ask.
static bool askedLit = false;

// Asks the game, through its own commands, as its console would: LIGHTING 2 (per pixel) and SHADOWS 1, or LIGHTING 1 (Gouraud) and SHADOWS 0.
// The game takes them between two frames (ViewSwitches_ApplyAsked), and its own check of the card has the last word. Only on a change.
static void AskForTheLighting(bool lit)
{
	if (lit == askedLit)
	{
		return;
	}

	// The commands take words a console typed, which they may cut up in place, so each gets its own copy
	char lighting[2] = { lit ? '2' : '1', 0 };
	char shadows[2] = { lit ? '1' : '0', 0 };

	LightingCommand(lighting);
	ShadowsCommand(shadows);
	askedLit = lit;
}

void ViewToggles_Apply()
{
	// A screen whose start loaded no textures (load flag 0x80: the hub, Module Linking, Adjacent Modules, Path, Waypoint) draws without them whatever the Textured switch says: its
	// Filled polyline is the hidden-line look (black faces, white edges: inteng's kind 0x10 in white, FUN_0046dae0), its Polygon is white and LIT (kind 2 with flag 2 cleared,
	// FUN_0046db20: Module Linking's View Mode > Filled 0x48).
	host::ViewToggles now = ViewToggles_Now();

	if (screenNoTextures)
	{
		now.textured = false;
	}

	host::GameViewSwitches switches = host::ViewToggles_GameSwitches(now, ViewToggles_GameCanShow());

	if (screenNoTextures && now.drawMode == host::DrawMode::Polygon)
	{
		switches.drawFullBright = 0;
	}

	// STRATEGY DATA's No Textures (0x3a: FUN_00524cc0 -> FUN_00522ab0 -> FUN_0046e700(0x93)) is a WHITE WIREFRAME, the Module Linking look: with load flag 0x80 no texture is loaded (FUN_0046e700 0x46ed57: the table is NULL), so the
	// shape converter makes every textured polygon kind 0xe, a see-through line, with flag 2, unlit (FUN_004ff010 0x4ffc53-0x4ffc62), and FUN_00522ab0 0x522bca paints every level shape 0xffffff; the strategy colours (green has a
	// strategy, red the current object) colour the lines. The untextured polygons (kinds 2 / 3) are left as they are: FILLED, white, LIT (their flag 2 is not set), and a strategy object's in its colour. So here the game lights
	// every polygon (full bright off) and the renderer fills the untextured ones and draws every other one again as a white unlit line over its lit one (R_SetEditorFillUntextured, avpx renderer.h).
	// The Module Linking look (moduleWire) has no fill: FUN_0046daa0 makes every polygon a line there.
	bool const wire = moduleWire || paintWhite;
	bool const fillUntextured = paintWhite && !moduleWire;

	// AVPX LIGHTING (view_toggles.h): on Strategy Data > Normal the level is lit in a lit look, whatever the Gouraud switch says, and the
	// game is told how to draw the marks over it (R_SetEditorTintLook: 0, as before, whenever the level isn't lit)
	bool const strategyNormal = strategyData && !paintWhite && !moduleWire && !screenNoTextures;
	bool const avpxLit = host::ViewToggles_AvPxLit(now, strategyNormal) || (strategyNormal && host::GroundInset_Shown());   // while Sky Map's ground inset is shown, the look is lit

	DrawFullBright = wire ? (fillUntextured ? 0 : 1) : (avpxLit ? 0 : switches.drawFullBright);
	AskForTheLighting(avpxLit);
	R_SetEditorTintLook(host::ViewToggles_TintLook(now, strategyNormal));
	R_SetEditorUntextured(switches.untextured != 0 || wire, wire ? host::kUntexturedColour : switches.untexturedColour);
	R_SetEditorFillUntextured(fillUntextured, host::kUntexturedColour);
	// Every level shape painted white, its plain polygons too (no texture, the file's kinds 2 / 3), on the screens that load no textures and on Strategy Data's No Textures:
	// inteng's FUN_0046da70 (R-1 of view-state-table.md, the hub: FUN_00447550 0x44760f; No Textures: FUN_00522ab0 0x522bca). Elsewhere each keeps its own colour
	R_SetEditorPlainWhite(screenNoTextures || paintWhite);
	WireFrameMode = wire ? host::kWireFrameEverything : switches.wireFrameMode;

	// R-DRAWMODES-1's outlines: Polyline's and Filled polyline's white lines. Set every frame, like the others, so leaving a mode takes its
	// outlines away on the very next frame.
	DrawFilledOutlines = wire ? 0 : switches.filledOutlines;   // the game's own lines carry the colours; white outlines over them would cover them
	DrawFilledOutlinesColour = mixed && switches.filledOutlines ? 0xFF7F00 : switches.outlineColour;
	R_SetEditorMixed(mixed);
	DrawFilledOutlinesLit = switches.outlinesLit;
	DrawFilledOutlinesDepthBias = switches.outlineDepthBias;

	if (switches.gamma != appliedGamma)
	{
		InitialiseGammaSettings(switches.gamma);
		appliedGamma = switches.gamma;
	}

	if (switches.headlight)
	{
		AddTheHeadlight();
	}

	// switches.drawBackFaces goes to the game's DrawBackFaces once the editor's avpx carries R-BACKFACES-1; until then it's always 0, and
	// there's nothing in the game to set
}

void ViewToggles_LevelOpenedAgain()
{
	appliedGamma = -1;   // LevelView_Open gave the game its own gamma (128): the next frame gives it the toggles' again
}
