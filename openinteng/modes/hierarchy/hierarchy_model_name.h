// hierarchy_model_name.h: MAY THE HIERARCHY VIEW HAND THIS MODEL'S NAME TO THE GAME'S LOADER? Written 2026-12-26 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHAT THE NAME IS. The view (hierarchy_view.h) loads a model with the game's own loader from a path it makes of the name:
//   - "<name>": a model of the game's, read from avp_huds/<name>.rif;
//   - "avp_rifs/<name>": the opened file itself, read from avp_rifs/<name>.rif;
//   - "avp_rifs/OpenedByEditor/<name>": the editor's copy of a file opened from elsewhere (open_with.h), that one folder and no other.
//
// WHY THE RULE IS MADE HERE. The game's loader opens the path as it is given: a plain read, with no rule of its own for the name, because the
// game only ever gives it names from its own tables (avpx game/levels/projload.cpp, npcsetup.cpp). Here the name is a file's on a person's disk,
// so it is checked before any path is made of it.
//
// THE RULE: the part after those folders is a PLAIN FILE NAME by the game's own rule for a name from outside that goes into one of its folders
// (avpx engine/files/plain_file_name.h): not empty; no control character and none of \ / : * ? " < > | ; not "." or ".."; no dot or space at
// its end; not a device's name (CON, NUL, COM1 ..., with or without an ending). A dot INSIDE the name is part of a plain name ("marine.v2").
// And the whole name is at most kHierarchyModelNameMost bytes, so the path made of it fits the 100 bytes the view makes it in.
//
// No editor state and nothing of Windows here: tests/host_hierarchy_model_name_test.cpp runs it on its own.
#pragma once

#include <string.h>

#include <string>

#include "plain_file_name.h"

size_t const kHierarchyModelNameMost = 80;

// Where the plain part of a model's name starts: after "avp_rifs/" and then after "OpenedByEditor/" (in any case, as Windows reads a folder's name)
inline const char *HierarchyModelName_Plain(const char *modelName)
{
	static char const kOfTheLevel[] = "avp_rifs/";
	static char const kOpened[] = "openedbyeditor/";
	const char *plain = modelName;

	if (strncmp(plain, kOfTheLevel, sizeof(kOfTheLevel) - 1) != 0)
	{
		return plain;
	}

	plain += sizeof(kOfTheLevel) - 1;

	for (size_t i = 0; i < sizeof(kOpened) - 1; i++)
	{
		char const c = plain[i];

		if (((c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c) != kOpened[i])
		{
			return plain;   // (a 0 ends the walk here too: it is never a letter of the folder's name)
		}
	}

	return plain + (sizeof(kOpened) - 1);
}

// "" when the view may load the model of this name; else why not, in words for the status line
inline std::string HierarchyModelName_Why(const char *modelName)
{
	if (!modelName || !modelName[0])
	{
		return "the model has no name";
	}

	if (strnlen(modelName, kHierarchyModelNameMost + 1) > kHierarchyModelNameMost)
	{
		return "the model's name is longer than " + std::to_string((unsigned long long)kHierarchyModelNameMost) + " characters";
	}

	std::string const why = PlainFileName_Why(HierarchyModelName_Plain(modelName));

	return why.empty() ? std::string() : "the model's name is not a plain file name: " + why;
}
