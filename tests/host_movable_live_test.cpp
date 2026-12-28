// host_movable_live_test.cpp: movable_live.h, the gizmo's dragged thing drawn where the drag has it (the owner's "the object doesn't move with it"): which thing each drawing question
// matches (a special object by its kind and number, the five movable kinds mapped to the four special kinds; a placed hierarchy by its ID, or by its number when the ref has none; a
// virtual object by its ID), nothing after Clear or for a kind of no icon, and the state line's currenticon. Written 2026-11-19 by Melanikus (Frost) for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>
#include <string.h>

#include <string>

#include "movable_live.h"
#include "state_line.h"

static int checks = 0, checksFailed = 0;

static void Check(bool ok, std::string const &what)
{
	checks++;

	if (!ok)
	{
		checksFailed++;
	}

	printf("  %s  %s\n", ok ? "ok" : "FAILED", what.c_str());
}

static host::MovablePose PoseAt(int32_t x, int32_t y, int32_t z)
{
	host::MovablePose pose;

	pose.place[0] = x;
	pose.place[1] = y;
	pose.place[2] = z;
	pose.turn[0] = 0.5f;
	pose.turn[3] = 0.866f;
	return pose;
}

int main()
{
	host::MovablePose got;
	host::MovableRef ref;
	uint8_t const idA[8] = { 1, 2, 3, 4, 5, 6, 7, 8 }, idB[8] = { 9, 9, 9, 9, 9, 9, 9, 9 };

	printf("NOTHING DRAGGED\n");
	Check(!host::MovableLive_PoseOfSpecial(host::SpecialKind::PlayerStart, 0, &got) && !host::MovableLive_PoseOfHierarchy(idA, 0, &got) &&
		!host::MovableLive_PoseOfVirtual(idA, &got), "no drag: every thing is drawn as the level holds it");

	printf("A SPECIAL OBJECT\n");
	ref.kind = host::MovableKind::BadGuy;
	ref.number = 3;
	host::MovableLive_Show(ref, PoseAt(100, -20, 300));
	Check(host::MovableLive_PoseOfSpecial(host::SpecialKind::BadGuy, 3, &got) && got.place[0] == 100 && got.place[1] == -20 && got.place[2] == 300 && got.turn[0] == 0.5f,
		"bad guy 3: drawn at the drag's pose, its turn too");
	Check(!host::MovableLive_PoseOfSpecial(host::SpecialKind::BadGuy, 2, &got) && !host::MovableLive_PoseOfSpecial(host::SpecialKind::Generator, 3, &got),
		"bad guy 2 and generator 3: as the level holds them");

	ref.kind = host::MovableKind::AvpGenerator;
	host::MovableLive_Show(ref, PoseAt(1, 2, 3));
	Check(host::MovableLive_PoseOfSpecial(host::SpecialKind::Generator, 3, &got) && !host::MovableLive_PoseOfSpecial(host::SpecialKind::BadGuy, 3, &got),
		"an AVP generator is the special kind Generator (movable_special.cpp's mapping), not BadGuy");

	host::MovableKind const movable[3] = { host::MovableKind::PlayerStart, host::MovableKind::ParticleGenerator, host::MovableKind::Sound };
	host::SpecialKind const special[3] = { host::SpecialKind::PlayerStart, host::SpecialKind::ParticleGenerator, host::SpecialKind::Sound };
	bool mapped = true;

	for (int k = 0; k < 3; k++)
	{
		ref.kind = movable[k];
		ref.number = 0;
		host::MovableLive_Show(ref, PoseAt(k, k, k));
		mapped = mapped && host::MovableLive_PoseOfSpecial(special[k], 0, &got) && got.place[0] == k;
	}

	Check(mapped, "player start, particle generator and sound map to their own special kinds");

	host::MovableLive_Clear();
	Check(!host::MovableLive_PoseOfSpecial(host::SpecialKind::Sound, 0, &got), "Clear: the sound is drawn as the level holds it again");

	printf("A PLACED HIERARCHY\n");
	ref = host::MovableRef();
	ref.kind = host::MovableKind::PlacedHierarchy;
	memcpy(ref.id, idA, 8);
	ref.number = 5;
	host::MovableLive_Show(ref, PoseAt(7, 8, 9));
	Check(host::MovableLive_PoseOfHierarchy(idA, 0, &got) && got.place[2] == 9, "by its ID when the ref has one (whatever its number)");
	Check(!host::MovableLive_PoseOfHierarchy(idB, 5, &got), "another ID, even with the ref's number: not it");

	memset(ref.id, 0, 8);
	host::MovableLive_Show(ref, PoseAt(4, 5, 6));
	Check(host::MovableLive_PoseOfHierarchy(idB, 5, &got) && got.place[0] == 4 && !host::MovableLive_PoseOfHierarchy(idB, 4, &got), "a ref with no ID: by its number");
	Check(!host::MovableLive_PoseOfSpecial(host::SpecialKind::BadGuy, 5, &got) && !host::MovableLive_PoseOfVirtual(idB, &got), "a placed hierarchy is no special object nor virtual object");

	printf("A VIRTUAL OBJECT\n");
	ref = host::MovableRef();
	ref.kind = host::MovableKind::VirtualObject;
	memcpy(ref.id, idB, 8);
	host::MovableLive_Show(ref, PoseAt(-5, 0, 5));
	Check(host::MovableLive_PoseOfVirtual(idB, &got) && got.place[0] == -5 && !host::MovableLive_PoseOfVirtual(idA, &got) && !host::MovableLive_PoseOfVirtual(nullptr, &got),
		"by its ID; another ID or none: not it");

	ref.kind = host::MovableKind::PlacedObject;
	host::MovableLive_Show(ref, PoseAt(1, 1, 1));
	Check(!host::MovableLive_PoseOfVirtual(idB, &got) && !host::MovableLive_PoseOfHierarchy(idB, 0, &got), "a placed object (Drake's live copy) matches none of these");
	ref.kind = host::MovableKind::None;
	host::MovableLive_Show(ref, PoseAt(1, 1, 1));
	Check(!host::MovableLive_PoseOfVirtual(idB, &got), "kind None: nothing is dragged");
	host::MovableLive_Clear();

	// added 2026-12-17: Track Editing draws its live copy of the tracked object at the dragged section end (track_edit_screen.cpp TrackEndDragged)
	printf("A TRACK SECTION END\n");
	ref = host::MovableRef();
	ref.kind = host::MovableKind::TrackSectionEnd;
	memcpy(ref.id, idA, 8);
	ref.number = 2;
	host::MovableLive_Show(ref, PoseAt(122, -376, 2643));
	Check(host::MovableLive_PoseOfTrackEnd(idA, 2, &got) && got.place[0] == 122 && got.place[2] == 2643 && got.turn[3] == 0.866f, "the tracked object's ID and the section: the drag's pose, its turn too");
	Check(!host::MovableLive_PoseOfTrackEnd(idA, 1, &got) && !host::MovableLive_PoseOfTrackEnd(idB, 2, &got) && !host::MovableLive_PoseOfTrackEnd(nullptr, 2, &got),
		"another section, another object, or no ID: as the track holds it");
	Check(!host::MovableLive_PoseOfVirtual(idA, &got) && !host::MovableLive_PoseOfHierarchy(idA, 2, &got), "a track section end is no virtual object nor placed hierarchy");
	ref.number = -1;
	host::MovableLive_Show(ref, PoseAt(1, 1, 1));
	Check(!host::MovableLive_PoseOfTrackEnd(idA, (size_t)-1, &got), "a ref with no section: not it");
	ref.number = 2;
	ref.kind = host::MovableKind::VirtualObject;
	host::MovableLive_Show(ref, PoseAt(1, 1, 1));
	Check(!host::MovableLive_PoseOfTrackEnd(idA, 2, &got), "a virtual object with that ID: not a track end");
	ref.kind = host::MovableKind::TrackSectionEnd;
	host::MovableLive_Show(ref, PoseAt(1, 1, 1));
	host::MovableLive_Clear();
	Check(!host::MovableLive_PoseOfTrackEnd(idA, 2, &got), "Clear: drawn as the track holds it again");

	printf("A LIGHT\n");
	ref = host::MovableRef();
	ref.kind = host::MovableKind::Light;
	ref.number = 6;
	host::MovableLive_Show(ref, PoseAt(300, -40, 900));
	Check(host::MovableLive_PoseOfLight(6, &got) && got.place[0] == 300 && got.place[1] == -40 && got.place[2] == 900 && got.turn[0] == 0.5f, "light 6: its marker is drawn at the drag's pose, its turn too");
	Check(!host::MovableLive_PoseOfLight(5, &got) && !host::MovableLive_PoseOfLight(7, &got), "another light: as the level holds it");
	Check(!host::MovableLive_PoseOfSpecial(host::SpecialKind::BadGuy, 6, &got) && !host::MovableLive_PoseOfVirtual(idA, &got), "a light is no special object nor virtual object");
	ref.number = -1;
	host::MovableLive_Show(ref, PoseAt(1, 1, 1));
	Check(!host::MovableLive_PoseOfLight((size_t)-1, &got), "a ref with no number: not a light");
	ref.kind = host::MovableKind::BadGuy;
	ref.number = 6;
	host::MovableLive_Show(ref, PoseAt(1, 1, 1));
	Check(!host::MovableLive_PoseOfLight(6, &got), "a bad guy with that number: not a light");
	ref.kind = host::MovableKind::Light;
	host::MovableLive_Show(ref, PoseAt(1, 1, 1));
	host::MovableLive_Clear();
	Check(!host::MovableLive_PoseOfLight(6, &got), "Clear: drawn as the level holds it again");

	printf("THE STATE LINE\n");
	{
		double const at[3] = { 10.4, -20.6, 30.5 };

		StateLine_NewFrame();
		host::MovableLive_ForgetDrawn();
		host::MovableLive_StateLine();

		std::string const empty = StateLine_Words();

		StateLine_NewFrame();
		host::MovableLive_NoteDrawn("player start", at);
		host::MovableLive_StateLine();

		std::string const noted = StateLine_Words();

		double const axes[9] = { 1, 0, 0, 0, 1, 0, 0.6, -0.0004, 0.8 };

		StateLine_NewFrame();
		host::MovableLive_NoteDrawn("player start", at, axes);
		host::MovableLive_StateLine();

		std::string const turned = StateLine_Words();

		Check(empty.find("currenticon \"\"") != std::string::npos, "nothing drawn: currenticon is empty: " + empty);
		Check(noted.find("currenticon \"player start 10 -21 31\"") != std::string::npos, "drawn unturned: its words and its place to the nearest: " + noted);
		Check(turned.find("currenticon \"player start 10 -21 31 facing 600 0 800\"") != std::string::npos, "drawn turned: and its third axis (the way it faces) in thousandths: " + turned);
	}

	// MovableLive_DrawnAt (Frost 2026-11-29): where the frame drew the current thing, as placement mode's slide of a player start reports it (surfacelive "x y z drawn 1")
	printf("WHERE IT WAS DRAWN\n");
	{
		double const at[3] = { 10.4, -20.6, 30.5 };
		double got[3] = { 0.0, 0.0, 0.0 };

		host::MovableLive_ForgetDrawn();
		Check(!host::MovableLive_DrawnAt(got), "nothing drawn this frame: no place");

		host::MovableLive_NoteDrawn("player start", at);
		Check(host::MovableLive_DrawnAt(got) && got[0] == 10.4 && got[1] == -20.6 && got[2] == 30.5, "drawn: the very place it was drawn at, not rounded");
		Check(!host::MovableLive_DrawnAt(nullptr), "no room to say it: false");

		host::MovableLive_ForgetDrawn();
		Check(!host::MovableLive_DrawnAt(got), "forgotten as the next frame's drawing starts: no place again");
	}

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
