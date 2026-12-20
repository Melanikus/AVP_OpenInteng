// The test for TYPED PLACEMENT (Dietrich 2026-11-23, Bishop's card for beta.0; the owner: "Yes, set the known type"): a new object of a shape the identity table
// knows is made as the game object its kind says, only ever one of the closed list's (openinteng/engine/files/shape_identity.h ShapeIdentity_PlacedAs), and a tile of the
// level's own shape is known by the file that shape makes (openinteng/engine/files/shape_extract.h ShapeExtract_FileSums). Written 2026-11-23 by Melanikus (Dietrich) for
// AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Modified 2026-12-09 for the AvP port: (6) the old tools' package's own files known too, and the special pickup on the closed list.
// USE: host_shape_typed_test.exe <Invasion.RIF> (only read; nothing is saved). Stock Invasion holds smrtam01 (ammo: smartgun) and pistol (weapon: marine pistol)
// at their own size, and timdesk (furniture), measured in the identity table (shape_identity_data.cpp, 2026-11-23).
//   (1) THE CLOSED LIST over the whole built-in table: a row is typed exactly when its kind is one of the 18 pickups, each with its own Type and ExtraData
//   (2) HOSTILE WORDS: anything else, near misses and very long words too, gives false and Type 0, ExtraData 0
//   (3) THE LEVEL'S OWN SHAPES: Invasion as the next save would write it (BuildLevel), each outside shape's file worked out: smrtam01 and pistol known by it
//   (4) THE MAKER: an object of smrtam01's shape made as its kind says holds Type 3, ExtraData 2 and the maker's other fields; made with no type, Type 0
//   (5) FURNITURE (HAND 2, 2026-11-24): timdesk takes its own commonest stock placement (Type 1, mass 1000, integrity 8, flags 1); every furniture row has one
//       the editor takes; a placement past what the game and the old editor allow is never taken; the desk made with it holds those fields
// RED FIRST: the acceptance acceptance-picker-typed (the editor before this card made every object Type 0, and had no green border); these checks are the new
// calls' own.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <map>
#include <string>
#include <vector>

#include <windows.h>

#include "chunk.hpp"
#include "chunk_object.hpp"
#include "chunk_shape.hpp"
#include "mishchnk.hpp"
#include "level_file.h"
#include "object_make.h"
#include "shape_extract.h"
#include "shape_identity.h"

static int checks = 0, checksFailed = 0;

static void Check(bool good, std::string const &what)
{
	checks++;
	printf("  %s  %s\n", good ? "ok" : "FAILED", what.c_str());

	if (!good)
	{
		checksFailed++;
	}
}

// ---- Stand-ins for the parts of the game the chunk code calls: files are read by Windows' own
HANDLE avp_CreateFile(const char *name, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD creation, DWORD flags, HANDLE model)
{
	return CreateFileA(name, access, share, security, creation, flags, model);
}

DWORD avp_GetFileAttributes(const char *name)
{
	return GetFileAttributesA(name);
}

void avp_MessageBox(const char *message, int)
{
	printf("  the game's code says: %s\n", message ? message : "");
}

void avp_exit(int code)
{
	printf("  FAILED  the game's code stopped the program (code %d)\n", code);
	exit(code ? code : 1);
}

void LogErrorStringC(const char *)
{
}

void Sound_ForgetAddressesInside(const void *, size_t)
{
}

// The AVPSTRAT payload of the placed object of that name (its OBJPRJDT's), or empty
static std::vector<unsigned char> StrategyOf(OpenLevelFile &open, std::string const &name)
{
	List<Object_Chunk *> all;
	std::vector<unsigned char> payload;

	open.Level()->list_objects(&all);

	for (LIF<Object_Chunk *> each(&all); !each.done(); each.next())
	{
		Object_Chunk *const object = each();

		if (!object || name != object->object_data.o_name)
		{
			continue;
		}

		Chunk *const projectChunk = object->lookup_single_child("OBJPRJDT");
		Chunk_With_Children *const project = projectChunk && !projectChunk->r_u_miscellaneous() ? dynamic_cast<Chunk_With_Children *>(projectChunk) : nullptr;
		Chunk *const strategy = project ? project->lookup_single_child("AVPSTRAT") : nullptr;

		if (strategy)
		{
			open.PayloadOf(strategy, &payload);
		}

		break;
	}

	return payload;
}

static int32_t IntIn(std::vector<unsigned char> const &bytes, size_t at)
{
	int32_t value = 0;

	if (at + 4 <= bytes.size())
	{
		memcpy(&value, bytes.data() + at, 4);
	}

	return value;
}

int main(int argc, char **argv)
{
	// ---- (1) THE CLOSED LIST over the whole built-in table
	struct Wanted
	{
		char const *kind;
		int32_t type, extra;
	};

	Wanted const wanted[] = {
		{ "health", 4, 0 }, { "armour", 5, 0 }, { "field charge", 15, 0 },
		{ "weapon: pulse rifle", 2, 0 }, { "weapon: smartgun", 2, 2 }, { "weapon: flamethrower", 2, 3 }, { "weapon: SADAR", 2, 5 },
		{ "weapon: grenade launcher", 2, 6 }, { "weapon: minigun", 2, 7 }, { "weapon: marine pistol", 2, 22 }, { "weapon: frisbee launcher", 2, 23 },
		{ "ammo: pulse rifle", 3, 0 }, { "ammo: smartgun", 3, 2 }, { "ammo: flamethrower", 3, 3 }, { "ammo: SADAR", 3, 5 }, { "ammo: grenade launcher", 3, 6 },
		{ "ammo: minigun", 3, 7 }, { "ammo: pulse grenade", 3, 8 },
		{ "special pickup", 13, 0 },   // the security pass (asked for 2026-12-09: "make it a real pickup")
	};

	for (Wanted const &w : wanted)
	{
		host::ShapePlacedAs as;
		bool const typed = host::ShapeIdentity_PlacedAs(w.kind, &as);

		Check(typed && as.type == w.type && as.extra == w.extra, std::string("(1) \"") + w.kind + "\" is placed as Type " + std::to_string(w.type) + ", ExtraData " +
			std::to_string(w.extra) + " (it is " + (typed ? std::to_string(as.type) + ", " + std::to_string(as.extra) : std::string("not typed")) + ")");
	}

	size_t typedRows = 0, rowsWrong = 0;
	std::string firstWrong;

	for (size_t i = 0; i < host::kShapeIdentityRowCount; i++)
	{
		host::ShapeIdentityRow const &row = host::kShapeIdentityRows[i];
		host::ShapePlacedAs as;
		bool const typed = host::ShapeIdentity_PlacedAs(row.kind, &as);
		bool listed = false;

		for (Wanted const &w : wanted)
		{
			listed = listed || strcmp(row.kind, w.kind) == 0;
		}

		typedRows += typed ? 1 : 0;

		if (typed != listed)
		{
			rowsWrong++;
			firstWrong = firstWrong.empty() ? std::string(row.fileName) + " (" + row.kind + ")" : firstWrong;
		}
	}

	Check(rowsWrong == 0 && typedRows > 0, "(1) every row of the built-in table is typed exactly when its kind is on the list: " + std::to_string((unsigned long long)typedRows) +
		" of " + std::to_string((unsigned long long)host::kShapeIdentityRowCount) + " typed" + (firstWrong.empty() ? std::string() : "; first wrong " + firstWrong));

	// ---- (2) HOSTILE WORDS
	std::string const longWords(100000, 'h');
	char const *const refused[] = { "", "static", "furniture", "unknown", "special pickups", "placed light", "video screen", "track", "type 16", "Health", "health ",
		" health", "health; armour", "weapon: plasma gun", "weapon: number 2", "ammo: file number 2", "ammo: shotgun (map tool; no gun)", "weapon:pulse rifle" };

	for (char const *words : refused)
	{
		host::ShapePlacedAs as;

		as.type = 99;
		as.extra = 99;

		bool const typed = host::ShapeIdentity_PlacedAs(words, &as);

		Check(!typed && as.type == 0 && as.extra == 0, std::string("(2) \"") + words + "\" is not typed, Type 0, ExtraData 0");
	}

	{
		host::ShapePlacedAs as;
		bool const typed = host::ShapeIdentity_PlacedAs(longWords, &as);
		std::string withZero("health");

		withZero.push_back('\0');

		host::ShapePlacedAs zeroAs;
		bool const zeroTyped = host::ShapeIdentity_PlacedAs(withZero, &zeroAs);

		Check(!typed && as.type == 0, "(2) 100,000 letters are not typed");
		Check(!zeroTyped && zeroAs.type == 0, "(2) \"health\" with a zero after it is not typed (the words are compared whole)");
	}

	// the words the status line and the picker say
	host::ShapeIdentityRow const *medpack = nullptr;

	for (size_t i = 0; i < host::kShapeIdentityRowCount && !medpack; i++)
	{
		medpack = strcmp(host::kShapeIdentityRows[i].fileName, "medbox01.rif") == 0 && strcmp(host::kShapeIdentityRows[i].kind, "health") == 0 ? &host::kShapeIdentityRows[i] : nullptr;
	}

	std::string const medpackWords = host::ShapeIdentity_PlacedAsWords(medpack);
	std::string const unknownWords = host::ShapeIdentity_PlacedAsWords(nullptr);

	Check(medpack && medpackWords == "placed as health (the game's Type 4, ExtraData 0)", "(2) a medpack's words: " + medpackWords);
	Check(unknownWords == "placed as static (Type 0): its shape is not one the editor knows", "(2) an unknown shape's words: " + unknownWords);

	if (argc < 2)
	{
		printf("  FAILED  give Invasion.RIF: (3) and (4) were not tested\n");
		return 1;
	}

	// ---- (3) THE LEVEL'S OWN SHAPES
	OpenLevelFile open;

	Check(open.Open(argv[1]) == LevelOpenResult::Opened && open.Level(), std::string("(3) the level opens: ") + argv[1]);

	if (!open.Level())
	{
		printf("%d checks, %d failed\n", checks, checksFailed);
		return 1;
	}

	std::vector<char> image;
	std::map<int32_t, std::string> sums;
	bool const walked = open.BuildLevel(image) && host::ShapeExtract_FileSums(image, &sums);
	int32_t ammoNumber = -1, deskNumber = -1;
	size_t known = 0;
	bool pistol = false, desk = false;
	host::ShapeIdentityRow const *deskRow = nullptr;

	for (auto const &[number, sum] : sums)
	{
		host::ShapeIdentityRow const *const row = host::ShapeIdentity_Find(sum);

		known += row ? 1 : 0;
		ammoNumber = row && strcmp(row->fileName, "smrtam01.rif") == 0 && strcmp(row->kind, "ammo: smartgun") == 0 ? number : ammoNumber;
		pistol = pistol || (row && strcmp(row->fileName, "pistol.rif") == 0 && strcmp(row->kind, "weapon: marine pistol") == 0);
		desk = desk || (row && strcmp(row->fileName, "timdesk.rif") == 0);
		deskNumber = row && strcmp(row->fileName, "timdesk.rif") == 0 ? number : deskNumber;
		deskRow = row && strcmp(row->fileName, "timdesk.rif") == 0 ? row : deskRow;
	}

	Check(walked && !sums.empty(), "(3) the level as the next save writes it: " + std::to_string((unsigned long long)sums.size()) + " outside shapes made into their files, " +
		std::to_string((unsigned long long)known) + " of them rows of the table");
	Check(ammoNumber >= 0, "(3) the level's own smrtam01 is known by its file: ammo: smartgun (shape " + std::to_string(ammoNumber) + ")");
	Check(pistol, "(3) the level's own pistol is known by its file: weapon: marine pistol");
	Check(desk, "(3) the level's own timdesk is known by its file (furniture)");

	{
		std::vector<char> cut(image.begin(), image.begin() + (std::ptrdiff_t)(image.size() / 2));
		std::map<int32_t, std::string> cutSums;
		bool const cutWalked = host::ShapeExtract_FileSums(cut, &cutSums);

		Check(!cutWalked && cutSums.empty(), "(3) HOSTILE: the level's first half only (its chunks run past the end) is refused, and nothing is given");
	}

	// ---- (4) THE MAKER
	int32_t const place[3] = { 0, 0, 0 };
	int32_t const matrix[9] = { 65536, 0, 0, 0, 65536, 0, 0, 0, 65536 };
	host::ShapePlacedAs as;
	bool const typed = host::ShapeIdentity_PlacedAs("ammo: smartgun", &as);
	host::ObjectStrategyType makeAs;

	makeAs.type = as.type;
	makeAs.extra = as.extra;

	uint8_t id[8] = {};
	std::string typedName, plainName;
	host::ObjectMakeResult const madeTyped = ammoNumber >= 0 && typed ? host::CreateObjectFromShapeNumber(&open, ammoNumber, "smrtam01", place, matrix, id, &typedName, &makeAs) :
		host::ObjectMakeResult::NoSuchShape;
	std::vector<unsigned char> const typedStrategy = StrategyOf(open, typedName);

	Check(madeTyped == host::ObjectMakeResult::Done && typedStrategy.size() == 52 && IntIn(typedStrategy, 8) == 62 && IntIn(typedStrategy, 20) == 3 && IntIn(typedStrategy, 24) == 2,
		"(4) made as its kind says: " + std::string(host::ObjectMakeWords(madeTyped)) + ", " + typedName + " kind " + std::to_string(IntIn(typedStrategy, 8)) + " Type " +
		std::to_string(IntIn(typedStrategy, 20)) + " ExtraData " + std::to_string(IntIn(typedStrategy, 24)) + " (" + std::to_string((unsigned long long)typedStrategy.size()) + " bytes)");
	Check(IntIn(typedStrategy, 28) == 50 && (uint32_t)IntIn(typedStrategy, 32) == 0x80000002u && IntIn(typedStrategy, 36) == 1 && IntIn(typedStrategy, 40) == 0 &&
		IntIn(typedStrategy, 44) == 0 && IntIn(typedStrategy, 48) == 0, "(4) and the maker's other fields, as every stock pickup has them: mass " +
		std::to_string(IntIn(typedStrategy, 28)) + ", integrity word " + std::to_string((uint32_t)IntIn(typedStrategy, 32)) + ", flags " + std::to_string(IntIn(typedStrategy, 36)) +
		", no target");

	host::ObjectMakeResult const madePlain = ammoNumber >= 0 ? host::CreateObjectFromShapeNumber(&open, ammoNumber, "smrtam01", place, matrix, id, &plainName) :
		host::ObjectMakeResult::NoSuchShape;
	std::vector<unsigned char> const plainStrategy = StrategyOf(open, plainName);

	Check(madePlain == host::ObjectMakeResult::Done && plainStrategy.size() == 52 && IntIn(plainStrategy, 20) == 0 && IntIn(plainStrategy, 24) == 0,
		"(4) made with no type: static, Type " + std::to_string(IntIn(plainStrategy, 20)) + " ExtraData " + std::to_string(IntIn(plainStrategy, 24)) + " (" + plainName + ")");

	// ---- (5) FURNITURE (HAND 2, Dietrich 2026-11-24): its own commonest stock placement, from the table, each field checked first
	host::ShapePlacedWith deskWith;
	bool const deskTyped = host::ShapeIdentity_PlacedWith(deskRow, &deskWith);

	Check(deskTyped && deskWith.type == 1 && deskWith.extra == 0 && deskWith.mass == 1000 && deskWith.integrity == 0x80000008u && deskWith.flags == 1,
		"(5) timdesk is placed as furniture with its own stock placement: Type " + std::to_string(deskWith.type) + ", mass " + std::to_string(deskWith.mass) +
		", integrity word " + std::to_string(deskWith.integrity) + ", flags " + std::to_string(deskWith.flags) + (deskRow ? std::string(" (") + host::ShapeIdentity_PlacedAsWords(deskRow) + ")" : ""));

	size_t furnitureRows = 0, furnitureTyped = 0;

	for (size_t i = 0; i < host::kShapeIdentityRowCount; i++)
	{
		host::ShapePlacedWith with;

		if (strcmp(host::kShapeIdentityRows[i].kind, "furniture") == 0)
		{
			furnitureRows++;
			furnitureTyped += host::ShapeIdentity_PlacedWith(&host::kShapeIdentityRows[i], &with) && with.type == 1 ? 1 : 0;
		}
	}

	Check(furnitureRows > 0 && furnitureTyped == furnitureRows, "(5) every furniture row of the table has a stock placement the editor takes: " +
		std::to_string((unsigned long long)furnitureTyped) + " of " + std::to_string((unsigned long long)furnitureRows));

	// fields outside what the game and the old editor allow are never taken: each one wrong on its own, on a copy of the desk's row
	if (deskRow)
	{
		struct Wrong
		{
			char const *what;
			int32_t mass;
			uint32_t integrity, flags;
			int32_t type;
		};

		Wrong const wrong[] = {
			{ "mass 65536", 65536, 0x80000008u, 1, 1 }, { "mass -1", -1, 0x80000008u, 1, 1 }, { "integrity without its top bit", 1000, 0x00000008u, 1, 1 },
			{ "integrity with bits past its low 8", 1000, 0x80000108u, 1, 1 }, { "flags past 0x33", 1000, 0x80000008u, 0x41, 1 }, { "Type 2 under furniture", 1000, 0x80000008u, 1, 2 },
		};

		for (Wrong const &w : wrong)
		{
			host::ShapeIdentityRow row = *deskRow;
			host::ShapePlacedWith with;

			row.placement.mass = w.mass;
			row.placement.integrity = w.integrity;
			row.placement.flags = w.flags;
			row.placement.type = w.type;

			bool const typed = host::ShapeIdentity_PlacedWith(&row, &with);

			Check(!typed && with.type == 0 && with.mass == 50, std::string("(5) HOSTILE: a furniture row's ") + w.what + " is not taken: static");
		}

		host::ShapeIdentityRow unplaced = *deskRow;
		host::ShapePlacedWith unplacedWith;

		unplaced.placement.known = false;
		Check(!host::ShapeIdentity_PlacedWith(&unplaced, &unplacedWith) && unplacedWith.type == 0, "(5) a furniture row with no stock placement known: static");
	}

	host::ShapePlacedWith noRow;

	Check(!host::ShapeIdentity_PlacedWith(nullptr, &noRow) && noRow.type == 0, "(5) an unknown shape (no row): static");

	// the maker with the desk's own fields
	host::ObjectStrategyType deskAs;

	deskAs.type = deskWith.type;
	deskAs.extra = deskWith.extra;
	deskAs.mass = deskWith.mass;
	deskAs.integrity = deskWith.integrity;
	deskAs.flags = deskWith.flags;

	std::string deskName;
	host::ObjectMakeResult const madeDesk = deskNumber >= 0 && deskTyped ? host::CreateObjectFromShapeNumber(&open, deskNumber, "timdesk", place, matrix, id, &deskName, &deskAs) :
		host::ObjectMakeResult::NoSuchShape;
	std::vector<unsigned char> const deskStrategy = StrategyOf(open, deskName);

	Check(madeDesk == host::ObjectMakeResult::Done && deskStrategy.size() == 52 && IntIn(deskStrategy, 20) == 1 && IntIn(deskStrategy, 24) == 0 && IntIn(deskStrategy, 28) == 1000 &&
		(uint32_t)IntIn(deskStrategy, 32) == 0x80000008u && IntIn(deskStrategy, 36) == 1 && IntIn(deskStrategy, 40) == 0 && IntIn(deskStrategy, 44) == 0,
		"(5) the desk made with them: Type " + std::to_string(IntIn(deskStrategy, 20)) + ", mass " + std::to_string(IntIn(deskStrategy, 28)) + ", integrity word " +
		std::to_string((uint32_t)IntIn(deskStrategy, 32)) + ", flags " + std::to_string(IntIn(deskStrategy, 36)) + ", no target (" + deskName + ")");

	// ---- (6) THE OLD TOOLS' PACKAGE KNOWN TOO (asked for 2026-12-09: "know the package too"): with Rebellion's own package of shape files in
	// <game>\Tools\shape_rifs, the placement picker shows the package's file of a name, not Steam's (the lookup order), so a pickup with no row of its own was
	// unknown, sorted last and had no green border. Each package file that stands for a row with a green border (a closed-list pickup, the special pickup, or
	// furniture with a usable stock placement) is now its own row, by the SHA-256 of its exact bytes: that row's kind and stock placement, from Tools/shape_rifs.
	// The 35 files (cabinet.rif stands for the stock row cabinet_elevator.rif, by its geometry), measured 2026-12-09 on the package copy AvP-downloads avptools-shape_rifs-20261122 (byte for byte the files of his Tools folder).
	struct PackageFile
	{
		char const *sha256, *fileName, *kind;
	};

	PackageFile const packageFiles[] = {
		{ "22fbe67bb2534d04e2726f643570ba208ad6dcd6d0deecbd1e3503269b0a5096", "Armour01.RIF", "armour" },
		{ "289f97446df0f559988cfd48fc84197b5e85aef6618d8fce16e8a5ed4de46656", "b_flrdest1.rif", "furniture" },
		{ "315d3299a9a46062baccccafeb0cf4d5986db35e1e3608d8890470d29d3e2349", "b_flrdest2.rif", "furniture" },
		{ "87d7dc1157a8ed60508881155913b9fe9e173a592d334c37c9988caffad2091b", "b_flrdest3.rif", "furniture" },
		{ "bec43ec3da9730c0fe57fa1779e92ef28ec61e092d66aec682c2c53994ec4b10", "bdrum.rif", "furniture" },
		{ "7bd68bb4fea1385474e16bf6ea30f39f3e8badf432e88ed1b36c5caa6e358553", "brtrolley.rif", "furniture" },
		{ "14814f4a575b0e25faaec6dc05458c880bfacf387c7b9fe36c442d0256825618", "cabinet.rif", "furniture" },   // the geometry of the stock row cabinet_elevator.rif (Genshd1 and the elevators), not of Steam's cabinet.rif
		{ "7679b5953668724c6c9c39dd677ea87dee8875759d9cdca741de4bbf94d9d6c7", "cedchair2.rif", "furniture" },
		{ "ffb9bd2e01e1dfb58f33d24cd0b932035c0f46fb84ce9a4428560ea4a1bfebd1", "coldesk.rif", "furniture" },
		{ "ffb926217fd6d5121aa30ddddc8bf32072209738b647a97885a19da7e0d9bb2c", "coltv.rif", "furniture" },
		{ "1d17a77fdd6866b61314c0102c5561a14cff880f0462733833f771aead846271", "edbox01.rif", "furniture" },
		{ "2355c9ae54b3bf63a35b34da02b2952cfcb9479f87f079f5afa01973dc303b36", "edbox02.rif", "furniture" },
		{ "6041c2b99cd8cc9cb275b492ab6bd6c3e749f3bce69ecf4b28288f3efffed1cd", "FLAM01.RIF", "ammo: flamethrower" },
		{ "2738e85688f6f41d2b50093d3b616e1096ad36e5f61da18732b77bd41a06c063", "flame.rif", "weapon: flamethrower" },
		{ "743ffd0bf431c12fe5a2a363cf04af0aec59675027a19ab6368b5583f282ec87", "Grenade.RIF", "weapon: grenade launcher" },
		{ "b1416ba263bd7903a9f3b9db0c9c87059caa22cb62fb7ca3a614a1f35a8f152c", "helm.rif", "furniture" },
		{ "899d1dda26a231f95cb42d77f726ad09957137e77fb51b2144bcadde033d9f5f", "Medbox01.RIF", "health" },
		{ "2767d4b3dca9d8c866b498854ee9b6f43a62a1b075a7e8f09d9c4b2283328b6e", "Miniamo.RIF", "ammo: minigun" },
		{ "cb3f68e441f75adfcbef97e013ad439ac39f6d2a2495810c8ca86be49b49ebe4", "Minigun.RIF", "weapon: minigun" },
		{ "61e6ee8e85f8d7f6af6baf83aac65a0dfd5d49af58f1c9d45225244cd8457819", "Pboost.RIF", "field charge" },
		{ "941c6494602e12f55a97cc423ebe1a1e2e4b4573174bee22718b572fc9007ee1", "Pistol.RIF", "weapon: marine pistol" },
		{ "18d0890a20c418798aedc49e7871601176ce03bbfa1f8c44de772ab279c428ed", "Pulam.RIF", "ammo: pulse rifle" },
		{ "00e42ef5c9edab256404ba3b1cf87815a321bfb861b86d01779d3ce9c6024b4f", "Pulse.RIF", "weapon: pulse rifle" },
		{ "aef49d4cdbd85d22c6b85da2c7c2478a143c07f798e244b1250fc2a999e54ab5", "queenammo_rock01.rif", "furniture" },
		{ "c427b34b7ee74c0f674d5a953d6db17ca93e20e73951954ec4dbf3e9f7bb863f", "queenammo_rock02.rif", "furniture" },
		{ "023786f4e76fd1eed1b034eeba84492708c45d36341e9b7240472456679a5792", "Rocam01.RIF", "ammo: SADAR" },
		{ "882ceac1a05deb23b1f06161c0532730aa8436cc3d6a3f81d388f5eb9e3e3684", "SADAR.rif", "weapon: SADAR" },
		{ "e5989d46c78cd3a5ce0f995b9a387bc6d3662d6dd80c477662f69aabfd52afa5", "secpass.rif", "special pickup" },
		{ "da221b3d939846a0589b2f89c00b7753185dc3bbc67c93732a41f6e06f4bf346", "Skeeter.RIF", "weapon: frisbee launcher" },
		{ "d9ca36cda4a6c5391139036da819e678b798f708520ed02fcb1d1ba9097cd6d1", "Smart.RIF", "weapon: smartgun" },
		{ "1035a47850c143a66a75a73a9aca25c9fa39995b94d70d5bb68dbc6c4f9c67b1", "Smrtam01.RIF", "ammo: smartgun" },
		{ "3b167e1494e466893dd9c64ef4a7d88c28bf85c80ce0b497be572061ac4cde16", "temtv.rif", "furniture" },
		{ "3d6aefa77f1221fbb1aaee087259b03a8ffe052106ca1df2a5227c994f6b010f", "timdesk.rif", "furniture" },
		{ "9cbe9709e4b5aae22e378898db624f842fa12cd93be3496122ad5dbb6b44b58e", "timtable.rif", "furniture" },
		{ "ec215d2e6ff2cf99922a4ecb917880f1549dc1804f72b030e202080c999981d6", "trolley.rif", "furniture" },
	};
	size_t const packageCount = sizeof(packageFiles) / sizeof(packageFiles[0]);
	size_t packageKnown = 0;
	std::string packageWrong;

	for (PackageFile const &p : packageFiles)
	{
		host::ShapeIdentityRow const *const row = host::ShapeIdentity_Find(p.sha256);
		host::ShapePlacedWith with;
		bool const typed = host::ShapeIdentity_PlacedWith(row, &with);
		bool const right = row && strcmp(row->kind, p.kind) == 0 && _stricmp(row->fileName, p.fileName) == 0 && strcmp(row->levels, "Tools/shape_rifs") == 0 && typed;

		packageKnown += right ? 1 : 0;
		packageWrong += right ? std::string() : std::string(packageWrong.empty() ? "" : ", ") + p.fileName +
			(row ? std::string(" (") + row->kind + ", " + row->levels + (typed ? "" : ", not typed") + ")" : std::string(" (no row)"));
	}

	Check(packageKnown == packageCount, "(6) every package file that stands for a green row is known by its own bytes, of that kind, from Tools/shape_rifs, typed: " +
		std::to_string((unsigned long long)packageKnown) + " of " + std::to_string((unsigned long long)packageCount) + (packageWrong.empty() ? std::string() : "; wrong: " + packageWrong));

	// EXACT BYTES ONLY: the package's first file with one letter of its SHA-256 changed is unknown (no likeness is ever guessed)
	std::string otherBytes = packageFiles[0].sha256;

	otherBytes[0] = otherBytes[0] == 'a' ? 'b' : 'a';
	Check(!host::ShapeIdentity_Find(otherBytes), "(6) a package file with other bytes is unknown");

	// THE SPECIAL PICKUP made as the stock ones are: Type 13, ExtraData 0, mass 50, integrity 0x80000015 (indestructible), flags 0x2
	host::ShapeIdentityRow const *const pass = host::ShapeIdentity_Find("3eb699d36ad453f827e75abc59f917fb833e98ec98b225415c7bf213e5b60354");   // Steam's secpass.rif
	host::ShapePlacedWith passWith;
	bool const passTyped = host::ShapeIdentity_PlacedWith(pass, &passWith);

	Check(passTyped && passWith.type == 13 && passWith.extra == 0 && passWith.mass == 50 && passWith.integrity == 0x80000015u && passWith.flags == 0x2u,
		"(6) Steam's security pass is a pickup made as the stock ones: Type " + std::to_string(passWith.type) + ", ExtraData " + std::to_string(passWith.extra) + ", mass " +
		std::to_string(passWith.mass) + ", integrity word " + std::to_string(passWith.integrity) + ", flags " + std::to_string(passWith.flags) + " (" + host::ShapeIdentity_PlacedAsWords(pass) + ")");

	// every package row stands for the stock row its evidence names ("... the stock row smart_lockdown4.rif's"), with that row's kind and stock placement (a
	// furniture's own fields), field by field
	size_t unmatched = 0;

	for (size_t i = 0; i < host::kShapeIdentityPackageRowCount; i++)
	{
		host::ShapeIdentityRow const &row = host::kShapeIdentityPackageRows[i];
		host::ShapeIdentityPlacement const &rp = row.placement;
		bool matched = false;

		for (size_t k = 0; k < host::kShapeIdentityRowCount && !matched; k++)
		{
			host::ShapeIdentityRow const &stock = host::kShapeIdentityRows[k];
			host::ShapeIdentityPlacement const &sp = stock.placement;
			std::string const named = std::string("stock row ") + stock.fileName + "'s";

			matched = std::string(row.evidence).find(named) != std::string::npos && strcmp(stock.kind, row.kind) == 0 && sp.known == rp.known && sp.type == rp.type &&
				sp.extra == rp.extra && sp.mass == rp.mass && sp.integrity == rp.integrity && sp.flags == rp.flags && sp.same == rp.same && sp.of == rp.of;
		}

		unmatched += matched ? 0 : 1;
	}

	Check(host::kShapeIdentityPackageRowCount == packageCount && unmatched == 0, "(6) the table holds " +
		std::to_string((unsigned long long)host::kShapeIdentityPackageRowCount) + " package rows, each standing for the stock row its evidence names, of its kind and " +
		"placement (" + std::to_string((unsigned long long)unmatched) + " not)");

	// A LIST OF THEIR OWN: a package file is no stock shape, so the stock rows (what the first launch counts as Steam's shapes still to write,
	// shapes_start.cpp ShapesStart_StockShapesMissing) hold none of them
	size_t packageInStock = 0;

	for (size_t i = 0; i < host::kShapeIdentityRowCount; i++)
	{
		packageInStock += strcmp(host::kShapeIdentityRows[i].levels, "Tools/shape_rifs") == 0 ? 1 : 0;
	}

	Check(packageInStock == 0, "(6) no package row among the stock rows (" + std::to_string((unsigned long long)packageInStock) + ")");

	// WHAT EACH PACKAGE ROW STANDS FOR (the placement picker says it on the tile): the stock row its evidence names, and "the same points" exactly when
	// it is the same surface, not the very geometry; cabinet.rif is Genshd1's cabinet_elevator.rif, Miniamo the same points as miniamo.rif
	size_t ofWrong = 0;

	for (size_t i = 0; i < host::kShapeIdentityPackageRowCount; i++)
	{
		host::ShapeIdentityRow const &row = host::kShapeIdentityPackageRows[i];
		host::ShapeIdentityPackageOf of;
		bool const known = host::ShapeIdentity_PackageOf(&row, &of);
		std::string const evidence = row.evidence;

		ofWrong += known && evidence.find(std::string("stock row ") + of.standsFor + "'s") != std::string::npos &&
			(evidence.find("the same points") != std::string::npos) == of.sameSurface ? 0 : 1;
	}

	host::ShapeIdentityPackageOf cabinetOf, miniamoOf, stockOf, noneOf;
	bool const cabinetKnown = host::ShapeIdentity_PackageOf(host::ShapeIdentity_Find("14814f4a575b0e25faaec6dc05458c880bfacf387c7b9fe36c442d0256825618"), &cabinetOf);
	bool const miniamoKnown = host::ShapeIdentity_PackageOf(host::ShapeIdentity_Find("2767d4b3dca9d8c866b498854ee9b6f43a62a1b075a7e8f09d9c4b2283328b6e"), &miniamoOf);

	Check(ofWrong == 0, "(6) every package row stands for the stock row its evidence names, the same surface exactly when it says so (" +
		std::to_string((unsigned long long)ofWrong) + " not)");
	Check(cabinetKnown && strcmp(cabinetOf.standsFor, "cabinet_elevator.rif") == 0 && !cabinetOf.sameSurface,
		std::string("(6) the package's cabinet.rif stands for cabinet_elevator.rif, its very geometry (") + (cabinetKnown ? cabinetOf.standsFor : "no package row") + ")");
	Check(miniamoKnown && strcmp(miniamoOf.standsFor, "miniamo.rif") == 0 && miniamoOf.sameSurface,
		std::string("(6) the package's Miniamo.RIF stands for miniamo.rif, the same points (") + (miniamoKnown ? miniamoOf.standsFor : "no package row") + ")");
	Check(!host::ShapeIdentity_PackageOf(pass, &stockOf) && !stockOf.standsFor && !host::ShapeIdentity_PackageOf(nullptr, &noneOf) && !noneOf.standsFor,
		"(6) a stock row (Steam's secpass.rif) and no row stand for nothing");

	printf("%d checks, %d failed\n", checks, checksFailed);
	return checksFailed ? 1 : 0;
}
