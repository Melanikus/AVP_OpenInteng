// key_script.h: -keys, a picture run's keys and clicks given on the command line, so the same moves are made on every system and the
// pictures taken along the way can be compared pixel by pixel. Written 2026-12-19 for AVP_OpenInteng. AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// THE SCRIPT: steps separated by commas, no spaces, run one after the other from the first frame after the level is up.
//   wait:N                  N frames with nothing pressed
//   KEY  or  KEY*N          the key goes down, is held N frames (1 when not given), and is let go
//   shift+KEY*N (ctrl+, alt+, joined: ctrl+shift+s)   the modifiers held with the key; a modifier alone is a key too (ctrl*5)
//   click:X:Y  rclick:X:Y  dclick:X:Y                 a left, right or double click at the window's pixel X,Y, in one frame
//   drag:X1:Y1:X2:Y2*N      the left button down at 1, moved in a straight line over N frames, up at 2
//   rdrag:X1:Y1:X2:Y2*N     the same with the right button (the fly camera's mouse turn; Shape Mode's camera turns only so)
//   point:X1:Y1:X2:Y2*N     the pointer moved the same way with NO button down (Object Placement's live Snap To Vertex follows the pointer and
//                           waits for a click: point: then click: at its end; added 2026-12-20)
//   type:TEXT               typed one letter a frame: letters, digits, . and -; _ types a space
//   shot                    the next frame drawn is saved as shot-01.png, shot-02.png, ... (it takes that frame for itself: nothing else is pressed in it)
//   orbit:NAME[:UP[:STEP[:MM[:FROM]]]]   the camera DRIVEN by its own keys round the object, module, light, sound or player start NAME (_ for a space: light_3, sound_2, start_1: the n-th player starting position; module_base2a
//                           for the module when an object has its name too), UP degrees above its centre
//                           (45 when not given, 1 to 89), one stop every STEP degrees round (45: 8 stops, 10 to 360; 360: one stop), MM millimetres from the centre (0 or
//                           not given: from its box's size), the first stop FROM degrees round (0 to 359, 0 when not given: the stops are FROM, FROM + STEP, ...; 0 round
//                           looks along the map's z, so orbit:NAME:45:360:0:45 is one stop between the map's axes, 45 up), with a shot at each stop (key_orbit.h); it
//                           takes as many frames as it needs, at most kKeyScriptOrbitFrames
//   menu:TITLE>ITEM[>ITEM...]   a menu of the editor's BAR, picked the way a mouse does: the pointer goes to the top edge over the TITLE (the hidden bar shows while it is
//                           there), the TITLE is clicked, then each ITEM in the open drop-down (a cascade's row after its item). 2 to 4 parts of 1 to 64 letters (letters, digits,
//                           _ for a space, and . - ( ) / + ' :), each matched to the shown words with the & mark and any shortcut text after a tab taken out, in any case.
//                           It takes the title 2 frames and each item 1 (the bar must be shown a frame before it is pressed). A part the menu has not says which it has,
//                           lets go of the menu (Escape) and the script goes on. Only the bar's menus: the pop-up menus (rclick) are clicked with click.
//   menulit:TITLE>ITEM[>ITEM...]   as menu:, but the last part is only pointed at: the title is clicked (and a cascade's row), the pointer is put on the last item and nothing is
//                           pressed, so that row is lit when the next shot is taken (the menu stays open). The same words, frames and refusals; a part that two rows share is refused too
//   popup:ROW[>ITEM]        a row of the right-click pop-up that is open (the screen's own: rclick opens it), clicked by its words, as menu: clicks the bar's: ROW is matched to the
//                           shown words (letters, digits, _ for a space, ^ for a comma (a comma ends a step), and . - ( ) / + ' :, in any case, the & mark and any shortcut text after a tab taken out); ROW>ITEM clicks a
//                           row that opens a cascade, then the item of that cascade (one frame each). No pop-up open, a row the pop-up has not, or two rows with the same words:
//                           nothing is clicked, the log says which rows there are, and the pop-up is let go of (Escape)
//   popuplit:ROW            the pointer put on that pop-up row and nothing pressed, so the row is lit when the next shot is taken (one frame; the same refusals)
//   camera:X:Y:Z:TURN:LOOK  the camera put at X,Y,Z (millimetres, a minus sign for less than 0), turned TURN (0 to 4095: 0 looks along z, 1024 along x)
//                           and LOOK (-1024 to 1024, a quarter turn up or down), with no roll, in one frame (seen from the next frame drawn, as a key's press is).
//                           The numbers are the ones -at takes, read by -at's own reader
//                           (shot_read.h ShotRead_Numbers), and the editor says "camera: x y z turn look roll" as for a scenario's camera line. So a row
//                           can start from a place the level's own start doesn't give, such as a player start or a window
//   press:WORDS  tick:WORDS  untick:WORDS  field:WORDS   a part of the window of ours that is open (a message, a question, a text window or a form; not a
//                           list window), found BY ITS WORDS and clicked at its middle the way a mouse clicks it, through the same path a real click takes:
//                           press: a button (or a tab's head), tick:/untick: a tick box (its words are the label beside it), field: a box that takes
//                           letters (its words are the label on its row), so the type: after it types there. WORDS: 1 to 64 letters (letters, digits,
//                           _ for a space, and . - ( ) / + ' :), matched to the part's words in any case, the & mark taken out: a part whose words are
//                           exactly these wins, else the one part whose words START with them ("tick:close_an_open_shape's_cuts_too"). No window of ours
//                           open, no part with the words, or two parts with them: nothing is clicked and the log says which parts there are. tick: on a
//                           box already ticked (untick: on one not ticked) clicks nothing and says so. One frame each; the log says what was hit and where
//   reopen                  the open level opened again from its file, as the scenarios' reopen-level does it (a -picture run only; refused, in the log's words, while a plot, AutoLink, a links
//                           delete or All stock maps runs on the level). One frame. For the proofs of what a level change does to what is open (a Play Track's rider copies)
//   gizmo:move:AXIS:MM*N  gizmo:turn:AXIS:DEGREES*N   the gizmo shown now (Object Placement's, the other screens', Shape Mode's piece gizmo) dragged BY ITS HANDLE'S
//                           NAME, the way a mouse drags it: the arrow of AXIS (x, y or z) moves the thing MM millimetres along it, the ring of AXIS turns it DEGREES
//                           about it (a minus sign for the other way; 1 to kKeyScriptMostGizmoMm, 1 to kKeyScriptMostGizmoDegrees), over N frames (15 when not given).
//                           The editor works out, with the gizmo's own sums, a pixel of that handle to press and the pixel to let go at (gizmo.h Gizmo_ScriptDrag);
//                           a turn of a whole number of 15 degrees is made with Shift held, the gizmo's own snap, so it is exactly that turn. No gizmo shown, a
//                           ring the thing has not, or no drag of it on the view: nothing is pressed and the log says why. Else the log says the handle, the press
//                           and the release, what those pixels give, and the thing's place and turn after
// KEY names: a-z, 0-9, up down left right pageup pagedown home end insert delete space enter escape tab backspace f1-f12, lbracket rbracket
// comma period slash semicolon quote minus equals, numpad0-numpad9 numpadplus numpadminus numpadstar numpadslash, shift ctrl alt.
//
// THE SCRIPT IS INPUT FROM OUTSIDE, read as hostile: at most kKeyScriptMostLetters letters and kKeyScriptMostSteps steps, every number
// in its bounds (N 1 to kKeyScriptMostFrames, a pixel 0 to kKeyScriptMostPixel), every name one of the list. Anything else refuses the
// whole script, and the refusal names the step. Nothing here touches the editor: the editor plays the steps (editor_main.cpp, -keys).

#pragma once

#include <stdint.h>

#include <string>
#include <vector>

namespace host
{
	size_t const kKeyScriptMostLetters = 4096;
	size_t const kKeyScriptMostSteps = 256;
	int const kKeyScriptMostFrames = 3000;
	int const kKeyScriptMostPixel = 16383;   // a window's pixel; whether it is inside the window is the editor's check, when the step runs
	size_t const kKeyScriptMostTyped = 128;
	int const kKeyScriptOrbitFrames = 1500;   // the most an orbit step takes (the run is made that long; it ends sooner when the orbit does)
	size_t const kKeyScriptMostOrbitName = 64;
	size_t const kKeyScriptMostMenuParts = 4;       // menu:'s title and its items
	size_t const kKeyScriptMostMenuLetters = 64;    // one part of a menu: step
	int const kKeyScriptMostOrbitMm = 100000;
	int const kKeyScriptMostGizmoMm = 100000;       // gizmo:move's most millimetres
	int const kKeyScriptMostGizmoDegrees = 170;     // gizmo:turn's most degrees (gizmo.h kGizmoScriptMostDegrees: a ring reads -180 to 180)
	int const kKeyScriptGizmoFrames = 15;           // a gizmo drag's frames when no *N is given

	enum class KeyStepKind
	{
		Wait,
		Key,
		Click,
		RightClick,
		DoubleClick,
		Drag,
		Type,
		Shot,
		Orbit,
		Press,       // press:WORDS: text is the words, in lower case with a space for each _
		Tick,        // tick:WORDS
		Untick,      // untick:WORDS
		Field,       // field:WORDS
		Menu,
		Camera,
		Popup,       // popup:ROW[>ITEM]: text is the parts joined by '>', as a Menu step's
		PopupLit,    // popuplit:ROW
		MenuLit,     // menulit:TITLE>ITEM[>ITEM...]: text and frames as a Menu step's
		Gizmo,       // gizmo:move|turn:AXIS:AMOUNT*N: gizmoTurn, gizmoAxis, amount, frames
		Reopen       // reopen: the open level opened again from its file (the harness's reopen-level, editor_main.cpp kHarnessReopen)
	};

	struct KeyStep
	{
		KeyStepKind kind = KeyStepKind::Wait;
		uint8_t key = 0;          // Key: the editor's key number (editor_keys.h)
		bool shift = false;       // Key: the modifiers held with it
		bool ctrl = false;
		bool alt = false;
		int frames = 1;           // Wait, Key, Drag: how many frames the step takes; Type: one a letter; Click, DoubleClick, Shot: as written below
		int x1 = 0, y1 = 0;       // Click, RightClick, DoubleClick, Drag: the window's pixel
		int x2 = 0, y2 = 0;       // Drag: where the button comes up
		bool right = false;       // Drag: the right button (rdrag), else the left
		bool noButton = false;    // Drag: no button at all (point), only the pointer moved
		std::string text;         // Type: the letters (a space already put for each _); Orbit: the subject's name (the same); Menu: the parts, each in lower case with a space for each _, joined by '>'
		int up = 45;              // Orbit: degrees above the subject's centre
		int around = 45;          // Orbit: degrees round from one stop to the next
		int distance = 0;         // Orbit: millimetres from the centre, 0 for the box's own
		int from = 0;             // Orbit: the first stop's degrees round
		int place[3] = { 0, 0, 0 };   // Camera: where it is put, in millimetres
		int turn = 0;                 // Camera: its turn, 0 to 4095
		int look = 0;                 // Camera: its look up or down, -1024 to 1024
		bool gizmoTurn = false;       // Gizmo: a ring (a turn), else an arrow (a move)
		int gizmoAxis = 0;            // Gizmo: 0 x, 1 y, 2 z
		int amount = 0;               // Gizmo: millimetres along the arrow or degrees about the ring, a minus for the other way
	};

	// The script into *steps; false with *why ("step 3 (\"upp*2\"): ...") on anything the format above doesn't allow, and *steps empty
	bool KeyScript_Parse(char const *script, std::vector<KeyStep> *steps, std::string *why);

	// The frames a step takes: Wait / Key / Drag their N, Type one a letter, a click one, a shot none, an orbit at most kKeyScriptOrbitFrames, a menu its parts plus one (2 for the title),
	// a camera one, a popup: one a frame for each of its parts, a popuplit: one
	int KeyScript_StepFrames(KeyStep const &step);

	// The frames the whole script takes
	long KeyScript_Frames(std::vector<KeyStep> const &steps);

	// The key number of a letter that type: types (a-z, 0-9, ., -, space); 0 for any other
	uint8_t KeyScript_KeyOfLetter(char letter);
}
