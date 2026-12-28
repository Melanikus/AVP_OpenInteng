// shape_mode.h: SHAPE MODE, THE SCREEN THAT SHOWS ONE SHAPE ALONE AND THE PIECES IT BREAKS INTO. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code:
// see License.txt, "AVP_OpenInteng's own code".
//
// WHY. Asked for on 2026-12-18: a POC of "shape mode", also reached by right-clicking a shape that may be broken in
// Object Placement, with the slicer (openinteng/engine/model/shape_slicer.h), so a mapper can see how a thing breaks. This is the SCREEN's part, in steps:
//   1. (this file now) The screen exists, the shape of one placed object is shown alone, turned and zoomed, and the pieces it already has (SHPFRAGS > SUBSHAPE, each with
//      its FRAGDATA and FRAGLOCN) can be shown in place.
//   2. The slicer's controls and the cut lines drawn on the shape. 3. The destruction played as the game throws it. 4. Apply: the pieces written to the level.
//
// THE ENTRY: two ways.
//   - The hub's Mode > Shape Mode (ours, after Sky Map; IntengWork::ShapeModeEnter). With nothing chosen the screen is empty and says how to choose one.
//   - Object Placement's right-click pop-up, last row "Shape Mode": with a placed object selected, its shape is taken (ShapeMode_Take) and the screen shown;
//     its Mode > Exit goes back to Object Placement. A placed object that "may break" is any placed object, and the screen SAYS whether the game would break it
//     (its strategy's integrity, the rule of pvisible.cpp: 20 or less breaks) instead of hiding the row from the ones that don't: a mapper can want to fix that.
//
// THE SCREEN is the stand-in "Shape Mode", the last of inteng_menus.cpp's screens (as Sky Map's). The level is hidden (every module and object) and the shape is drawn
// by the game's own renderer as solid triangles (LevelView_WorldTriangles, the solid group), about the middle of its box, made the same size whatever the shape's own
// (kShapeModeDrawRadius), so a barrel and a window pane are seen alike. The camera goes round it (orbit_camera.h): the right mouse button drags it round, A nearer, Z
// farther, as on Sky Map. NOTHING IS WRITTEN to the level by this step.
//
// THE RULES (a level's bytes are hostile; Tao 1 and 3). The shape is read through ShapeEdit_Read (every count checked against the bytes), a piece through
// ReadShapeModel too, and a piece whose bytes can't be read is left out and said, never guessed at. The most drawn is kShapeModeMostPolygons polygons.

#pragma once

#include "shape_mode_origin.h"   // ShapeMode_SetFromPlacement, ShapeMode_CameFromPlacement
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <string>
#include <vector>

#include "inteng_menus.h"
#include "shape_pieces.h"   // the slicer's settings and what it gives

class File_Chunk;      // the game's chunk library
class OpenLevelFile;   // the editor's own open of a level
struct FlyCamera;      // level_view.h

namespace host
{
	// The Shape menu's items: ours, after Sky Map's 0x734a to 0x7351 and the Lighting looks (docs/inteng/menu-status.json, the stand-in "Shape Mode")
	int32_t const kShapeModeResetCommand = 0x7360;    // Shape > Reset the view
	int32_t const kShapeModePiecesCommand = 0x7361;   // Shape > Show the pieces in place (and back to the shape)
	int32_t const kShapeModeSliceCommand = 0x7362;    // Shape > Slice the shape...: the slicer's window (shape_mode_window.h)
	int32_t const kShapeModeNewPiecesCommand = 0x7363;   // Shape > Show the new pieces (and back to the shape)
	int32_t const kShapeModeTexturesCommand = 0x7364;    // Shape > Textures (on, or flat tints)
	int32_t const kShapeModePiecesListCommand = 0x7365;  // Shape > Pieces...: the list of the shape's own pieces (the stack view)
	int32_t const kShapeModePullApartCommand = 0x7366;   // Shape > Display overlapping shapes: pieces that share a place drawn side by side
	int32_t const kShapeModePlayCommand = 0x7367;        // Shape > Play the break (P)
	int32_t const kShapeModeApplyCommand = 0x7368;       // Shape > Apply the new pieces...: the new pieces written into the level, after a question
	int32_t const kShapeModePutBackCommand = 0x7369;     // Shape > Put the applied pieces back: the way back of the last Apply
	int32_t const kShapeModeHelpCommand = 0x736c;        // Mode > Help: the table of what each item of the Shape menu does (shape_mode_help.h)
	int32_t const kShapeModeRemoveCommand = 0x736b;      // Shape > Remove the pieces...: the shape's own pieces (or its link to a fragment type) taken out of the level, after a question
	int32_t const kShapeModeDeleteCommand = 0x736d;      // Shape > Delete the picked piece (the Delete key does the same): the piece the gizmo has picked, taken out of the working pieces
	int32_t const kShapeModeEditCommand = 0x736a;        // Shape > Edit the pieces (gizmo): pieces picked, moved and turned by hand

	// The shape is drawn about as big as this (millimetres of the game's view: the farthest corner from the middle)
	double const kShapeModeDrawRadius = 2000.0;

	// The Shape Mode screen's number: the screen named "Shape Mode" (one of inteng_menus.cpp's stand-in screens), or kIntengScreenCount when the menus have none
	inline size_t ShapeModeScreen_Number()
	{
		for (size_t s = 0; s < kIntengScreenCount; s++)
		{
			if (strcmp(kIntengScreens[s].name, "Shape Mode") == 0)
			{
				return s;
			}
		}

		return kIntengScreenCount;
	}

	inline bool ShapeModeScreen_Is(size_t screen)
	{
		return screen < kIntengScreenCount && screen == ShapeModeScreen_Number();
	}

	// THE KEYS THE SCREEN OWNS: A and Z (the camera nearer and farther) and P (Play, step 3). Every other key does nothing here (editor_main.cpp): the level behind is hidden, and its
	// keys (Delete, the zoom, the fly keys, the camera slots, Object Placement's) are not this screen's to press
	inline bool ShapeMode_OwnsKey(int key)
	{
		return key == 'A' || key == 'Z' || key == 'P';
	}

	// Takes the shape of the placed object whose 8-byte ID is id (the level's own bytes, through the edit store, so an earlier edit is seen) and holds it for the screen,
	// with the pieces it already has. True: held, *words the status line's (what the shape is, and whether the game would break the object). False: nothing is held
	// that wasn't, *words says why. Changes nothing in the level.
	bool ShapeMode_Take(File_Chunk *level, OpenLevelFile const *store, uint8_t const *id, std::string *words);

	// THE HELD SHAPE BELONGS TO ONE OPEN OF A LEVEL (level_file.h LevelIdentity; the open ShapeMode_Take took it on). Its number, its cut pieces, a trial's pieces and the way
	// back of the last Apply are that open's: in a level opened after it the same number may name another shape. True, ONCE, when the level at hand is no longer that open:
	// everything held is let go, and NOTHING of the level open now is read or written for it (a trial's pieces went with their level). *words say so. The editor asks once
	// a frame and leaves the screen; every function below that writes the level asks first too. Compared by the open alone: Shape Mode's own writes swap the level.
	bool ShapeMode_LetGoOfAnotherOpens(std::string *words);

	// True when a shape is held; what it says when the screen is shown, and what the harness's state line says ("off" when none)
	bool ShapeMode_Has();
	std::string ShapeMode_Words();
	std::string ShapeMode_StateWords();

	// Entered from Object Placement's pop-up (its Exit goes back there) or from the hub's menu (its Exit goes to the hub): shape_mode_origin.h holds the flag

	// Every screen change (editor_main.cpp OnScreenChanged): entering keeps the level's camera, leaving gives it back and lets go of the shape
	void ShapeMode_ScreenChanged(size_t was, size_t now, FlyCamera *camera);

	// THE SLICER (step 2). The shape is made into one mesh when it is taken (model::PieceMeshFromShape: a polygon of 5 corners, or a texture list that is missing, says why it can't
	// be cut). ShapeMode_Slice cuts it with the settings (model::SliceShape, the same numbers and seed always give the same pieces) and holds the answer: the cut lines are drawn on
	// the shape, and the new pieces can be shown (pulled apart a little, to be seen). Nothing is written to the level: the pieces are the screen's until Apply (step 4).
	model::SliceSettings ShapeMode_Settings();                                                    // the settings last used (the defaults before any slice)
	bool ShapeMode_CanSlice(std::string *why);                                                    // false, with why, when no shape is held or the shape can't be made into a mesh
	bool ShapeMode_Slice(model::SliceSettings const &settings, std::string *words);               // true: pieces made, *words says how many; false: nothing made, *words says why
	std::string ShapeMode_SliceWords();                                                           // what the last slice said ("" when none yet)
	// THE STACK VIEW of the shape's own pieces: how many, at how many places, how many in one, how many different, a set repeated, and each piece in a row; clicking a row lights that piece
	std::string ShapeMode_PiecesSummary();                                                        // "" when the shape has no pieces of its own
	std::vector<std::string> ShapeMode_PieceRows();                                               // each piece: number, faces, place, "same as #n", how many sit at its place
	void ShapeMode_LightPiece(int index);                                                         // -1: none lit
	std::string ShapeMode_TogglePullApart();                                                      // pieces that share a place drawn side by side, or together
	bool ShapeMode_PullApartIsOn();

	// PLAY THE BREAK (P): the object breaks as the game breaks it, in its room, with its own explosion and the engine's own dynamics moving the pieces until they are gone; then the level is loaded
	// again so everything is as it was. ShapeMode_PlayStart: the words (why not, or that it plays). ShapeMode_PlayFrame: every frame on the screen, with the frame's seconds: steps the game and says
	// what it saw ("" when nothing is playing)
	// APPLY (step 4): the slicer's pieces written into the level as the shape's own pieces (openinteng/modes/shape-mode/shape_pieces_write.h): the only step of the screen that changes the level, and only on the mapper's
	// yes. ShapeMode_ApplyAsk: false, with why, when there is nothing to apply or it can't be now; else the words of the question, and whether pieces or a fragment type the shape holds are replaced.
	// ShapeMode_Apply: writes them; *words says what was done or why not. ShapeMode_PutBackApplied: the way back, while nothing else was changed since.
	bool ShapeMode_ApplyAsk(std::string *question, bool *replaces, std::string *why);
	bool ShapeMode_Apply(bool replaceExisting, std::string *words);

	// REMOVE THE PIECES (Shape > Remove the pieces...): the question (what the shape holds now, which objects use it, what the game then does, and for THIS shape whether its file is in the
	// shape folder now) and, on the mapper's yes, the pieces taken out through the writer (ShapePieces_Remove), with the same way back as Apply's (ShapeMode_PutBackApplied). False from
	// RemoveAsk, with *why: nothing to ask (no shape, cut pieces not applied on the screen, a play running, Gravity on, or the shape has no pieces and no type).
	bool ShapeMode_RemoveAsk(std::string *question, std::string *why);
	bool ShapeMode_Remove(std::string *words);
	std::string ShapeMode_PutBackApplied();

	// THE PIECE GIZMO (step B): Shape > Edit the pieces takes the slicer's pieces (or, with none cut, the shape's own, as a copy for editing), draws them in place, and lets one be picked with a click and
	// moved by an arrow or turned by a ring (gizmo.h, the maths the other gizmos use). A move changes the piece's PLACE (its FRAGLOCN); a turn has no home in the file (a piece has a place and no turn), so
	// it is baked into the piece's own points about its centre. Nothing is written to the level until Apply; re-slicing with hand edits present asks first.
	std::string ShapeMode_ToggleEdit();
	bool ShapeMode_EditPress(int32_t x, int32_t y);                     // the screen's left press (editor pixels): true when the gizmo or a pick took it
	bool ShapeMode_EditPointer(int32_t x, int32_t y, bool shift);       // the pointer moved: true while a drag has it
	bool ShapeMode_EditRelease();                                       // the left button let go: true when a drag ended
	bool ShapeMode_EditEscape();

	// For a test script's gizmo:move and gizmo:turn (key_script.h; added 2026-12-20): the piece gizmo shown now, with the camera a press is read by (false when none is
	// shown, a drag is held, or a press can't start one now); and the picked piece as the screen holds it: "piece N at X Y Z, first point X Y Z" (a turn lives in the
	// points, so the first point says where the turn has left it), "" when none is picked
	struct GizmoShown;
	bool ShapeMode_GizmoShown(GizmoShown *shown);
	std::string ShapeMode_PickedPieceWords();

	// DELETE THE PICKED PIECE (the gizmo's: Shape > Delete the picked piece, and the Delete key on this screen): the piece picked with the gizmo is taken out of the working pieces (the shape's own, shown for
	// editing, or the sliced ones), nothing is written to the level before Apply (a deleted piece comes back when Shape Mode is left without applying, or by slicing again). The words say what was done, or why
	// not: not editing, no piece picked, a drag going, a play running, or it is the last piece (Shape > Remove the pieces... takes all of them out). Never touches the level behind.
	std::string ShapeMode_DeletePicked();

	// CUT PIECES NOT APPLIED. The pieces the slicer cuts and the moves and deletes made with the gizmo live in the screen only, until Apply writes them into the level; leaving Shape Mode (or closing the editor) threw them away and said
	// "nothing was changed" (a mapper's report, 2026-12-18: he cut, moved, saved the level, played it, and nothing broke). HasUnapplied: the screen holds working pieces that are not in the level (cut ones, or the shape's own with a hand edit:
	// the shape's own pieces shown for editing and not touched are only a copy of what the level holds). UnappliedCount: how many. UnappliedNote: a plain sentence for a save made while the screen is up.
	bool ShapeMode_HasUnapplied();
	size_t ShapeMode_UnappliedCount();
	std::string ShapeMode_UnappliedNote();

	// The editor's log gets one line for the answer to the question about them: when ("leaving Shape Mode", "closing the editor") and the answer ("Apply", "Leave out", "Go back")
	void ShapeMode_LogAnswer(char const *when, char const *answer);

	// An Apply or a Remove of this visit is in the level (Put the applied pieces back can still undo it): for the words of the Exit
	bool ShapeMode_HasApplied();

	// What the status line says when Shape Mode is left: that cut pieces were left out (the question was answered Leave out), that an Apply or Remove of this visit is in the level, or that nothing was changed
	std::string ShapeMode_ExitWords();                                        // Esc: true when it gave a drag up
	void ShapeMode_EditFrame(int32_t viewX, int32_t viewY, int32_t viewWidth, int32_t viewHeight);
	void ShapeMode_EditAfterEyes();   // made again with the frame's own camera, after the other gizmos' (they share the overlay's one slot of extra lines: the last to write wins)   // each frame before the level is drawn: the gizmo on the picked piece

	std::string ShapeMode_PlayStart();
	std::string ShapeMode_PlayFrame(double seconds);
	bool ShapeMode_Playing();
	// A PLAY ENDED NOW, and its trial: the slicer's pieces a play put into the level for the look are taken out, and the view loaded as it was. Every way off the screen calls it, and
	// so does the window's close, before it asks or saves anything (a trial in the level reads as a change, and a save would keep it). Nothing playing: nothing done. True when no
	// trial piece is in the level after it; false when they could not be taken out, with *failed (when given) saying why ("; the trial pieces could NOT be taken out ...")
	bool ShapeMode_EndPlay(std::string *failed);
	// The notes of a Play that ended, when they are too long for the status line (it cuts what is wider than its room): given once, then empty. The editor shows them in a window (ShapeModeWindow_OpenPlayNotes)
	std::string ShapeMode_PlayNotesForWindow();

	std::string ShapeMode_ToggleTextures();                                                       // Shape > Textures: on or off, the words
	std::string ShapeMode_ToggleNewPieces();                                                      // the new pieces shown, or the shape again: the words

	// Shape > Reset the view / Show the pieces in place: the words for the status line
	std::string ShapeMode_ResetView();
	std::string ShapeMode_TogglePieces();

	// The camera of a frame on the screen: round the shape, from the keys' zoom (-1 nearer, +1 farther) and the mouse's turn and look since the last frame (4096ths).
	// False when no shape is held (the fly camera moves as before)
	bool ShapeMode_CameraFrame(FlyCamera *camera, int zoom, double seconds, int turn4096, int look4096);

	// Every frame (before the view is drawn): on the screen the level is hidden and the shape's triangles given; off it, what was hidden is shown again
	void ShapeMode_Frame(bool onTheScreen);
}
