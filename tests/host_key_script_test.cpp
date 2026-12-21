// The test for -keys' reader (key_script.h): the format's steps are read as written, and a script from outside that the format doesn't
// allow is refused whole, with the step named. Written 2026-12-19 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".
//
// It runs none of the editor. Each check's words say what it proves. The program gives back a non-zero result if any check failed.

#include <stdio.h>

#include <string>
#include <vector>

#include "editor_keys.h"
#include "key_script.h"

using namespace host;

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// The script is refused, nothing is kept, and the refusal's words hold the given part
static void Refused(char const *script, char const *words, std::string const &what)
{
	std::vector<KeyStep> steps(3);
	std::string why;
	bool const read = KeyScript_Parse(script, &steps, &why);

	Check(!read && steps.empty() && why.find(words) != std::string::npos, what + " (said: " + why + ")");
}

int main()
{
	std::vector<KeyStep> steps;
	std::string why;

	printf("key_script: the steps as written\n");
	Check(KeyScript_Parse("wait:5,up*20,shot,left*20,shot,up*20,left*20,shot", &steps, &why) && steps.size() == 8,
		"the example script reads as 8 steps");
	Check(steps.size() == 8 && steps[0].kind == KeyStepKind::Wait && steps[0].frames == 5, "wait:5 is 5 frames of nothing");
	Check(steps.size() == 8 && steps[1].kind == KeyStepKind::Key && steps[1].key == kKeyUp && steps[1].frames == 20, "up*20 is the Up key held 20 frames");
	Check(steps.size() == 8 && steps[2].kind == KeyStepKind::Shot && KeyScript_StepFrames(steps[2]) == 0, "a shot takes no frame");
	Check(KeyScript_Frames(steps) == 5 + 20 + 20 + 20 + 20, "the script's frames are its steps' frames added up (85)");

	Check(KeyScript_Parse("wait:3,reopen,wait:2", &steps, &why) && steps.size() == 3 && steps[1].kind == KeyStepKind::Reopen && steps[1].frames == 1 && KeyScript_Frames(steps) == 3 + 1 + 2, "reopen is one step of one frame: the level opened again");
	Check(!KeyScript_Parse("reopen:2", &steps, &why) && !why.empty(), "reopen takes no number: refused, in words");

	Check(KeyScript_Parse("ctrl+shift+s,alt+f4*2,a,ctrl*5,numpadplus*3,rbracket", &steps, &why) && steps.size() == 6, "modifiers, a modifier alone, and named keys read");
	Check(steps.size() == 6 && steps[0].ctrl && steps[0].shift && !steps[0].alt && steps[0].key == 'S' && steps[0].frames == 1, "ctrl+shift+s holds Ctrl and Shift with S, 1 frame");
	Check(steps.size() == 6 && steps[1].alt && steps[1].key == kKeyF4 && steps[1].frames == 2, "alt+f4*2 holds Alt with F4 for 2 frames");
	Check(steps.size() == 6 && steps[3].key == kKeyCtrl && steps[3].frames == 5, "ctrl*5 holds Ctrl alone 5 frames (the hidden bar shows while Ctrl is held)");
	Check(steps.size() == 6 && steps[4].key == kKeyPadPlus && steps[5].key == kKeyCloseBracket, "numpadplus and rbracket are their keys");

	Check(KeyScript_Parse("click:640:360,rclick:0:0,dclick:10:20,drag:200:200:260:240*10", &steps, &why) && steps.size() == 4, "clicks and a drag read");
	Check(steps.size() == 4 && steps[0].kind == KeyStepKind::Click && steps[0].x1 == 640 && steps[0].y1 == 360 && steps[0].frames == 1, "click:640:360 is one frame at 640,360");
	Check(steps.size() == 4 && steps[1].kind == KeyStepKind::RightClick && steps[2].kind == KeyStepKind::DoubleClick, "rclick and dclick are their kinds");
	Check(steps.size() == 4 && steps[3].kind == KeyStepKind::Drag && steps[3].x2 == 260 && steps[3].y2 == 240 && steps[3].frames == 10 && !steps[3].right,
		"the drag goes to 260,240 over 10 frames, with the left button");
	Check(KeyScript_Parse("rdrag:600:300:700:300*20", &steps, &why) && steps.size() == 1 && steps[0].kind == KeyStepKind::Drag && steps[0].right && steps[0].x1 == 600 &&
		steps[0].x2 == 700 && steps[0].frames == 20, "rdrag is a drag with the right button, 600,300 to 700,300 over 20 frames");
	Check(KeyScript_Parse("point:640:360:760:430*30", &steps, &why) && steps.size() == 1 && steps[0].kind == KeyStepKind::Drag && steps[0].noButton && !steps[0].right &&
		steps[0].x1 == 640 && steps[0].y2 == 430 && steps[0].frames == 30, "point is the pointer moved with no button, 640,360 to 760,430 over 30 frames");
	Check(KeyScript_Parse("drag:1:2:3:4*2,rdrag:1:2:3:4*2", &steps, &why) && steps.size() == 2 && !steps[0].noButton && !steps[1].noButton, "drag and rdrag still press a button");

	Check(KeyScript_Parse("type:Box_01.a-b", &steps, &why) && steps.size() == 1 && steps[0].text == "Box 01.a-b" && steps[0].frames == 10, "type: keeps its letters, _ is a space, a frame each");
	Check(KeyScript_KeyOfLetter('q') == 'Q' && KeyScript_KeyOfLetter('7') == '7' && KeyScript_KeyOfLetter('.') == kKeyPeriod && KeyScript_KeyOfLetter('!') == 0, "a typed letter's key, and none for a letter type: can't type");

	printf("key_script: menulit:TITLE>ITEM (the pointer on a row of the bar's menu, nothing pressed)\n");
	Check(KeyScript_Parse("menulit:Shape>Show_the_new_pieces,menulit:Shape>Textures>All_on,shot,menu:Shape>Textures", &steps, &why) && steps.size() == 4, "menulit: reads as menu: does, two to four parts");
	Check(steps.size() == 4 && steps[0].kind == KeyStepKind::MenuLit && steps[0].text == "shape>show the new pieces" && steps[0].frames == 3 && KeyScript_StepFrames(steps[0]) == 3,
		"menulit:Shape>Show_the_new_pieces is the title clicked and the pointer put on the item: 3 frames, as menu: takes");
	Check(steps.size() == 4 && steps[1].kind == KeyStepKind::MenuLit && steps[1].text == "shape>textures>all on" && steps[1].frames == 4, "a cascade's item is a third part: 4 frames");
	Check(steps.size() == 4 && steps[3].kind == KeyStepKind::Menu && steps[3].text == "shape>textures", "menu: keeps its own kind beside menulit:");

	printf("key_script: ^ is a comma inside a menu's, a pop-up's or a window part's words\n");
	Check(KeyScript_Parse("menu:Level>Lighting:_AvPx^_all_lit,popup:Lighting:_AvPx^_marks_unlit,menulit:Level>Lighting:_as_before_(unlit),press:Apply^_then_Ok", &steps, &why) && steps.size() == 4,
		"a ^ in a menu:, popup:, menulit: or press: part reads, and the comma it stands for does not end the step");
	Check(steps.size() == 4 && steps[0].text == "level>lighting: avpx, all lit" && steps[1].text == "lighting: avpx, marks unlit" && steps[2].text == "level>lighting: as before (unlit)" && steps[3].text == "apply, then ok",
		"each ^ is a comma in the kept words, _ a space, the letters in lower case");

	printf("key_script: popup:ROW (a row of the right-click pop-up)\n");
	Check(KeyScript_Parse("popup:Shape_Mode,popuplit:Shape_Mode,popup:Create_Weapon>Pistol,shot", &steps, &why) && steps.size() == 4, "popup:, popuplit: and a cascade's popup:ROW>ITEM read");
	Check(steps.size() == 4 && steps[0].kind == KeyStepKind::Popup && steps[0].text == "shape mode" && steps[0].frames == 1 && KeyScript_StepFrames(steps[0]) == 1,
		"popup:Shape_Mode is the pop-up row \"shape mode\" clicked, one frame");
	Check(steps.size() == 4 && steps[1].kind == KeyStepKind::PopupLit && steps[1].text == "shape mode" && steps[1].frames == 1, "popuplit:Shape_Mode is the pointer put on that row, nothing pressed, one frame");
	Check(steps.size() == 4 && steps[2].kind == KeyStepKind::Popup && steps[2].text == "create weapon>pistol" && steps[2].frames == 2, "popup:Create_Weapon>Pistol is the row, then the item of its cascade: two frames");
	Check(KeyScript_Parse("popup:Set_Parent_(AvPx)...", &steps, &why) && steps.size() == 1 && steps[0].text == "set parent (avpx)...", "a row's ( ) and . are taken, in lower case");
	Check(KeyScript_Parse("menu:Shape>Slice_the_shape...,popup:Shape_Mode", &steps, &why) && steps.size() == 2 && steps[0].kind == KeyStepKind::Menu && steps[1].kind == KeyStepKind::Popup, "menu: and popup: side by side keep their own kinds");

	printf("key_script: menu:TITLE>ITEM (a menu of the bar)\n");
	Check(KeyScript_Parse("menu:Module>Acoustic_type", &steps, &why) && steps.size() == 1 && steps[0].kind == KeyStepKind::Menu && steps[0].text == "module>acoustic type",
		"menu:Module>Acoustic_type is a menu step with its parts in lower case and _ made a space");
	Check(steps.size() == 1 && steps[0].frames == 3 && KeyScript_StepFrames(steps[0]) == 3, "a title and one item take 3 frames (2 for the title, 1 for the item)");
	Check(KeyScript_Parse("menu:Hierarchy>Sequence>Play,shot,menu:A>b>C>d", &steps, &why) && steps.size() == 3 && steps[0].text == "hierarchy>sequence>play" && steps[0].frames == 4 &&
		steps[2].text == "a>b>c>d" && steps[2].frames == 5, "three and four parts read (4 and 5 frames), a comma ends the step");
	Check(KeyScript_Parse("menu:Edit>Repeat_(1.5)/x+y'z-q", &steps, &why) && steps.size() == 1 && steps[0].text == "edit>repeat (1.5)/x+y'z-q", "the letters . - ( ) / + ' are taken in a part");
	Check(KeyScript_Parse(std::string("menu:T>" + std::string(64, 'a')).c_str(), &steps, &why) && steps.size() == 1 && steps[0].text.size() == 2 + 64, "a part of 64 letters is taken");
	Refused("menu:", "empty part", "menu: with nothing");
	Refused("menu:Module", "menu: takes a title", "a title and no item");
	Refused("menu:Module>", "empty part", "an item that is nothing");
	Refused("menu:>Acoustic", "empty part", "a title that is nothing");
	Refused("menu:a>>b", "empty part", "an empty part between two");
	Refused("menu:a>b>c>d>e", "menu: takes a title", "5 parts");
	Refused(std::string("menu:T>" + std::string(65, 'a')).c_str(), "1 to 64", "a part of 65 letters");
	Refused("menu:a>b!", "which '!' is not", "a letter a menu's words do not take");
	Check(KeyScript_Parse("menu:Options>Polys_Shown:_Textured", &steps, &why) && steps.size() == 1 && steps[0].text == "options>polys shown: textured", "a colon is taken in a part (Texture Map's items have one)");
	Refused("menu:a>b=c", "which '=' is not", "an equals sign inside a part");
	Refused("menu:a>b*2", "which '*' is not", "a star inside a part");
	Refused("up,menu:a>b?", "step 2", "the step is named when the refusal is a menu's");

	printf("key_script: camera:X:Y:Z:TURN:LOOK (the camera put at a place)\n");
	Check(KeyScript_Parse("camera:23698:-7006:108213:3072:0,shot", &steps, &why) && steps.size() == 2 && steps[0].kind == KeyStepKind::Camera && steps[0].place[0] == 23698 &&
		steps[0].place[1] == -7006 && steps[0].place[2] == 108213 && steps[0].turn == 3072 && steps[0].look == 0 && steps[0].frames == 1,
		"camera:23698:-7006:108213:3072:0 (the Sulaco's front window) is one frame's camera step, its minus sign taken");
	Refused("camera:1:2:3:4096:0", "the numbers -at takes", "a turn past 4095 (-at's own bound)");

	printf("key_script: press:, tick:, untick:, field: (a part of our open window, by its words)\n");
	Check(KeyScript_Parse("field:Pieces,type:50,tick:Close_an_open_shape's_cuts_too,press:Slice,untick:Close_each_cut_with_caps,press:Close", &steps, &why) && steps.size() == 6,
		"the slicer's steps by name read: field, type, tick, press, untick, press");
	Check(steps.size() == 6 && steps[0].kind == KeyStepKind::Field && steps[0].text == "pieces" && steps[0].frames == 1 && KeyScript_StepFrames(steps[0]) == 1,
		"field:Pieces is the field with the words \"pieces\", one frame");
	Check(steps.size() == 6 && steps[2].kind == KeyStepKind::Tick && steps[2].text == "close an open shape's cuts too" && steps[2].frames == 1,
		"tick: keeps the ' and makes each _ a space, in lower case");
	Check(steps.size() == 6 && steps[3].kind == KeyStepKind::Press && steps[3].text == "slice" && steps[4].kind == KeyStepKind::Untick && steps[5].kind == KeyStepKind::Press &&
		steps[5].text == "close", "press: and untick: are their own kinds");
	Check(KeyScript_Parse("press:Another_seed,press:OK,press:Set_Parent_(AvPx)...,field:Seed,_chooses_the_planes", &steps, &why) == false, "a comma ends a step, so a label's comma can't be written (its first words are)");
	Check(KeyScript_Parse("press:Another_seed,press:OK,press:Set_Parent_(AvPx)...,field:Seed", &steps, &why) && steps.size() == 4 && steps[0].text == "another seed" &&
		steps[2].text == "set parent (avpx)..." && steps[3].text == "seed", "( ) . and a word's start are taken");
	Check(KeyScript_Parse(std::string("press:" + std::string(64, 'a')).c_str(), &steps, &why) && steps.size() == 1 && steps[0].text.size() == 64, "64 letters are taken");
	Check(KeyScript_Parse("press:bunky0_#98^_carries_riders,press:bunky0_#98", &steps, &why) && steps.size() == 2 && steps[0].text == "bunky0 #98, carries riders" && steps[1].text == "bunky0 #98",
		"a # is a letter of a part's words (Set Parent's rows are \"bunky0 #98, carries riders\"), kept as typed, so a row can be pressed by its number");
	Refused("press:", "1 to 64", "press: with no words");
	Refused("tick:", "1 to 64", "tick: with no words");
	Refused(std::string("field:" + std::string(65, 'a')).c_str(), "1 to 64", "field: with 65 letters");
	Refused("press:a>b", "which '>' is not", "press: with a > (a window's part is one part, not a menu's path)");
	Refused("untick:a!", "which '!' is not", "untick: with a letter a label can't be written with");
	Refused("press:a=b", "which '=' is not", "press: with an equals sign");
	Refused("up,field:a*2", "step 2", "the step is named when the refusal is a window part's");
	Refused("pres:ok", "a click is", "a verb that is almost press: is not one");

	printf("key_script: gizmo:move and gizmo:turn (the shown gizmo's arrow or ring, by its name)\n");
	Check(KeyScript_Parse("gizmo:move:y:-300*15,gizmo:move:x:300,gizmo:turn:z:30*20,gizmo:turn:x:-30", &steps, &why) && steps.size() == 4, "the gizmo demo's steps are read (" + why + ")");
	Check(steps.size() == 4 && steps[0].kind == host::KeyStepKind::Gizmo && !steps[0].gizmoTurn && steps[0].gizmoAxis == 1 && steps[0].amount == -300 && steps[0].frames == 15,
		"move y -300 over 15 frames");
	Check(steps.size() == 4 && steps[1].gizmoAxis == 0 && steps[1].amount == 300 && steps[1].frames == host::kKeyScriptGizmoFrames, "no *N: the gizmo drag's own 15 frames");
	Check(steps.size() == 4 && steps[2].gizmoTurn && steps[2].gizmoAxis == 2 && steps[2].amount == 30 && steps[2].frames == 20 && steps[3].amount == -30, "turn z 30 over 20, turn x -30");
	Check(KeyScript_Parse("gizmo:move:z:100000,gizmo:turn:y:170", &steps, &why) && steps.size() == 2, "the most: 100 m, 170 degrees");
	Refused("gizmo:move:y:0", "gizmo takes", "no amount");
	Refused("gizmo:turn:y:171", "gizmo takes", "a turn past 170 degrees (a ring reads -180 to 180)");
	Refused("gizmo:move:y:100001", "gizmo takes", "a move past 100 m");
	Refused("gizmo:move:w:30", "gizmo takes", "an axis that isn't x, y or z");
	Refused("gizmo:slide:x:30", "gizmo takes", "a handle kind that isn't move or turn");
	Refused("gizmo:move:x:+30", "gizmo takes", "a plus sign (only a minus is written)");
	Refused("gizmo:move:x:--30", "gizmo takes", "two minus signs");
	Refused("gizmo:move:x", "gizmo takes", "no amount at all");
	Refused("gizmo:move:x:30:5", "gizmo takes", "a number too many");
	Refused("gizmo:move:x:30*0", "frames, 1 to", "a drag of no frames");
	Refused("gizmo:move:X:30", "gizmo takes", "an axis in capitals (the words are written as the log writes them)");

	printf("key_script: orbit's first stop and its one-stop step (orbit:NAME:UP:STEP:MM:FROM)\n");
	Check(KeyScript_Parse("orbit:minigun0:45:360:0:45", &steps, &why) && steps.size() == 1 && steps[0].up == 45 && steps[0].around == 360 && steps[0].distance == 0 &&
		steps[0].from == 45, "one stop, 45 up, 45 round is read (" + why + ")");
	Check(KeyScript_Parse("orbit:bunky0:35:90", &steps, &why) && steps.size() == 1 && steps[0].from == 0, "with no FROM the first stop is at 0, as before");
	Refused("orbit:a:45:45:0:360", "the first stop 0 to 359", "a first stop of 360 degrees");
	Refused("orbit:a:45:361", "step 10 to 360", "a step past 360");
	Refused("orbit:a:45:45:0:45:1", "orbit takes", "a number too many");

	printf("key_script: a script the format doesn't allow is refused whole, the step named\n");
	Refused("", "1 to 4096", "an empty script");
	Refused("up, left", "a space", "a space anywhere");
	Refused("up,\xe9", "plain printable", "a letter past plain ASCII");
	Refused("up,,left", "step 2", "two commas in a row");
	Refused("up,", "step 2", "a comma at the end");
	Refused("upp*2", "\"upp\" is not a key", "a name that isn't a key");
	Refused("up*0", "1 to 3000", "a key held 0 frames");
	Refused("up*3001", "1 to 3000", "a key held past the most frames");
	Refused("up*-1", "1 to 3000", "a sign in a number");
	Refused("up*99999999999", "1 to 3000", "a number far past the most (no overflow)");
	Refused("wait:0", "wait takes", "a wait of 0 frames");
	Refused("wait:x", "wait takes", "a wait that isn't a number");
	Refused("shift+shift+a", "each at most once", "a modifier twice");
	Refused("super+a", "is not shift+", "a modifier that isn't one");
	Refused("click:1:2:3", "a click is", "a click with three numbers");
	Refused("click:16384:0", "0 to 16383", "a click past the most pixel");
	Refused("hover:1:2", "a click is", "a verb that isn't one");
	Refused("menulit:", "menulit: has an empty part", "menulit: with nothing");
	Refused("menulit:Shape", "menulit: takes a title", "menulit: with a title and no item");
	Refused("menulit:Shape>", "menulit: has an empty part", "menulit: with an item that is nothing");
	Refused("menulit:a>b>c>d>e", "menulit: takes a title", "menulit: with 5 parts");
	Refused("menulit:a>b!", "which '!' is not", "menulit: with a letter a menu's words do not take");
	Refused(std::string("menulit:T>" + std::string(65, 'a')).c_str(), "1 to 64", "menulit: with a part of 65 letters");
	Refused("popup:", "popup:", "popup: with no row");
	Refused("popup:a>", "popup:", "popup: with an empty second part");
	Refused("popup:a>b>c", "popup:", "popup: with three parts");
	Refused("popup:a!b", "popup:", "popup: with a letter a row can't have");
	Refused(std::string("popup:" + std::string(65, 'a')).c_str(), "1 to 64", "popup: with a part of 65 letters");
	Refused("popuplit:", "popuplit:", "popuplit: with no row");
	Refused("popuplit:a>b", "popuplit:", "popuplit: with two parts (it only lights a row of the pop-up itself)");
	Refused("drag:1:2:3*5", "drag takes", "a drag with three numbers");
	Refused("drag:1:2:3:4*0", "its frames", "a drag of 0 frames");
	Refused("rdrag:1:2:3*5", "rdrag takes", "an rdrag with three numbers");
	Refused("point:1:2:3*5", "point takes", "a point with three numbers");
	Refused("point:1:2:3:4*0", "its frames", "a point of 0 frames");
	Refused("type:a!b", "type takes letters", "type: with a letter it can't type");
	Refused("type:", "1 to 128", "type: with nothing");
	Refused(std::string("type:" + std::string(129, 'a')).c_str(), "1 to 128", "type: past 128 letters");
	Refused(std::string(4097, 'a').c_str(), "1 to 4096", "a script past 4096 letters");

	std::string many;

	for (int i = 0; i < 257; i++)
	{
		many += i ? ",a" : "a";
	}

	Refused(many.c_str(), "at most 256 steps", "257 steps");
	many.resize(many.size() - 2);
	Check(KeyScript_Parse(many.c_str(), &steps, &why) && steps.size() == 256, "256 steps are taken");

	printf(checksFailed ? "key_script: %d checks FAILED\n" : "key_script: every check passed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
