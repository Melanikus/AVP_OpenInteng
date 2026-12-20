// The test of key_reader (openinteng/platform/windows/key_reader.cpp): while a scenario drives the editor the real keyboard is not read (Bishop 2026-11-16: a person holding Shift at the computer
// turned a scenario's S into Shift+S); outside a scenario it is, as inteng reads it. The real keyboard is a stand-in that says Shift is held. Written 2026-11-16 by Melanikus
// (Dietrich) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>
#include <string.h>

#include <string>

#include <windows.h>

#include "key_reader.h"

static int checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// the person at the computer holds Shift (and nothing else)
static bool ShiftHeldByThePerson(int vk)
{
	return vk == VK_SHIFT;
}

// THE WINDOW LAYER'S KEYBOARD. key_reader.cpp's default real reader asks the window layer (openinteng/platform/shared/editor_window.h, EditorWindow_KeyHeld, the real keyboard on every
// system). That layer's own file (a window and its message loop) is not linked into this test, so a stand-in answers here: the Control key is held and no other, and each call is counted,
// so the test can see which reads reach it.
static int askedOfTheWindowLayer = 0;

bool EditorWindow_KeyHeld(int vk)
{
	askedOfTheWindowLayer++;
	return vk == VK_CONTROL;
}

int main()
{
	bool table[256];

	memset(table, 0, sizeof(table));

	// the default reader (nothing was put in its place) is the window layer's keyboard, and only when no scenario drives the editor
	host::KeyReader_SetRealReader(nullptr);
	Check(host::KeyReader_Held(VK_CONTROL, table, false) && !host::KeyReader_Held(VK_MENU, table, false) && askedOfTheWindowLayer == 2, "the default real keyboard is the window layer's: Control held, Alt not, two questions asked");
	Check(!host::KeyReader_Held(VK_CONTROL, table, true) && askedOfTheWindowLayer == 2, "a scenario drives the editor: the window layer is not even asked");

	host::KeyReader_SetRealReader(ShiftHeldByThePerson);

	Check(!host::KeyReader_Held(VK_SHIFT, table, true), "a scenario drives the editor: the person's real Shift is not read");
	Check(host::KeyReader_Held(VK_SHIFT, table, false), "no scenario: the real Shift is read, as inteng reads it");

	table[VK_SHIFT] = true;
	Check(host::KeyReader_Held(VK_SHIFT, table, true), "a scenario's own posted Shift (the table) is held");
	table[VK_SHIFT] = false;

	table[VK_DELETE] = true;
	Check(host::KeyReader_Held(VK_DELETE, table, true) && host::KeyReader_Held(VK_DELETE, table, false), "a key in the table is held in both");
	Check(!host::KeyReader_Held(VK_CONTROL, table, true) && !host::KeyReader_Held(VK_CONTROL, table, false), "a key neither says is not held");
	Check(!host::KeyReader_Held(-1, table, false) && !host::KeyReader_Held(256, table, false), "a key number outside 0..255 is not held");
	Check(!host::KeyReader_Held(VK_DELETE, nullptr, true), "no table: only the real keyboard, and not in a scenario");

	printf("%d checks failed\n", checksFailed);
	return checksFailed ? 1 : 0;
}
