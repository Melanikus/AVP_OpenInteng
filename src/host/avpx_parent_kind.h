// avpx_parent_kind.h: SET PARENT (AvPx), THE RULE ON WHAT FOLLOWS A TRACK OBJECT, the editor's side (avpx_parents.h says what Set Parent is). Written 2026-12-17 for
// AVP_OpenInteng, moved out of avpx_parents.h. It is pure (no open level), in step with the game's follow pass (avpx_parent.cpp KindOf), and its unit test is
// tests/host_parent_kind_test.cpp. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#pragma once

#include <stdint.h>

#include <string>

namespace host
{
	enum class ParentChildKind
	{
		Follows,   // the game follows it
		NotYet,    // not yet in AvPx (none now: every kind either follows or never does)
		Never,     // it can't take a parent
	};

	// What the editor knows of a placed object, for the rule
	struct ParentChildFacts
	{
		bool placed = false;         // OBJHEAD1's placed-object flag
		bool module = false;         // OBJHEAD1's module flag
		int32_t strategyKind = -1;   // its AVPSTRAT's kind (strategy_fields.cpp); -1 for none
		int32_t simpleType = -1;     // a simple object's Type (simple_object_edit.cpp); -1 when it isn't one
		bool placedLight = false;    // it holds a PLOBJLIT
		bool hasTrack = false;       // it holds its own track (OBJTRAK2): a switch follows only when it has one
	};

	// The rule, with the words for the status line (what the object is, and why it can't when it can't)
	ParentChildKind Parents_ChildKindOf(ParentChildFacts const &facts, std::string *words);
}
