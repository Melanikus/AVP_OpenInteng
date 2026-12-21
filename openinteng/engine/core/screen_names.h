// screen_names.h: what the editor DRAWS never shows a full path. Written 2026-11-18 by Melanikus (Drake) for AVP_OpenInteng (alpha.1, Bishop's privacy item: Hicks found
// Sound Edit's title "Sound Edit - C:\Users\<name>\..." and "Saved a copy: C:\Users\..." in pictures for the wiki, so the user's name was in every screenshot of them).
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
//   ScreenNames_Cut(words)   the words with every full path in them cut to its last part: a file's NAME ("Invasion.RIF"), or a folder's when the path ends with \ or /
//                            ("C:\Users\me\sound\" -> "sound"). The rest of the words is kept as it is.
//
// What a full path is: the same rule as the screenshot's Shot_ScrubPaths (shot_context.cpp): a drive letter, a colon and \ or / ("C:\", "d:/"), not inside a word; or a network
// path's two backslashes and a name ("\\server\share\..."). Its folders are the parts that a \ or / follows (spaces inside a folder's name are part of it; a colon ends a part); the
// last part ends at a space, a colon, a quote, a character Windows never allows in a name, a tab, a line's end, a comma or a semicolon. A relative path ("avp_rifs\Invasion.RIF")
// holds no folder of the user's and is kept. The log file keeps full paths: this is for the screen only (the status line's words, the dialogs' texts, message boxes).
// HOSTILE WORDS: the text may come from a level or a file name anyone makes. One pass, every index checked against the length; nothing is ever read past the end.
//
// LINUX'S WHOLE PATHS (added 2026-12-19): a path from the root, "/home/<name>/...", is a full path too. On Linux Sound Edit's title showed
// "/home/<name>/.../data\Sound\env\kens-co-op\" whole, the user's name with it, where Windows shows "kens-co-op". It is a '/' that starts a word (nothing
// before it, or anything but a letter, a digit, a separator, '.', '_' or '-'), then a name with no space that starts with a letter, a digit, '_', '.' or '~',
// then at least one more '/' or '\': so "A/Z", "1/2", "./x", "../x", "+/- then / again" and a lone "/help" are kept as they are.
// Two more rules came from a review of it (2026-12-19):
//   - A path from the root that starts after a space ends the path before it: "Moved /home/<name>/a.rif to /home/<name>/b.rif" is
//     "Moved a.rif to b.rif". A folder's name may hold spaces, so before this the words "a.rif to " were taken for a folder and lost.
//   - A user's own folder is not shown by its name: when the part that would be shown comes right after a "home" or "Users" folder (any
//     case), "~" is shown in its place. So "/home/<name>", "/home/<name>/", "C:\Users\<name>" and "/mnt/c/Users/<name>" are all "~"
//     (closing brackets and full stops at the name's end are kept: "($HOME=/home/<name>)" is "($HOME=~)").
//   - A run of slashes is one: "//home/<name>/x.rif" and "file:///home/<name>/x.rif" are cut as "/home/<name>/x.rif" is.

#pragma once

#include <stddef.h>

#include <string>
#include <vector>

namespace host
{
	namespace screen_names_detail
	{
		inline bool Letter(char c)
		{
			return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
		}

		inline bool LetterOrDigit(char c)
		{
			return Letter(c) || (c >= '0' && c <= '9');
		}

		inline bool Separator(char c)
		{
			return c == '\\' || c == '/';
		}

		inline bool PartEnds(char c)
		{
			return c == '"' || c == '\'' || c == '<' || c == '>' || c == '|' || c == '*' || c == '?' || c == '\r' || c == '\n' || c == '\t' || c == ',' || c == ';' || c == 0;
		}

		// Whether a path from the root starts at words[i] (Linux's: see the top): a '/' that starts a word, a name after it, and a separator after that name
		inline bool RootPathAt(std::string const &words, size_t i)
		{
			size_t const n = words.size();

			if (i + 1 >= n || words[i] != '/')
			{
				return false;
			}

			if (i > 0)
			{
				char const before = words[i - 1];

				if (LetterOrDigit(before) || Separator(before) || before == '.' || before == '_' || before == '-')
				{
					return false;
				}
			}

			// a run of slashes is one ("//home/...", "file:///home/...")
			size_t start = i + 1;

			while (start < n && words[start] == '/')
			{
				start++;
			}

			char const first = start < n ? words[start] : ' ';

			if (!LetterOrDigit(first) && first != '_' && first != '.' && first != '~')
			{
				return false;
			}

			// the first name holds no space ("/home", "/mnt", "/tmp"), so words with a slash in them ("+/- then / again") are never taken for a path
			size_t end = start;

			while (end < n && !PartEnds(words[end]) && !Separator(words[end]) && words[end] != ':' && words[end] != ' ')
			{
				end++;
			}

			return end < n && Separator(words[end]);
		}

		// Whether the separator at words[at] starts a NEW path from the root after a space ("a.rif to /home/..."): the path before it ends there
		inline bool NewRootPathAt(std::string const &words, size_t at)
		{
			return at > 0 && at < words.size() && words[at - 1] == ' ' && RootPathAt(words, at);
		}

		// Whether words[start, end) is a folder that holds the users' own folders: "home" (Linux) or "Users" (Windows), in any case. The part
		// right after it is a user's name
		inline bool HomesFolder(std::string const &words, size_t start, size_t end)
		{
			char const *const kNames[] = { "home", "users" };

			for (char const *name : kNames)
			{
				size_t k = 0;

				while (start + k < end && start + k < words.size() && name[k] != 0)
				{
					char const c = words[start + k];

					if ((c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c) != name[k])
					{
						break;
					}

					k++;
				}

				if (name[k] == 0 && start + k == end)
				{
					return true;
				}
			}

			return false;
		}

		// Where the closing marks at the end of words[start, end) begin (')', ']', '}', '.': a name in brackets or at a sentence's end), so they
		// are kept when the name itself is not shown; end when there are none
		inline size_t ClosingMarksAt(std::string const &words, size_t start, size_t end)
		{
			while (end > start && end <= words.size() && (words[end - 1] == ')' || words[end - 1] == ']' || words[end - 1] == '}' || words[end - 1] == '.'))
			{
				end--;
			}

			return end;
		}
	}

	inline std::string ScreenNames_Cut(std::string const &words)
	{
		using namespace screen_names_detail;

		std::string out;
		size_t const n = words.size();
		size_t i = 0;

		out.reserve(n);

		while (i < n)
		{
			bool const drive = i + 2 < n && Letter(words[i]) && words[i + 1] == ':' && Separator(words[i + 2]) && (i == 0 || !LetterOrDigit(words[i - 1]));
			bool const network = !drive && i + 2 < n && words[i] == '\\' && words[i + 1] == '\\' && !Separator(words[i + 2]) && !PartEnds(words[i + 2]) && words[i + 2] != ' ';
			bool const root = !drive && !network && RootPathAt(words, i);

			if (!drive && !network && !root)
			{
				out += words[i];
				i++;
				continue;
			}

			// the folders: each part a \ or / follows; the last of them is kept, for a path that ends with a separator, and the one before it, for the user's own folder
			size_t part = drive ? i + 3 : (root ? i + 1 : i + 2);
			size_t folder = part, folderEnd = part;
			size_t before = part, beforeEnd = part;

			for (;;)
			{
				size_t end = part;

				while (end < n && !PartEnds(words[end]) && !Separator(words[end]) && words[end] != ':')
				{
					end++;
				}

				// a new path after a space ends this one: this part is its last (the file's name is cut at its space below)
				if (end < n && Separator(words[end]) && !NewRootPathAt(words, end))
				{
					if (end > part)
					{
						before = folder;
						beforeEnd = folderEnd;
						folder = part;
						folderEnd = end;
					}

					part = end + 1;
					continue;
				}

				break;
			}

			size_t end = part;

			while (end < n && !PartEnds(words[end]) && !Separator(words[end]) && words[end] != ' ' && words[end] != ':')
			{
				end++;
			}

			if (end > part)
			{
				// the file's name, or "~" when it is a user's own folder ("/home/<name>")
				if (folderEnd > folder && HomesFolder(words, folder, folderEnd))
				{
					size_t const marks = ClosingMarksAt(words, part, end);

					out += '~';
					out.append(words, marks, end - marks);
				}
				else
				{
					out.append(words, part, end - part);
				}
			}
			else if (folderEnd > folder)
			{
				// a folder's path: its last folder's name, or "~" when it is a user's own folder ("/home/<name>/")
				if (beforeEnd > before && HomesFolder(words, before, beforeEnd))
				{
					out += '~';
				}
				else
				{
					out.append(words, folder, folderEnd - folder);
				}
			}
			else
			{
				out.append(words, i, part - i);   // "C:\" alone: a drive names no one
			}

			i = end;
		}

		return out;
	}

	// THE CLAUSES THAT STAY WHEN WORDS ARE TOO LONG (the status line joins its clauses with "; ": "Current module: X (3 adjacent modules); the one before: ...; Entry points
	// calculated: ...; Saved a copy: <file>"). The FIRST clause says what the line is about and the LAST is the newest news, so they stay, and the ones between go first, whole,
	// one at a time from the second on, until the rest fits (fits(candidate) says so, in bytes or in pixels). When the first and the last together do not fit, the last stays
	// alone. An EMPTY clause (nothing between two "; ", or after the last) is no news and is not kept. Gives back the words that fit, or an empty string when even the last clause
	// alone does not fit (or there is only one): the caller then cuts that clause's end.
	template <class Fits>
	inline std::string ScreenNames_ClausesThatFit(std::string const &words, Fits const &fits)
	{
		if (fits(words))
		{
			return words;
		}

		std::vector<std::string> clauses;   // the clauses with something in them, in order

		for (size_t from = 0; from <= words.size();)
		{
			size_t const at = words.find("; ", from);
			size_t const to = at == std::string::npos ? words.size() : at;

			if (to > from)
			{
				clauses.push_back(words.substr(from, to - from));
			}

			if (at == std::string::npos)
			{
				break;
			}

			from = at + 2;
		}

		if (clauses.size() < 2)
		{
			return std::string();
		}

		// the first clause, then the newest ones from the k-th on (k = 2 drops one clause, the second; the last k keeps the first and the last only)
		for (size_t k = 2; k < clauses.size(); k++)
		{
			std::string candidate = clauses[0];

			for (size_t j = k; j < clauses.size(); j++)
			{
				candidate += "; " + clauses[j];
			}

			if (fits(candidate))
			{
				return candidate;
			}
		}

		// the first and the newest clause as they are, with the clauses between them gone: that is what the last k was; this is the newest alone
		return fits(clauses.back()) ? clauses.back() : std::string();
	}

	// The newest clause with something in it, for the caller that must cut it. The separators at the end are taken off first, so what is left holds no "; " at its end, and
	// begin (0, or the place after a "; " that was found) is never past it: the clause is the rest from begin, with no subtraction of places
	inline std::string ScreenNames_NewestClause(std::string const &words)
	{
		std::string trimmed(words);

		while (trimmed.size() >= 2 && trimmed.compare(trimmed.size() - 2, 2, "; ") == 0)
		{
			trimmed.erase(trimmed.size() - 2);   // separators at the end are no clause
		}

		size_t begin = 0;

		for (size_t at = trimmed.find("; "); at != std::string::npos; at = trimmed.find("; ", at + 2))
		{
			begin = at + 2;
		}

		return trimmed.substr(begin);
	}

	// The words for a fixed buffer of `size` bytes (the end mark counted), when they hold full paths: THE PATHS ARE CUT FIRST, and only then the words are made to fit. The
	// other order cuts the clip, not the path: a clip that lands in the middle of "C:\runs\tour-runs\win\edited\x-edited.rif" leaves "C:\runs\tour-runs\", which is read
	// as a folder and shown as "tour-runs" (Adjacent Modules' step 11, the status line said "Saved a copy: tour-runs", a folder of the user's where the copy's file
	// belongs), and one that lands inside a name shows half of it ("edite"). When even the cut words are too long, the clauses between the first and the newest go (see
	// ScreenNames_ClausesThatFit); only a newest clause that is itself longer than the buffer is cut, at its end.
	inline std::string ScreenNames_CutFit(std::string const &words, size_t size)
	{
		std::string cut(ScreenNames_Cut(words));

		if (size == 0)
		{
			return std::string();
		}

		size_t const limit = size - 1;
		std::string kept = ScreenNames_ClausesThatFit(cut, [&](std::string const &candidate) { return candidate.size() <= limit; });

		if (kept.empty())
		{
			kept = ScreenNames_NewestClause(cut);   // one clause, or not even the newest fits: its beginning, cut at the limit below
		}

		if (kept.size() > limit)
		{
			kept.resize(limit);
		}

		return kept;
	}
}
