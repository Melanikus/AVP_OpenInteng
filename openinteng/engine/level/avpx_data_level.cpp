// See avpx_data.h: AvPx's own block of the OPEN level, read and written through the game's own loader (OpenLevelFile), apart from avpx_data.cpp's bytes so
// its unit test needs no level and no chunk library. Written 2026-11-29 by Melanikus (Drake), from Melanikus (Dietrich)'s water_surface_level.cpp of the
// same day, for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "avpx_data.h"

#include "level_file.h"

#include <new>
#include <utility>

namespace host
{
	AvpxDataResult AvpxData_LevelImage(OpenLevelFile *file, std::vector<char> *image)
	{
		if (!file || !file->Level())
		{
			return AvpxDataResult::NothingOpen;
		}

		return file->BuildLevel(*image) ? AvpxDataResult::Done : AvpxDataResult::CantRead;
	}

	AvpxDataResult AvpxData_PutLevel(OpenLevelFile *file, std::vector<char> const &before, std::vector<char> const &made)
	{
		if (!file || !file->Level())
		{
			return AvpxDataResult::NothingOpen;
		}

		if (made == before)
		{
			return AvpxDataResult::Done;
		}

		LevelOpenResult const result = file->ReplaceLevel(made);

		if (result == LevelOpenResult::Opened)
		{
			return AvpxDataResult::Done;
		}

		return result == LevelOpenResult::CantRead ? AvpxDataResult::CantRead : AvpxDataResult::LoaderRefused;
	}

	namespace
	{
		// THE LAST READ, KEPT (added 2026-12-14 for the AvP port). One kept Sky Map change asked for the level's AvPx data about ten times, and
		// each time the whole level's image was made again (some 10 ms on a 4 MB level): a third of the editor's freeze after a change. The
		// answer can only differ once the level does, so it is kept with the file's generation (a number of its own at each open, and one
		// more at each swap: level_file.cpp GENERATIONS) and its change count, and given again while both stand. A write never takes it:
		// AvpxData_Write makes the level's image afresh. One for each thread, as the planner may open levels away from the editor's own.
		struct LastRead
		{
			OpenLevelFile const *file = nullptr;
			unsigned generation = 0;
			unsigned changes = 0;
			AvpxDataResult result = AvpxDataResult::Done;
			AvpxBlock block;
		};

		thread_local LastRead lastRead;
	}

	AvpxDataResult AvpxData_Read(OpenLevelFile *file, AvpxBlock *out)
	{
		if (file && file->Level() && lastRead.file == file && lastRead.generation == file->Generation() && lastRead.changes == file->Changes())
		{
			*out = lastRead.block;
			return lastRead.result;
		}

		// the level's stamp as the image is about to be made: the answer is kept under this one, whatever happens while it is read
		unsigned const generation = file ? file->Generation() : 0;
		unsigned const changes = file ? file->Changes() : 0;

		std::vector<char> image;
		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		if (got != AvpxDataResult::Done)
		{
			return got;
		}

		if (!AvpxData_FromImage(image, out))
		{
			return AvpxDataResult::CantRead;
		}

		// two AVPXDATA still read (the first one's records, as AvPx reads them; out->containers says so): only a write refuses them
		AvpxDataResult const result = out->damaged ? AvpxDataResult::Damaged : AvpxDataResult::Done;

		// Kept for the next read of the level as it stands. A copy that runs out of memory keeps nothing: the answer in *out is whole, and the
		// next read makes it again (the editor catches nothing on the way out of a read, so a throw here would close it)
		lastRead.file = nullptr;

		try
		{
			AvpxBlock kept = *out;

			lastRead.block = std::move(kept);
			lastRead.generation = generation;
			lastRead.changes = changes;
			lastRead.result = result;
			lastRead.file = file;
		}
		catch (std::bad_alloc const &)
		{
			lastRead.block = AvpxBlock();
		}

		return result;
	}

	AvpxDataResult AvpxData_Write(OpenLevelFile *file, std::vector<AvpxRecord> const &records, std::string *why)
	{
		std::vector<char> image, made;

		why->clear();

		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		if (got != AvpxDataResult::Done)
		{
			*why = AvpxDataWords(got);
			return got;
		}

		AvpxDataResult const built = AvpxData_ToImage(image, records, &made, why);

		if (built != AvpxDataResult::Done)
		{
			return built;
		}

		AvpxDataResult const put = AvpxData_PutLevel(file, image, made);

		if (put != AvpxDataResult::Done)
		{
			*why = AvpxDataWords(put);
		}

		return put;
	}

	AvpxDataResult AvpxData_PackLevel(OpenLevelFile *file, std::string *why)
	{
		std::vector<char> image, made;

		why->clear();

		AvpxDataResult const got = AvpxData_LevelImage(file, &image);

		if (got != AvpxDataResult::Done)
		{
			*why = AvpxDataWords(got);
			return got;
		}

		AvpxBlock block;

		AvpxData_FromImage(image, &block);

		if (block.containers == 0)
		{
			return AvpxDataResult::Done;   // no AvPx block: nothing to pack
		}

		AvpxDataResult const built = AvpxData_ToImagePacked(image, block.records, &made, why);

		if (built != AvpxDataResult::Done)
		{
			return built;
		}

		// made byte for byte the image (every kind packed already) changes nothing
		AvpxDataResult const put = AvpxData_PutLevel(file, image, made);

		if (put != AvpxDataResult::Done)
		{
			*why = AvpxDataWords(put);
		}

		return put;
	}
}
