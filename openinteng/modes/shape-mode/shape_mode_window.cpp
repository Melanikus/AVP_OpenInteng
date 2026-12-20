// See shape_mode_window.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "shape_mode_window.h"

#include <stdint.h>
#include <stdlib.h>

#include <string>
#include <vector>

#include "dialog_box.h"
#include "dialogs.h"
#include "editor_shared.h"   // statusWords: the status line
#include "shape_mode.h"      // the screen's slicer calls
#include "shape_pieces.h"
#include "text_wrap.h"       // the result words cut to the window's width

namespace
{
	int32_t const kSliceAnswer = 10;     // Slice, and Return's
	int32_t const kAnotherAnswer = 11;   // Another seed

	// The widgets, by number in the form (what the answer reads back)
	size_t const kPiecesBox = 3, kSeedBox = 5, kOffCentreBox = 7, kThinnestBox = 9, kCloseCutsBox = 10, kOpenCapsBox = 12, kHullBox = 14;

	std::string said;

	// The slicer's words without their "Shape Mode: " front (the window's own lines need no title)
	std::string Plain(std::string const &words)
	{
		std::string const front = "Shape Mode: ";

		return words.compare(0, front.size(), front) == 0 ? words.substr(front.size()) : words;
	}

	void Say(std::string const &text)
	{
		said = text;
		statusWords = said.c_str();
	}

	// A whole number typed: digits only, one to maxDigits of them, nothing else (no sign, no point, no letter, no space). False when it is not such a number.
	bool WholeOf(std::string const &text, size_t maxDigits, uint64_t *value)
	{
		if (text.empty() || text.size() > maxDigits)
		{
			return false;
		}

		uint64_t number = 0;

		for (char const c : text)
		{
			if (c < '0' || c > '9')
			{
				return false;
			}

			number = number * 10 + (uint64_t)(c - '0');
		}

		*value = number;
		return true;
	}

	// The words cut into lines of at most `width` letters, at spaces (a window label is one line). The slicer's result words use host::TextWrap (by pixels) instead; the other windows below keep this
	std::vector<std::string> Wrapped(std::string const &words, size_t width, size_t most)
	{
		std::vector<std::string> lines;
		std::string line;
		size_t at = 0;

		while (at < words.size() && lines.size() < most)
		{
			size_t const space = words.find(' ', at);
			std::string const word = words.substr(at, space == std::string::npos ? std::string::npos : space - at);

			if (!line.empty() && line.size() + 1 + word.size() > width)
			{
				lines.push_back(line);
				line.clear();

				if (lines.size() >= most)
				{
					break;
				}
			}

			line += (line.empty() ? "" : " ") + word;
			at = space == std::string::npos ? words.size() : space + 1;
		}

		if (!line.empty() && lines.size() < most)
		{
			lines.push_back(line);
		}

		return lines;
	}

	int32_t const kLabelWidth = 456;      // a result line's width: the label's box
	int32_t const kLineHeight = 18;
	int32_t const kWindowHeight = 432;    // the window with 7 result lines (what 640 x 480 holds)
	size_t const kLeastLines = 7;
	size_t const kMostExtraLines = 20;

	host::DialogWidget Label(std::string const &text, int32_t y)
	{
		host::DialogWidget label;

		label.type = host::DialogWidgetType::Label;
		label.text = text;
		label.box = { 12, y, 456, 18 };
		return label;
	}

	host::DialogWidget Number(std::string const &text, size_t most, int32_t y)
	{
		host::DialogWidget edit;

		edit.type = host::DialogWidgetType::Edit;
		edit.text = text;
		edit.most = most;
		edit.takeWhole = true;
		edit.box = { 372, y - 2, 96, 20 };
		return edit;
	}

	host::DialogWidget Button(std::string const &text, int32_t answer, int32_t x, int32_t width, int32_t y)
	{
		host::DialogWidget button;

		button.type = host::DialogWidgetType::Button;
		button.text = text;
		button.answer = answer;
		button.box = { x, y, width, 22 };
		return button;
	}

	void OpenWindow(std::string const &pieces, std::string const &seed, std::string const &offCentre, std::string const &thinnest, bool closeCuts, bool openCaps, bool hull,
		std::string const &told)
	{
		host::DialogFormSpec spec;
		std::vector<host::DialogWidget> widgets;

		widgets.push_back(Label("Cuts the shape into pieces with straight planes (auto-frag).", 16));   // 0
		widgets.push_back(Label("The same numbers and seed always give the same pieces.", 34));          // 1
		widgets.push_back(Label("Pieces (2 to 100):", 62));                                              // 2
		widgets.push_back(Number(pieces, 3, 62));                                                        // 3
		widgets.push_back(Label("Seed, chooses the planes (0 to 4294967295):", 92));                     // 4
		widgets.push_back(Number(seed, 10, 92));                                                         // 5
		widgets.push_back(Label("Off centre, percent of a piece's size (0 to 90):", 122));               // 6
		widgets.push_back(Number(offCentre, 2, 122));                                                    // 7
		widgets.push_back(Label("Thinnest piece, millimetres (1 to 10000):", 152));                      // 8
		widgets.push_back(Number(thinnest, 5, 152));                                                     // 9

		host::DialogWidget closeBox;

		// a tick box draws only its box and its X: its words are a label beside it (dialogs.cpp)
		closeBox.type = host::DialogWidgetType::Check;
		closeBox.checked = closeCuts;
		closeBox.box = { 12, 186, 12, 12 };
		widgets.push_back(closeBox);                                                                     // 10

		host::DialogWidget closeWords = Label("Close each cut with caps", 183);

		closeWords.box = { 30, 183, 438, 18 };
		widgets.push_back(closeWords);                                                                   // 11

		// under it, the open shape's caps (model::SliceSettings capOpenShapes): set in from the box above, as it only adds to it
		host::DialogWidget openBox;

		openBox.type = host::DialogWidgetType::Check;
		openBox.checked = openCaps;
		openBox.box = { 30, 206, 12, 12 };
		widgets.push_back(openBox);                                                                      // 12

		host::DialogWidget openWords = Label("Close an open shape's cuts too (fill each cut's outline)", 203);

		openWords.box = { 48, 203, 420, 18 };
		widgets.push_back(openWords);                                                                    // 13

		host::DialogWidget hullBox;

		hullBox.type = host::DialogWidgetType::Check;
		hullBox.checked = hull;
		hullBox.box = { 12, 226, 12, 12 };
		widgets.push_back(hullBox);                                                                      // 14

		host::DialogWidget hullWords = Label("The solid is the hull (for rocks and hollow shapes)", 223);

		hullWords.box = { 30, 223, 438, 18 };
		widgets.push_back(hullWords);                                                                    // 15

		// the result words, cut to the label's width in the dialogs' own font, in as many lines as the screen has room for (7 on a 640 x 480 one, more on a bigger window): none runs past
		// the window's edge, and words left out for want of lines are said by a "..." (the whole words are on the status line, and in the log)
		int32_t const room = host::Dialogs_ScreenHeight() - 40 - kWindowHeight;
		size_t const extraLines = room <= 0 ? 0 : (size_t)(room / kLineHeight) > kMostExtraLines ? kMostExtraLines : (size_t)(room / kLineHeight);
		size_t const lineCount = kLeastLines + extraLines;
		int32_t const buttonsAt = 392 + (int32_t)extraLines * kLineHeight;
		std::vector<std::string> const lines = host::TextWrap(told, kLabelWidth, lineCount, host::Dialogs_TextWidth, nullptr);

		for (size_t l = 0; l < lineCount; l++)
		{
			widgets.push_back(Label(l < lines.size() ? lines[l] : std::string(), 254 + (int32_t)l * kLineHeight));   // 16 on
		}

		widgets.push_back(Button("Slice", kSliceAnswer, 12, 90, buttonsAt));
		widgets.push_back(Button("Another seed", kAnotherAnswer, 112, 120, buttonsAt));
		widgets.push_back(Button("Close", host::kDialogEscape, 378, 90, buttonsAt));

		spec.title = "Shape Mode: slice the shape";
		spec.width = 480;
		spec.height = kWindowHeight + (int32_t)extraLines * kLineHeight;
		spec.returnAnswer = kSliceAnswer;
		spec.viewStaysLive = true;   // the shape and its cut lines are seen as they are made
		spec.widgets = widgets;

		host::Dialogs_Form(spec, [](int32_t answer, std::vector<host::DialogWidget> const &parts)
		{
			if (answer != kSliceAnswer && answer != kAnotherAnswer)
			{
				Say("Shape Mode: slice window closed" + (host::ShapeMode_SliceWords().empty() ? std::string() : "; " + Plain(host::ShapeMode_SliceWords())));
				return;
			}

			std::string const typedPieces = parts[kPiecesBox].text, typedSeed = parts[kSeedBox].text, typedOff = parts[kOffCentreBox].text, typedThinnest = parts[kThinnestBox].text;
			bool const closeCuts = parts[kCloseCutsBox].checked;
			bool const openCaps = parts[kOpenCapsBox].checked;
			bool const hull = parts[kHullBox].checked;
			uint64_t pieces = 0, seed = 0, off = 0, thinnest = 0;

			if (!WholeOf(typedPieces, 3, &pieces) || !WholeOf(typedSeed, 10, &seed) || !WholeOf(typedOff, 2, &off) || !WholeOf(typedThinnest, 5, &thinnest) || seed > 4294967295ull)
			{
				std::string const why = "Nothing cut: each box takes digits only (pieces, seed, off centre, thinnest), a few of them";

				Say("Shape Mode: " + why);
				OpenWindow(typedPieces, typedSeed, typedOff, typedThinnest, closeCuts, openCaps, hull, why);
				return;
			}

			if (answer == kAnotherAnswer)
			{
				seed = (seed + 1) % 4294967296ull;
			}

			model::SliceSettings settings;

			settings.seed = (uint32_t)seed;
			settings.pieces = pieces > 1000 ? 1000 : (int)pieces;
			settings.offCentre = off > 1000 ? 1000 : (int)off;
			settings.thinnest = thinnest > 1000000 ? 1000000 : (int32_t)thinnest;
			settings.closeCuts = closeCuts;
			settings.capOpenShapes = openCaps;
			settings.solidIsTheHull = hull;

			std::string words;

			host::ShapeMode_Slice(settings, &words);
			Say(words);
			OpenWindow(std::to_string((unsigned long long)settings.pieces), std::to_string((unsigned long long)settings.seed), std::to_string((unsigned long long)settings.offCentre),
				std::to_string((unsigned long long)settings.thinnest), closeCuts, openCaps, hull, Plain(words));
		});
	}
}

void host::ShapeModeWindow_Open()
{
	std::string why;

	if (!ShapeMode_CanSlice(&why))
	{
		Say("Shape Mode: " + why);
		return;
	}

	model::SliceSettings const now = ShapeMode_Settings();

	OpenWindow(std::to_string((unsigned long long)now.pieces), std::to_string((unsigned long long)now.seed), std::to_string((unsigned long long)now.offCentre),
		std::to_string((unsigned long long)now.thinnest), now.closeCuts, now.capOpenShapes, now.solidIsTheHull, ShapeMode_SliceWords().empty() ? std::string("Press Slice to cut the shape.") :
		Plain(host::ShapeMode_SliceWords()));
}

// ---- THE STACK VIEW'S WINDOW (Shape > Pieces...) ----
namespace
{
	int32_t const kPullAnswer = 12;   // Display overlapping shapes / Put them together, and Return's

	void OpenPiecesWindow(int lit)
	{
		host::DialogFormSpec spec;
		std::vector<host::DialogWidget> widgets;
		std::vector<std::string> const lines = Wrapped(host::ShapeMode_PiecesSummary(), 70, 5);

		for (size_t l = 0; l < 5; l++)
		{
			widgets.push_back(Label(l < lines.size() ? lines[l] : std::string(), 16 + (int32_t)l * 18));   // 0 to 4
		}

		widgets.push_back(Label("Pick a piece to light it on the shape:", 114));   // 5

		host::DialogWidget list;

		list.type = host::DialogWidgetType::Combo;
		list.items = host::ShapeMode_PieceRows();
		list.selected = (lit >= 0 && (size_t)lit + 1 < list.items.size()) ? lit + 1 : 0;
		list.listRows = 10;
		list.box = { 12, 136, 456, 20 };
		widgets.push_back(list);                                                    // 6

		widgets.push_back(Button(host::ShapeMode_PullApartIsOn() ? "Put together" : "Display overlapping", kPullAnswer, 12, 150, 184));
		widgets.push_back(Button("Close", host::kDialogEscape, 378, 90, 184));

		spec.title = "Shape Mode: the shape's own pieces";
		spec.width = 480;
		spec.height = 224;
		spec.returnAnswer = kPullAnswer;
		spec.viewStaysLive = true;
		spec.widgets = widgets;
		spec.onChange = [](std::vector<host::DialogWidget> &parts, size_t number)
		{
			if (number == 6 && number < parts.size())
			{
				host::ShapeMode_LightPiece((int)parts[number].selected - 1);   // row 0 is "(none lit)"
			}
		};

		host::Dialogs_Form(spec, [](int32_t answer, std::vector<host::DialogWidget> const &parts)
		{
			int const picked = parts.size() > 6 ? (int)parts[6].selected - 1 : -1;

			if (answer == kPullAnswer)
			{
				Say(host::ShapeMode_TogglePullApart());
				OpenPiecesWindow(picked);
				return;
			}

			host::ShapeMode_LightPiece(-1);
			Say("Shape Mode: " + host::ShapeMode_PiecesSummary());
		});
	}
}

void host::ShapeModeWindow_OpenPieces()
{
	if (!ShapeMode_Has())
	{
		Say(ShapeMode_Words());
		return;
	}

	if (ShapeMode_PiecesSummary().empty())
	{
		Say("Shape Mode: this shape has no pieces of its own to list");
		return;
	}

	OpenPiecesWindow(-1);
}

// ---- THE APPLY QUESTION (Shape > Apply the new pieces...) ----
namespace
{
	int32_t const kApplyAnswer = 14;   // Apply (the mapper's yes), and Return's

	void OpenApplyWindow(std::string const &question, bool replaces)
	{
		host::DialogFormSpec spec;
		std::vector<host::DialogWidget> widgets;
		size_t const lineCount = 14;   // the question can be long: what Apply replaces, which objects it reaches, and what the next open does with an outside shape
		std::vector<std::string> const lines = Wrapped(question, 70, lineCount);

		for (size_t l = 0; l < lineCount; l++)
		{
			widgets.push_back(Label(l < lines.size() ? lines[l] : std::string(), 16 + (int32_t)l * 18));
		}

		widgets.push_back(Button("Apply", kApplyAnswer, 12, 90, 16 + (int32_t)lineCount * 18 + 12));
		widgets.push_back(Button("Cancel", host::kDialogEscape, 378, 90, 16 + (int32_t)lineCount * 18 + 12));

		spec.title = "Shape Mode: apply the new pieces";
		spec.width = 480;
		spec.height = 16 + (int32_t)lineCount * 18 + 52;
		spec.returnAnswer = kApplyAnswer;
		spec.widgets = widgets;

		host::Dialogs_Form(spec, [replaces](int32_t answer, std::vector<host::DialogWidget> const &)
		{
			if (answer != kApplyAnswer)
			{
				Say("Shape Mode: nothing applied: the level is as it was");
				return;
			}

			std::string words;

			host::ShapeMode_Apply(replaces, &words);
			Say(words);
		});
	}
}

// ---- THE REMOVE QUESTION (Shape > Remove the pieces...) ----
namespace
{
	int32_t const kRemoveAnswer = 15;   // Remove (the mapper's yes), and Return's

	void OpenRemoveWindow(std::string const &question)
	{
		host::DialogFormSpec spec;
		std::vector<host::DialogWidget> widgets;
		size_t const lineCount = 14;
		std::vector<std::string> const lines = Wrapped(question, 70, lineCount);

		for (size_t l = 0; l < lineCount; l++)
		{
			widgets.push_back(Label(l < lines.size() ? lines[l] : std::string(), 16 + (int32_t)l * 18));
		}

		widgets.push_back(Button("Remove", kRemoveAnswer, 12, 90, 16 + (int32_t)lineCount * 18 + 12));
		widgets.push_back(Button("Cancel", host::kDialogEscape, 378, 90, 16 + (int32_t)lineCount * 18 + 12));

		spec.title = "Shape Mode: remove the pieces";
		spec.width = 480;
		spec.height = 16 + (int32_t)lineCount * 18 + 52;
		spec.returnAnswer = kRemoveAnswer;
		spec.widgets = widgets;

		host::Dialogs_Form(spec, [](int32_t answer, std::vector<host::DialogWidget> const &)
		{
			if (answer != kRemoveAnswer)
			{
				Say("Shape Mode: nothing removed: the level is as it was");
				return;
			}

			std::string words;

			host::ShapeMode_Remove(&words);
			Say(words);
		});
	}
}

// ---- CUT PIECES NOT APPLIED (the question before they are thrown away) ----
namespace
{
	int32_t const kUnappliedApply = 16, kUnappliedLeaveOut = 17;

	void OpenUnappliedWindow(host::ShapeModeWhen when, std::function<void(bool)> const &then)
	{
		char const *const whenWords = when == host::ShapeModeWhen::LeavingShapeMode ? "leaving Shape Mode" : "closing the editor";
		std::string question, why;
		bool replaces = false;
		bool const canApply = host::ShapeMode_ApplyAsk(&question, &replaces, &why);
		size_t const count = host::ShapeMode_UnappliedCount();
		std::string words = std::to_string((unsigned long long)count) + " new pieces, cut or edited here, are NOT in the level yet. " +
			(when == host::ShapeModeWhen::LeavingShapeMode ? "Leaving Shape Mode throws them away. " : "Closing the editor throws them away. ");

		if (canApply)
		{
			words += "Apply puts them in the shape first (" + question + ") ";
		}
		else
		{
			words += "Apply can't be done now: " + why + ". ";
		}

		words += "Leave out throws them away and goes on. Go back stays here.";

		host::DialogFormSpec spec;
		std::vector<host::DialogWidget> widgets;
		std::vector<std::string> const lines = Wrapped(words, 70, 17);
		size_t const lineCount = lines.size() < 6 ? 6 : lines.size();   // as many lines as the words take (at least 6)

		for (size_t l = 0; l < lineCount; l++)
		{
			widgets.push_back(Label(l < lines.size() ? lines[l] : std::string(), 16 + (int32_t)l * 18));
		}

		host::DialogWidget apply = Button("Apply", kUnappliedApply, 12, 90, 16 + (int32_t)lineCount * 18 + 12);

		apply.enabled = canApply;
		widgets.push_back(apply);
		widgets.push_back(Button("Leave out", kUnappliedLeaveOut, 190, 100, 16 + (int32_t)lineCount * 18 + 12));
		widgets.push_back(Button("Go back", host::kDialogEscape, 378, 90, 16 + (int32_t)lineCount * 18 + 12));

		spec.title = "Shape Mode: cut pieces not applied";
		spec.width = 480;
		spec.height = 16 + (int32_t)lineCount * 18 + 52;
		spec.returnAnswer = host::kDialogEscape;   // Return is not a yes to a question that throws work away: it goes back
		spec.widgets = widgets;

		host::Dialogs_Form(spec, [whenWords, replaces, then](int32_t answer, std::vector<host::DialogWidget> const &)
		{
			if (answer == kUnappliedApply)
			{
				std::string applied;
				bool const ok = host::ShapeMode_Apply(replaces, &applied);

				Say(applied);
				host::ShapeMode_LogAnswer(whenWords, ok ? "Apply" : "Apply (refused)");
				then(ok);
			}
			else if (answer == kUnappliedLeaveOut)
			{
				host::ShapeMode_LogAnswer(whenWords, "Leave out");
				Say(std::string("Shape Mode: ") + std::to_string((unsigned long long)host::ShapeMode_UnappliedCount()) + " cut pieces left out: they were not applied, and are gone");
				then(true);
			}
			else
			{
				host::ShapeMode_LogAnswer(whenWords, "Go back");
				Say("Shape Mode: still here: the cut pieces are not applied yet");
				then(false);
			}

		});
	}
}

void host::ShapeModeWindow_AskUnapplied(ShapeModeWhen when, std::function<void(bool)> const &then)
{
	if (!ShapeMode_HasUnapplied())
	{
		then(true);
		return;
	}

	OpenUnappliedWindow(when, then);
}

void host::ShapeModeWindow_OpenRemove()
{
	std::string question, why;

	if (!ShapeMode_RemoveAsk(&question, &why))
	{
		Say("Shape Mode: nothing to remove: " + why);
		return;
	}

	OpenRemoveWindow(question);
}

void host::ShapeModeWindow_OpenApply()
{
	std::string question, why;
	bool replaces = false;

	if (!ShapeMode_ApplyAsk(&question, &replaces, &why))
	{
		Say("Shape Mode: nothing to apply: " + why);
		return;
	}

	OpenApplyWindow(question, replaces);
}

// ---- WHAT THE GAME WOULD ALSO DO (Play on a track object) ----
namespace
{
	int32_t const kPlayNotesOk = 16;   // OK, and Return's
}

void host::ShapeModeWindow_OpenPlayNotes(std::string const &notes)
{
	// each clause of the notes (they are told apart by "; ") on lines of its own, with a dash, so the mapper reads one thing at a time
	std::vector<std::string> lines;
	size_t at = 0;
	std::vector<std::string> clauses;

	while (at <= notes.size())
	{
		size_t const cut = notes.find("; ", at);

		std::string const one = notes.substr(at, cut == std::string::npos ? std::string::npos : cut - at);

		if (!one.empty())
		{
			clauses.push_back(one);
		}

		at = cut == std::string::npos ? notes.size() + 1 : cut + 2;
	}

	for (std::string const &one : clauses)
	{
		std::vector<std::string> const wrapped = Wrapped("- " + one, 68, 6);

		for (size_t k = 0; k < wrapped.size() && lines.size() < 18; k++)
		{
			lines.push_back((k ? "  " : "") + wrapped[k]);
		}
	}

	host::DialogFormSpec spec;
	std::vector<host::DialogWidget> widgets;
	size_t const lineCount = lines.size() < 6 ? 6 : lines.size();

	widgets.push_back(Label("Play broke it as the game does. In a level the game would also do this:", 16));

	for (size_t l = 0; l < lineCount; l++)
	{
		widgets.push_back(Label(l < lines.size() ? lines[l] : std::string(), 16 + 24 + (int32_t)l * 18));
	}

	widgets.push_back(Button("OK", kPlayNotesOk, 190, 100, 16 + 24 + (int32_t)lineCount * 18 + 12));

	spec.title = "Shape Mode: what the game would also do";
	spec.width = 480;
	spec.height = 16 + 24 + (int32_t)lineCount * 18 + 52;
	spec.returnAnswer = kPlayNotesOk;
	spec.widgets = widgets;

	host::Dialogs_Form(spec, [](int32_t, std::vector<host::DialogWidget> const &)
	{
	});
}
