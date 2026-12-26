// See object_key.h. Written 2026-12-14 for the AvP port. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".

#include "object_key.h"

#include <string.h>

#include <exception>
#include <mutex>
#include <random>
#include <tuple>

#include "chunk_object.hpp"   // Object_Chunk, Object_Header_Chunk
#include "mishchnk.hpp"       // File_Chunk::list_objects

namespace host
{
	namespace
	{
		// OBJHEAD1's module and placed-object flags (chunk_object.hpp OBJECT_FLAG_MODULE_OBJECT, OBJECT_FLAG_PLACED_OBJECT)
		uint32_t const kKindFlags = 0x200 | 0x400;

		// The kind of an object with no header: a number no header's flags can give (they are masked with kKindFlags)
		uint32_t const kNoHeader = 0x80000000u;

		// What an editor key stands for (object_key.h)
		struct Identity
		{
			int32_t number;
			uint32_t kind;
			std::string name;

			bool operator<(Identity const &other) const
			{
				return std::tie(number, kind, name) < std::tie(other.number, other.kind, other.name);
			}
		};

		// THE EDITOR KEYS OF THIS RUN, both ways. One key for each identity, so an object read again gets the key it had (the selection and the
		// lists compare keys byte for byte). Behind a lock: the lists may be read from more than one thread.
		std::mutex theKeysLock;
		std::map<Identity, uint64_t> theKeyOf;
		std::map<uint64_t, Identity> theIdentityOf;

		uint64_t AsNumber(uint8_t const *bytes)
		{
			uint64_t number = 0;

			memcpy(&number, bytes, sizeof(number));
			return number;
		}

		// An object's ID as the 8 bytes it is (the game's ObjectID, two ints)
		uint64_t IdOf(Object_Chunk *object)
		{
			static_assert(sizeof(object->object_data.ID) == kObjectKeyBytes, "an object's ID is 8 bytes");
			return AsNumber((uint8_t const *)&object->object_data.ID);
		}

		Identity IdentityOf(Object_Chunk *object)
		{
			Identity made;
			Object_Header_Chunk *const header = object->get_header();
			char const *const name = object->object_data.o_name;
			void const *const zero = memchr(name, 0, sizeof(object->object_data.o_name));

			made.number = object->object_data.index_num;
			made.kind = header ? ((uint32_t)header->flags & kKindFlags) : kNoHeader;
			made.name.assign(name, zero ? (size_t)((char const *)zero - name) : sizeof(object->object_data.o_name));
			return made;
		}

		// 8 bytes from the system's random source, the eighth byte never 0 (an ID the game makes always has 0 there). MSVC's random_device
		// draws from the system's cryptographic source (rand_s); it says so when it can't, by throwing, and then no key is made. Under the lock.
		bool NewEditorKey(uint64_t *key)
		{
			try
			{
				std::random_device source;

				for (int tries = 0; tries < 8; tries++)
				{
					uint64_t const drawn = ((uint64_t)source() << 32) | (uint64_t)source();
					uint64_t const made = drawn | (0x80ull << 56);

					// never one this run has given already (2 of 2^63 draws meeting: not met in practice, refused all the same)
					if (theIdentityOf.find(made) == theIdentityOf.end())
					{
						*key = made;
						return true;
					}
				}
			}
			catch (std::exception const &)
			{
			}

			return false;
		}

		// The editor key of an identity: the one it has, or a new one
		bool EditorKeyOf(Identity const &identity, uint64_t *key)
		{
			try
			{
				std::lock_guard<std::mutex> const held(theKeysLock);
				auto const known = theKeyOf.find(identity);

				if (known != theKeyOf.end())
				{
					*key = known->second;
					return true;
				}

				uint64_t made = 0;

				if (!NewEditorKey(&made))
				{
					return false;
				}

				theKeyOf[identity] = made;
				theIdentityOf[made] = identity;
				*key = made;
				return true;
			}
			catch (std::exception const &)
			{
				return false;   // out of memory, or the lock refused: no key
			}
		}

		// What an editor key stands for, or false for a key this run never gave
		bool IdentityOfKey(uint64_t key, Identity *identity)
		{
			try
			{
				std::lock_guard<std::mutex> const held(theKeysLock);
				auto const known = theIdentityOf.find(key);

				if (known == theIdentityOf.end())
				{
					return false;
				}

				*identity = known->second;
				return true;
			}
			catch (std::exception const &)
			{
				return false;
			}
		}

		void PutKey(uint64_t key, uint8_t out[kObjectKeyBytes])
		{
			memcpy(out, &key, kObjectKeyBytes);
		}
	}

	ObjectKeys::ObjectKeys(File_Chunk *level)
	{
		if (!level)
		{
			return;
		}

		List<Object_Chunk *> objects;

		level->list_objects(&objects);

		for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
		{
			if (each())
			{
				idCounts[IdOf(each())]++;
			}
		}
	}

	bool ObjectKeys::KeyOf(Object_Chunk *object, uint8_t key[kObjectKeyBytes]) const
	{
		if (!key)
		{
			return false;
		}

		memset(key, 0, kObjectKeyBytes);

		if (!object)
		{
			return false;
		}

		uint64_t const id = IdOf(object);
		auto const counted = idCounts.find(id);

		// its own ID, when it's no other object's: the game's name for it. (An ID read here always has its eighth byte 0, CalculateID makes it
		// so; the test is kept all the same, so an ID that isn't the game's could never be taken for an editor key.)
		if (id != 0 && counted != idCounts.end() && counted->second == 1 && ((id >> 56) & 0xff) == 0)
		{
			PutKey(id, key);
			return true;
		}

		uint64_t made = 0;

		if (!EditorKeyOf(IdentityOf(object), &made))
		{
			return false;
		}

		PutKey(made, key);
		return true;
	}

	bool ObjectKey_Of(File_Chunk *level, Object_Chunk *object, uint8_t key[kObjectKeyBytes])
	{
		ObjectKeys const keys(level);

		return keys.KeyOf(object, key);
	}

	Object_Chunk *ObjectKey_Find(File_Chunk *level, uint8_t const *key, std::string *why)
	{
		std::string said;
		Object_Chunk *found = nullptr;

		if (!level || !key)
		{
			said = "no level is open";
		}
		else if (AsNumber(key) == 0)
		{
			said = "no object picked (an ID of 0 names no object)";
		}
		else
		{
			List<Object_Chunk *> objects;

			level->list_objects(&objects);

			size_t matched = 0;
			Identity identity;
			bool const editorKey = ObjectKey_IsEditorKey(key);

			if (editorKey && !IdentityOfKey(AsNumber(key), &identity))
			{
				said = "that object's key is from before (the editor no longer knows it)";
			}
			else
			{
				for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
				{
					Object_Chunk *const object = each();

					if (!object)
					{
						continue;
					}

					bool same = false;

					if (!editorKey)
					{
						same = IdOf(object) == AsNumber(key);
					}
					else if (object->object_data.index_num == identity.number)
					{
						Identity const its = IdentityOf(object);

						same = its.kind == identity.kind && its.name == identity.name;
					}

					if (same)
					{
						matched++;
						found = object;
					}
				}

				if (matched == 0)
				{
					said = "that object isn't in the level now (taken out or renamed)";
					found = nullptr;
				}
				else if (matched > 1)
				{
					said = editorKey ? std::to_string(matched) + " objects of the level have that number, kind and name, so the editor can't tell which one is meant"
						: std::to_string(matched) + " objects of the level have that ID, so the editor can't tell which one is meant";
					found = nullptr;
				}
			}
		}

		if (why)
		{
			*why = found ? std::string() : said;
		}

		return found;
	}

	bool ObjectKey_IsAModule(Object_Chunk *object)
	{
		Object_Header_Chunk *const header = object ? object->get_header() : nullptr;

		return object && !(header && (header->flags & OBJECT_FLAG_PLACED_OBJECT));
	}

	Object_Chunk *ObjectKey_FindOrFirst(File_Chunk *level, uint8_t const *key)
	{
		if (!level || !key)
		{
			return nullptr;
		}

		if (ObjectKey_IsEditorKey(key))
		{
			return ObjectKey_Find(level, key, nullptr);
		}

		List<Object_Chunk *> objects;

		level->list_objects(&objects);

		for (LIF<Object_Chunk *> each(&objects); !each.done(); each.next())
		{
			if (each() && IdOf(each()) == AsNumber(key))
			{
				return each();
			}
		}

		return nullptr;
	}

	bool ObjectKey_IdentityOf(Object_Chunk *object, ObjectKeyIdentity *identity)
	{
		if (!object || !identity)
		{
			return false;
		}

		Identity const its = IdentityOf(object);

		identity->number = its.number;
		identity->kind = its.kind;
		identity->name = its.name;
		return true;
	}

	bool ObjectKey_HeaderIs(uint8_t const *payload, size_t length, ObjectKeyIdentity const &identity)
	{
		size_t const kNumberAt = 48, kNameAt = 60;

		if (!payload || length <= kNameAt)
		{
			return false;
		}

		uint32_t flags = 0;
		int32_t number = 0;

		memcpy(&flags, payload, sizeof(flags));
		memcpy(&number, payload + kNumberAt, sizeof(number));

		char const *const name = (char const *)payload + kNameAt;
		void const *const zero = memchr(name, 0, length - kNameAt);

		if (!zero)
		{
			return false;
		}

		size_t const nameLength = (size_t)((char const *)zero - name);

		return number == identity.number && (flags & kKindFlags) == identity.kind && nameLength == identity.name.size() &&
			memcmp(name, identity.name.data(), nameLength) == 0;
	}

	bool ObjectKey_Words(uint8_t const *key, std::string *words)
	{
		Identity identity;

		if (!words || !ObjectKey_IsEditorKey(key) || !IdentityOfKey(AsNumber(key), &identity))
		{
			return false;
		}

		// the name is the level's own bytes: each one outside the plain printable letters is shown as '?', and a double quote as a single one (a
		// double quote ends the status in the harness's state line)
		std::string name = identity.name.empty() ? std::string("(no name)") : identity.name;

		for (char &letter : name)
		{
			letter = (letter == '"') ? '\'' : ((letter >= ' ' && letter <= '~') ? letter : '?');
		}

		*words = name + " #" + std::to_string(identity.number);
		return true;
	}

	void ObjectKeys_Forget()
	{
		try
		{
			std::lock_guard<std::mutex> const held(theKeysLock);

			theKeyOf.clear();
			theIdentityOf.clear();
		}
		catch (std::exception const &)
		{
		}
	}
}
