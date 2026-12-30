// make-inteng-menus-test.js: the test of tools/make-inteng-menus.js. Each refusal the tool makes has a check of its own, on a file made
// wrong in one way (the menus file is hostile, Tao 3), and the C++ it writes is checked to escape what it must. Written 2026-11-15 by
// Melanikus for AVP_OpenInteng (A6). AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// Use, from the repository's root: node tools/make-inteng-menus-test.js. It prints "ok" or "FAILED" for each check, as the C++ tests do,
// and gives back 1 if any failed. It reads docs/inteng's two files and writes nothing.
'use strict';

const fs = require('fs');
const path = require('path');
const crypto = require('crypto');
const tool = require('./make-inteng-menus.js');

const root = path.join(__dirname, '..');
const goodBytes = fs.readFileSync(path.join(root, 'docs', 'inteng', 'inteng-menus.json'));
const statusBytes = fs.readFileSync(path.join(root, 'docs', 'inteng', 'menu-status.json'));
const builtBytes = fs.readFileSync(path.join(root, 'docs', 'inteng', 'inteng-menus-built.json'));
let failed = 0;

function check(good, what) {
	console.log(`  ${good ? 'ok' : 'FAILED'}  ${what}`);
	failed += good ? 0 : 1;
}

const sha = (bytes) => crypto.createHash('sha256').update(bytes).digest('hex');

// Reads a menus file made wrong by change, checked against its own sha256 so the shape checks are reached; gives back the refusal's words,
// or "" if it wasn't refused
function refusal(change) {
	const menus = JSON.parse(goodBytes.toString('utf8'));

	change(menus);

	const bytes = Buffer.from(JSON.stringify(menus, null, '\t'));

	// The whole way the tool goes: read, then build, so a refusal made while building (a name too long) is reached too
	try {
		const read = tool.readMenus(bytes, sha(bytes));

		tool.build(read, tool.readStatus(statusBytes, read), tool.readBuilt(builtBytes, tool.kBuiltSha256));
		return '';
	} catch (e) {
		if (!(e instanceof tool.Refused)) {
			throw e;
		}

		return e.message;
	}
}

function refusedFor(change, words, what) {
	const why = refusal(change);

	check(why.includes(words), `${what} (refused: "${why}")`);
}

console.log('The real files:');
check(sha(goodBytes) === tool.kMenusSha256, 'docs/inteng/inteng-menus.json is the pinned file');

const menus = tool.readMenus(goodBytes, tool.kMenusSha256);
const built = tool.readBuilt(builtBytes, tool.kBuiltSha256);
const screens = tool.build(menus, tool.readStatus(statusBytes, menus), built);

check(menus.tables.length === 16 && screens.length === 27, 'its 16 tables make 16 screens, and the status file adds 11 stand-ins');

// WAYPOINT MODE'S "ALIEN AUTO WAYPOINT" (ours, alien_auto_waypoint.h) ENDS WITH "ALL STOCK MAPS" (the owner's wishlist item 5, 2026-11-22): after
// Environment and Modules, its command 0x7338 (all_stock_maps_ui.h), handed to the Waypoint screen's commands as the other two are
const waypointScreen = screens.find((s) => s.name === 'Waypoint');
const autoMenu = waypointScreen ? waypointScreen.menus.find((m) => m.title === 'Alien auto waypoint') : null;

check(autoMenu && autoMenu.items.map((i) => i.name + ' ' + i.command.toString(16)).join('|') === 'Environment 7335|Modules 7334|All stock maps 7338' &&
	autoMenu.items.every((i) => i.work === 'waypoint'), "Waypoint's Alien auto waypoint menu is Environment, Modules, then All stock maps (0x7338), each a Waypoint command");

// THE 8TH STAND-IN IS VIDEO, AND ONLY IT WAS ADDED (the owner's Video mode, alpha.5 item 2; video_mode_screen.h): last, so screens 0-22 keep their numbers; its bar
// only Load > Browse... and the generator's Mode > Exit; and the hub's Mode gains ours, Video (0x1ff06), right after Hierarchy, which enters it
const video = screens[23];
const hubMode = screens[0].menus.find((m) => m.title === 'Mode');
const hierarchyAt = hubMode ? hubMode.items.findIndex((i) => i.name === 'Hierarchy') : -1;

check(video && video.name === 'Video' && video.table === '' && video.menus.length === 2 && video.menus[0].title === 'Load' && video.menus[0].items.length === 1 &&
	video.menus[0].items[0].name === 'Browse...' && video.menus[0].items[0].work === 'videobrowse' && video.menus[1].title === 'Mode' && video.menus[1].items.length === 1 &&
	video.menus[1].items[0].name === 'Exit' && video.menus[1].items[0].work === 'exitmode', 'the 8th stand-in, screen 23, is Video: Load > Browse... and Mode > Exit, nothing else');
check(screens.slice(16, 23).map((s) => s.name).join('|') === 'Waypoint|Path|Hierarchy|Strategy Data|Acoustic|Flag View|Texture Map', 'the 7 stand-ins before it keep their places (16 to 22)');
check(hubMode && hubMode.items.length === 15 && hierarchyAt >= 0 && hubMode.items[hierarchyAt + 1].name === 'Video' && hubMode.items[hierarchyAt + 1].action === 0x1ff06 &&
	hubMode.items[hierarchyAt + 1].work === 'videomode', "the hub's Mode has inteng's 11 and ours, Video (0x1ff06), right after Hierarchy, and Sky Map and Shape Mode (below)");

// THE 9TH STAND-IN IS SKY MAP (2026-12-08, his words that day: "the dome and its configurations (which we'll improve) goes into the Sky Map mode, we'll set
// AvPx atmospheres there"; sky_map_screen.h): last, so screens 0-23 keep
// their numbers; its bar its own Sky menu (the sky window, then Strategy Data's three Lighting looks, their own commands) and the generator's Mode > Exit; and the
// hub's Mode gains ours, Sky Map (0x1ff08), right after Video, which enters it
const sky = screens[24];
const sky0 = sky && sky.menus.length === 2 ? sky.menus[0] : null;

check(sky && sky.name === 'Sky Map' && sky.table === '' && sky0 && sky0.title === 'Sky' && sky0.items.length === 9 && sky.menus[1].title === 'Mode' &&
	sky.menus[1].items.length === 1 && sky.menus[1].items[0].name === 'Exit' && sky.menus[1].items[0].work === 'exitmode' &&
	sky0.items.map((i) => i.name + '=' + i.command.toString(16) + '=' + i.work).join('|') ===
	'Sun, air and day (AvPx)...=734a=skymap|Show the orbits=734c=skymap|Set home here=734d=skymap|Where on home...=734e=skymap|Start the level\'s clock here=7350=skymap|Pace of the system...=7351=skymap|Lighting: as before (level unlit)=7347=skymap|Lighting: AvPx, all lit=7348=skymap|Lighting: AvPx, marks unlit=7349=skymap',
	'the 9th stand-in, screen 24, is Sky Map: Sky (the sky window, the pace of the system, the three Lighting looks; no This star is the pulsar since 2026-12-14: a star\'s type in its settings makes it one) and Mode > Exit, nothing else (its Rain menu gone 2026-12-12: the rain is set on Strategy Data\'s Module flags only)');
check(screens[23] && screens[23].name === 'Video', 'Video keeps its place (23)');
check(hubMode && hierarchyAt >= 0 && hubMode.items[hierarchyAt + 2] && hubMode.items[hierarchyAt + 2].name === 'Sky Map' && hubMode.items[hierarchyAt + 2].action === 0x1ff08 &&
	hubMode.items[hierarchyAt + 2].work === 'skymapenter', "the hub's Mode has ours, Sky Map (0x1ff08), right after Video");
// THE 11TH STAND-IN IS WEATHER AND WATER (AVPX) (weather_screen.h): after Shape Mode, so screens 0-25 keep their numbers; its bar is Weather (the level's weather form, and its
// look and play form), Create (the water source and drain, the water surface and the waterfall), Water Options (AvPx) (the water's window), Rain (AvPx) (Rain rooms..., the
// rain on every room, the wind on every room that rains: Strategy Data's own commands), Object (Edit and Delete, inteng's own commands 0x18 and 0x16) and the generator's Mode >
// Exit and a Save (Object Placement's, where the water was made before); the hub's Mode gains ours, Weather and Water (AvPx) (0x1ff0c), after Shape Mode, which enters it
const weather = screens[26];

check(weather && weather.name === 'Weather and Water (AvPx)' && weather.table === '' && weather.menus.map((m) => m.title).join('|') === 'Weather|Create|Water Options (AvPx)|Rain (AvPx)|Object|Mode' &&
	weather.menus[0].items.map((i) => i.name + '=' + i.command.toString(16) + '=' + i.work).join('|') === 'The level\'s weather...=7370=weather|The level\'s look and play...=7371=weather' &&
	weather.menus[1].items.map((i) => i.name + '=' + i.work).join('|') === 'Water Source (AvPx)=watersource|Water Drain (AvPx)=waterdrain|Water Surface (AvPx)=watersurface|Waterfall (AvPx)=waterfall' &&
	weather.menus[2].items.map((i) => i.name + '=' + i.work).join('|') === 'Water Options...=wateroptions' &&
	weather.menus[3].items.map((i) => i.name + '=' + i.command.toString(16) + '=' + i.work).join('|') === 'Rain rooms...=7372=weather|Every room...=7345=strategy|Wind on every rain room...=7346=strategy' &&
	weather.menus[4].items.map((i) => i.name + '=' + i.command.toString(16) + '=' + i.work).join('|') === 'Edit=18=special|Delete=16=delete' &&
	weather.menus[5].items.length === 2 && weather.menus[5].items[0].name === 'Exit' && weather.menus[5].items[0].work === 'exitmode' && weather.menus[5].items[1].name === 'Save' && weather.menus[5].items[1].work === 'savecopy',
	'the 11th stand-in, screen 26, is Weather and Water (AvPx): Weather (0x7370, 0x7371), Create (Water Source, Water Drain, Water Surface, Waterfall), Water Options (AvPx), Rain (AvPx) (Rain rooms... 0x7372, Every room... 0x7345, Wind 0x7346), Object (Edit 0x18, Delete 0x16) and Mode > Exit and Save, nothing else');
// and none of what moved there is left where it was: Object Placement's Create has no water surface or waterfall and its bar no Water Options (AvPx); Strategy Data has
// no Rain (AvPx) row or menu on any of its pages
const placement = screens[6];
const everyItem = (menus) => (menus || []).reduce((all, m) => all.concat(m.items || []), []);
const strategyPages = (screens[19] && screens[19].pages ? screens[19].pages : []).reduce((all, page) => all.concat(everyItem(page.menus), (page.menus || []).map((m) => ({ name: m.title }))), []);

check(placement && !placement.menus.some((m) => m.title === 'Water Options (AvPx)') && !everyItem(placement.menus).some((i) => /^Water(fall| Surface) \(AvPx\)$|^Water Options/.test(i.name)) &&
	strategyPages.length > 0 && !strategyPages.some((i) => /Rain \(AvPx\)|^Every room|^Wind on every rain room/.test(i.name)),
	'Object Placement keeps no water surface, waterfall or Water Options (AvPx), and Strategy Data no rain row or menu: they moved to Weather and Water');
const shapeAt = hubMode ? hubMode.items.findIndex((i) => i.name === 'Shape Mode') : -1;

check(hubMode && shapeAt >= 0 && hubMode.items[shapeAt + 1].name === 'Weather and Water (AvPx)' && hubMode.items[shapeAt + 1].action === 0x1ff0c && hubMode.items[shapeAt + 1].work === 'weatherenter',
	"the hub's Mode has ours, Weather and Water (AvPx) (0x1ff0c), right after Shape Mode");
check(sha(builtBytes) === tool.kBuiltSha256, 'docs/inteng/inteng-menus-built.json is the pinned file');

const strategy = screens.find((s) => s.name === 'Strategy Data');

// row 1 is inteng's 4 titles and ONE of ours, "Level" (the level's own settings, 2026-11-27, menu-status.json extras; named in tests/host_inteng_menus_test.cpp)
// and since 2026-12-14 a second, "AvPx Sky Map" (Play the sky..., the sky clock window), last on each of its row 1 pages
check(strategy && strategy.pages.length === 6 && strategy.menus.length === 6 && strategy.menus[4].title === 'Level' && strategy.menus[5].title === 'AvPx Sky Map' && strategy.secondRow.length === 8,
	"Strategy Data has the 6 live pages inteng registers for game kind 0, inteng's 4 titles, our Level and our AvPx Sky Map on row 1, and 8 on row 2");
check(strategy && strategy.pages.some((p) => p.row === 2 && p.page === 1 && p.menus.reduce((n, m) => n + m.items.length, 0) > 0 && p.menus.length === 4), 'its second row page 1 is the set for the kinds other than 1 and 4 (4 titles), not the 36-record one');
check(screens.filter((s) => s.pages && !s.table).length === 5 && screens.filter((s) => s.pages && !s.table).every((s) => s.menus.some((m) => m.items.some((i) => i.work === 'hub' || i.work === 'exitmode'))), 'the five code-built screens each have an Exit on their first bar');
const track = screens.find((s) => s.name === 'Track Editing');

check(track && track.table === '0x5e6e98' && track.pages && track.pages.length === 13 && track.menus.length === 3, 'Track Editing keeps its table as its bar and has the 13 pages inteng registers (pages 2 to 11; bar A of 2, 3 and 4 is the table)');
check(track && ['2:2', '3:2', '4:2', '5:2', '6:2', '7:1', '8:2', '9:2', '10:2', '11:2', '2:1', '3:1', '4:1'].every((k) => track.pages.some((p) => `${p.page}:${p.row}` === k)), "Track Editing has each page and row of Frost's track-menu-pairs.md");
check(track && track.pages.find((p) => p.page === 2 && p.row === 2).menus.map((m) => m.title).join('|') === 'Edit Section End Position|Next Section|Previous Section|Add Section|Play Track|Properties|Sound|Start Sound|End Sound|Delete', "Track Editing's page 2 bar B has inteng's ten titles in order");
check(track && track.pages.find((p) => p.page === 3 && p.row === 2).menus.some((m) => m.items.some((i) => i.command === 0x517)), "page 3 has Finish End Pos Edit (0x517)");
check(strategy && strategy.menus.flatMap((m) => m.items).some((i) => i.command === 0x2), "the items carry inteng's own command numbers (Strategy Data's Exit is 0x2)");

// The letter inteng underlines (the one after its '&', FUN_0046ce70 0x46ceac; view-state-table.md H-5c) is kept as a place in the words shown
const hub = screens[0];
const fileMenu = hub.menus.find((m) => m.title === 'File');
const quit = fileMenu && fileMenu.items.find((i) => i.name === 'Quit');
check(fileMenu && fileMenu.access === 0 && quit && quit.access === 0, "the hub's &File and &Quit underline their first letter (access 0)");
const subItem = screens.flatMap((sc) => sc.menus).flatMap((m) => m.items).find((i) => i.name.includes(': ') && i.access >= 0);
check(subItem && subItem.access >= subItem.name.indexOf(': ') + 2, `a sub-item's letter is in its own words, after its parents' ("${subItem ? subItem.name : ''}")`);
check(screens.flatMap((sc) => sc.menus).every((m) => m.access === undefined || (m.access >= -1 && m.access < m.title.length)) && screens.flatMap((sc) => sc.menus).flatMap((m) => m.items).every((i) => i.access === undefined || (i.access >= -1 && i.access < i.name.length)), 'every underlined place is inside its words, or -1');
const written = tool.emit(screens);
check(written.includes('{ "Quit", 0x10001, 0xa, IntengTag::None, IntengWork::Quit, -1, 0 },') && /\{ "File", kItems0_0, \d+, 0 \},/.test(written), 'the C++ written carries the place: Quit 0, File 0');

console.log('Every refusal, each on a file made wrong in one way:');
refusedFor(() => {}, '', '(the same file, read back, is taken)');
check(refusal(() => {}) === '', 'a file with nothing wrong is taken');

let wrongSha = '';

try {
	tool.readMenus(goodBytes, '0'.repeat(64));
} catch (e) {
	wrongSha = e.message;
}

check(wrongSha.includes('sha256'), `a file whose sha256 isn't the pinned one is refused before it's read (refused: "${wrongSha}")`);
refusedFor((m) => { m.tables[0].records[1].words = 'Qu\x01it'; }, 'outside 0x20 to 0x7E', 'a control letter in a record\'s words');
refusedFor((m) => { m.tables[0].records[1].words = 'Quét'; }, 'outside 0x20 to 0x7E', 'a letter above 0x7E in a record\'s words');
refusedFor((m) => { m.tables[0].records[1].words = '&Qu&it'; }, 'more than one "&"', 'two "&" in one record\'s words');
refusedFor((m) => { m.tables[0].records[1].words = 'Quit &'; }, 'no letter or digit after it', 'an "&" with nothing after it');
refusedFor((m) => { m.tables[0].records[1].words = '&' + 'Q'.repeat(70); }, 'longer than', 'words too long for the bar with their tag');
refusedFor((m) => { delete m.tables[0].records[1].command; }, 'its fields are', 'a record with a field missing');
refusedFor((m) => { m.tables[0].records[1].extra = 1; }, 'its fields are', 'a record with a field too many');
refusedFor((m) => { m.tables[0].records[1].kind = '1'; }, 'not 0, 1 or 2', 'a record\'s kind of the wrong type (a text)');
refusedFor((m) => { m.tables[0].records[1].kind = 3; }, 'not 0, 1 or 2', 'a record\'s kind past 2');
refusedFor((m) => { m.tables[0].records[1].command = 10; }, 'not a number written 0x', 'a command of the wrong type (a number)');
refusedFor((m) => { m.tables[0].records[1].words = ''; m.tables[0].records[1].command = '0xa'; }, 'isn\'t a blank line', 'no words on a record that isn\'t a blank line');
refusedFor((m) => { m.tables[0].records[0].kind = 1; }, 'starts with a title', 'a table that doesn\'t start with a title');
refusedFor((m) => { m.tables.pop(); }, 'not 16', 'a file of 15 tables');
refusedFor((m) => { delete m.tables[3].usedBy; }, 'its fields are', 'a table with a field missing');

// The code-built menus' file, hostile like the other (Tao 3): each refusal on a file made wrong in one way
function builtRefusal(change) {
	const file = JSON.parse(builtBytes.toString('utf8'));

	change(file);

	const bytes = Buffer.from(JSON.stringify(file, null, '\t'));

	try {
		const read = tool.readBuilt(bytes, sha(bytes));

		tool.build(menus, tool.readStatus(statusBytes, menus), read);
		return '';
	} catch (e) {
		if (!(e instanceof tool.Refused)) {
			throw e;
		}

		return e.message;
	}
}

function builtRefusedFor(change, words, what) {
	const why = builtRefusal(change);

	check(why.includes(words), `${what} (refused: "${why}")`);
}

console.log('The code-built menus file, each refusal on a file made wrong in one way:');
check(builtRefusal(() => {}) === '', 'a built file with nothing wrong is taken');

let builtWrongSha = '';

try {
	tool.readBuilt(builtBytes, '0'.repeat(64));
} catch (e) {
	builtWrongSha = e.message;
}

check(builtWrongSha.includes('sha256'), `a built file whose sha256 isn't the pinned one is refused before it's read (refused: "${builtWrongSha}")`);
builtRefusedFor((f) => { f.screens[0].pages[0].records[0].words = 'Qu\x01it'; }, 'outside 0x20 to 0x7E', "a control letter in a built record's words");
builtRefusedFor((f) => { f.screens[0].pages[0].records[0].words = '&Qu&it'; }, 'more than one "&"', "two '&' in one built record's words");
builtRefusedFor((f) => { f.screens[0].pages[0].records[0].command = 5; }, 'not a number written 0x', 'a built command of the wrong type');
builtRefusedFor((f) => { f.screens[0].pages[0].records[0].kind = 4; }, 'not 0, 1, 2 or 3', "a built record's kind past 3");
builtRefusedFor((f) => { f.screens[0].pages[0].records[1].kind = 3; }, 'with no kind 2 above it', 'a kind 3 straight under a kind 0');
builtRefusedFor((f) => { f.screens[0].pages[0].records[0].kind = 1; }, 'a kind 1 with no kind 0 above it', "a page that doesn't start with a title");
builtRefusedFor((f) => { f.screens[0].pages[0].records[1].words = ''; f.screens[0].pages[0].records[1].command = '0x5'; }, "isn't a blank line", "no words on a built record that isn't a blank line");
builtRefusedFor((f) => { f.screens[0].pages[0].records[0].extra = 1; }, 'its fields are', 'a built record with a field too many');
builtRefusedFor((f) => { delete f.screens[0].pages[0].base; }, 'its fields are', 'a built page with a field missing');
builtRefusedFor((f) => { f.screens[0].pages[0].row = 3; }, 'its row is not 1 or 2', 'a built page of row 3');
builtRefusedFor((f) => { f.screens[0].pages[0].page = 99; }, 'its page number', 'a built page number too big');
builtRefusedFor((f) => { f.screens[0].pages[0].kinds = 'some'; }, 'its kinds are not', 'built kinds that are not all, other or a list');
builtRefusedFor((f) => { f.screens[0].pages[0].kinds = [1, 1]; }, 'its kinds are not', 'a list of built kinds with a repeat');
builtRefusedFor((f) => { f.screens[0].pages[0].records = []; }, 'its records are not a list', 'a built page with no records');
builtRefusedFor((f) => { f.screens[0].screen = 'Path'; }, 'is "Path", not Strategy Data', 'a built screen out of its place');
builtRefusedFor((f) => { f.screens.pop(); }, 'not 6', 'a built file of 5 screens');
builtRefusedFor((f) => { f.gameKind.value = -1; }, 'gameKind', 'a game kind below 0');
builtRefusedFor((f) => { delete f.gameKind.evidence; }, 'its fields are', 'a game kind with no evidence');
builtRefusedFor((f) => { f.screens[0].pages.push(JSON.parse(JSON.stringify(f.screens[0].pages[0]))); }, 'live pages', 'two live pages for one row and page number');
builtRefusedFor((f) => { f.screens[0].pages = f.screens[0].pages.filter((p) => !(p.row === 1 && p.page === 0)); }, 'no row 1 page 0', 'a screen with no row 1 page 0');
builtRefusedFor((f) => { f.screens[0].pages[0].records.forEach((r) => { if (r.words.includes('Exit')) { r.words = 'Leave'; } }); }, 'has no Exit', 'a built screen with no Exit on its first bar');
builtRefusedFor((f) => { f.screens[0].pages[0].records[1].words = 'X'.repeat(70); }, 'longer than', 'a built item longer than the bar takes');

let notJson = '';
const broken = Buffer.from('{ "what": ');

try {
	tool.readMenus(broken, sha(broken));
} catch (e) {
	notJson = e.message;
}

check(notJson.includes('isn\'t JSON'), `a file that isn't JSON is refused (refused: "${notJson}")`);

// The status file's additions (items of OURS put into one of inteng's tables, each named by its note): read as the rest of the status file is, each refusal on a file made wrong in one way
function statusRefusal(change) {
	const status = JSON.parse(statusBytes.toString('utf8'));

	change(status);

	try {
		tool.build(menus, tool.readStatus(Buffer.from(JSON.stringify(status, null, '\t')), menus), built);
		return '';
	} catch (e) {
		if (!(e instanceof tool.Refused)) {
			throw e;
		}

		return e.message;
	}
}

function statusRefusedFor(change, words, what) {
	const why = statusRefusal(change);

	check(why.includes(words), `${what} (refused: "${why}")`);
}

console.log('The status file\'s additions:');
const hubFile = screens[0].menus.find((m) => m.title === 'File');
const hubSave = hubFile && hubFile.items[1];

check(hubSave && hubFile.items[0].name === 'Quit' && hubSave.name === 'Save' && hubSave.action === 0x1ff01 && hubSave.command === 0 && hubSave.work === 'savecopy' && hubSave.access === 0 && !hubSave.level,
	"the hub's Save (the owner's addition) is File's second item, after Quit: our number 0x1ff01, no inteng command, SaveCopy, its S underlined");
check(written.includes('\t\t\t// OURS, NAMED (docs/inteng/menu-status.json, additions): THE OWNER\'S ADDITION') && written.includes('{ "Save", 0x1ff01, 0x0, IntengTag::None, IntengWork::SaveCopy, -1, 0 },'),
	'the C++ carries its note as a comment over it');
check(statusRefusal(() => {}) === '', 'a status file with nothing wrong is taken');
statusRefusedFor((f) => { f.additions = {}; }, 'additions are not a list', 'additions that are not a list');
statusRefusedFor((f) => { f.additions[0].extra = 1; }, 'its fields are', 'an addition with a field too many');
statusRefusedFor((f) => { delete f.additions[0].note; }, 'its fields are', 'an addition with no note (every addition is named)');
statusRefusedFor((f) => { f.additions[0].table = '0x123456'; }, 'no table 0x123456', 'an addition to a table that is not one of the 16');
statusRefusedFor((f) => { f.additions[0].title = 'Nowhere'; }, 'has no menu "Nowhere"', 'an addition under a menu its table has not');
statusRefusedFor((f) => { f.additions[0].after = 'Nothing'; }, 'with an item "Nothing"', 'an addition after an item its menu has not');
statusRefusedFor((f) => { f.additions[0].table = '0x5ced30'; f.additions[0].title = 'Mode'; f.additions[0].after = 'Normal'; }, 'outside a cascade', "an addition after a cascade's row (it would split the cascade)");
statusRefusedFor((f) => { f.additions[0].words = '&Sa&ve'; }, 'more than one "&"', "an addition's words with two \"&\"");
statusRefusedFor((f) => { f.additions[0].words = 'Sa\x01ve'; }, 'outside 0x20 to 0x7E', "a control letter in an addition's words");
statusRefusedFor((f) => { f.additions[0].words = 'S'.repeat(65); }, 'longer than', "an addition's words too long for the bar");
statusRefusedFor((f) => { f.additions[0].action = '0x10001'; }, 'is not one of ours', "an addition with the number of one of inteng's records (Quit's)");
statusRefusedFor((f) => { f.additions[0].action = '0x2ff01'; }, 'is not one of ours', "an addition with another table's number");
statusRefusedFor((f) => { f.additions[0].action = 65281; }, 'not a number written 0x', "an addition's number of the wrong type");
statusRefusedFor((f) => { f.additions.push(JSON.parse(JSON.stringify(f.additions[0]))); }, 'is already an item\'s', 'two additions with one number');
statusRefusedFor((f) => { f.additions[0].does = 'none'; }, 'it does none', 'an addition that does nothing');
statusRefusedFor((f) => { f.additions[0].does = 'format'; }, 'it does format', 'an addition that does what the editor has not');
statusRefusedFor((f) => { f.additions[0].note = 'a note ending in \\'; }, 'holds a "\\" or "??"', "a note with a \"\\\" (a comment line ending in one takes the next line in)");
statusRefusedFor((f) => { f.additions[0].note = 'what??/'; }, 'holds a "\\" or "??"', 'a note with "??" (a trigraph)');
statusRefusedFor((f) => { f.additions[0].note = 'line one\nline two'; }, 'outside 0x20 to 0x7E', 'a note of two lines (the second would be C++, not comment)');
statusRefusedFor((f) => { f.additions[0].note = 'N'.repeat(401); }, 'longer than 400', 'a note longer than 400 letters');

// The status file's corrections (OUR corrections of inteng's own words on an item, each named by its note): the menus file keeps inteng's words as read, the
// menu shows the corrected ones. THE ONE THERE (the choice of 2026-12-20: "Correct it: Set Visibility"): Module Linking's AutoLink item 0xa4, "Set Visiblity" in inteng
console.log('The status file\'s corrections:');
const linking = screens.find((s) => s.name === 'Module Linking');
const linkingAutoLink = linking ? linking.menus.find((m) => m.title === 'AutoLink') : null;
const setVisibility = linkingAutoLink ? linkingAutoLink.items.find((i) => i.command === 0xa4) : null;
const visibilityRecord = menus.tables.flatMap((t) => t.records).find((r) => r.address === '0x5e2ec8');

check(setVisibility && setVisibility.name === 'Set Visibility' && setVisibility.access === 0 && setVisibility.work === 'setvisibility',
	`Module Linking's AutoLink item 0xa4 reads "Set Visibility", its S underlined, and still sets the visibility (it reads "${setVisibility ? setVisibility.name : 'nothing'}")`);
check(visibilityRecord && visibilityRecord.words === '&Set Visiblity', 'the menus file keeps inteng\'s own words at 0x5e2ec8, "&Set Visiblity"');
check(written.includes('\t\t\t// OURS, NAMED (docs/inteng/menu-status.json, corrections): ') && written.includes('{ "Set Visibility", ') && !written.includes('{ "Set Visiblity"'),
	'the C++ carries the correction\'s note over the item, and only the corrected words');

const everyRecord = menus.tables.flatMap((t) => t.records);
const titleRecord = everyRecord.find((r) => r.kind === 0);
const blankRecord = everyRecord.find((r) => r.words === '');

statusRefusedFor((f) => { f.corrections = {}; }, 'corrections are not a list', 'corrections that are not a list');
statusRefusedFor((f) => { f.corrections[0].extra = 1; }, 'its fields are', 'a correction with a field too many');
statusRefusedFor((f) => { delete f.corrections[0].note; }, 'its fields are', 'a correction with no note (every correction is named)');
statusRefusedFor((f) => { f.corrections[0].record = 5975752; }, 'not a number written 0x', "a correction's record of the wrong type");
statusRefusedFor((f) => { f.corrections[0].record = '0x123456'; }, '0 records at 0x123456', 'a correction of a record the menus file has not');
statusRefusedFor((f) => { f.corrections[0].from = '&Set Visibility'; }, 'reads "&Set Visiblity"', 'a correction whose from is not the words read at its record');
statusRefusedFor((f) => { f.corrections.push(JSON.parse(JSON.stringify(f.corrections[0]))); }, 'corrected twice', 'two corrections of one record');
statusRefusedFor((f) => { f.corrections[0].record = titleRecord.address; f.corrections[0].from = titleRecord.words; }, 'a menu\'s title or a blank line',
	`a correction of a menu's title (${titleRecord.address}, "${titleRecord.words}")`);
statusRefusedFor((f) => { f.corrections[0].record = blankRecord.address; f.corrections[0].from = ''; }, 'a menu\'s title or a blank line', `a correction of a blank line (${blankRecord.address})`);
statusRefusedFor((f) => { f.corrections[0].to = f.corrections[0].from; }, 'corrects nothing', 'a correction to the same words');
statusRefusedFor((f) => { f.corrections[0].to = '&Set &Visibility'; }, 'more than one "&"', "a correction's words with two \"&\"");
statusRefusedFor((f) => { f.corrections[0].to = 'Set\x01Visibility'; }, 'outside 0x20 to 0x7E', "a control letter in a correction's words");
statusRefusedFor((f) => { f.corrections[0].to = ''; }, 'empty', "a correction to no words");
statusRefusedFor((f) => { f.corrections[0].to = 'S'.repeat(65); }, 'longer than', "a correction's words too long for the bar");
statusRefusedFor((f) => { f.corrections[0].note = 'a note ending in \\'; }, 'holds a "\\" or "??"', "a correction's note with a \"\\\"");
statusRefusedFor((f) => { f.corrections[0].note = 'what??/'; }, 'holds a "\\" or "??"', "a correction's note with \"??\" (a trigraph)");
statusRefusedFor((f) => { f.corrections[0].note = 'line one\nline two'; }, 'outside 0x20 to 0x7E', "a correction's note of two lines");
statusRefusedFor((f) => { f.corrections[0].note = 'N'.repeat(401); }, 'longer than 400', "a correction's note longer than 400 letters");

// EVERY ROW OF inteng's HAS ITS PLACE in the table made: for each menu, the made items that are inteng's (their action is (screen + 1) * 0x10000 + a record's place in its table) are the
// menu's records, all of them, in the records' order, with nothing of inteng's missing and none between that is not a record. Rows of ours may stand anywhere (a later piece moves them
// below inteng's last row). A blank record is a row too (inteng's AutoLink has one, between "Environment (delete old)" and "Delete Links": the bar draws it as an empty row and never picks it).
console.log('Every row of inteng\'s has its place in the made table:');
{
	const read = tool.readMenus(goodBytes, tool.kMenusSha256);
	const made = tool.build(read, tool.readStatus(statusBytes, read), tool.readBuilt(builtBytes, tool.kBuiltSha256));
	let rows = 0;
	let blanks = 0;
	const wrong = [];
	let blankItems = 0;

	read.tables.forEach((table, ti) => {
		const screenAt = ti;   // the first 16 screens are the 16 tables, in order
		const screen = made[screenAt];
		let menuAt = -1;
		const menus = [];

		table.records.forEach((record, r) => {
			if (record.kind === 0) {
				menuAt++;
				menus.push([]);
				return;
			}

			rows++;
			blanks += record.words === '' ? 1 : 0;
			menus[menuAt].push((screenAt + 1) * 0x10000 + r);
		});

		menus.forEach((wanted, mi) => {
			const ours = screen && screen.menus[mi] ? screen.menus[mi].items.filter((item) => item.action >= (screenAt + 1) * 0x10000 && item.action < (screenAt + 1) * 0x10000 + table.records.length) : [];
			const same = ours.length === wanted.length && ours.every((item, k) => item.action === wanted[k]);

			if (wanted.length > 0 && !same) {
				wrong.push(`table ${ti} menu ${mi} (${wanted.length} records, ${ours.length} made)`);
			}

			blankItems += ours.filter((item) => item.blank === true).length;
		});
	});

	check(wrong.length === 0, `every one of the ${rows} rows of inteng's tables (${blanks} of them blank) is in the made table, in the records' order${wrong.length ? ': not so for ' + wrong.join(', ') : ''}`);
	check(blanks === 1 && blankItems === 1, `the blank record is one, and the made table has one blank row (${blankItems})`);
}

console.log('The C++ written can\'t be broken out of:');
check(tool.cpp('a"b') === '"a\\"b"', 'a double quote is escaped');
check(tool.cpp('a\\b') === '"a\\\\b"', 'a backslash is escaped');
check(tool.cpp('a??=b') === '"a\\?\\?=b"', 'every "?" is written "\\?", so no trigraph can form');

console.log(failed ? `SOME CHECKS FAILED: ${failed}` : 'All checks passed');
process.exit(failed ? 1 : 0);
