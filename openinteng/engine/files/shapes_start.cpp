// shapes_start.cpp: the player's maps found and searched for object shapes, on the disk (shapes_start.h says what and why). Written 2026-11-23 by Melanikus
// (Frost) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
#include "shapes_start.h"

#include <ctype.h>

#include <algorithm>
#include <set>

#include <windows.h>

#include "game_folder.h"            // GameFolder_WhyNotPlainBelow: every folder below the data folder on the way, plain
#include "shape_extract_files.h"    // ShapeExtract_ReadMapFile, ShapeExtract_BytesToFolder, ShapeExtract_StockCheck
#include "picture_zero.h"            // a shape file counts by its mended bytes too
#include "shape_identity.h"         // the identity table's names (every stock outside shape)

namespace host
{
	namespace
	{
		// the folders searched, in this order, below the data folder (the levels, a player's own, the copies Open with works on, the HUD files)
		char const *const kMapFolders[] = { "avp_rifs", "avp_rifs\\Custom", "avp_rifs\\OpenedByEditor", "avp_huds" };

		std::string Lower(std::string text)
		{
			for (char &letter : text)
			{
				letter = (char)tolower((unsigned char)letter);
			}

			return text;
		}

		std::wstring Wide(std::string const &text)
		{
			int const length = MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, text.c_str(), -1, nullptr, 0);
			std::wstring wide(length > 1 ? (size_t)length - 1 : 0, L'\0');

			if (length > 1)
			{
				MultiByteToWideChar(CP_ACP, MB_ERR_INVALID_CHARS, text.c_str(), -1, &wide[0], length);
			}

			return wide;
		}

		// A long name as the editor's paths are (the code page), or false when the code page can't say a letter of it (WC_NO_BEST_FIT_CHARS: a letter it
		// lacks is never "best fitted" onto another, so one name can't stand for another)
		bool Narrow(wchar_t const *name, std::string *out)
		{
			BOOL unsaid = FALSE;
			int const length = WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, name, -1, nullptr, 0, nullptr, &unsaid);

			if (length <= 1 || unsaid)
			{
				return false;
			}

			out->assign((size_t)length - 1, '\0');
			unsaid = FALSE;
			return WideCharToMultiByte(CP_ACP, WC_NO_BEST_FIT_CHARS, name, -1, &(*out)[0], length, nullptr, &unsaid) == length && !unsaid;
		}

		bool EndsWithRif(std::string const &name)
		{
			return name.size() > 4 && Lower(name.substr(name.size() - 4)) == ".rif";
		}

		// Each plain file's long name in folder (FindExInfoBasic: no short 8.3 name is even looked up), the ones a test keeps, at most `most`, sorted (any
		// case, then as written, so the order is fixed). False with *why when the folder can't be listed; a folder that isn't there gives back true, empty
		bool PlainFiles(std::string const &folder, bool (*keep)(std::string const &), size_t most, std::vector<std::string> *names, size_t *more, size_t *unsaid,
			std::string *why)
		{
			WIN32_FIND_DATAW found;
			HANDLE const search = FindFirstFileExW(Wide(folder + "\\*").c_str(), FindExInfoBasic, &found, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);

			if (search == INVALID_HANDLE_VALUE)
			{
				DWORD const error = GetLastError();

				if (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND)
				{
					return true;
				}

				*why = "it can't be listed (Windows error " + std::to_string((unsigned long)error) + ")";
				return false;
			}

			do
			{
				if (found.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT))
				{
					continue;   // a folder (".", ".." among them), or a link of any kind: never a map
				}

				std::string name;

				if (!Narrow(found.cFileName, &name))
				{
					(*unsaid)++;
					continue;
				}

				if (!keep(name))
				{
					continue;
				}

				if (names->size() < most)
				{
					names->push_back(name);
				}
				else
				{
					(*more)++;
				}
			} while (FindNextFileW(search, &found));

			FindClose(search);
			std::sort(names->begin(), names->end(), [](std::string const &a, std::string const &b)
			{
				std::string const la = Lower(a), lb = Lower(b);
				return la != lb ? la < lb : a < b;
			});
			return true;
		}

		bool AnyName(std::string const &)
		{
			return true;
		}

		// the data folder as the editor may have it from DataFolder= ("C:\Games\AvP\"): without its last slashes, so no path made from it has an empty part
		std::string WithoutLastSlash(std::string folder)
		{
			while (folder.size() > 3 && (folder.back() == '\\' || folder.back() == '/'))
			{
				folder.pop_back();
			}

			return folder;
		}

		// "C:\Games\AvP\avp_rifs\Genshd1.RIF" -> "Genshd1.RIF"
		std::string FileOf(std::string const &path)
		{
			size_t const cut = path.find_last_of("\\/");

			return cut == std::string::npos ? path : path.substr(cut + 1);
		}

		size_t const kShapeFilesMostHashed = 8192;   // shape_rifs' files read to judge a map's shapes new: well above the ~900 the stock maps give

		// THE SHAPES SHAPE_RIFS HOLDS, BY THEIR BYTES (the owner's disclaimer, 2026-11-28: a shape is new when no file there has its bytes): each plain .rif's
		// SHA-256, read as the maps are (ShapeExtract_ReadMapFile: a plain file, hashed on the handle it is read from). False when the folder can't be listed or
		// holds more than kShapeFilesMostHashed: then nothing is known, and every shape of the map counts as new (so the player is asked: a copy waits for Continue)
		bool ShapeFileSums(std::string const &folder, std::set<std::string> *sums)
		{
			std::vector<std::string> names;
			size_t more = 0, unsaid = 0;
			std::string why;

			if (!PlainFiles(folder, EndsWithRif, kShapeFilesMostHashed, &names, &more, &unsaid, &why) || more > 0)
			{
				return false;
			}

			for (std::string const &name : names)
			{
				std::vector<char> bytes;
				std::string sum;

				if (ShapeExtract_ReadMapFile(folder + "\\" + name, &bytes, &sum).empty())
				{
					sums->insert(Lower(sum));

					// NO PICTURE NUMBERED 0 (picture_zero.h): a shape file that numbers a picture 0 is the same shape as the one a level holds after the import, the
					// update or the extract moved that picture. So the file also counts by the bytes it has once mended, and such a level's shape is not "new".
					PictureZeroSpace space;
					bool hasList = false;

					if (PictureZero_SpaceOfFile(bytes, &space, &hasList, nullptr) && hasList && PictureZero_Renumber(&bytes, space, nullptr, nullptr) == PictureZeroResult::Done)
					{
						sums->insert(Lower(ShapeExtract_Sha256(bytes)));
					}
				}
			}

			return true;
		}
	}

	std::vector<std::string> ShapesStart_MapsFound(std::string const &dataFolderAsGiven, std::vector<std::string> *refused)
	{
		std::string const dataFolder = WithoutLastSlash(dataFolderAsGiven);
		std::vector<std::string> maps;

		for (char const *const below : kMapFolders)
		{
			std::string const folder = dataFolder + "\\" + below;
			DWORD const kind = GetFileAttributesW(Wide(folder).c_str());   // (of the folder's own name: a link isn't followed by this)

			if (kind == INVALID_FILE_ATTRIBUTES)
			{
				DWORD const error = GetLastError();

				if (error != ERROR_FILE_NOT_FOUND && error != ERROR_PATH_NOT_FOUND)
				{
					refused->push_back(std::string(below) + ": it can't be looked at (Windows error " + std::to_string((unsigned long)error) + ")");
				}

				continue;   // not there: nothing in it to search
			}

			// every folder from the data folder down to this one plain, this one too (asked of a file name inside it)
			std::string which;

			if (char const *const notPlain = GameFolder_WhyNotPlainBelow(dataFolder, folder + "\\x.rif", &which))
			{
				refused->push_back((which.empty() ? std::string(below) : which) + ": " + notPlain + ", so it isn't looked in");
				continue;
			}

			std::vector<std::string> names;
			size_t more = 0, unsaid = 0;
			std::string why;

			if (!PlainFiles(folder, EndsWithRif, kShapesStartMostAFolder, &names, &more, &unsaid, &why))
			{
				refused->push_back(std::string(below) + ": " + why);
				continue;
			}

			for (std::string const &name : names)
			{
				maps.push_back(folder + "\\" + name);
			}

			if (more)
			{
				refused->push_back(std::string(below) + ": " + std::to_string((unsigned long long)more) + (more == 1 ? " more .rif file" : " more .rif files") +
					" not taken (at most " + std::to_string((unsigned long long)kShapesStartMostAFolder) + " a folder)");
			}

			if (unsaid)
			{
				refused->push_back(std::string(below) + ": " + std::to_string((unsigned long long)unsaid) + (unsaid == 1 ? " file name" : " file names") +
					" Windows' code page can't say, not taken");
			}
		}

		return maps;
	}

	size_t ShapesStart_StockShapesMissing(std::string const &dataFolderAsGiven)
	{
		std::string const dataFolder = WithoutLastSlash(dataFolderAsGiven);
		std::vector<std::string> names;
		size_t more = 0, unsaid = 0;
		std::string why;
		std::set<std::string> there;

		// (a shape_rifs holding more than its most is listed only to that most: a name past it counts as missing, so the form may ask; the search decides)
		if (PlainFiles(dataFolder + "\\shape_rifs", AnyName, 65536, &names, &more, &unsaid, &why))
		{
			for (std::string const &name : names)
			{
				there.insert(Lower(name));
			}
		}

		size_t missing = 0;

		for (size_t k = 0; k < kShapeIdentityRowCount; k++)
		{
			missing += there.count(Lower(kShapeIdentityRows[k].fileName)) ? 0 : 1;
		}

		return missing;
	}

	bool ShapesStart_ShapeFilesThere(std::string const &dataFolderAsGiven, std::string *whyNotListed)
	{
		std::string const dataFolder = WithoutLastSlash(dataFolderAsGiven);
		std::vector<std::string> names;
		size_t more = 0, unsaid = 0;
		std::string why;

		// one shape file is enough to know (names keeps at most 1; the rest are only counted). A folder that isn't there lists as empty. A file whose name
		// the code page can't say isn't counted (it may not be a shape at all): with nothing else there the maps are searched again, which writes nothing over
		if (!PlainFiles(dataFolder + "\\shape_rifs", EndsWithRif, 1, &names, &more, &unsaid, &why))
		{
			if (whyNotListed)
			{
				*whyNotListed = dataFolder + "\\shape_rifs " + why;
			}

			return true;
		}

		return !names.empty() || more > 0;
	}

	FirstLaunchFacts ShapesStart_Facts(std::string const &programFolder, std::string const &dataFolderAsGiven, bool fromIni)
	{
		std::string const dataFolder = WithoutLastSlash(dataFolderAsGiven);
		ShapeStockCheck const check = ShapeExtract_StockCheck(dataFolder);
		FirstLaunchFacts facts;

		facts.programFolder = programFolder;
		facts.found = true;
		facts.fromIni = fromIni;
		facts.gameFolder = dataFolder;
		facts.levels = check.levels;
		facts.huds = check.huds;
		facts.notOwn = check.notOwn;
		facts.missing = check.missing;

		// only Rebellion's maps are searched at the start (the owner's disclaimer, 2026-11-28): a map not by Rebellion waits until it is opened, and asks then,
		// so what is to write at the start is the stock shapes missing alone (before it, one more was counted for each map found that isn't Steam's own)
		facts.shapesToWrite = ShapesStart_StockShapesMissing(dataFolder);
		return facts;
	}

	bool ShapesStart_ShouldAsk(bool listKept, FirstLaunchFacts const &facts)
	{
		return !listKept && facts.found && facts.shapesToWrite > 0;
	}

	ShapesStartSearch::ShapesStartSearch(std::string const &folder) : shapeFolder(folder)
	{
	}

	ShapesTriggerHooks ShapesStartSearch::Hooks()
	{
		ShapesTriggerHooks hooks;

		hooks.read = [this](const std::string &path, std::string *sha256)
		{
			held.clear();
			heldPath.clear();
			sha256->clear();

			std::vector<char> bytes;
			std::string sum;
			std::string const why = ShapeExtract_ReadMapFile(path, &bytes, &sum);

			if (why.empty())
			{
				held.swap(bytes);
				heldPath = path;
				*sha256 = sum;
			}

			return why;
		};

		hooks.search = [this](const std::string &path)
		{
			ShapesMapSearch result;

			if (path != heldPath)
			{
				result.failed = true;
				result.why = "it wasn't the map just read, so it isn't searched";
				return result;
			}

			ShapeLevelReport report;
			ShapeExtract_BytesToFolder(FileOf(path), held, shapeFolder, &report);

			std::vector<char>().swap(held);   // the map's bytes let go at once (a map can be 16 MB)
			heldPath.clear();
			result.written = report.written.size();
			notes.insert(notes.end(), report.notes.begin(), report.notes.end());
			result.failed = report.failed;
			result.why = report.why;
			return result;
		};

		// REBELLION'S OWN (the owner's disclaimer, 2026-11-28: "All maps not rebellion" ask): the bytes just read are Steam's, the size and SHA-256 of a stock
		// file of the identity table, whatever folder or name they are found under here (a stock level's copy in OpenedByEditor is still Rebellion's)
		hooks.rebellions = [this](const std::string &sha256)
		{
			std::string const wanted = Lower(sha256);

			for (size_t k = 0; k < kShapeIdentityStockFileCount; k++)
			{
				ShapeIdentityStockFile const &stock = kShapeIdentityStockFiles[k];

				if (stock.sha256 && stock.size == (uint64_t)held.size() && Lower(stock.sha256) == wanted)
				{
					return true;
				}
			}

			return false;
		};

		// HOW MANY OF ITS SHAPES ARE NEW: the bytes just read scanned in memory (ShapeExtract_ScanMap: nothing written), each shape new when no file in shape_rifs
		// has its bytes (the spec's 3). Out of memory (a 32-bit editor, a map at the limits) is said in words, never the editor's end
		hooks.newShapes = [this](const std::string &path)
		{
			ShapesMapScan scan;

			if (path != heldPath)
			{
				scan.why = "it wasn't the map just read, so it isn't scanned";
				scan.again = true;   // (the editor's own order of things, not the map's bytes)
				return scan;
			}

			try
			{
				ULONGLONG const began = GetTickCount64();
				ShapeExtractMap const map = ShapeExtract_ScanMap(FileOf(path), held);

				if (!map.scanned)
				{
					scan.why = map.why.empty() ? "it can't be read as a map" : map.why;
					return scan;
				}

				ULONGLONG const scannedAt = GetTickCount64();
				std::set<std::string> sums;
				bool const known = ShapeFileSums(shapeFolder, &sums);

				for (ShapeExtractShape const &shape : map.shapes)
				{
					scan.fresh += (!known || !sums.count(Lower(shape.sha256))) ? 1 : 0;
				}

				// how long it took, for the log (Vasquez's NIT 3 on 5fcbb844: every shape_rifs file is read and hashed at each map opened; kept per run if it shows)
				lastScanWords = FileOf(path) + " scanned in memory in " + std::to_string((unsigned long long)(scannedAt - began)) + " ms, " +
					(known ? std::to_string((unsigned long long)sums.size()) : std::string("too many")) + " shape_rifs files hashed in " +
					std::to_string((unsigned long long)(GetTickCount64() - scannedAt)) + " ms, " + std::to_string((unsigned long long)scan.fresh) + " shapes new";
				return scan;
			}
			catch (std::exception const &)
			{
				scan.fresh = 0;
				scan.why = "there is not the memory to scan it in the editor";
				scan.again = true;   // (the editor short of memory, not the map: it is scanned again when next opened; Vasquez's NIT 1 on 5fcbb844)
				return scan;
			}
		};

		hooks.letGo = [this]()
		{
			std::vector<char>().swap(held);   // (a map can be 16 MB)
			heldPath.clear();
		};

		return hooks;
	}

	std::string ShapesStartSearch::LastScanWords()
	{
		std::string words;

		words.swap(lastScanWords);
		return words;
	}

	std::vector<std::string> ShapesStartSearch::TakeNotes()
	{
		std::vector<std::string> taken;

		taken.swap(notes);
		return taken;
	}
}
