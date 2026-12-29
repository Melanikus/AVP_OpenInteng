// check-scenario-inputs.js: the scenarios' OUTSIDE INPUTS (issue #203). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: many scenario files open levels (and read folders) that are kept OUTSIDE this repository, in a folder of their own and in the game's folder. A clean-up once removed nine of
// them and the scenarios could not run until they were found again, because nothing said which files they were or how to make them again. tests/scenario-inputs.txt is the list (one row
// for each outside file or folder: what it is, its SHA-256, where it comes from); this script reads it and the scenario files.
//
// WHAT IT DOES (never downloads anything, never writes outside the folder a row names):
//   node tools/check-scenario-inputs.js rows    --inputs-root <folder> --game-root <folder>
//       THE CHECK THAT EVERY OUTSIDE FILE A SCENARIO NAMES HAS A ROW. Reads tests/scenarios/*.txt as HOSTILE TEXT (nothing in them is opened or run) and fails, in words, for every path
//       a scenario names that no row lists, that has a ".." in it, or that is in neither root. It needs no game data and no inputs folder: only the text, so it runs anywhere.
//       WHAT IT READS: every *.txt and *.sh scenario in the folder. A thing it cannot read is a REFUSAL in words and counted, never a skip: a line over 20,000 letters, a network path (\\server\share, //server/share),
//       a word with ..\ or ../ in it, a scenario file with an odd name, a link or over 2 MiB. A *.sh scenario names its inputs in the defaults of its *_FROM variables (the game's folder, the program libraries
//       it copies in and RUNS): those are read too (ShellPathsNamedIn). NOT READ, SO NOT CHECKED: every other default in a *.sh scenario: PLUGIN_MAPS (acceptance-plugin-map.sh: maps from the AvP-blender
//       folder, which is in neither root) and PLUGIN_MAP_KEEP, HARNESS and DRIVE (programs), the *_WORK folders (written, not read), and acceptance-track-editing.sh's runner, lane and proofs paths. Issue #203 stays open for them. CI runs "rows" (checks.yml); "files" and "restore" need the real folders, so they are a by-hand check on the machine that holds them.
//   node tools/check-scenario-inputs.js files   --inputs-root <folder> --game-root <folder>
//       THE CHECK OF THE FILES THEMSELVES: every row's file (or folder) is there and its SHA-256 is the one in the list. A file whose hash differs is REFUSED, in words. A path that is a
//       link, a device or a name Windows reads as one is refused before anything is read.
//   node tools/check-scenario-inputs.js restore --inputs-root <folder> --game-root <folder>
//       PUTS BACK what is missing, from the sources a row names (copy-from), only a source whose hash is the row's, never over a file that is there.
//   node tools/check-scenario-inputs.js hash <file or folder>
//       prints the hash a row takes (sha256 of a file; tree-sha256 of a folder), to write a new row.
// Options: --list <file> (default tests/scenario-inputs.txt), --scenarios <folder> (default tests/scenarios). Gives back 0 when all is well, 1 when something was refused, 2 for a misuse.
//
// THE ROOTS are given at run time (the list holds no private path): "inputs" is the one folder the outside inputs are kept in, "game" is the game's folder. A scenario names a file by its full
// path; the root's path is cut off it and what is left is the row's name: inputs:<path under the inputs folder> or game:<path under the game's folder>.
// A TREE HASH (a folder row) is the SHA-256 of one text: a line "<sha256 of a file>  <its size>  <its path under the folder, with />" for every file, sorted by that path, each line ending in LF.
// WHAT IS NOT AN INPUT: a *.exe a scenario names (a checker or maker program built from this source tree before a run), a path with a {placeholder} after it (made for each run), and a
// path the list names as "absent" (a folder the scenario means NOT to be there). Everything else a scenario names by a full path is read, so it has a row.
'use strict';
const fs = require('fs');
const path = require('path');
const crypto = require('crypto');

const kMostListBytes = 4 * 1024 * 1024;
const kMostRows = 5000;
const kMostScenarioBytes = 2 * 1024 * 1024;
const kMostLineChars = 20000;
const kMostFilesInTree = 20000;
const kMostBytesInTree = 4 * 1024 * 1024 * 1024;
const kMostDepth = 32;
const kKinds = ['release-file', 'saved-by-editor', 'copy', 'made', 'remade', 'install', 'kept', 'pack', 'pc-only'];
const kKeys = ['input', 'what', 'kind', 'sha256', 'tree-sha256', 'from', 'copy-from', 'remade', 'used-by', 'absent', 'why', 'maker', 'reason'];

// THE TWO CEILINGS (A2 of the inputs' tooling). Each is a number a review sees: raising one is a line in this file, never a quiet change of a scene or of the list.
//  kMostAbsolutePaths: how many absolute paths (a drive letter and a folder) the scenarios and the shell scenarios name, counted by this tool on the day the rule landed. One more fails "rows". Every folder
//    that is moved to {datadir}, {inputs}, {pack} or pc-only:<n> lowers it in the same commit by what it took out; at 0 the refusal is whole, and --inputs-root goes.
//  kMostPcOnlyRows: how many rows of kind pc-only the list may hold (an input only one PC has, named by a number, never by a path or a name). One more fails every command; each row that goes lowers it.
const kMostAbsolutePaths = 629;
const kMostPcOnlyRows = 46;
const kSafeSegment = /^[A-Za-z0-9._()+ -]+$/;
const kDeviceName = /^(con|prn|aux|nul|com[0-9]|lpt[0-9]|conin\$|conout\$|clock\$)(\..*)?$/i;

// text for a screen: anything that is not a plain character is shown as ?, so a name in a hostile file cannot move the cursor or change the colour
function Plain(text) {
	return String(text).replace(/[^\x20-\x7e]/g, '?').slice(0, 300);
}

function Same(a, b) {
	return a.toLowerCase() === b.toLowerCase();
}

// ---- THE PATHS GIVEN ON THE COMMAND LINE ARE INPUT (Tao 3) -----------------------------------------------------------------------------------------------------------------------------
// --inputs-root, --game-root, --list, --scenarios and the path of "hash" are checked before any use: CheckedPath refuses an empty or very long one, a control character (a NUL too), a path that is
// not absolute (a drive and a folder, or a path from /; a relative path and a network path \\server are refused), a ".." or "." part, a device name, and (when it must be there) one that is not there,
// is a link (the path itself is looked at WITHOUT following a link) or is not the kind of thing asked for (a plain folder, a plain file). Every path the program then opens, reads or lists goes
// through Guard, which takes only a path inside one of the checked ones; anything else stops the program (exit 2), so no path made from a part of the command line leaves its folder.
const kMostPathChars = 4096;
const checkedPaths = [];   // lower-case, with / and no end slash

function NormalPath(text) {
	const plain = String(text).replace(/\\/g, '/').replace(/[/]+$/, '');

	return /^[A-Za-z]:$/.test(plain) ? plain + '/' : plain;
}

// { path } (the path in one form, with /) or { why } (words for what is wrong with it); kind 'folder', 'file' or 'either'
function CheckedPath(value, kind, mustExist) {
	if (typeof value !== 'string' || value === '') {
		return { why: 'is empty' };
	}

	if (value.length > kMostPathChars) {
		return { why: 'is longer than ' + kMostPathChars + ' letters' };
	}

	if (/[\x00-\x1f\x7f]/.test(value)) {
		return { why: 'has a control character in it (a NUL too)' };
	}

	if (!/^([A-Za-z]:[\\/]|[\\/](?![\\/]))/.test(value)) {
		return { why: 'is not an absolute path (a drive and a folder, or a path from /): a relative path and a network path are refused' };
	}

	const parts = value.split(/[\\/]/);

	if (parts.includes('..') || parts.includes('.')) {
		return { why: 'has a "." or ".." part in it' };
	}

	if (parts.some((part, i) => (i > 0 || !/^[A-Za-z]:$/.test(part)) && kDeviceName.test(part))) {
		return { why: 'has a part that Windows reads as a device' };
	}

	const plain = NormalPath(value);

	if (mustExist) {
		let s;

		try {
			s = fs.lstatSync(plain);
		} catch (e) {
			return { why: 'is not there' };
		}

		if (s.isSymbolicLink()) {
			return { why: 'is a link, which is never followed' };
		}

		if (kind === 'folder' && !s.isDirectory()) {
			return { why: 'is not a plain folder' };
		}

		if (kind === 'file' && !s.isFile()) {
			return { why: 'is not a plain file' };
		}

		if (kind === 'either' && !s.isDirectory() && !s.isFile()) {
			return { why: 'is neither a plain file nor a plain folder' };
		}
	}

	return { path: plain };
}

function Trust(plainPath) {
	checkedPaths.push(plainPath.toLowerCase());
}

function Inside(candidate) {
	try {
		Guard(candidate);
		return true;
	} catch (e) {
		return false;
	}
}

// the path itself when it is one of the checked ones or inside one (never through a "..", never a NUL), else the program stops: nothing is opened that a checked path does not hold
function Guard(candidate) {
	const plain = NormalPath(candidate);
	// compared in lower case because every path that reaches here is a checked folder's text followed by names from a row (SplitName takes letters, digits and . _ ( ) + - and space only) or from a listing of
	// that folder (WalkTree, CopyTree: a name from a listing holds no separator, and ".." is refused)
	const low = plain.toLowerCase();

	if (plain.includes('\0') || plain.split('/').includes('..') || !checkedPaths.some((root) => low === root || low.startsWith(root.endsWith('/') ? root : root + '/'))) {
		throw new Error('a path outside the checked folders was asked for: ' + Plain(candidate));
	}

	return plain;
}

// ---- THE LIST --------------------------------------------------------------------------------------------------------------------------------------------------------------------------

// A row's name "inputs:a/b", "game:a/b", "pack:a/b" (or "pack:" alone, the community pack's zip) or "pc-only:<n>" taken apart, or null and why
function SplitName(name) {
	const pc = /^pc-only:([1-9][0-9]{0,5})$/.exec(name);

	if (pc) {
		return { root: 'pc-only', rel: pc[1] };
	}

	const m = /^(inputs|game|pack):(.*)$/.exec(name);

	if (!m || (m[2] === '' && m[1] !== 'pack')) {
		return { why: 'a name is inputs:<path>, game:<path>, pack:<path> (pack: alone is the pack\'s zip) or pc-only:<n> (a whole number from 1, never a path or a name)' };
	}

	if (m[2] === '') {
		return { root: 'pack', rel: '', zip: true };
	}

	const parts = m[2].split('/');

	for (const part of parts) {
		if (part === '' || part === '.' || part === '..') {
			return { why: 'no empty, "." or ".." part in a path' };
		}

		if (!kSafeSegment.test(part) || /[. ]$/.test(part) || kDeviceName.test(part)) {
			return { why: 'the part "' + Plain(part) + '" has a character, an end or a name the list does not take' };
		}
	}

	return { root: m[1], rel: parts.join('/') };
}

// A MAKER ROW'S WORDS (kind made, "maker:"): the tool and its words, run from the repository by tools/make-inputs.js. They are HOSTILE TEXT, so they are narrow: "node", a script of tools/ or tests/ (.js, no
// ".."), then words of plain letters, digits and . _ - / : = , +, where a word may start with the one placeholder {inputs} (the inputs root); no quote, no space inside a word, no ; & | < > $ ` or backslash, no
// drive path. They are cut at single spaces and handed to the program as separate words (never to a shell). { argv } or { why }.
function MakerWords(text) {
	if (typeof text !== 'string' || text.length === 0 || text.length > 500) {
		return { why: 'is empty or longer than 500 letters' };
	}

	const words = text.split(' ');

	if (words[0] !== 'node') {
		return { why: 'does not start with "node" (the tool is run by node: "node tools/<script>.js <words>")' };
	}

	if (words.length < 2 || !/^(tools|tests)\/[A-Za-z0-9._-]+(\/[A-Za-z0-9._-]+)*\.js$/.test(words[1]) || words[1].split('/').includes('..') || words[1].split('/').includes('.')) {
		return { why: 'has to name a .js script under tools/ or tests/ after "node" (no ".." part)' };
	}

	for (const word of words.slice(2)) {
		const plain = word.replace(/^\{inputs\}/, '');

		if (word === '' || !/^[A-Za-z0-9._\/:=,+-]*$/.test(plain) || /^[A-Za-z]:/.test(plain) || plain.split('/').includes('..')) {
			return { why: 'has a word it does not take (' + Plain(word) + '): words are letters, digits and . _ - / : = , + , one {inputs} at the start of a word, no drive path, no ".."' };
		}
	}

	return { argv: words.slice(1) };
}

// the list's text taken apart: { rows, absent, errors }. The text is hostile: bounded, and every field checked.
function ParseList(text) {
	const result = { rows: [], absent: [], errors: [] };

	if (text.length > kMostListBytes) {
		result.errors.push('the list is bigger than ' + kMostListBytes + ' bytes');
		return result;
	}

	const blocks = text.replace(/\r/g, '').split('\n\n');
	const seen = new Set();

	for (const block of blocks) {
		const lines = block.split('\n').filter((line) => line.trim() !== '' && !line.startsWith('#'));

		if (lines.length === 0) {
			continue;
		}

		const one = { copyFrom: [] };
		let bad = false;

		for (const line of lines) {
			const m = /^([a-z0-9-]+): ?(.*)$/.exec(line);

			if (!m || line.length > kMostLineChars) {
				result.errors.push('a line of the list is not "key: value": "' + Plain(line) + '"');
				bad = true;
				continue;
			}

			if (!kKeys.includes(m[1])) {
				result.errors.push('the key "' + m[1] + '" is not one of ' + kKeys.join(', '));
				bad = true;
				continue;
			}

			if (m[1] === 'copy-from') {
				one.copyFrom.push(m[2]);
			} else if (one[m[1]] !== undefined) {
				result.errors.push('the key "' + m[1] + '" is twice in one row ("' + Plain(lines[0]) + '")');
				bad = true;
			} else {
				one[m[1]] = m[2];
			}
		}

		if (bad) {
			continue;
		}

		if (one.absent !== undefined) {
			if (!one.why) {
				result.errors.push('the absent path "' + Plain(one.absent) + '" has no "why:"');
			} else if (!/^[A-Za-z]:(\/[A-Za-z0-9._ ()+-]+)+$/.test(one.absent) || one.absent.split('/').includes('..')) {
				result.errors.push('the absent path "' + Plain(one.absent) + '" is not a drive and names (no "..")');
			} else {
				result.absent.push({ path: one.absent, why: one.why });
			}

			continue;
		}

		const label = 'row "' + Plain(one.input || lines[0]) + '"';
		const split = SplitName(one.input || '');

		if (!split.root) {
			result.errors.push(label + ': ' + split.why);
			continue;
		}

		one.root = split.root;
		one.rel = split.rel;

		if (seen.has(one.input.toLowerCase())) {
			result.errors.push(label + ' is in the list twice (names are compared without regard to upper and lower case)');
			continue;
		}

		seen.add(one.input.toLowerCase());

		if (!one.what || !one.from) {
			result.errors.push(label + ' has no "what:" or no "from:" (what it is, and how it is made or where it comes from)');
		}

		if (!kKinds.includes(one.kind)) {
			result.errors.push(label + ': kind is one of ' + kKinds.join(', '));
		}

		// a pc-only row may give a hash (files checks it where the PC's map has the path) or none; every other row has exactly one
		if (one.kind === 'pc-only' ? (one.sha256 !== undefined && one['tree-sha256'] !== undefined) : ((one.sha256 === undefined) === (one['tree-sha256'] === undefined))) {
			result.errors.push(label + (one.kind === 'pc-only' ? ' has both sha256 and tree-sha256: at most one' : ' has to have exactly one of sha256 (a file) and tree-sha256 (a folder)'));
		}

		const hash = one.sha256 !== undefined ? one.sha256 : one['tree-sha256'];

		if (hash !== undefined && !/^[0-9a-f]{64}$/.test(hash)) {
			result.errors.push(label + ': a hash is 64 small hex digits');
		}

		if (one.kind === 'remade' && !one.remade) {
			result.errors.push(label + ' is a remake and has no "remade:" (how it was made again)');
		}

		for (const source of one.copyFrom) {
			const s = SplitName(source);

			if (!s.root) {
				result.errors.push(label + ': copy-from "' + Plain(source) + '": ' + s.why);
			}
		}

		// THE NEW KINDS AND FIELDS (A1). A name and a kind go together: a pack:<path> row is of kind pack, a pc-only:<n> row of kind pc-only, and no other row is either.
		if ((one.kind === 'pack') !== (one.root === 'pack')) {
			result.errors.push(label + ': kind pack goes with a pack:<path> name (pack: alone is the pack\'s zip), and only with that');
		}

		if ((one.kind === 'pc-only') !== (one.root === 'pc-only')) {
			result.errors.push(label + ': a pc-only:<n> name goes with kind pc-only, and only with that');
		}

		if (one.reason !== undefined && one.kind !== 'pc-only') {
			result.errors.push(label + ': a "reason:" is for a pc-only row only');
		}

		if (one.kind === 'pc-only' && !one.reason) {
			result.errors.push(label + ' is a pc-only row and has no "reason:" (why no maker can make it from stock or the pack, and what would let it go)');
		}

		if (one.maker !== undefined) {
			if (one.kind !== 'made') {
				result.errors.push(label + ': a "maker:" is for a row of kind made only');
			} else {
				const words = MakerWords(one.maker);

				if (words.why) {
					result.errors.push(label + ': the maker ' + words.why);
				}
			}
		}

		if (one.kind === 'pack' && one.sha256 === undefined) {
			result.errors.push(label + ' is a pack row and has no sha256 (the pack\'s file, or its zip)');
		}

		// A PACK ROW AND A PC-ONLY ROW HOLD NO PATH OF THIS PC. A pack row's fields may not hold a drive path or a backslash; a pc-only row's fields (and copy-from) hold no path at all, no "/" and no "\\":
		// its name is a number, so that neither a folder nor a person's name is in the repository.
		if (one.kind === 'pack' || one.kind === 'pc-only') {
			for (const key of Object.keys(one)) {
				if (!kKeys.includes(key) || key === 'input' || key === 'copyFrom') {
					continue;
				}

				const value = String(one[key]);
				const thisPc = /[A-Za-z]:[\\/]|\\/.test(value);
				const anySlash = /[\\/]/.test(value);

				if (thisPc || (one.kind === 'pc-only' && anySlash)) {
					result.errors.push(label + ' has a path in the field "' + key + '": a ' + one.kind + ' row ' + (one.kind === 'pc-only' ? 'holds no path at all' : 'holds no path of this PC'));
				}
			}

			for (const source of one.copyFrom) {
				if (one.kind === 'pc-only' || /[A-Za-z]:[\\/]|\\/.test(source)) {
					result.errors.push(label + ' has a path in a copy-from: a ' + one.kind + ' row ' + (one.kind === 'pc-only' ? 'copies from nothing' : 'holds no path of this PC'));
				}
			}
		}

		one.isTree = one['tree-sha256'] !== undefined;
		one.hash = hash;
		result.rows.push(one);
	}

	if (result.rows.length > kMostRows) {
		result.errors.push('more than ' + kMostRows + ' rows');
	}

	const pcOnlyRows = result.rows.filter((row) => row.kind === 'pc-only').length;

	if (pcOnlyRows > kMostPcOnlyRows) {
		result.errors.push(pcOnlyRows + ' pc-only rows is over the ceiling of ' + kMostPcOnlyRows + ' (kMostPcOnlyRows in this tool): a row that goes lowers the ceiling, a row that comes is a change a review sees');
	}

	return result;
}

// ---- WHAT THE SCENARIOS NAME -----------------------------------------------------------------------------------------------------------------------------------------------------

// every full path a scenario file names, as { path, line }: from a quoted text, from a word, and from the value of a "#ini Key=value" line. The text is hostile and is never opened.
// A THING IT CANNOT READ IS A REFUSAL, NEVER A SKIP: it gives back { refuse: <words>, line } for a line longer than kMostLineChars, for a network path (\\server\share or //server/share: the
// editor opens those, and no root can place them), and for any word with ..\ or ../ in it (a relative path goes up a folder: no root can place it). A comment line (# but not #ini) is not read.
function PathsNamedIn(text) {
	const found = [];
	const lines = text.replace(/\r/g, '').split('\n');

	for (let n = 0; n < lines.length; n++) {
		let line = lines[n].trim();

		if (line === '') {
			continue;
		}

		if (line.startsWith('#') && !/^#ini[ -]/.test(line)) {
			continue;
		}

		if (line.length > kMostLineChars) {
			found.push({ refuse: 'the line is longer than ' + kMostLineChars + ' letters: it is not read, so it is refused', line: n + 1 });
			continue;
		}

		// THE NETWORK CHECK READS THE .txt SCENARIOS ONLY (the *.sh scenarios are read by ShellPathsNamedIn, which refuses by its own rules).
		// Two or more separators of either kind (\\ // \/ /\) that can START a network path: at the start of the line or after any character that is not a letter, a digit or one of _ [ ] \ / : . -
		// (so after a space, a quote, a comma, a semicolon, = or ( it does start one; "https://", "C:\\" and "C://" are the drive or a URL; a letter before it is the middle of a word,
		// and a [\\/] in a regular expression of an inline script is not a path). Windows reads the mixed pairs as a network path too (\/server/share is \\server\share). A "file:" address is refused too.
		if (/(^|[^A-Za-z0-9_[\]\\/:.-])(\\\\|\/\/)/.test(line) || /(^|[^A-Za-z0-9_[\]\\/:.-])[\\/]{2,}[A-Za-z0-9_.$-]+[\\/]/.test(line) || /(^|[^A-Za-z0-9_])file:[\\/]/i.test(line)) {
			found.push({ refuse: 'has \\\\ or // (or a mix of them, or "file:/") where a network path (\\\\server\\share, //server/share) could start: the editor opens those and no root places them, so it is refused', line: n + 1 });
		}

		if (/(^|[^A-Za-z0-9.])\.\.[\\/]/.test(line)) {
			found.push({ refuse: 'has a word with ..\\ or ../ in it (a relative path that goes up a folder): no root places it, so it is refused', line: n + 1 });
		}

		// THE PLACEHOLDERS A SCENE NAMES AN INPUT BY (A2): {datadir}/<path> (the game's data copy), {inputs}/<path>, {pack}/<path> and pc-only:<n>. A backslash after the placeholder is the same (cmd's own copy
		// needs it); a path with another { in it, or none after the placeholder, is made for each run and is no input. A quoted path keeps its spaces.
		const holders = (words) => {
			for (const m of words.matchAll(/"\{(datadir|inputs|pack)\}[\\/]([^"]*)"/g)) {
				const rel = m[2].replace(/\\/g, '/').replace(/[/]+$/, '');

				if (rel !== '' && !rel.includes('{') && !/[*?]/.test(rel)) {
					found.push({ placeholder: m[1], rel, line: n + 1 });
				}
			}

			const bare = words.replace(/"[^"]*"/g, ' ');

			for (const m of bare.matchAll(/(^|[\s"'=(,;|<>])\{(datadir|inputs|pack)\}[\\/]([^\s"'|<>,;)]*)/g)) {
				const rel = m[3].replace(/\\/g, '/').replace(/[/]+$/, '');

				if (rel !== '' && !rel.includes('{') && !/[*?]/.test(rel)) {
					found.push({ placeholder: m[2], rel, line: n + 1 });
				}
			}

			for (const m of bare.matchAll(/(^|[\s"'=(,;|<>])pc-only:([0-9]+)(?![A-Za-z0-9_.\\/-])/g)) {
				found.push({ pcOnly: m[2], line: n + 1 });
			}
		};

		holders(line);

		const add = (raw, followedBy) => {
			if (followedBy === '{' || raw.includes('{')) {
				return;   // made for each run
			}

			found.push({ path: raw.replace(/\\/g, '/').replace(/[/]+$/, '').replace(/[,;)]+$/, ''), line: n + 1 });
		};

		if (/^#ini[ -]/.test(line)) {
			const value = line.split('=').slice(1).join('=').trim();

			if (/^[A-Za-z]:[\\/]/.test(value)) {
				add(value, '');
			}

			continue;
		}

		for (const m of line.matchAll(/"([A-Za-z]:[\\/][^"]*)"/g)) {
			add(m[1], '');
		}

		line = line.replace(/"[^"]*"/g, ' ');

		for (const m of line.matchAll(/[A-Za-z]:[\\/][^\s"'|<>]*/g)) {
			add(m[0], line[m.index + m[0].length]);
		}
	}

	return found;
}

// THE SHELL SCENARIOS (*.sh): they copy in and RUN files (the game's folders, the program libraries) from the folders that the defaults of their *_FROM variables name:
//   X=/c/Users/.../AvP-builds-excluded     from="${GAME_FROM:-$X/AvP-play-release}"     dlls="${DLLS_FROM:-$X/libs-31c9b73c/bin}"
// Only that form is read: X's one plain assignment, and each ${NAME_FROM:-default} with $X or ${X} and plain letters in it. A default built any other way is a refusal, never a skip.
// The /c/ spelling is the drive C: (as MSYS writes it). Nothing is run.
function ShellPathsNamedIn(text) {
	const found = [];
	// a line that ends in a backslash goes on in the next one, as the shell reads it: they are joined, and the number printed is the PHYSICAL line the joined line began on (the lines after it
	// keep their own numbers). A comment line is not continued (bash does not continue one): a "# ... C:\" line leaves the next line a line of its own
	const lines = [];
	const at = [];
	const physical = text.replace(/\r/g, '').split('\n');

	for (let p = 0; p < physical.length; p++) {
		let joined = physical[p];
		const began = p + 1;

		while (!joined.trim().startsWith('#') && /(^|[^\\])(\\\\)*\\$/.test(joined) && p + 1 < physical.length) {
			joined = joined.replace(/\\$/, '') + physical[++p];
		}

		lines.push(joined);
		at.push(began);
	}

	let x = null;

	for (let n = 0; n < lines.length; n++) {
		const line = lines[n].trim();

		if (line === '' || line.startsWith('#')) {
			continue;
		}

		if (line.length > kMostLineChars) {
			found.push({ refuse: 'the line is longer than ' + kMostLineChars + ' letters: it is not read, so it is refused', line: at[n] });
			continue;
		}

		// X's value is the one plain "X=<path>" line and no other: a second line that sets X in any way (X=, X+=, export / readonly / declare / typeset / local X, also after a ; & | or ( on a line)
		// would change where a default points, so it is a refusal, never a skip
		const assign = /^X=([^\s"'$`;|&<>()]+)$/.exec(line);

		if (assign && x === null) {
			x = assign[1];
			continue;
		}

		if (/(^|[\s;&|(])X\+?=/.test(line) || /(^|[\s;&|(])(export|readonly|declare|typeset|local)\s+(-[A-Za-z]+\s+)*X(\+?=|\s|;|$)/.test(line)) {
			found.push({ refuse: 'sets X again (or sets it in a form this check does not read): X would not be the folder it was first given, so it is refused', line: at[n] });
			continue;
		}

		// THE ALLOWLIST BEHIND THE LIST ABOVE: after the one plain X= line, X may appear only as $X or ${X}. Any other X on a line (a bare word: eval "X=..", bash -c, read X, printf -v X, for X in,
		// X[0]=, unset X, getopts, mapfile, a backtick, ...; or ${X:=...} and the like) is a form this check does not read, so it is refused. Another script read in (source, .) is refused too.
		const rest = line.replace(/\$\{X\}/g, '').replace(/\$X(?![A-Za-z0-9_])/g, '');

		if (/(?<![A-Za-z0-9_$])X(?![A-Za-z0-9_])/.test(rest) || /\$\{X/.test(rest)) {
			found.push({ refuse: 'uses X in a form this check does not read (only $X and ${X} are read, after the one plain X= line): it is refused', line: at[n] });
			continue;
		}

		// ANOTHER SCRIPT OR TEXT READ IN, ANYWHERE ON A LINE (after then, do, { , a variable's assignment, command, builtin ...): the WORDS eval and source, and a standalone . in the place of a command (a dot that is a word
		// of its own, as in ". ./other.sh", also written \. or "." or '.', at the start of a line or after ; & | ( ) { then do else time command or a variable's assignment, or after a case pattern's ); "find ." is an argument and is not refused). They can set X in a file or a string this check does not read. "bash ./other.sh" runs a CHILD, which cannot change this script's X: it is not refused, and what
		// that other script reads is not read here either (its inputs are not checked). THIS IS A TRIPWIRE FOR MISTAKES, NOT A SANDBOX: a command name built at run time (s=sour; "${s}ce" f) cannot be caught by reading text, and nothing here can stop a script
		// that means to hide where it reads from; the shell scenarios are the repository's own and are reviewed, and this check makes the ordinary ways of changing X or reading a file in a refusal.
		if (/(^|[^A-Za-z0-9_$./-])(eval|source)(?![A-Za-z0-9_-])/.test(line) || /(^|[;&|(){`!]|\b(?:then|do|else|elif|if|while|until|command|builtin)|\btime(?:\s+-\w+)*|(?<![\w-])[0-9]*[<>]+\S+|(?<![\w-])[A-Za-z_]\w*=\S*)\s*(?:\\\.|"\."|'\.'|\.)(?=\s|$|;|\))/.test(line)) {
			found.push({ refuse: 'reads another script or text in (eval, source or a standalone .), which this check does not read: it is refused', line: at[n] });
			continue;
		}

		for (const m of line.matchAll(/\$\{([A-Z][A-Z0-9_]*_FROM):-([^}]*)\}/g)) {
			let value = m[2];

			if (/\$\{?X\}?/.test(value)) {
				if (x === null) {
					found.push({ refuse: 'the default of ' + m[1] + ' names $X and the script has no plain X= line before it: not read, so it is refused', line: at[n] });
					continue;
				}

				value = value.replace(/\$\{X\}|\$X/g, x);
			}

			if (/[$`"';|&<>()*?]/.test(value) || value.includes('..') || !/^(\/[A-Za-z]\/|[A-Za-z]:\/)/.test(value)) {
				found.push({ refuse: 'the default of ' + m[1] + ' is not a plain drive path that this check can read: it is refused', line: at[n] });
				continue;
			}

			found.push({ path: value.replace(/^\/([A-Za-z])\//, (all, d) => d.toUpperCase() + ':/').replace(/[/]+$/, ''), line: at[n] });
		}
	}

	return found;
}

// a path a scenario names, taken against the roots: { name } (a row's name), { skip: why }, or { refuse: words }
function Classify(scenarioPath, roots, absent) {
	const p = scenarioPath;

	if (p.split('/').includes('..')) {
		return { refuse: 'has ".." in it' };
	}

	for (const a of absent) {
		if (Same(a.path, p)) {
			return { skip: 'absent on purpose' };
		}
	}

	if (/\.exe$/i.test(p)) {
		return { skip: 'a program' };
	}

	for (const root of ['inputs', 'game']) {
		const prefix = roots[root].replace(/\\/g, '/').replace(/[/]+$/, '') + '/';

		if (p.length > prefix.length && p.slice(0, prefix.length).toLowerCase() === prefix.toLowerCase()) {
			const name = root + ':' + p.slice(prefix.length);
			const split = SplitName(name);

			return split.root ? { name } : { refuse: split.why };
		}
	}

	return { refuse: 'is in neither the inputs folder nor the game\'s folder: every outside input is kept in one of them' };
}

// the check of the scenarios against the list: gives back the lines to print (each a refusal), and the rows no scenario names
function CheckRows(list, scenarioFiles, roots) {
	const refusals = [];
	const have = new Map();
	const named = new Set();
	const datadirNoRow = new Set();
	let absolute = 0;

	for (const row of list.rows) {
		have.set(row.input.toLowerCase(), row);
	}

	for (const file of scenarioFiles) {
		const refusedHere = new Set();

		for (const hit of file.sh ? ShellPathsNamedIn(file.text) : PathsNamedIn(file.text)) {
			if (hit.refuse) {
				refusals.push(file.name + ':' + hit.line + ': ' + hit.refuse);
				continue;
			}

			// THE PLACEHOLDERS (A2): {inputs}, {pack} and pc-only:<n> always need their row; {datadir} is a row when there is one ("game:<path>") and is only counted when there is none (a file a scene writes
			// into the data copy is no input), and a {datadir} path whose row is made, remade or pc-only is refused: a made file lives under {inputs}
			if (hit.placeholder || hit.pcOnly !== undefined) {
				let name;

				if (hit.pcOnly !== undefined) {
					name = 'pc-only:' + hit.pcOnly;
				} else {
					name = { datadir: 'game:', inputs: 'inputs:', pack: 'pack:' }[hit.placeholder] + hit.rel;
				}

				const split = SplitName(name);
				const shown = hit.pcOnly !== undefined ? 'pc-only:' + Plain(hit.pcOnly) : '{' + hit.placeholder + '}/' + Plain(hit.rel);
				const key = name.toLowerCase();

				if (!split.root) {
					if (!refusedHere.has(key)) {
						refusedHere.add(key);
						refusals.push(file.name + ':' + hit.line + ': the path "' + shown + '" ' + split.why);
					}

					continue;
				}

				const row = have.get(key);

				if (hit.placeholder === 'datadir') {
					if (!row) {
						datadirNoRow.add(key);
						continue;
					}

					if (row.kind === 'made' || row.kind === 'remade') {
						if (!refusedHere.has(key)) {
							refusedHere.add(key);
							refusals.push(file.name + ':' + hit.line + ': {datadir}/' + Plain(hit.rel) + ' names ' + Plain(name) + ', a row of kind ' + row.kind + ': a made file lives under {inputs}, never in the data copy');
						}

						continue;
					}

					named.add(key);
					continue;
				}

				named.add(key);

				if (!row && !refusedHere.has(key)) {
					refusedHere.add(key);
					refusals.push(file.name + ':' + hit.line + ': it names ' + Plain(name) + ' and the list has no row for it (tests/scenario-inputs.txt): add one with what it is, its SHA-256 and where it comes from');
				}

				continue;
			}

			absolute++;

			const c = Classify(hit.path, roots, list.absent);

			if (c.skip) {
				continue;
			}

			if (c.refuse) {
				const key = hit.path.toLowerCase();

				if (!refusedHere.has(key)) {
					refusedHere.add(key);
					refusals.push(file.name + ':' + hit.line + ': the path "' + Plain(hit.path) + '" ' + c.refuse);
				}

				continue;
			}

			named.add(c.name.toLowerCase());

			if (!have.has(c.name.toLowerCase())) {
				const key = c.name.toLowerCase();

				if (!refusedHere.has(key)) {
					refusedHere.add(key);
					refusals.push(file.name + ':' + hit.line + ': it names ' + c.name + ' and the list has no row for it (tests/scenario-inputs.txt): add one with what it is, its SHA-256 and where it comes from');
				}
			}
		}
	}

	const unusedRows = list.rows.filter((row) => !named.has(row.input.toLowerCase()));

	// a pc-only row that no scene names any more is refused, not noted: each one is a place in the ceiling, and a row nobody uses holds it for nothing
	for (const row of unusedRows.filter((one) => one.kind === 'pc-only')) {
		refusals.push(row.input + ': a pc-only row no scenario names is unused: delete it (the ceiling kMostPcOnlyRows goes down by one in the same commit)');
	}

	const unused = unusedRows.filter((row) => row.kind !== 'pc-only').map((row) => row.input);

	if (absolute > kMostAbsolutePaths) {
		refusals.push('absolute paths: ' + absolute + ' is over the ceiling of ' + kMostAbsolutePaths + ' (kMostAbsolutePaths in this tool): name an input by {datadir}, {inputs}, {pack} or pc-only:<n>; the ceiling goes down, never up');
	}

	return { refusals, unused, absolute, datadirNoRow: datadirNoRow.size, pcOnlyRows: list.rows.filter((row) => row.kind === 'pc-only').length };
}

// ---- THE FILES -------------------------------------------------------------------------------------------------------------------------------------------------------------------

function HashOfFile(file) {
	const hash = crypto.createHash('sha256');
	const fd = fs.openSync(Guard(file), 'r');
	const buffer = Buffer.alloc(1024 * 1024);

	try {
		for (;;) {
			const n = fs.readSync(fd, buffer, 0, buffer.length, null);

			if (n === 0) {
				break;
			}

			hash.update(buffer.subarray(0, n));
		}
	} finally {
		fs.closeSync(fd);
	}

	return hash.digest('hex');
}

// a folder's files and the tree hash: { tree, files: [[relative, size, full]] } or { refuse: words }. A link, a device or anything that is not a file or a folder is refused.
function WalkTree(folder) {
	const files = [];
	let total = 0;
	const stack = [{ dir: folder, rel: '', depth: 0 }];

	while (stack.length > 0) {
		const here = stack.pop();

		if (here.depth > kMostDepth) {
			return { refuse: 'the folder goes deeper than ' + kMostDepth + ' levels' };
		}

		let names;

		try {
			names = fs.readdirSync(Guard(here.dir));
		} catch (e) {
			return { refuse: 'a folder in it cannot be read (' + Plain(e.code) + ')' };
		}

		for (const name of names) {
			const full = here.dir + '/' + name;
			const rel = here.rel + name;
			let s;

			try {
				s = fs.lstatSync(Guard(full));
			} catch (e) {
				return { refuse: 'an entry in it cannot be read (' + Plain(e.code) + '): ' + Plain(rel) };
			}

			if (s.isSymbolicLink()) {
				return { refuse: 'it holds a link, which is never followed: ' + Plain(rel) };
			}

			if (s.isDirectory()) {
				stack.push({ dir: full, rel: rel + '/', depth: here.depth + 1 });
			} else if (s.isFile()) {
				total += s.size;

				if (files.length >= kMostFilesInTree || total > kMostBytesInTree) {
					return { refuse: 'it holds more than ' + kMostFilesInTree + ' files or ' + kMostBytesInTree + ' bytes' };
				}

				files.push([rel, s.size, full]);
			} else {
				return { refuse: 'it holds something that is neither a file nor a folder: ' + Plain(rel) };
			}
		}
	}

	files.sort((a, b) => (a[0] < b[0] ? -1 : a[0] > b[0] ? 1 : 0));

	let manifest = '';

	for (const [rel, size, full] of files) {
		manifest += HashOfFile(full) + '  ' + size + '  ' + rel + '\n';
	}

	return { tree: crypto.createHash('sha256').update(manifest).digest('hex'), files };
}

// the place a name stands for under the roots, or { refuse }: each part from the root down is looked at WITHOUT following a link, and none may be one
function PlaceOf(name, roots) {
	const split = SplitName(name);

	if (!split.root) {
		return { refuse: split.why };
	}

	let at = roots[split.root].replace(/\\/g, '/').replace(/[/]+$/, '');
	const parts = split.rel.split('/');

	for (let i = 0; i < parts.length; i++) {
		at += '/' + parts[i];

		let s;

		try {
			s = fs.lstatSync(Guard(at));
		} catch (e) {
			// not there: the place is the ROW's whole path, not this part of it. The first part that is missing may be a folder (a clean-up takes whole folders), and restore
			// writes at the place it is given: given the folder's path it wrote the file under the folder's own name, which then failed its check.
			return { missing: true, at: [at].concat(parts.slice(i + 1)).join('/') };
		}

		if (s.isSymbolicLink()) {
			return { refuse: 'a part of its path is a link (' + Plain(parts.slice(0, i + 1).join('/')) + '), which is never followed' };
		}

		if (i < parts.length - 1 && !s.isDirectory()) {
			return { refuse: 'a part of its path is not a folder (' + Plain(parts.slice(0, i + 1).join('/')) + ')' };
		}

		if (i === parts.length - 1) {
			return { at, stat: s };
		}
	}

	return { missing: true, at };
}

// what the hash of a place is: { hash } or { refuse }
function HashOfPlace(place, wantTree) {
	if (wantTree) {
		if (!place.stat.isDirectory()) {
			return { refuse: 'the row is a folder and this is not one' };
		}

		const walked = WalkTree(place.at);

		return walked.refuse ? { refuse: walked.refuse } : { hash: walked.tree };
	}

	if (!place.stat.isFile()) {
		return { refuse: 'the row is a file and this is not one' };
	}

	return { hash: HashOfFile(place.at) };
}

// one row against the disk: a line of words and whether it is good
function CheckRow(row, roots) {
	const place = PlaceOf(row.input, roots);

	if (place.refuse) {
		return { good: false, words: 'REFUSED ' + row.input + ': ' + place.refuse };
	}

	if (place.missing) {
		const sources = row.copyFrom.length > 0 ? ' It can be put back with: restore (from ' + row.copyFrom.map(Plain).join(' or ') + ').' : '';

		return { good: false, words: 'MISSING ' + row.input + ': it is not there. It is: ' + Plain(row.what) + '. It comes from: ' + Plain(row.from) + '.' + sources };
	}

	const got = HashOfPlace(place, row.isTree);

	if (got.refuse) {
		return { good: false, words: 'REFUSED ' + row.input + ': ' + got.refuse };
	}

	if (got.hash !== row.hash) {
		return {
			good: false,
			words: 'REFUSED ' + row.input + ': its ' + (row.isTree ? 'tree-sha256' : 'sha256') + ' is ' + got.hash + ' and the list says ' + row.hash + ': it is not the ' + (row.isTree ? 'folder' : 'file') +
				' the scenarios were written for (' + Plain(row.what) + '; ' + Plain(row.from) + '). Nothing was changed; take the right one back with restore, or make it again as the row says.',
		};
	}

	return { good: true, words: 'ok ' + row.input };
}

// the folder tree copied, verified before and after
function CopyTree(from, to) {
	fs.mkdirSync(Guard(to), { recursive: true });

	for (const name of fs.readdirSync(Guard(from))) {
		const a = from + '/' + name;
		const b = to + '/' + name;

		if (fs.lstatSync(Guard(a)).isDirectory()) {
			CopyTree(a, b);
		} else {
			fs.copyFileSync(Guard(a), Guard(b), fs.constants.COPYFILE_EXCL);
		}
	}
}

// puts back one missing row from the first source whose hash is the row's: { done, words }
function RestoreRow(row, roots) {
	const place = PlaceOf(row.input, roots);

	if (place.refuse) {
		return { done: false, words: 'REFUSED ' + row.input + ': ' + place.refuse };
	}

	if (!place.missing) {
		return { done: false, words: 'left ' + row.input + ': it is there (restore never writes over a file or folder)' };
	}

	for (const source of row.copyFrom) {
		const from = PlaceOf(source, roots);

		if (from.refuse || from.missing) {
			continue;
		}

		const got = HashOfPlace(from, row.isTree);

		if (got.refuse || got.hash !== row.hash) {
			continue;   // not the file the row is: never used
		}

		const split = SplitName(row.input);
		const parent = path.dirname(place.at);

		// the nearest parent folder that is there is looked at without following a link (the ones below it are made new)
		let up = parent;

		while (Inside(up) && !fs.existsSync(up)) {
			up = path.dirname(up);
		}

		if (!Inside(up) || fs.lstatSync(Guard(up)).isSymbolicLink()) {
			return { done: false, words: 'REFUSED ' + row.input + ': the folder it would go in is a link, or is not inside its root' };
		}

		fs.mkdirSync(Guard(parent), { recursive: true });

		if (row.isTree) {
			CopyTree(from.at, place.at);
		} else {
			fs.copyFileSync(Guard(from.at), Guard(place.at), fs.constants.COPYFILE_EXCL);
		}

		const again = CheckRow(row, roots);

		if (!again.good) {
			// what restore has just written is taken out again: a put-back that does not check is not left lying where a scenario would read it
			fs.rmSync(Guard(place.at), { recursive: true, force: true });

			return { done: false, words: 'put back ' + row.input + ' from ' + source + ' but it did not check, so it was taken out again: ' + again.words };
		}

		return { done: true, words: 'put back ' + row.input + ' from ' + source + ' (' + split.rel + ')' };
	}

	return { done: false, words: 'cannot put back ' + row.input + ': ' + (row.copyFrom.length > 0 ? 'no source in copy-from (' + row.copyFrom.map(Plain).join(', ') + ') holds a file with the row\'s hash' : 'the row names no source (copy-from)') + '. It comes from: ' + Plain(row.from) };
}

// ---- THE COMMAND LINE ------------------------------------------------------------------------------------------------------------------------------------------------------------

// The scenario files of a folder: every *.txt and *.sh in it, as { files, refusals }. A file it cannot read is a REFUSAL, in words and counted, never a skip: a name with a letter other than
// letters, digits and . _ -, a link or anything that is not a plain file, a file over kMostScenarioBytes. Other files in the folder (helper programs, folders) are not scenarios and are not looked at.
function ReadScenarios(folder) {
	const files = [];
	const refusals = [];

	for (const name of fs.readdirSync(Guard(folder)).sort()) {
		if (!/\.(txt|sh)$/i.test(name)) {
			continue;
		}

		const sh = /\.sh$/i.test(name);

		if (!/^[A-Za-z0-9._-]+$/.test(name)) {
			refusals.push(Plain(name) + ': the scenario file\'s name has a letter other than letters, digits, . _ -: it is not read, so it is refused');
			continue;
		}

		const full = folder + '/' + name;
		const s = fs.lstatSync(Guard(full));

		if (!s.isFile()) {
			refusals.push(name + ': the scenario file is a link or not a plain file: it is not read, so it is refused');
			continue;
		}

		if (s.size > kMostScenarioBytes) {
			refusals.push(name + ': the scenario file is bigger than ' + kMostScenarioBytes + ' bytes: it is not read, so it is refused');
			continue;
		}

		// between the lstat above and this read a file could be swapped for a link: the scenarios folder is the repository's own checkout and nobody else writes in it while the check runs
		files.push({ name, sh, text: fs.readFileSync(Guard(full), 'latin1') });
	}

	return { files, refusals };
}

function Main(argv) {
	const repo = path.resolve(__dirname, '..');
	const options = { list: repo + '/tests/scenario-inputs.txt', scenarios: repo + '/tests/scenarios' };
	const positional = [];

	for (let i = 0; i < argv.length; i++) {
		if (argv[i] === '--inputs-root' || argv[i] === '--game-root' || argv[i] === '--list' || argv[i] === '--scenarios') {
			if (i + 1 >= argv.length) {
				console.error('check-scenario-inputs: ' + argv[i] + ' needs a value');
				return 2;
			}

			options[argv[i].slice(2).replace(/-([a-z])/g, (m, c) => c.toUpperCase())] = argv[++i];
		} else {
			positional.push(argv[i]);
		}
	}

	const command = positional[0];

	if (command === 'hash' && positional.length === 2) {
		const given = CheckedPath(positional[1], 'either', true);

		if (given.why) {
			console.error('check-scenario-inputs: ' + Plain(positional[1]) + ' ' + given.why);
			return 2;
		}

		Trust(given.path);

		const s = fs.lstatSync(Guard(given.path));
		const got = HashOfPlace({ at: given.path, stat: s }, s.isDirectory());

		console.log(got.refuse ? 'REFUSED: ' + got.refuse : (s.isDirectory() ? 'tree-sha256: ' : 'sha256: ') + got.hash);
		return got.refuse ? 1 : 0;
	}

	if (!['rows', 'files', 'restore'].includes(command) || positional.length !== 1) {
		console.error('usage: node tools/check-scenario-inputs.js rows|files|restore --inputs-root <folder> --game-root <folder> [--list <file>] [--scenarios <folder>]\n       node tools/check-scenario-inputs.js hash <file or folder>');
		return 2;
	}

	if (!options.inputsRoot || !options.gameRoot) {
		console.error('check-scenario-inputs: the roots are given at run time: --inputs-root <the outside inputs folder> --game-root <the game\'s folder>');
		return 2;
	}

	// every path from the command line is checked first (CheckedPath); the roots are looked at on disk only by "files" and "restore", which open them ("rows" reads text and never opens a root)
	const mustLookAtRoots = command !== 'rows';
	const given = { inputsRoot: CheckedPath(options.inputsRoot, 'folder', mustLookAtRoots), gameRoot: CheckedPath(options.gameRoot, 'folder', mustLookAtRoots), list: CheckedPath(options.list, 'file', true), scenarios: CheckedPath(options.scenarios, 'folder', true) };

	for (const [option, flag] of [['inputsRoot', '--inputs-root'], ['gameRoot', '--game-root'], ['list', '--list'], ['scenarios', '--scenarios']]) {
		if (given[option].why) {
			console.error('check-scenario-inputs: ' + flag + ' ' + Plain(options[option]) + ' ' + given[option].why);
			return 2;
		}
	}

	options.inputsRoot = given.inputsRoot.path;
	options.gameRoot = given.gameRoot.path;
	options.list = given.list.path;
	options.scenarios = given.scenarios.path;

	for (const checked of [given.list.path, given.scenarios.path].concat(mustLookAtRoots ? [given.inputsRoot.path, given.gameRoot.path] : [])) {
		Trust(checked);
	}

	const roots = { inputs: options.inputsRoot, game: options.gameRoot };
	let listText;

	try {
		const s = fs.statSync(Guard(options.list));

		if (s.size > kMostListBytes) {
			console.error('check-scenario-inputs: the list is bigger than ' + kMostListBytes + ' bytes');
			return 2;
		}

		listText = fs.readFileSync(Guard(options.list), 'utf8');
	} catch (e) {
		console.error('check-scenario-inputs: the list ' + Plain(options.list) + ' cannot be read');
		return 2;
	}

	const list = ParseList(listText);

	if (list.errors.length > 0) {
		for (const error of list.errors) {
			console.log('LIST ' + error);
		}

		console.log('check-scenario-inputs: the list has ' + list.errors.length + ' faults: fix them first');
		return 1;
	}

	if (command === 'rows') {
		const read = ReadScenarios(options.scenarios);
		const result = CheckRows(list, read.files, roots);

		result.refusals.unshift(...read.refusals);

		for (const line of result.refusals) {
			console.log(line);
		}

		for (const name of result.unused) {
			console.log('note: no scenario names ' + name + ' (a row nobody uses)');
		}

		console.log('absolute paths: ' + result.absolute + ' (at most ' + kMostAbsolutePaths + ')');
		console.log('pc-only rows: ' + result.pcOnlyRows + ' (at most ' + kMostPcOnlyRows + ')');

		if (result.datadirNoRow > 0) {
			console.log(result.datadirNoRow + (result.datadirNoRow === 1 ? ' {datadir} path' : ' {datadir} paths') + ' without a row: scene outputs, or stock files not yet listed');
		}

		console.log('check-scenario-inputs rows: ' + (result.refusals.length === 0 ? 'every outside file a scenario names has a row (' + list.rows.length + ' rows)' : result.refusals.length + ' paths without a row or not allowed: REFUSED'));
		return result.refusals.length === 0 ? 0 : 1;
	}

	let bad = 0;

	if (command === 'files') {
		let badAbsent = 0;

		for (const row of list.rows) {
			const r = CheckRow(row, roots);

			if (!r.good) {
				bad++;   // the rows that are not as the list says
				console.log(r.words);
			}
		}

		for (const a of list.absent) {
			// the list's own words are input too: the path goes through CheckedPath as the command line's do (C:/nul and the like are refused), but is only looked for, never opened
			const absent = CheckedPath(a.path, 'either', false);

			if (absent.why) {
				badAbsent++;
				console.log('REFUSED absent path ' + Plain(a.path) + ': it ' + absent.why);
			} else if (fs.existsSync(absent.path)) {
				badAbsent++;
				console.log('REFUSED ' + a.path + ': it is there and the scenarios mean it NOT to be (' + Plain(a.why) + ')');
			}
		}

		// the rows are counted apart from the absent paths: a refused absent path is no row
		console.log('check-scenario-inputs files: ' + (list.rows.length - bad) + ' of ' + list.rows.length + ' rows are as the list says' + (bad > 0 ? ', ' + bad + ' REFUSED or missing' : '') + (badAbsent > 0 ? ', ' + badAbsent + ' absent path' + (badAbsent === 1 ? '' : 's') + ' REFUSED' : ''));
		return bad === 0 && badAbsent === 0 ? 0 : 1;
	}

	let put = 0;

	for (const row of list.rows) {
		if (CheckRow(row, roots).good) {
			continue;
		}

		const r = RestoreRow(row, roots);

		console.log(r.words);
		put += r.done ? 1 : 0;
		bad += r.done ? 0 : 1;
	}

	console.log('check-scenario-inputs restore: ' + put + ' put back, ' + bad + ' not');
	return bad === 0 ? 0 : 1;
}

module.exports = { kMostAbsolutePaths, kMostPcOnlyRows, MakerWords, ParseList, PathsNamedIn, ShellPathsNamedIn, ReadScenarios, CheckedPath, Trust, Guard, Classify, CheckRows, CheckRow, RestoreRow, HashOfFile, WalkTree, SplitName };

if (require.main === module) {
	try {
		process.exitCode = Main(process.argv.slice(2));
	} catch (e) {
		console.error('check-scenario-inputs: stopped: ' + Plain(e && e.message));
		process.exitCode = 2;
	}
}
