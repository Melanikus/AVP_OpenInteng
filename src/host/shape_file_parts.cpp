// See shape_file_parts.h. Written 2026-12-09 for the AvP port. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own
// code".
#include "shape_file_parts.h"

#include <stdint.h>
#include <string.h>

#include "shape_import.h"   // shape_chunks: the chunk walk with every size checked, MakeChunk

namespace host
{
	char const *const kShapeFileShapeChunkNames[kShapeFileShapeChunks] = { "SHPHEAD1", "SHPRAWVT", "SHPPOLYS", "SHPPNORM", "SHPVNORM", "SHPUVCRD" };

	namespace
	{
		using namespace shape_chunks;

		size_t const kMostChunk = (size_t)INT32_MAX;   // a chunk's size word is a signed 32-bit number: no chunk may be bigger

		// One more chunk of `name` holding `payload` onto *into, when its whole size fits the size word and the sum still does; false otherwise
		bool Append(Bytes *into, char const *name, Bytes const &payload)
		{
			if (payload.size() > kMostChunk - kHeadingBytes || into->size() > kMostChunk - kHeadingBytes - payload.size())
			{
				return false;
			}

			Bytes const chunk = MakeChunk(name, payload);

			into->insert(into->end(), chunk.begin(), chunk.end());
			return true;
		}

		// The first child named `name` of those walked (`inside`), as a part: present, with the bytes after its heading
		ShapeFilePart FirstPart(Bytes const &bytes, std::vector<Span> const &inside, char const *name)
		{
			ShapeFilePart part;
			size_t const at = FirstNamed(bytes, inside, name);

			if (at != inside.size())
			{
				part.present = true;
				part.payload.assign(bytes.begin() + (std::ptrdiff_t)(inside[at].at + kHeadingBytes), bytes.begin() + (std::ptrdiff_t)(inside[at].at + inside[at].size));
			}

			return part;
		}
	}

	bool ShapeFile_FromParts(ShapeFileParts const &parts, std::vector<char> *file)
	{
		Bytes shape, environment;

		for (int k = 0; k < kShapeFileShapeChunks; k++)
		{
			if (parts.shape[k].present && !Append(&shape, kShapeFileShapeChunkNames[k], parts.shape[k].payload))
			{
				return false;
			}
		}

		// the picture list under the name a shape FILE gives it (a level's SHPEXTFL holds the very same bytes as BMPLSTST: shape_import.h), then the name
		if ((parts.pictures.present && !Append(&environment, "BMPNAMES", parts.pictures.payload)) ||
			(parts.fileName.present && !Append(&environment, "RIFFNAME", parts.fileName.payload)))
		{
			return false;
		}

		Bytes whole;

		if (!Append(&whole, "REBSHAPE", shape) || !Append(&whole, "REBENVDT", environment))
		{
			return false;
		}

		Bytes made;

		if (!Append(&made, "REBINFF2", whole))
		{
			return false;
		}

		file->swap(made);
		return true;
	}

	bool ShapeFile_PartsOfShapeChunk(std::vector<char> const &rebshape, ShapeFileParts *parts, std::string *why)
	{
		Bytes const &bytes = rebshape;
		size_t size = 0;

		// ONE REBSHAPE chunk, its size word exactly the bytes' size: nothing cut off, nothing after it
		if (bytes.size() < kHeadingBytes || !NameIs(bytes, 0, "REBSHAPE"))
		{
			*why = "not a shape chunk (no REBSHAPE heading)";
			return false;
		}

		if (!ChunkSizeAt(bytes, 0, bytes.size(), &size) || size != bytes.size())
		{
			*why = "the shape chunk's size word isn't its bytes' size";
			return false;
		}

		// its children, each inside it (a child shorter than a heading, one that runs past the shape, or a tail too short to be one: refused)
		std::vector<Span> children;

		if (!Children(bytes, kHeadingBytes, size, &children))
		{
			*why = "the shape's chunks don't walk inside it";
			return false;
		}

		ShapeFileParts made;

		for (int k = 0; k < kShapeFileShapeChunks; k++)
		{
			made.shape[k] = FirstPart(bytes, children, kShapeFileShapeChunkNames[k]);
		}

		// the outside file's data, when it has some: its own children walked the same way
		size_t const outside = FirstNamed(bytes, children, "SHPEXTFL");

		if (outside != children.size())
		{
			std::vector<Span> fileData;

			if (!Children(bytes, children[outside].at + kHeadingBytes, children[outside].at + children[outside].size, &fileData))
			{
				*why = "the shape's outside-file chunk (SHPEXTFL) doesn't walk inside it";
				return false;
			}

			made.pictures = FirstPart(bytes, fileData, "BMPLSTST");
			made.fileName = FirstPart(bytes, fileData, "RIFFNAME");
		}

		*parts = made;
		why->clear();
		return true;
	}
}
