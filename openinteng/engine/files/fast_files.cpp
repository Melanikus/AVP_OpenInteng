// fast_files.cpp: see fast_files.h. Written 2026-12-18 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "fast_files.h"

#include <windows.h>

#include <stdio.h>
#include <string.h>

#include <algorithm>
#include <map>
#include <set>

#include "level_file_name.h"   // LevelFileName_WhyRefused: the game's own rule for a name from a level
#include "new_file_save.h"    // NewFile_Save: a new file, written safely, below the game's folder
#include "video_import.h"     // VideoImport_ReadPlainFile: the one reader for a file someone could have touched

namespace host
{
	namespace
	{
		std::wstring Wide(std::string const &narrow)
		{
			int const letters = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), nullptr, 0);
			std::wstring wide(letters > 0 ? (size_t)letters : 0, L'\0');

			if (letters > 0)
			{
				MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, narrow.c_str(), (int)narrow.size(), &wide[0], letters);
			}

			return wide;
		}

		uint32_t LittleEnd(std::vector<uint8_t> const &bytes, uint64_t at)
		{
			return (uint32_t)bytes[(size_t)at] | ((uint32_t)bytes[(size_t)at + 1] << 8) | ((uint32_t)bytes[(size_t)at + 2] << 16) | ((uint32_t)bytes[(size_t)at + 3] << 24);
		}

		char Lower(char c)
		{
			return (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
		}

		bool EndsWithCaseBlind(std::string const &text, char const *ending)
		{
			size_t const length = strlen(ending);

			if (text.size() < length)
			{
				return false;
			}

			for (size_t i = 0; i < length; i++)
			{
				if (Lower(text[text.size() - length + i]) != Lower(ending[i]))
				{
					return false;
				}
			}

			return true;
		}

		// A name from a pack, made safe to put in words: printable letters only, cut short
		std::string Safe(std::string const &name)
		{
			std::string out;

			for (size_t i = 0; i < name.size() && i < 80; i++)
			{
				unsigned char const c = (unsigned char)name[i];

				out += (c >= 0x20 && c < 0x7f) ? (char)c : '?';
			}

			return name.size() > 80 ? out + "..." : out;
		}

		std::string Plural(size_t n, char const *one, char const *many)
		{
			return std::to_string((unsigned long long)n) + " " + (n == 1 ? one : many);
		}

		std::string Megabytes(uint64_t bytes)
		{
			char text[40];

			snprintf(text, sizeof(text), "%.1f MB", (double)bytes / (1024.0 * 1024.0));
			return text;
		}

		std::string WithBackslashes(std::string entry)
		{
			std::replace(entry.begin(), entry.end(), '/', '\\');
			return entry;
		}

		// the folder parts of an entry, and its last part
		void SplitEntry(std::string const &entry, std::vector<std::string> *folders, std::string *leaf)
		{
			std::string part;

			folders->clear();

			for (char c : WithBackslashes(entry))
			{
				if (c == '\\')
				{
					folders->push_back(part);
					part.clear();
				}
				else
				{
					part += c;
				}
			}

			*leaf = part;
		}

		enum class Found
		{
			NotThere,
			PlainFile,
			Other,       // a folder, a link, a file the reader refuses
		};

		// What is at path: nothing, a plain file (read whole into *bytes, at most kFastFileMostMemberBytes), or something else (*why says what)
		Found Look(std::string const &path, std::vector<uint8_t> *bytes, std::string *why)
		{
			std::wstring const wide = Wide(path);
			DWORD const attributes = wide.empty() ? INVALID_FILE_ATTRIBUTES : GetFileAttributesW(wide.c_str());

			if (attributes == INVALID_FILE_ATTRIBUTES)
			{
				DWORD const error = GetLastError();

				if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
				{
					return Found::NotThere;
				}

				*why = "Windows can't say what is at " + Safe(path) + " (error " + std::to_string((unsigned long long)error) + ")";
				return Found::Other;
			}

			if (attributes & FILE_ATTRIBUTE_DIRECTORY)
			{
				*why = "a folder is where the file would go";
				return Found::Other;
			}

			if (attributes & FILE_ATTRIBUTE_REPARSE_POINT)
			{
				*why = "a link is where the file would go";
				return Found::Other;
			}

			std::string reason;

			if (VideoImport_ReadPlainFile(wide, bytes, &reason, kFastFileMostMemberBytes, "Fast Files", "the file") != VideoImportResult::Done)
			{
				*why = "the file that is there can't be read as a plain file: " + reason;
				return Found::Other;
			}

			return Found::PlainFile;
		}

		std::string ReasonFor(uint32_t number)
		{
			return std::to_string((unsigned long long)number);
		}
	}

	namespace
	{
		uint32_t Crc32(uint32_t crc, uint8_t const *bytes, size_t count)
		{
			static uint32_t table[256];
			static bool made = false;

			if (!made)
			{
				for (uint32_t n = 0; n < 256; n++)
				{
					uint32_t c = n;

					for (int k = 0; k < 8; k++)
					{
						c = (c & 1) ? 0xedb88320u ^ (c >> 1) : c >> 1;
					}

					table[n] = c;
				}

				made = true;
			}

			crc = ~crc;

			for (size_t i = 0; i < count; i++)
			{
				crc = table[(crc ^ bytes[i]) & 0xff] ^ (crc >> 8);
			}

			return ~crc;
		}

		void PutBigEnd(std::vector<uint8_t> *to, uint32_t value)
		{
			for (int shift = 24; shift >= 0; shift -= 8)
			{
				to->push_back((uint8_t)(value >> shift));
			}
		}

		void PutChunk(std::vector<uint8_t> *to, char const *type, std::vector<uint8_t> const &body)
		{
			size_t const start = to->size() + 4;

			PutBigEnd(to, (uint32_t)body.size());
			to->insert(to->end(), type, type + 4);
			to->insert(to->end(), body.begin(), body.end());
			PutBigEnd(to, Crc32(0, to->data() + start, 4 + body.size()));
		}
	}

	bool FastFile_PngBytes(std::vector<uint8_t> const &bgra, uint32_t width, uint32_t height, std::vector<uint8_t> *png, std::string *why)
	{
		std::string notSaid;

		why = why ? why : &notSaid;
		why->clear();
		png->clear();

		if (width == 0 || height == 0 || width > 16384 || height > 16384)
		{
			*why = "a picture's side must be 1 to 16384 pixels";
			return false;
		}

		uint64_t const pixels = (uint64_t)width * height;

		if (bgra.size() != pixels * 4 || pixels * 4 + height > 512ull * 1024 * 1024)
		{
			*why = "the pixels are not width x height x 4 bytes, or are more than a PNG is made of here";
			return false;
		}

		// the rows, each with its filter byte 0, in RGBA order
		std::vector<uint8_t> raw;

		raw.reserve((size_t)(pixels * 4 + height));

		for (uint32_t y = 0; y < height; y++)
		{
			raw.push_back(0);

			for (uint32_t x = 0; x < width; x++)
			{
				uint8_t const *p = &bgra[((size_t)y * width + x) * 4];

				raw.push_back(p[2]);
				raw.push_back(p[1]);
				raw.push_back(p[0]);
				raw.push_back(p[3]);
			}
		}

		// zlib: the heading 78 01, stored blocks of at most 65535 bytes, the Adler-32 of the data
		std::vector<uint8_t> zlib = { 0x78, 0x01 };
		uint32_t a = 1, b = 0;

		for (uint8_t const byte : raw)
		{
			a = (a + byte) % 65521;
			b = (b + a) % 65521;
		}

		for (size_t at = 0; at < raw.size() || at == 0; )
		{
			size_t const count = std::min<size_t>(65535, raw.size() - at);
			bool const last = at + count >= raw.size();

			zlib.push_back(last ? 1 : 0);
			zlib.push_back((uint8_t)(count & 0xff));
			zlib.push_back((uint8_t)(count >> 8));
			zlib.push_back((uint8_t)(~count & 0xff));
			zlib.push_back((uint8_t)((~count >> 8) & 0xff));
			zlib.insert(zlib.end(), raw.begin() + (std::ptrdiff_t)at, raw.begin() + (std::ptrdiff_t)(at + count));
			at += count;

			if (last)
			{
				break;
			}
		}

		PutBigEnd(&zlib, (b << 16) | a);

		std::vector<uint8_t> header;

		PutBigEnd(&header, width);
		PutBigEnd(&header, height);
		header.push_back(8);   // bit depth
		header.push_back(6);   // RGBA
		header.push_back(0);
		header.push_back(0);
		header.push_back(0);

		static uint8_t const kSignature[8] = { 0x89, 'P', 'N', 'G', 0x0d, 0x0a, 0x1a, 0x0a };

		png->assign(kSignature, kSignature + 8);
		PutChunk(png, "IHDR", header);
		PutChunk(png, "IDAT", zlib);
		PutChunk(png, "IEND", {});
		return true;
	}

	std::string FastFile_EntryOf(std::string const &name)
	{
		static char const kPrefix[] = "graphics";
		size_t const length = sizeof(kPrefix) - 1;

		if (name.size() <= length + 1 || (name[length] != '\\' && name[length] != '/'))
		{
			return std::string();
		}

		for (size_t i = 0; i < length; i++)
		{
			if (Lower(name[i]) != kPrefix[i])
			{
				return std::string();
			}
		}

		return name.substr(length + 1);
	}

	std::string FastFile_KeyOf(std::string const &name)
	{
		std::string key = name;

		for (char &c : key)
		{
			c = (c == '\\') ? '/' : Lower(c);
		}

		return key;
	}

	std::string FastFile_NameWhy(std::string const &name)
	{
		if (name.empty())
		{
			return "the name is empty";
		}

		if (name.size() > kFastFileMostNameBytes)
		{
			return "the name is longer than " + std::to_string((unsigned long long)kFastFileMostNameBytes) + " letters";
		}

		for (unsigned char c : name)
		{
			if (c < 0x20 || c > 0x7e)
			{
				return "the name has a letter that isn't printable";
			}
		}

		std::string const entry = FastFile_EntryOf(name);

		if (entry.empty())
		{
			return "the name doesn't start with graphics\\";
		}

		if (entry.size() < 5 || !EndsWithCaseBlind(entry, ".rim"))
		{
			return "the name doesn't end in .RIM";
		}

		char const *const why = LevelFileName_WhyRefused(entry.c_str());

		return why ? std::string(why) : std::string();
	}

	bool FastFile_ParsePack(std::string const &fileName, std::vector<uint8_t> const &bytes, FastFilePack *out, std::string *why)
	{
		std::string notSaid;

		why = why ? why : &notSaid;
		why->clear();

		out->fileName = fileName;
		out->rims.clear();
		out->refused.clear();
		out->others = 0;

		if (bytes.size() < 20)
		{
			*why = "the file is shorter than a pack's heading";
			return false;
		}

		if (memcmp(bytes.data(), "RFFL", 4) != 0)
		{
			*why = "the file doesn't start with RFFL, so it isn't a fast file";
			return false;
		}

		uint32_t const version = LittleEnd(bytes, 4);
		uint32_t const nFiles = LittleEnd(bytes, 8);
		uint32_t const nHeaderBytes = LittleEnd(bytes, 12);

		if (version != 0)
		{
			*why = "it is version " + ReasonFor(version) + ", and only version 0 is read";
			return false;
		}

		uint64_t const headerEnd = 20ull + nHeaderBytes;

		if (headerEnd > bytes.size())
		{
			*why = "its heading (" + ReasonFor(nHeaderBytes) + " bytes) is longer than the file";
			return false;
		}

		if (nFiles > kFastFileMostMembers)
		{
			*why = "it lists " + ReasonFor(nFiles) + " files, more than " + std::to_string((unsigned long long)kFastFileMostMembers);
			return false;
		}

		uint64_t at = 20;

		for (uint32_t i = 0; i < nFiles; i++)
		{
			if (at + 9 > headerEnd)
			{
				*why = "its heading ends before the " + ReasonFor(nFiles) + " files it lists";
				return false;
			}

			uint32_t const dataOffset = LittleEnd(bytes, at);
			uint32_t const length = LittleEnd(bytes, at + 4);

			at += 8;

			uint64_t end = at;

			while (end < headerEnd && bytes[(size_t)end] != 0)
			{
				end++;
			}

			if (end >= headerEnd)
			{
				*why = "a name in its heading has no end inside the heading";
				return false;
			}

			std::string const name((char const *)&bytes[(size_t)at], (size_t)(end - at));
			uint64_t const block = ((end - at) + 4) & ~3ull;   // the name, its NUL and the padding that makes the whole a multiple of 4 (the game's FF_Open)

			if (at + block > headerEnd)
			{
				*why = "a name in its heading runs past the heading";
				return false;
			}

			at += block;

			if (!EndsWithCaseBlind(name, ".rim"))
			{
				out->others++;
				continue;
			}

			std::string const nameWhy = FastFile_NameWhy(name);

			if (!nameWhy.empty())
			{
				out->refused.push_back({ Safe(name), nameWhy });
				continue;
			}

			uint64_t const start = headerEnd + dataOffset;

			if (start + length > bytes.size())
			{
				out->refused.push_back({ Safe(name), "its place (" + std::to_string((unsigned long long)start) + ", " + ReasonFor(length) + " bytes) runs past the end of the pack, which is " +
					std::to_string((unsigned long long)bytes.size()) + " bytes" });
				continue;
			}

			if (length > kFastFileMostMemberBytes || length == 0)
			{
				out->refused.push_back({ Safe(name), length ? "it is " + ReasonFor(length) + " bytes, more than a picture is" : "it holds no bytes" });
				continue;
			}

			FastFileMember member;

			member.name = name;
			member.offset = start;
			member.size = length;
			out->rims.push_back(member);
		}

		return true;
	}

	std::string FastFile_MoveBackFailedWords(std::string const &entry, std::string const &stamp, unsigned long error)
	{
		return "; and the file that was there could not be put back (Windows error " + std::to_string((unsigned long long)error) + "): it is now graphics\\" + entry + ".bak-" + stamp + ", in the same folder";
	}

	bool FastFile_ReadPacks(std::string const &gameFolder, std::vector<FastFilePack> *packs, std::vector<std::string> *notPacks, std::string *why, uint64_t mostBytes)
	{
		std::string notSaid;

		why = why ? why : &notSaid;
		why->clear();
		packs->clear();
		notPacks->clear();

		std::string folder = gameFolder;

		while (!folder.empty() && (folder.back() == '\\' || folder.back() == '/'))
		{
			folder.pop_back();
		}

		std::wstring const pattern = Wide(folder + "\\fastfile\\*.FFL");
		WIN32_FIND_DATAW found;
		HANDLE const search = pattern.empty() ? INVALID_HANDLE_VALUE : FindFirstFileW(pattern.c_str(), &found);

		if (search == INVALID_HANDLE_VALUE)
		{
			*why = "there is no fastfile folder with packs in it in the game's folder";
			return false;
		}

		std::vector<std::string> names;

		do
		{
			if (!(found.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)))
			{
				char narrow[MAX_PATH * 2] = {};

				if (WideCharToMultiByte(CP_ACP, 0, found.cFileName, -1, narrow, (int)sizeof(narrow) - 1, nullptr, nullptr) > 0)
				{
					names.push_back(narrow);
				}
			}
		} while (FindNextFileW(search, &found));

		FindClose(search);

		std::sort(names.begin(), names.end(), [](std::string const &a, std::string const &b) { return FastFile_KeyOf(a) < FastFile_KeyOf(b); });

		uint64_t held = 0;   // the bytes of the packs kept so far

		for (std::string const &name : names)
		{
			std::vector<uint8_t> bytes;
			std::string reason;
			uint64_t const room = held < mostBytes ? mostBytes - held : 0;
			uint64_t const most = room < kFastFileMostPackBytes ? room : kFastFileMostPackBytes;

			if (VideoImport_ReadPlainFile(Wide(folder + "\\fastfile\\" + name), &bytes, &reason, most, "Fast Files", "the pack") != VideoImportResult::Done)
			{
				notPacks->push_back(name + ": " + reason);
				continue;
			}

			FastFilePack pack;

			if (!FastFile_ParsePack(name, bytes, &pack, &reason))
			{
				notPacks->push_back(name + ": " + reason);
				continue;
			}

			held += bytes.size();
			pack.bytes = std::move(bytes);
			packs->push_back(std::move(pack));
		}

		return true;
	}

	namespace
	{
		std::vector<uint8_t> BytesOf(FastFilePack const &pack, FastFileMember const &member)
		{
			return std::vector<uint8_t>(pack.bytes.begin() + (std::ptrdiff_t)member.offset, pack.bytes.begin() + (std::ptrdiff_t)(member.offset + member.size));
		}
	}

	FastFilePlan FastFile_MakePlan(std::string const &gameFolder, std::vector<FastFilePack> const &packs, FastFileWhat what, std::vector<std::string> const &levelEntries,
		FastFileEnv const &env)
	{
		FastFilePlan plan;

		plan.gameFolder = gameFolder;
		plan.what = what;

		while (!plan.gameFolder.empty() && (plan.gameFolder.back() == '\\' || plan.gameFolder.back() == '/'))
		{
			plan.gameFolder.pop_back();
		}

		plan.freeBytes = env.freeBytes ? env.freeBytes(plan.gameFolder) : 0;

		// the keys the level names (this level): "graphics/" + the entry, folded
		std::set<std::string> wanted;
		std::map<std::string, std::string> levelNameOf;

		std::vector<std::string> refusedNames;

		for (std::string const &entry : levelEntries)
		{
			// the level's names are hostile: one the game itself refuses is never made into a path (the game counts it as a missing file)
			if (LevelFileName_WhyRefused(entry.c_str()))
			{
				refusedNames.push_back(Safe(entry) + " (the game refuses the name)");
				continue;
			}

			std::string const key = FastFile_KeyOf("graphics\\" + entry);

			wanted.insert(key);
			levelNameOf[key] = WithBackslashes(entry);
		}

		// every member that holds a path, in the order of the packs
		std::vector<std::string> order;
		std::map<std::string, size_t> placeOf;

		for (size_t p = 0; p < packs.size(); p++)
		{
			for (size_t m = 0; m < packs[p].rims.size(); m++)
			{
				std::string const key = FastFile_KeyOf(packs[p].rims[m].name);

				if (what == FastFileWhat::ThisLevel && !wanted.count(key))
				{
					continue;
				}

				auto const old = placeOf.find(key);

				if (old == placeOf.end())
				{
					FastFileItem item;

					item.key = key;
					item.entry = WithBackslashes(FastFile_EntryOf(packs[p].rims[m].name));
					plan.items.push_back(item);
					placeOf[key] = plan.items.size() - 1;
				}

				plan.items[placeOf[key]].from.push_back({ p, m });
			}
		}

		std::set<std::string> packsUsed;

		for (FastFileItem &item : plan.items)
		{
			item.destination = plan.gameFolder + "\\graphics\\" + item.entry;

			std::vector<uint8_t> first = BytesOf(packs[item.from[0].first], packs[item.from[0].first].rims[item.from[0].second]);

			item.bytes = first.size();

			bool packsAgree = true;

			for (size_t i = 1; i < item.from.size(); i++)
			{
				packsAgree = packsAgree && BytesOf(packs[item.from[i].first], packs[item.from[i].first].rims[item.from[i].second]) == first;
			}

			for (auto const &place : item.from)
			{
				packsUsed.insert(packs[place.first].fileName);
			}

			std::vector<uint8_t> there;
			std::string why;
			Found const found = Look(item.destination, &there, &why);

			if (found == Found::Other)
			{
				item.state = FastFileState::Refused;
				item.why = why;
				plan.refusedHere++;
			}
			else if (found == Found::PlainFile)
			{
				if (packsAgree && there == first)
				{
					item.state = FastFileState::AlreadyThere;
					plan.alreadyThere++;
				}
				else
				{
					item.state = FastFileState::Conflict;
					plan.conflicts++;
					plan.bytesToWrite += item.bytes;
				}
			}
			else if (!packsAgree)
			{
				item.state = FastFileState::Conflict;
				plan.conflicts++;
				plan.bytesToWrite += item.bytes;
			}
			else
			{
				item.state = FastFileState::ToWrite;
				plan.toWrite++;
				plan.bytesToWrite += item.bytes;
			}
		}

		plan.packsUsed.assign(packsUsed.begin(), packsUsed.end());

		if (what == FastFileWhat::AllMaps)
		{
			for (FastFilePack const &pack : packs)
			{
				if (packsUsed.count(pack.fileName))
				{
					plan.refusedInPacks += pack.refused.size();
				}
			}
		}

		// this level: the level's pictures that no pack holds are loose already, or nowhere
		if (what == FastFileWhat::ThisLevel)
		{
			plan.missing = refusedNames;

			for (auto const &one : levelNameOf)
			{
				if (placeOf.count(one.first))
				{
					continue;
				}

				std::vector<uint8_t> there;
				std::string why;

				if (Look(plan.gameFolder + "\\graphics\\" + one.second, &there, &why) == Found::PlainFile)
				{
					plan.alreadyLoose++;
				}
				else
				{
					plan.missing.push_back(one.second);
				}
			}
		}

		return plan;
	}

	namespace
	{
		// " (<the game's folder's own name>\graphics\)": the last part of the game's folder only, never the whole path (a screen is shown, filmed and pasted: the path holds the
		// Windows user's name). Nothing for a folder with no name of its own
		std::string FolderWords(std::string const &gameFolder)
		{
			std::string folder = gameFolder;

			while (!folder.empty() && (folder.back() == '\\' || folder.back() == '/'))
			{
				folder.pop_back();
			}

			size_t const cut = folder.find_last_of("\\/");
			std::string const leaf = cut == std::string::npos ? folder : folder.substr(cut + 1);

			return leaf.empty() || leaf.find(':') != std::string::npos ? std::string() : " (" + leaf + "\\graphics\\)";
		}

		// The user's temporary folder, with no backslash at its end: where the pictures of a conflict are looked at (never the game's folder). Empty when Windows gives none
		std::string TempRoot()
		{
			wchar_t wide[MAX_PATH + 2] = {};
			DWORD const length = GetTempPathW(MAX_PATH, wide);

			if (length == 0 || length >= MAX_PATH)
			{
				return std::string();
			}

			char narrow[MAX_PATH * 2] = {};

			if (WideCharToMultiByte(CP_ACP, 0, wide, -1, narrow, (int)sizeof(narrow) - 1, nullptr, nullptr) <= 0)
			{
				return std::string();
			}

			std::string root = narrow;

			while (!root.empty() && (root.back() == '\\' || root.back() == '/'))
			{
				root.pop_back();
			}

			return root;
		}
	}

	std::string FastFilePlan_Words(FastFilePlan const &plan, bool png)
	{
		std::string words;
		size_t const all = plan.items.size();

		words += plan.what == FastFileWhat::AllMaps ? "Unpack Textures (All maps)\n" : "Unpack Textures (this level)\n";
		words += "\n";
		words += "What will be done: " + Plural(all, "picture", "pictures") + " (.RIM) will be taken out of " + Plural(plan.packsUsed.size(), "fast file pack", "fast file packs");

		if (!plan.packsUsed.empty())
		{
			words += " (";

			for (size_t i = 0; i < plan.packsUsed.size() && i < 4; i++)
			{
				words += (i ? ", " : "") + plan.packsUsed[i];
			}

			words += plan.packsUsed.size() > 4 ? " and " + std::to_string((unsigned long long)(plan.packsUsed.size() - 4)) + " more)" : ")";
		}

		words += " and put, loose, into the game's own graphics\\ folder" + FolderWords(plan.gameFolder) + ", each in the folder the pack gives it. About " + Megabytes(plan.bytesToWrite) +
			(png ? " of RIMs, and the PNG of each beside it (a few times more)" : " in all") + ".\n";
		words += "\n";
		words += Plural(plan.toWrite, "picture", "pictures") + " to write now; " + std::to_string((unsigned long long)plan.alreadyThere) +
			" already there with the same bytes (left as they are).\n";

		if (plan.what == FastFileWhat::ThisLevel)
		{
			words += std::to_string((unsigned long long)plan.alreadyLoose) + " of the level's pictures are already loose and in no pack: left as they are.\n";

			if (!plan.missing.empty())
			{
				words += Plural(plan.missing.size(), "picture", "pictures") + " the level names are in no pack and not loose either (the game shows nothing for them).\n";
			}
		}

		if (plan.conflicts)
		{
			words += Plural(plan.conflicts, "picture", "pictures") + " already exist with other bytes, or two packs hold the same path: each is shown, side by side, and you pick "
				"Use left (keep what is there), Use right (the pack's, the old one kept as .bak), Rename (the pack's beside it as _2) or Overwrite (use right for all the rest).\n";
		}

		if (plan.refusedHere || plan.refusedInPacks)
		{
			words += std::to_string((unsigned long long)(plan.refusedHere + plan.refusedInPacks)) + " are refused (a name or a place the rules don't allow, a folder or link in the way); the end report says why.\n";
		}

		words += "\n";
		words += "Every picture is checked by the game's own reader before it is kept. Nothing is written over another file. The disk must keep 20 GB free.\n";
		words += "\n";
		words += "WHAT THE GAME DOES WITH A LOOSE COPY: AvPx opens a loose file BEFORE the pack, so it shows these. Steam's own AvP opens the pack first, so it ignores a loose "
			"copy of a name the pack holds; only a new name (a Rename) shows there.";

		return words;
	}

	namespace
	{
		bool SameBytes(std::vector<uint8_t> const &a, std::vector<uint8_t> const &b)
		{
			return a == b;
		}

		// "Envrnmts\a.RIM" -> "Envrnmts\a_2.RIM" (n = 2, 3, ...)
		std::string RenamedEntry(std::string const &entry, int n)
		{
			size_t const dot = entry.rfind('.');
			std::string const base = dot == std::string::npos ? entry : entry.substr(0, dot);
			std::string const ending = dot == std::string::npos ? std::string() : entry.substr(dot);

			return base + "_" + std::to_string(n) + ending;
		}
	}

	FastFileRun::FastFileRun(FastFilePlan const &thePlan, std::vector<FastFilePack> const &thePacks, FastFileEnv const &theEnv, bool wantPng)
		: plan(thePlan), packs(thePacks), env(theEnv), png(wantPng)
	{
		// what the rules left out of the packs the run uses (All maps): counted refused, with each one's why
		if (plan.what == FastFileWhat::AllMaps)
		{
			std::set<std::string> used(plan.packsUsed.begin(), plan.packsUsed.end());

			for (FastFilePack const &pack : packs)
			{
				if (!used.count(pack.fileName))
				{
					continue;
				}

				for (FastFileRefusal const &one : pack.refused)
				{
					report.refused++;

					if (report.refusals.size() < kFastFileMostRefusalsKept)
					{
						report.refusals.push_back(pack.fileName + ": " + one.name + ": " + one.why);
					}
				}
			}
		}
	}

	std::vector<uint8_t> FastFileRun::MemberBytes(size_t pack, size_t member) const
	{
		return BytesOf(packs[pack], packs[pack].rims[member]);
	}

	void FastFileRun::Refuse(FastFileItem const &item, std::string const &why)
	{
		report.refused++;

		if (report.refusals.size() < kFastFileMostRefusalsKept)
		{
			report.refusals.push_back(item.entry + ": " + why);
		}
	}

	void FastFileRun::Finish()
	{
		finished = true;
		asking = false;
	}

	// One file written: a temp file made with CREATE_NEW beside its place, decoded by the game's reader, then renamed into place. replaceLoose: a file is there, kept
	// as <name>.bak-<stamp> first. False, with the refusal said, when nothing was put in place
	bool FastFileRun::WriteMember(FastFileItem const &item, std::vector<uint8_t> const &bytes, std::string const &entry, bool replaceLoose)
	{
		std::string const destination = plan.gameFolder + "\\graphics\\" + entry;
		std::vector<std::string> folders = { "graphics" };
		std::vector<std::string> parts;
		std::string leaf;

		SplitEntry(entry, &parts, &leaf);
		folders.insert(folders.end(), parts.begin(), parts.end());

		// the disk first: a write that would leave less than the floor free is refused
		uint64_t const free = env.freeBytes ? env.freeBytes(plan.gameFolder) : 0;

		if (free < kFastFileLeastFreeBytes + bytes.size() * (png ? 8ull : 1ull))
		{
			Refuse(item, "the disk would have less than 20 GB free after it (" + Megabytes(free) + " free now)");
			return false;
		}

		static unsigned counter = 0;
		std::string const tempLeaf = leaf + ".part-" + std::to_string((unsigned long long)GetCurrentProcessId()) + "-" + std::to_string((unsigned long long)++counter);
		std::string tempFolder;

		for (std::string const &part : folders)
		{
			tempFolder += "\\" + part;
		}

		std::string const temp = plan.gameFolder + tempFolder + "\\" + tempLeaf;
		std::string why;
		NewFileSaved const saved = NewFile_Save(plan.gameFolder, folders, tempLeaf, bytes, "graphics\\" + entry, kFastFileMostMemberBytes, "Fast Files", &why);

		if (saved == NewFileSaved::Refused)
		{
			Refuse(item, why);
			return false;
		}

		// the game's own reader must take it
		FastFileLook const look = env.decode ? env.decode(temp, false) : FastFileLook();

		if (!look.ok)
		{
			DeleteFileW(Wide(temp).c_str());
			Refuse(item, "the game's reader doesn't take it: " + look.why);
			return false;
		}

		std::wstring const finalWide = Wide(destination);
		std::wstring backupWide;
		std::string backupStamp;   // the stamp the backup's name was made with, for the words if it can't be put back

		if (replaceLoose)
		{
			backupStamp = env.stamp ? env.stamp() : std::string("backup");
			backupWide = Wide(destination + ".bak-" + backupStamp);

			if (!MoveFileExW(finalWide.c_str(), backupWide.c_str(), 0))
			{
				DeleteFileW(Wide(temp).c_str());
				Refuse(item, "the file that is there couldn't be kept as a .bak (Windows error " + std::to_string((unsigned long long)GetLastError()) + ")");
				return false;
			}

			report.backups++;
		}

		if (!MoveFileExW(Wide(temp).c_str(), finalWide.c_str(), 0))
		{
			DWORD const error = GetLastError();

			// the file that was there goes back; if that fails too, it stays counted and the refusal says where it is now (the move back's result was never looked at before)
			std::string where;

			if (replaceLoose)
			{
				if (MoveFileExW(backupWide.c_str(), finalWide.c_str(), 0))
				{
					report.backups--;
				}
				else
				{
					where = FastFile_MoveBackFailedWords(entry, backupStamp, GetLastError());
				}
			}

			DeleteFileW(Wide(temp).c_str());
			Refuse(item, "it couldn't be put in place (Windows error " + std::to_string((unsigned long long)error) + ")" + where);
			return false;
		}

		report.written++;
		report.bytesWritten += bytes.size();

		if (png && env.decode && env.encodePng)
		{
			FastFileLook const pixels = env.decode(destination, true);
			std::vector<uint8_t> pngBytes;
			std::string pngWhy;

			if (pixels.ok && env.encodePng(pixels, &pngBytes, &pngWhy))
			{
				std::string const pngLeaf = (leaf.size() > 4 ? leaf.substr(0, leaf.size() - 4) : leaf) + ".png";
				NewFileSaved const pngSaved = NewFile_Save(plan.gameFolder, folders, pngLeaf, pngBytes, "graphics\\" + entry + " (PNG)", 256ull * 1024 * 1024, "Fast Files", &pngWhy);

				(pngSaved == NewFileSaved::Refused ? report.pngsSkipped : report.pngs)++;
			}
			else
			{
				report.pngsSkipped++;
			}
		}

		return true;
	}

	FastFileRun::Step FastFileRun::Next()
	{
		if (finished)
		{
			return Step::Done;
		}

		if (asking)
		{
			return Step::Asking;
		}

		if (at >= plan.items.size())
		{
			Finish();
			return Step::Done;
		}

		FastFileItem const &item = plan.items[at];

		if (item.state == FastFileState::AlreadyThere)
		{
			report.skipped++;
			at++;
			return Step::Working;
		}

		if (item.state == FastFileState::Refused)
		{
			Refuse(item, item.why);
			at++;
			return Step::Working;
		}

		if (item.state == FastFileState::ToWrite)
		{
			WriteMember(item, MemberBytes(item.from[0].first, item.from[0].second), item.entry, false);
			at++;
			return Step::Working;
		}

		// A CONFLICT. The candidate that stays on the left is the file that is there, or the first pack's; each other pack's is compared in turn
		if (!resolving)
		{
			resolving = true;
			nextMember = 0;
			renames.clear();

			std::vector<uint8_t> there;
			std::string why;

			currentIsLoose = Look(item.destination, &there, &why) == Found::PlainFile;
			looseWas = currentIsLoose;

			if (currentIsLoose)
			{
				currentBytes = there;
				currentSource = "graphics\\" + item.entry + " (loose, in the game's folder)";
				currentPack = (size_t)-1;
			}
			else
			{
				currentPack = item.from[0].first;
				currentMember = item.from[0].second;
				currentBytes = MemberBytes(currentPack, currentMember);
				currentSource = packs[currentPack].fileName;
				nextMember = 1;
			}
		}

		while (nextMember < item.from.size())
		{
			size_t const p = item.from[nextMember].first;
			size_t const m = item.from[nextMember].second;
			std::vector<uint8_t> const other = MemberBytes(p, m);

			if (SameBytes(other, currentBytes))
			{
				nextMember++;
				continue;
			}

			if (!overwriteAll)
			{
				// asks: left is what stays, right is this pack's
				conflict = FastFileConflict();
				conflict.entry = item.entry;
				conflict.left.source = currentSource;
				conflict.left.bytes = currentBytes.size();
				conflict.left.raw = currentBytes;
				conflict.left.loose = currentIsLoose;
				conflict.right.source = packs[p].fileName;
				conflict.right.bytes = other.size();
				conflict.right.raw = other;
				asking = true;

				// each side decoded by the game's reader, through a temporary copy in a folder of the editor's own (the user's temporary folder), NEVER in the game's: nothing is written
				// in his game's folder before he answers, and a copy that a crash or a failed delete leaves is not in the game. The reader opens a file by its path
				for (int side = 0; side < 2 && env.decode; side++)
				{
					FastFileSide &one = side == 0 ? conflict.left : conflict.right;
					static unsigned looks = 0;
					std::string const root = TempRoot();
					std::string const lookFolder = "AvPxFastFilesLook-" + std::to_string((unsigned long long)GetCurrentProcessId());
					std::string const lookLeaf = std::string(side == 0 ? "left-" : "right-") + std::to_string((unsigned long long)++looks) + ".RIM";
					std::string why;

					if (!root.empty() && NewFile_Save(root, { lookFolder }, lookLeaf, one.raw, "a picture to look at", kFastFileMostMemberBytes, "Fast Files", &why) != NewFileSaved::Refused)
					{
						std::string const path = root + "\\" + lookFolder + "\\" + lookLeaf;

						one.look = env.decode(path, true);

						if (!DeleteFileW(Wide(path).c_str()))
						{
							// said by its own name in the temporary folder, never the whole path (it holds the Windows user's name)
							report.notes.push_back("a temporary copy for the picture window could not be deleted (Windows error " + std::to_string((unsigned long long)GetLastError()) + "): " + lookFolder + "\\" + lookLeaf + " in the temporary folder");
						}

						RemoveDirectoryW(Wide(root + "\\" + lookFolder).c_str());   // only an empty folder goes; one that still holds a copy stays
					}
					else
					{
						one.look.why = root.empty() ? std::string("there is no temporary folder to look at it in") : why;
					}
				}

				pendingP = p;
				pendingM = m;
				return Step::Asking;
			}

			// Overwrite was chosen before: the right one takes the place of the left
			report.overwritten++;
			currentBytes = other;
			currentSource = packs[p].fileName;
			currentPack = p;
			currentMember = m;
			currentIsLoose = false;
			nextMember++;
		}

		return Resolved(item);
	}

	void FastFileRun::Answer(FastFileChoice choice)
	{
		if (!asking)
		{
			return;
		}

		asking = false;

		switch (choice)
		{
			case FastFileChoice::UseLeft:
				report.usedLeft++;
				break;
			case FastFileChoice::UseRight:
			case FastFileChoice::Overwrite:
				(choice == FastFileChoice::Overwrite ? report.overwritten : report.usedRight)++;
				overwriteAll = overwriteAll || choice == FastFileChoice::Overwrite;
				currentBytes = MemberBytes(pendingP, pendingM);
				currentSource = packs[pendingP].fileName;
				currentPack = pendingP;
				currentMember = pendingM;
				currentIsLoose = false;
				break;
			case FastFileChoice::Rename:
				report.renamed++;
				renames.push_back(MemberBytes(pendingP, pendingM));
				break;
			case FastFileChoice::Cancel:
				report.cancelled = true;
				Finish();
				return;
		}

		nextMember++;
	}

	// The item's conflicts are all answered: what stays on the left is written (a pack's, in the place of the file that was there when there was one, which is kept as
	// .bak), then each Rename's beside it
	FastFileRun::Step FastFileRun::Resolved(FastFileItem const &item)
	{
		if (!currentIsLoose)
		{
			WriteMember(item, currentBytes, item.entry, looseWas);
		}
		else
		{
			report.skipped++;
		}

		for (std::vector<uint8_t> const &bytes : renames)
		{
			int n = 2;
			std::vector<uint8_t> there;
			std::string why;

			while (n < 1000 && Look(plan.gameFolder + "\\graphics\\" + RenamedEntry(item.entry, n), &there, &why) != Found::NotThere)
			{
				n++;
			}

			WriteMember(item, bytes, RenamedEntry(item.entry, n), false);
		}

		resolving = false;
		at++;
		return Step::Working;
	}
}
