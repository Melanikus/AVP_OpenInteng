# docs/inteng: the old editor's menus, as data

The editor shows every menu of the old editor, Rebellion's inteng (2000), in its own words and order (openinteng/engine/core/inteng_menus.h). Two
files here are where those menus come from. tools/make-inteng-menus.js turns them into openinteng/engine/core/inteng_menus.cpp. Never edit that
file by hand.

## inteng-menus.json: the old editor's 16 menu tables

- **What it is:** each menu table found in inteng.exe. For every record it gives the record's kind (0 a title on the bar, 1 an item,
  2 an item under the last item), its words exactly as stored (an "&" marks the letter the old editor underlined), and its command
  number. Each table also gives the address of the code that uses it.
- **inteng.exe** read: sha256 `c52294569560217e45eb2bca0efbd3327339a1d1be5628c70eaef6a48d3a22cb`, image base 0x400000.
- **How it was made (2026-11-14):** a script walked inteng.exe's menu records. They're 48 bytes each: a 16-bit kind at +0, the
  words at +2, the command at +0x2c, and a kind of 0xffff ends a table. It found 16 tables and 363 records, none unended. That script
  isn't published. Anyone with the same inteng.exe can check the file without it: each table and each record gives its address, so
  every record can be read again at that address with the layout above. Each table's user was then found with Ghidra, read-only.
- **This file's sha256:** `bf0cdf842d5b52b9a48d9598cb86848e6826d8721ff35bdd84ffe9702d3527ee`. tools/make-inteng-menus.js refuses
  any other bytes, so changing this file means changing the tool's pin too, in the same reviewed commit.
- **It is treated as hostile input,** because it was read out of another program. The tool checks its sha256, then its whole shape,
  and every text in it, before anything is made of it (tools/make-inteng-menus.js says how). tools/make-inteng-menus-test.js holds
  one test for each refusal.

## inteng-menus-built.json: the menus inteng builds in code

Six of inteng's screens build menus in code: their code makes the menus on the stack and hands them to the menu class. Five of them
(Strategy Data, Path, Waypoint, Texture Map, Hierarchy) have no menu table in the program at all. Track Editing has one (0x5e6e98, in
inteng-menus.json) and builds its pages 2 to 11 in code, with that table as the first bar of pages 2, 3 and 4. This file holds those
menus exactly as the program registers them.

- **What a page is:** inteng's menu class takes pages. Method +0x10 registers a page of the first row, +0x14 a page of the second row, and +0x18
  shows page n of both. A page is the run of 48-byte records from the table's address to the first record whose kind is 0xffff. The two rows show
  together, row 1 on top and row 2 under it.
- **`offsetCorrection`:** a page's records were read at stack offsets that differ from its registered `base` by one constant for each
  screen: 0, 4 or 32 bytes here. `offsetCorrection` is that constant: the page's records start at `base` plus `offsetCorrection`, the
  smallest correction that gives a whole run of records ending in an end record.
- **Each record:** `kind` (0 a title on the bar, 1 an item, 2 an item under the last kind 1, 3 an item under the last kind 2), `words` as stored,
  `command` number. A blank line is a record with no words and command 0.
- **Game kind:** the program registers some pages only for some values of its game-kind global (DAT_00915104). That global is written once, to 0, and
  nothing else ever sets it (a search of every reference, code and data, gave 15 places: 14 reads and that one write). So the file keeps every page
  with its `kinds` (`all`, a list of values, or `other` for every value not listed) and the tool takes the pages that are registered for kind 0.
- **How it was made (2026-11-15):** every record was read from the code that builds each screen's menus, with its offset on the stack and its
  words from the bytes the code copies out of inteng.exe's data; the page registrations (page number, row, table address, condition) were
  read from the full listing of the program. Each page was then put together as the run of records from its base to the first end record.
  A page with a gap or no end record was refused, and so was a record in two different tables. One table registered for two pages is one
  table (Waypoint's 0xaac, its first row's pages 1 and 3), and pages registered for different game kinds may share records. Every record
  read lands in a page. The scripts that did this aren't published. Each page can be checked against the program without them: the file
  gives each screen's building function and the address range of the code that registers its pages, and each page's base (its offset on
  the stack, or a table's address) and `offsetCorrection`.
- **This file's sha256:** `5932e880bf462dafddf720498cad35f11f47b4aa7c4be3b095f143c34d98527c`. tools/make-inteng-menus.js refuses any other bytes, so
  changing the file means changing the tool's pin too, in the same reviewed commit.
- **It is treated as hostile input** like the other file: the tool checks its sha256, its whole shape, every text and every number before anything is
  made of it, and tools/make-inteng-menus-test.js holds a test for each refusal.
- **In the editor:** a stand-in screen of menu-status.json with `"built": "<its name>"` takes its first bar (row 1, page 0), its second bar (row 2,
  page 0) and every other page from this file, with inteng's own command numbers. What an item does is set in menu-status.json, in `items`, with the
  table written `built:<screen name>` and the command; the same command is the same item wherever it appears.

## menu-status.json: what the editor does of them

It belongs to this editor, so it changes as the editor grows. For each table it gives:
- the name the editor's Screens menu shows;
- the tag of an item the editor doesn't do yet: `wip`, `blender` (geometry and textures, which the Blender plugin edits), or `noavp`
  (camera tracks, cutscenes and the other game's objects, which AvP never reads).

It also lists:
- the items the editor does (`does`: `quit`, `screen`, `hub`, `keys`), and items tagged otherwise than their table;
- the stand-in screens: Strategy Data, Path, Waypoint, Texture Map and Hierarchy take their menus from inteng-menus-built.json (`"built"`);
  Acoustic and Video carry their own menus here (`menus`); Flag View has none yet;
- `additions`: the editor's own items put into one of inteng's tables (the hub's File > Save, for one), each after an item it names, with a
  number of the editor's own (its table's, 0xff00 to 0xffff) and a `note` that says why. The note is written into inteng_menus.cpp as a
  comment over the item, so the file is never edited by hand.
- `corrections`: the editor's own corrections of inteng's words on one of its items (a misspelling: Module Linking's "Set Visiblity" reads
  "Set Visibility"). Each names its `record` by the record's address in inteng-menus.json, gives the words read there (`from`), the words the
  menu shows (`to`) and a `note` that says why, written over the item as an addition's is. inteng-menus.json keeps inteng's own words, so it
  still matches inteng.exe. The tool refuses a correction whose `from` is not what its record reads, so a correction never lands on
  another item. A menu's title or a blank line can't be corrected.

An item named "Exit" goes back to the hub unless this file says otherwise.

## Making it again

From the repository's root:
1. `node tools/make-inteng-menus.js` writes openinteng/engine/core/inteng_menus.cpp.
2. `node tools/make-inteng-menus.js --check` says whether it's what the two files make. CI runs this on every change
   (`.github/workflows/checks.yml`).
3. `node tools/make-inteng-menus-test.js` runs the tool's own tests.
