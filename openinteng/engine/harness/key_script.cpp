// key_script.cpp: -keys' reader (key_script.h). Written 2026-12-19 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt,
// "AVP_OpenInteng's own code".

#include "key_script.h"

#include <string.h>

#include "editor_keys.h"
#include "shot_read.h"   // ShotRead_Numbers: camera:'s numbers are read as -at's are

namespace host
{
	namespace
	{
		struct KeyName
		{
			char const *name;
			uint8_t key;
		};

		// Every key a script may name, besides a-z and 0-9 (their own letters are their numbers, as Windows' keys are)
		KeyName const kKeyNames[] = {
			{ "up", kKeyUp }, { "down", kKeyDown }, { "left", kKeyLeft }, { "right", kKeyRight },
			{ "pageup", kKeyPageUp }, { "pagedown", kKeyPageDown }, { "home", kKeyHome }, { "end", kKeyEnd },
			{ "insert", kKeyInsert }, { "delete", kKeyDelete }, { "space", kKeySpace }, { "enter", kKeyEnter },
			{ "escape", kKeyEscape }, { "tab", kKeyTab }, { "backspace", kKeyBackspace },
			{ "f1", kKeyF1 }, { "f2", kKeyF2 }, { "f3", kKeyF3 }, { "f4", kKeyF4 }, { "f5", kKeyF5 }, { "f6", kKeyF6 },
			{ "f7", kKeyF7 }, { "f8", kKeyF8 }, { "f9", kKeyF9 }, { "f10", kKeyF10 }, { "f11", kKeyF11 }, { "f12", kKeyF12 },
			{ "lbracket", kKeyOpenBracket }, { "rbracket", kKeyCloseBracket }, { "comma", kKeyComma }, { "period", kKeyPeriod },
			{ "slash", kKeySlash }, { "semicolon", kKeySemicolon }, { "quote", kKeyQuote }, { "minus", kKeyMinus }, { "equals", kKeyPlus },
			{ "numpad0", kKeyPad0 }, { "numpad1", kKeyPad1 }, { "numpad2", kKeyPad2 }, { "numpad3", kKeyPad3 }, { "numpad4", kKeyPad4 },
			{ "numpad5", kKeyPad5 }, { "numpad6", kKeyPad6 }, { "numpad7", kKeyPad7 }, { "numpad8", kKeyPad8 }, { "numpad9", kKeyPad9 },
			{ "numpadplus", kKeyPadPlus }, { "numpadminus", kKeyPadMinus }, { "numpadstar", kKeyPadStar }, { "numpadslash", kKeyPadSlash },
			{ "shift", kKeyShift }, { "ctrl", kKeyCtrl }, { "alt", kKeyAlt },
		};

		// A whole number from 0 to most, all of the word's letters digits; false for anything else (a sign, a space, too many digits)
		bool Number(std::string const &word, int most, int *out)
		{
			if (word.empty() || word.size() > 6)
			{
				return false;
			}

			long value = 0;

			for (char const letter : word)
			{
				if (letter < '0' || letter > '9')
				{
					return false;
				}

				value = value * 10 + (letter - '0');
			}

			if (value > most)
			{
				return false;
			}

			*out = (int)value;
			return true;
		}

		// The word split at each ':' (a click's or a drag's numbers)
		std::vector<std::string> Parts(std::string const &word)
		{
			std::vector<std::string> parts(1);

			for (char const letter : word)
			{
				if (letter == ':')
				{
					parts.emplace_back();
				}
				else
				{
					parts.back() += letter;
				}
			}

			return parts;
		}

		// "NAME" or "NAME*N": the name and N (1 when not given); false when the N is not a number in bounds
		bool Repeated(std::string const &word, std::string *name, int *frames)
		{
			size_t const star = word.find('*');

			*name = word.substr(0, star);
			*frames = 1;

			return star == std::string::npos || (Number(word.substr(star + 1), kKeyScriptMostFrames, frames) && *frames >= 1);
		}

		bool KeyOfName(std::string const &name, uint8_t *key)
		{
			if (name.size() == 1 && ((name[0] >= 'a' && name[0] <= 'z') || (name[0] >= '0' && name[0] <= '9')))
			{
				*key = (uint8_t)(name[0] >= 'a' ? name[0] - 'a' + 'A' : name[0]);
				return true;
			}

			for (KeyName const &one : kKeyNames)
			{
				if (name == one.name)
				{
					*key = one.key;
					return true;
				}
			}

			return false;
		}

		// A letter a menu's or a pop-up's words can hold (letters, digits, _ for a space, . - ( ) / + ' # and the colon: Texture Map's items are "Polys Shown: Textured"; Set Parent's list rows are "bunky0 #98, carries riders")
		bool MenuLetterAllowed(char letter)
		{
			return (letter >= 'a' && letter <= 'z') || (letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9') || letter == '_' || letter == '.' || letter == '-' || letter == '(' ||
				letter == ')' || letter == '/' || letter == '+' || letter == '\'' || letter == ':' || letter == '^' || letter == '#';
		}

		// A letter of a menu's, a pop-up's or a window part's words as the step keeps it: _ is a space, ^ is a COMMA (a comma ends a step, and rows such as "Lighting: AvPx, all lit" have one),
		// the rest in lower case
		char KeptLetter(char letter)
		{
			return letter == '_' ? ' ' : letter == '^' ? ',' : (char)((letter >= 'A' && letter <= 'Z') ? letter - 'A' + 'a' : letter);
		}

		// press:, tick:, untick: and field: (key_script.h): one part's words, kept in lower case with a space for each _, 1 to kKeyScriptMostMenuLetters letters
		// of the ones a menu's words can hold (a window's buttons and labels are written with the same letters). verb is the step's word with its colon
		bool ReadWidgetWords(std::string const &text, std::string const &verb, KeyStep *step, std::string *why)
		{
			step->text.clear();

			for (char const letter : text)
			{
				if (!MenuLetterAllowed(letter))
				{
					*why = verb + " takes letters, digits, _ for a space, ^ for a comma, and . - ( ) / + ' :, which '" + letter + "' is not";
					return false;
				}

				step->text += KeptLetter(letter);
			}

			if (step->text.empty() || step->text.size() > kKeyScriptMostMenuLetters)
			{
				*why = verb + " takes 1 to " + std::to_string(kKeyScriptMostMenuLetters) + " letters (" + verb + "WORDS)";
				return false;
			}

			step->frames = 1;
			return true;
		}

		// popup:ROW[>ITEM] and popuplit:ROW (key_script.h): the parts kept in lower case with a space for each _, joined by '>', 1 to most parts of 1 to kKeyScriptMostMenuLetters letters.
		// verb is the step's word with its colon ("popup:"), for the refusal's words
		bool ReadPopupParts(std::string const &text, std::string const &verb, size_t most, KeyStep *step, std::string *why)
		{
			std::string const form = most == 1 ? verb + "ROW" : verb + "ROW or " + verb + "ROW>ITEM";
			size_t parts = 1;
			size_t letters = 0;

			step->text.clear();

			for (char const letter : text)
			{
				if (letter == '>')
				{
					if (letters == 0)
					{
						*why = verb + " has an empty part (" + form + ")";
						return false;
					}

					parts++;
					letters = 0;
					step->text += '>';
					continue;
				}

				if (!MenuLetterAllowed(letter))
				{
					*why = verb + " takes letters, digits, _ for a space, ^ for a comma, and . - ( ) / + ' : # in each part, which '" + letter + "' is not";
					return false;
				}

				if (++letters > kKeyScriptMostMenuLetters)
				{
					*why = "a " + verb + " part takes 1 to " + std::to_string(kKeyScriptMostMenuLetters) + " letters";
					return false;
				}

				step->text += KeptLetter(letter);
			}

			if (letters == 0 || parts > most)
			{
				*why = letters == 0 ? verb + " has an empty part (" + form + ")" : verb + " takes " + (most == 1 ? "one row" : "a row, or a row and an item of its cascade, joined by >") + " (" + form + ")";
				return false;
			}

			step->frames = (int)parts;
			return true;
		}

		// menu:TITLE>ITEM[>ITEM...] and menulit:TITLE>ITEM[>ITEM...]: 2 to kKeyScriptMostMenuParts parts of 1 to kKeyScriptMostMenuLetters letters each. A part's letters are the ones a menu's words can hold
		// (letters, digits, _ for a space, . - ( ) / + ' and the colon: Texture Map's items are "Polys Shown: Textured"), kept in lower case: the editor matches them to the shown words in any case.
		// verb is the step's word with its colon ("menu:"), for the refusal's words
		bool ReadMenuParts(std::string const &text, std::string const &verb, KeyStep *step, std::string *why)
		{
			step->text.clear();

			size_t parts = 1;
			size_t letters = 0;

			for (char const letter : text)
			{
				if (letter == '>')
				{
					if (letters == 0)
					{
						*why = verb + " has an empty part (" + verb + "TITLE>ITEM)";
						return false;
					}

					parts++;
					letters = 0;
					step->text += '>';
					continue;
				}

				if (!MenuLetterAllowed(letter))
				{
					*why = verb + " takes letters, digits, _ for a space, ^ for a comma, and . - ( ) / + ' : # in each part, which '" + letter + "' is not";
					return false;
				}

				if (++letters > kKeyScriptMostMenuLetters)
				{
					*why = "a " + verb + " part takes 1 to " + std::to_string(kKeyScriptMostMenuLetters) + " letters";
					return false;
				}

				step->text += KeptLetter(letter);
			}

			if (letters == 0 || parts < 2 || parts > kKeyScriptMostMenuParts)
			{
				*why = letters == 0 ? verb + " has an empty part (" + verb + "TITLE>ITEM)" : verb + " takes a title and 1 to " + std::to_string(kKeyScriptMostMenuParts - 1) + " items, joined by > (" + verb + "TITLE>ITEM)";
				return false;
			}

			step->frames = (int)parts + 1;
			return true;
		}

		// One step's word into *step; false with *why
		bool ReadStep(std::string const &word, KeyStep *step, std::string *why)
		{
			std::string name;
			int frames = 1;

			if (word == "reopen")
			{
				step->kind = KeyStepKind::Reopen;
				step->frames = 1;
				return true;
			}

			if (word == "shot")
			{
				step->kind = KeyStepKind::Shot;
				step->frames = 0;
				return true;
			}

			if (word.compare(0, 5, "wait:") == 0)
			{
				step->kind = KeyStepKind::Wait;

				if (!Number(word.substr(5), kKeyScriptMostFrames, &step->frames) || step->frames < 1)
				{
					*why = "wait takes a number of frames, 1 to " + std::to_string(kKeyScriptMostFrames);
					return false;
				}

				return true;
			}

			if (word.compare(0, 5, "type:") == 0)
			{
				step->kind = KeyStepKind::Type;
				step->text.clear();

				for (char const letter : word.substr(5))
				{
					char const typed = letter == '_' ? ' ' : letter;

					if (KeyScript_KeyOfLetter(typed) == 0)
					{
						*why = "type takes letters, digits, . and -, with _ for a space";
						return false;
					}

					step->text += typed;
				}

				if (step->text.empty() || step->text.size() > kKeyScriptMostTyped)
				{
					*why = "type takes 1 to " + std::to_string(kKeyScriptMostTyped) + " letters";
					return false;
				}

				step->frames = (int)step->text.size();
				return true;
			}

			// press:WORDS, tick:WORDS, untick:WORDS, field:WORDS: a part of the open window, by its words
			struct WidgetVerb
			{
				char const *verb;
				KeyStepKind kind;
			};

			static WidgetVerb const kWidgetVerbs[] = { { "press:", KeyStepKind::Press }, { "tick:", KeyStepKind::Tick }, { "untick:", KeyStepKind::Untick }, { "field:", KeyStepKind::Field } };

			for (WidgetVerb const &one : kWidgetVerbs)
			{
				size_t const length = strlen(one.verb);

				if (word.compare(0, length, one.verb) == 0)
				{
					step->kind = one.kind;
					return ReadWidgetWords(word.substr(length), one.verb, step, why);
				}
			}

			if (word.compare(0, 6, "gizmo:") == 0)
			{
				// gizmo:move:AXIS:MM[*N] and gizmo:turn:AXIS:DEGREES[*N]: the shown gizmo's arrow or ring, by its name, dragged over N frames (kKeyScriptGizmoFrames when not given)
				std::string rest;
				int gizmoFrames = kKeyScriptGizmoFrames;

				if (!Repeated(word.substr(6), &rest, &gizmoFrames))
				{
					*why = "a gizmo drag's *N is its frames, 1 to " + std::to_string(kKeyScriptMostFrames);
					return false;
				}

				if (word.find('*') == std::string::npos)
				{
					gizmoFrames = kKeyScriptGizmoFrames;
				}

				std::vector<std::string> const parts = Parts(rest);
				bool const turn = parts.size() == 3 && parts[0] == "turn";
				int const most = turn ? kKeyScriptMostGizmoDegrees : kKeyScriptMostGizmoMm;
				bool const minus = parts.size() == 3 && !parts[2].empty() && parts[2][0] == '-';
				int size = 0;

				if (parts.size() != 3 || (parts[0] != "move" && parts[0] != "turn") || (parts[1] != "x" && parts[1] != "y" && parts[1] != "z") ||
					!Number(minus ? parts[2].substr(1) : parts[2], most, &size) || size < 1)
				{
					*why = "gizmo takes move:x|y|z:MILLIMETRES (1 to " + std::to_string(kKeyScriptMostGizmoMm) + ") or turn:x|y|z:DEGREES (1 to " +
						std::to_string(kKeyScriptMostGizmoDegrees) + "), a minus sign for the other way, then *N frames";
					return false;
				}

				step->kind = KeyStepKind::Gizmo;
				step->gizmoTurn = turn;
				step->gizmoAxis = parts[1][0] - 'x';
				step->amount = minus ? -size : size;
				step->frames = gizmoFrames;
				return true;
			}

			if (word.compare(0, 6, "orbit:") == 0)
			{
				// orbit:NAME[:UP[:STEP[:MM[:FROM]]]]: the name's letters as type: takes them, then up to four numbers in their bounds
				std::vector<std::string> const parts = Parts(word.substr(6));

				step->kind = KeyStepKind::Orbit;
				step->text.clear();

				for (char const letter : parts[0])
				{
					char const named = letter == '_' ? ' ' : letter;

					if (KeyScript_KeyOfLetter(named) == 0 && !(named >= 'A' && named <= 'Z'))
					{
						*why = "orbit's name takes letters, digits, . and -, with _ for a space";
						return false;
					}

					step->text += named;
				}

				if (step->text.empty() || step->text.size() > kKeyScriptMostOrbitName || parts.size() > 5 ||
					(parts.size() > 1 && (!Number(parts[1], 89, &step->up) || step->up < 1)) ||
					(parts.size() > 2 && (!Number(parts[2], 360, &step->around) || step->around < 10)) ||
					(parts.size() > 3 && !Number(parts[3], kKeyScriptMostOrbitMm, &step->distance)) ||
					(parts.size() > 4 && !Number(parts[4], 359, &step->from)))
				{
					*why = "orbit takes a name of 1 to " + std::to_string(kKeyScriptMostOrbitName) + " letters, then up 1 to 89, step 10 to 360, millimetres 0 to " +
						std::to_string(kKeyScriptMostOrbitMm) + ", the first stop 0 to 359 degrees round";
					return false;
				}

				step->frames = kKeyScriptOrbitFrames;
				return true;
			}

			if (word.compare(0, 7, "camera:") == 0)
			{
				// camera:X:Y:Z:TURN:LOOK: exactly five numbers, read by -at's own reader, so a script's camera has the bounds the command line's has
				std::vector<std::string> const parts = Parts(word.substr(7));

				if (parts.size() != 5)
				{
					*why = "camera takes five numbers: camera:X:Y:Z:TURN:LOOK";
					return false;
				}

				char const *const numbers[5] = { parts[0].c_str(), parts[1].c_str(), parts[2].c_str(), parts[3].c_str(), parts[4].c_str() };
				ShotPlace place;
				std::string numbersWhy;

				if (!ShotRead_Numbers(numbers, &place, &numbersWhy))
				{
					*why = "camera:X:Y:Z:TURN:LOOK takes the numbers -at takes (" + numbersWhy + ")";
					return false;
				}

				step->kind = KeyStepKind::Camera;

				for (int k = 0; k < 3; k++)
				{
					step->place[k] = (int)place.pos[k];
				}

				step->turn = (int)place.turn;
				step->look = (int)place.look;
				step->frames = 1;
				return true;
			}

			if (word.compare(0, 6, "popup:") == 0 || word.compare(0, 9, "popuplit:") == 0)
			{
				bool const lit = word[5] == 'l';

				step->kind = lit ? KeyStepKind::PopupLit : KeyStepKind::Popup;
				return ReadPopupParts(word.substr(lit ? 9 : 6), lit ? "popuplit:" : "popup:", lit ? 1 : 2, step, why);
			}

			if (word.compare(0, 8, "menulit:") == 0)
			{
				step->kind = KeyStepKind::MenuLit;
				return ReadMenuParts(word.substr(8), "menulit:", step, why);
			}

			if (word.compare(0, 5, "menu:") == 0)
			{
				step->kind = KeyStepKind::Menu;
				return ReadMenuParts(word.substr(5), "menu:", step, why);
			}

			size_t const colon = word.find(':');

			if (colon != std::string::npos)
			{
				std::string const verb = word.substr(0, colon);
				std::string const afterColon = word.substr(colon + 1);
				std::string rest = afterColon;   // the numbers; for a drag, without its *N (Repeated reads one string and writes another: never the same one)
				bool const drag = verb == "drag" || verb == "rdrag" || verb == "point";

				if (drag)
				{
					if (!Repeated(afterColon, &rest, &frames))
					{
						*why = "a drag's *N is its frames, 1 to " + std::to_string(kKeyScriptMostFrames);
						return false;
					}
				}

				std::vector<std::string> const parts = Parts(rest);
				size_t const wanted = drag ? 4 : 2;
				int numbers[4] = {};

				if ((!drag && verb != "click" && verb != "rclick" && verb != "dclick") || parts.size() != wanted)
				{
					*why = drag ? verb + " takes X1:Y1:X2:Y2 and *N" : "a click is click:X:Y, rclick:X:Y or dclick:X:Y";
					return false;
				}

				for (size_t i = 0; i < wanted; i++)
				{
					if (!Number(parts[i], kKeyScriptMostPixel, &numbers[i]))
					{
						*why = "a pixel is a whole number, 0 to " + std::to_string(kKeyScriptMostPixel);
						return false;
					}
				}

				step->kind = drag ? KeyStepKind::Drag : (verb == "click" ? KeyStepKind::Click : (verb == "rclick" ? KeyStepKind::RightClick : KeyStepKind::DoubleClick));
				step->x1 = numbers[0];
				step->y1 = numbers[1];
				step->x2 = numbers[2];
				step->y2 = numbers[3];
				step->frames = drag ? frames : 1;
				step->right = verb == "rdrag";
				step->noButton = verb == "point";
				return true;
			}

			// a key, with its modifiers before it: shift+ctrl+a*3
			std::string keyWord = word;

			step->kind = KeyStepKind::Key;

			for (;;)
			{
				size_t const plus = keyWord.find('+');

				if (plus == std::string::npos)
				{
					break;
				}

				std::string const modifier = keyWord.substr(0, plus);

				if (modifier == "shift" && !step->shift)
				{
					step->shift = true;
				}
				else if (modifier == "ctrl" && !step->ctrl)
				{
					step->ctrl = true;
				}
				else if (modifier == "alt" && !step->alt)
				{
					step->alt = true;
				}
				else
				{
					*why = "\"" + modifier + "+\" is not shift+, ctrl+ or alt+ (each at most once)";
					return false;
				}

				keyWord = keyWord.substr(plus + 1);
			}

			if (!Repeated(keyWord, &name, &frames))
			{
				*why = "a key's *N is its frames, 1 to " + std::to_string(kKeyScriptMostFrames);
				return false;
			}

			if (!KeyOfName(name, &step->key))
			{
				*why = "\"" + name + "\" is not a key's name (key_script.h has the list)";
				return false;
			}

			step->frames = frames;
			return true;
		}
	}

	uint8_t KeyScript_KeyOfLetter(char letter)
	{
		if (letter >= 'a' && letter <= 'z')
		{
			return (uint8_t)(letter - 'a' + 'A');
		}

		if ((letter >= 'A' && letter <= 'Z') || (letter >= '0' && letter <= '9'))
		{
			return (uint8_t)letter;
		}

		return letter == '.' ? kKeyPeriod : (letter == '-' ? kKeyMinus : (letter == ' ' ? kKeySpace : 0));
	}

	bool KeyScript_Parse(char const *script, std::vector<KeyStep> *steps, std::string *why)
	{
		steps->clear();
		why->clear();

		size_t const length = script ? strnlen(script, kKeyScriptMostLetters + 1) : 0;

		if (length == 0 || length > kKeyScriptMostLetters)
		{
			*why = "-keys takes a script of 1 to " + std::to_string(kKeyScriptMostLetters) + " letters";
			return false;
		}

		std::string word;

		for (size_t i = 0; i <= length; i++)
		{
			char const letter = i < length ? script[i] : ',';

			if (letter != ',')
			{
				if (letter <= ' ' || letter > '~')
				{
					*why = "-keys' script has a letter it can't take (a space, or one that isn't plain printable): step " + std::to_string(steps->size() + 1);
					steps->clear();
					return false;
				}

				word += letter;
				continue;
			}

			KeyStep step;
			std::string stepWhy;

			if (steps->size() >= kKeyScriptMostSteps)
			{
				*why = "-keys takes at most " + std::to_string(kKeyScriptMostSteps) + " steps";
				steps->clear();
				return false;
			}

			if (word.empty() || !ReadStep(word, &step, &stepWhy))
			{
				*why = "-keys step " + std::to_string(steps->size() + 1) + " (\"" + word + "\"): " + (word.empty() ? std::string("empty (two commas in a row, or one at an end)") : stepWhy);
				steps->clear();
				return false;
			}

			steps->push_back(step);
			word.clear();
		}

		return true;
	}

	int KeyScript_StepFrames(KeyStep const &step)
	{
		return step.kind == KeyStepKind::Shot ? 0 : step.frames;
	}

	long KeyScript_Frames(std::vector<KeyStep> const &steps)
	{
		long total = 0;

		for (KeyStep const &step : steps)
		{
			total += KeyScript_StepFrames(step);
		}

		return total;
	}
}
