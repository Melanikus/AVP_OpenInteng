// host_parent_kind_test.cpp: SET PARENT (AvPx), THE RULE ON WHAT FOLLOWS A TRACK OBJECT (avpx_parent_kind.h). Written 2026-12-17 for AVP_OpenInteng
// (OI #170 item 1, AvP #468). Every kind of placed object, asked what the rule says: what follows (a video screen, a pick-up, a prop and any other placed object,
// a placed light, a track object, a switch that moves on its own track), what never does (each named), and the words for the status line. AVP_OpenInteng's own
// code: see License.txt, "AVP_OpenInteng's own code".
#include <stdio.h>

#include <string>

#include "avpx_parent_kind.h"

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	checksFailed += good ? 0 : 1;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());
}

static host::ParentChildFacts Placed(int32_t strategyKind, int32_t simpleType = -1)
{
	host::ParentChildFacts facts;

	facts.placed = true;
	facts.strategyKind = strategyKind;
	facts.simpleType = simpleType;
	return facts;
}

static bool Says(host::ParentChildKind want, host::ParentChildFacts const &facts, std::string const &inWords, std::string *words)
{
	host::ParentChildKind const got = host::Parents_ChildKindOf(facts, words);

	return got == want && words->find(inWords) != std::string::npos;
}

int main()
{
	std::string words;

	// a module and an object that isn't placed
	{
		host::ParentChildFacts module = Placed(62, 0);

		module.module = true;
		Check(Says(host::ParentChildKind::Never, module, "a module can't take a parent", &words), "a module never follows: " + words);

		host::ParentChildFacts notPlaced = Placed(62, 0);

		notPlaced.placed = false;
		Check(Says(host::ParentChildKind::Never, notPlaced, "a module can't take a parent", &words), "an object that isn't placed never follows: " + words);
	}

	// THE KINDS THAT NEVER FOLLOW, each named (asked for on 2026-12-17, and what the port added, confirmed)
	struct Never
	{
		int32_t kind;
		char const *name;
	};

	Never const never[] = {
		{ 50, "a door" }, { 51, "a lift" }, { 54, "a platform lift" }, { 57, "an airlock" }, { 59, "a switch door" }, { 60, "a lift" }, { 63, "a console" },
		{ 67, "a teleport" }, { 68, "an area switch" }, { 69, "an enemy" }, { 70, "a mission objective" }, { 71, "a mission hint" }, { 73, "a message" },
		{ 75, "a fan" }, { 76, "a hierarchy" }, { 77, "a volume" }, { 78, "a self destruct" }, { 79, "a generator" },
	};

	for (Never const &one : never)
	{
		Check(Says(host::ParentChildKind::Never, Placed(one.kind), std::string(one.name) + " never follows a track object", &words),
		      "kind " + std::to_string(one.kind) + " is " + one.name + ", never");
	}

	// the other game's kinds and any kind nobody knows: never, in words
	Check(Says(host::ParentChildKind::Never, Placed(1000), "this kind of object never follows", &words), "an unknown kind never follows: " + words);
	Check(Says(host::ParentChildKind::Never, Placed(2005), "this kind of object never follows", &words), "another game's kind never follows");

	// TRACK OBJECTS follow (72, and 80, one that can be destroyed)
	Check(Says(host::ParentChildKind::Follows, Placed(72), "a track object", &words), "a track object follows: " + words);
	Check(Says(host::ParentChildKind::Follows, Placed(80), "a track object", &words), "a destructible track object follows");

	// SWITCHES: only one that moves on its own track
	for (int32_t const kind : { 52, 61, 66 })
	{
		host::ParentChildFacts moving = Placed(kind);
		host::ParentChildFacts flat = Placed(kind);

		moving.hasTrack = true;
		Check(Says(host::ParentChildKind::Follows, moving, "a switch that moves on its own track", &words), "kind " + std::to_string(kind) + " with a track follows: " + words);
		Check(Says(host::ParentChildKind::Never, flat, "a switch with no track of its own never follows", &words),
		      "kind " + std::to_string(kind) + " with no track never follows: " + words);
	}

	// PLACED OBJECTS: video screen (9), pick-ups (weapon, ammo, health, armour, key, IR goggles, data tape, motion tracker, pod, charge), props (0 static, 1
	// furniture), a light (16), and every other Type; kind 53 (the old simple object) and a placed object with no strategy at all
	Check(Says(host::ParentChildKind::Follows, Placed(62, 9), "a video screen", &words), "a video screen follows");
	Check(Says(host::ParentChildKind::Follows, Placed(62, 16), "a placed light", &words), "a placed light (Type 16) follows");

	{
		host::ParentChildFacts light = Placed(64);

		light.placedLight = true;
		Check(Says(host::ParentChildKind::Follows, light, "a placed light", &words), "an object holding a light follows");
	}

	for (int32_t const type : { 2, 3, 4, 5, 6, 8, 10, 11, 12, 15 })
	{
		Check(Says(host::ParentChildKind::Follows, Placed(62, type), "a pick-up", &words), "Type " + std::to_string(type) + " is a pick-up and follows");
	}

	Check(Says(host::ParentChildKind::Follows, Placed(62, 0), "a prop", &words), "a static object is a prop and follows: " + words);
	Check(Says(host::ParentChildKind::Follows, Placed(62, 1), "a prop", &words), "furniture is a prop and follows");

	for (int32_t const type : { 7, 13, 14, 17, 40 })
	{
		Check(Says(host::ParentChildKind::Follows, Placed(62, type), "a placed object", &words), "Type " + std::to_string(type) + " is a placed object and follows");
	}

	Check(Says(host::ParentChildKind::Follows, Placed(53), "a placed object", &words), "the old simple object (53) follows");
	Check(Says(host::ParentChildKind::Follows, Placed(-1), "a placed object", &words), "a placed object with no strategy follows");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed == 0 ? 0 : 1;
}
