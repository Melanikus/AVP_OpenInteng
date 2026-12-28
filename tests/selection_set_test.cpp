// The test for the set of selected objects (selection.h): Shift+click adds or takes out, a plain pick makes one, "L" clears. Written 2026-11-15
// by Melanikus (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt. No window, none of the game.

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include <string>

#include "selection.h"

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

static Selected Obj(uint8_t first)
{
	Selected s = { SelectedKind::Object, 0, { first, 1, 2, 3, 4, 5, 6, 7 } };
	return s;
}

static bool LastIs(uint8_t first)
{
	Selected const now = Selection_Get();
	return now.kind == SelectedKind::Object && now.objectId[0] == first;
}

int main()
{
	puts("The set of selected objects:");

	// no level has been counted yet: the bound is the number of objects the open level holds, so nothing is added until it is told
	Check(!Selection_Toggle(Obj(1)) && Selection_SetCount() == 0 && Selection_Bound() == 0, "before a level is counted nothing can be added");

	Selection_SetBound(100);
	Selection_Clear();
	Check(Selection_SetCount() == 0, "empty at the start");
	Check(Selection_Toggle(Obj(1)) && Selection_Toggle(Obj(2)) && Selection_Toggle(Obj(3)) && Selection_SetCount() == 3 && LastIs(3),
		"Shift+click adds, and the last one added is the one the panel shows");
	uint32_t const before = Selection_Changes();
	Check(Selection_Toggle(Obj(2)) && Selection_SetCount() == 2 && LastIs(3) && Selection_Changes() != before, "Shift+click on one in the set takes it out");
	uint8_t id[kSelectionIdBytes];
	Check(Selection_SetMember(0, id) && id[0] == 1 && Selection_SetMember(1, id) && id[0] == 3 && !Selection_SetMember(2, id), "the others keep their order");
	Check(Selection_Toggle(Obj(3)) && LastIs(1) && Selection_SetCount() == 1, "taking out the last shown makes the last one left the shown one");
	Check(Selection_Toggle(Obj(1)) && Selection_SetCount() == 0 && Selection_Get().kind == SelectedKind::Nothing, "taking out the only one leaves nothing");

	Selection_Toggle(Obj(1));
	Selection_Toggle(Obj(2));
	Check(Selection_Set(Obj(9)) && Selection_SetCount() == 1 && LastIs(9), "a plain pick makes the set that one object");
	Selected module = { SelectedKind::Module, 4, { 0 } };
	Check(Selection_Set(module) && Selection_SetCount() == 0, "a module makes the set empty");
	Check(Selection_Toggle(Obj(5)) && Selection_SetCount() == 1 && LastIs(5), "and Shift+click on an object after a module starts a set of objects");
	Selection_Toggle(Obj(6));
	Selection_Clear();
	Check(Selection_SetCount() == 0 && Selection_Get().kind == SelectedKind::Nothing, "L (Selection_Clear) deselects all");

	Selected none = { SelectedKind::Object, 0, { 0 } };
	Check(!Selection_Toggle(none) && !Selection_Toggle(module) && Selection_SetCount() == 0, "a nameless object or a module can't be toggled in");

	// THE SET HOLDS AS MANY OBJECTS AS THE LEVEL HAS (S-19): the bound is the level's own count, told at each open and swap, and no number of ours. A level of 300 objects: 300 are held, the 301st is refused
	Selection_SetBound(300);
	for (int i = 0; i < 300; i++)
	{
		Selected s = { SelectedKind::Object, 0, { (uint8_t)(i & 255), (uint8_t)(i >> 8), 1, 0, 0, 0, 0, 0 } };
		Selection_Toggle(s);
	}

	Selected extra = { SelectedKind::Object, 0, { 0xAA, 0xBB, 1, 0, 0, 0, 0, 0 } };
	Check(Selection_SetCount() == 300 && Selection_Bound() == 300, "a level of 300 objects: all 300 are selected (no cap of 256)");
	Check(!Selection_Toggle(extra) && Selection_SetCount() == 300, "the 301st distinct object is refused: the level has none");
	Selected again = { SelectedKind::Object, 0, { 5, 0, 1, 0, 0, 0, 0, 0 } };
	Check(Selection_Add(again) && Selection_SetCount() == 300, "an object already in the full set stays (Add changes nothing)");
	Check(Selection_Toggle(again) && Selection_SetCount() == 299 && Selection_Toggle(extra) && Selection_SetCount() == 300, "one taken out from a full set makes room for one more");

	// a smaller level swapped in: the bound is its count, and the set it had is let go of by the swap (Selection_Clear) before the next pick
	Selection_Clear();
	Selection_SetBound(5);
	for (int i = 0; i < 9; i++)
	{
		Selected s = { SelectedKind::Object, 0, { (uint8_t)(i + 10), 0, 1, 0, 0, 0, 0, 0 } };
		Selection_Toggle(s);
	}

	Check(Selection_SetCount() == 5 && Selection_Bound() == 5, "a level of 5 objects: 5 are held and the rest are refused");
	Selection_Clear();
	Selection_SetBound(100);

	PickReport report;
	memset(&report, 0, sizeof(report));
	report.found = PickFound::Object;
	Selection_Clear();
	memcpy(report.objectId, Obj(7).objectId, kSelectionIdBytes);
	std::string const first = Selection_UsePickToggling(report);
	Check(first == "1 object selected", "the words after a Shift+click say how many: " + first);
	std::string const second = Selection_UsePickToggling(report);
	Check(second == "0 objects selected" && Selection_SetCount() == 0, "and again takes it out: " + second);

	// THE HUB'S SHIFT+CLICK ONLY ADDS (FUN_00444750, d-f-1:53613-53636: one already in the list stays): Selection_Add and Selection_UsePickAdding
	Selection_Clear();
	Check(Selection_Add(Obj(1)) && Selection_Add(Obj(2)) && Selection_SetCount() == 2 && LastIs(2), "Selection_Add adds objects to the set");
	uint32_t const addedAt = Selection_Changes();
	Check(Selection_Add(Obj(1)) && Selection_SetCount() == 2 && LastIs(2) && Selection_Changes() == addedAt, "one already in the set stays: nothing changes, not even which is the last");
	Check(!Selection_Add(none) && !Selection_Add(module) && Selection_SetCount() == 2, "a nameless object or a module can't be added");
	Selection_Clear();
	std::string const added = Selection_UsePickAdding(report);
	Check(added == "1 object selected", "UsePickAdding: a Shift+click adds, and says how many: " + added);
	std::string const addedAgain = Selection_UsePickAdding(report);
	Check(addedAgain == "1 object selected" && Selection_SetCount() == 1, "and again leaves it in, where UsePickToggling takes it out: " + addedAgain);

	printf("%s\n", checksFailed ? "SOME CHECKS FAILED" : "all checks ok");
	return checksFailed ? 1 : 0;
}
