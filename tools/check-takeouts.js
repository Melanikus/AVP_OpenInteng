// check-takeouts.js: EVERY TAKE-OUT CHANGE NAMES TEXT THAT IS IN ITS FILE. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// WHY: a take-out (tests/takeouts/<test>.json) is a change to the source that one of the test's checks must turn red: each row has changes of the form { file, from, to }, and applying one means
// replacing the text "from" in the file. When the source is changed and a row's "from" text is no longer in its file, the take-out cannot be applied and its check is tried by nothing: the row is
// stale. This tool reads the rows as hostile text and says, for every change whose text is not in its file, which row and which file.
//
// Run as: node tools/check-takeouts.js. The root is the folder above this tool's own (the repository it lies in), never a folder the command line names: the command line is not read. It reads
// root/tests/takeouts/*.json and the files they name, and nothing else (no program is started, nothing is written, no other folder is read). The test (check-takeouts-test.js) asks Check(root) of a
// tree of its own. A file is named by a path under the root, with forward slashes: an absolute path, a drive, a backslash or a ".." is REFUSED, in words.
// A file that is not JSON, or has another shape, a file named that is not there or is over 8 MiB, a row with no name or no changes: each is REFUSED in words and counted, never skipped.
// Gives back 0 when every change's text is in its file, 1 when something was refused or is not there.
'use strict';
const fs = require('fs');
const path = require('path');

const mostBytes = 8 * 1024 * 1024;

// a path under the root: forward slashes, no drive, no leading slash, no ".." and no empty part
function PathIsUnderTheRoot(name) {
	if (typeof name !== 'string' || name.length === 0 || name.length > 260) return false;
	if (name.indexOf('\\') >= 0 || name.indexOf(':') >= 0 || name.indexOf('\0') >= 0 || name[0] === '/') return false;
	return name.split('/').every((part) => part.length > 0 && part !== '.' && part !== '..');
}

// Reads every take-out of the tree at root, and says what was not as it should be: { changesRead, refused, said } (or { missing } when the tree has no tests/takeouts)
function Check(root) {
	const folder = path.join(root, 'tests', 'takeouts');
	let changesRead = 0;
	let refused = 0;
	const said = [];

	function Refuse(where, why) {
		refused++;
		said.push(where + ': ' + why);
	}

	function ReadFileText(name) {
		const full = path.join(root, name);
		const known = fs.lstatSync(full, { throwIfNoEntry: false });
		if (!known || !known.isFile()) return null;   // not there, or a link, a folder or a device: not read
		if (known.size > mostBytes) return null;
		return fs.readFileSync(full, 'latin1');
	}

	if (!fs.existsSync(folder)) {
		return { missing: true, folder: folder };
	}

	const texts = new Map();   // each file read once

	for (const name of fs.readdirSync(folder).filter((n) => n.endsWith('.json')).sort()) {
		const where = name;
		let spec;

		try {
			const known = fs.lstatSync(path.join(folder, name));
			if (!known.isFile() || known.size > mostBytes) {
				Refuse(where, 'not a plain file, or over 8 MiB');
				continue;
			}
			spec = JSON.parse(fs.readFileSync(path.join(folder, name), 'utf8'));
		} catch (e) {
			Refuse(where, 'not JSON (' + e.message + ')');
			continue;
		}

		if (!spec || typeof spec !== 'object' || !Array.isArray(spec.rows)) {
			Refuse(where, 'no list of rows');
			continue;
		}

		for (const row of spec.rows) {
			const rowName = row && typeof row.name === 'string' && row.name.length > 0 ? row.name : null;

			if (!rowName) {
				Refuse(where, 'a row with no name');
				continue;
			}

			if (!Array.isArray(row.changes) || row.changes.length === 0) {
				Refuse(where + ' | ' + rowName, 'no changes');
				continue;
			}

			for (const change of row.changes) {
				changesRead++;

				if (!change || typeof change.from !== 'string' || change.from.length === 0 || typeof change.to !== 'string') {
					Refuse(where + ' | ' + rowName, 'a change with no "from" text or no "to" text');
					continue;
				}

				if (!PathIsUnderTheRoot(change.file)) {
					Refuse(where + ' | ' + rowName, 'the file "' + String(change.file).slice(0, 80) + '" is not a path under the root');
					continue;
				}

				if (!texts.has(change.file)) {
					texts.set(change.file, ReadFileText(change.file));
				}

				const text = texts.get(change.file);

				if (text === null) {
					Refuse(where + ' | ' + rowName, change.file + ' is not there, is not a plain file, or is over 8 MiB');
				} else if (!text.includes(change.from)) {
					Refuse(where + ' | ' + rowName, 'the text to change is not in ' + change.file + ': ' + JSON.stringify(change.from.slice(0, 100)));
				}
			}
		}
	}


	return { changesRead: changesRead, refused: refused, said: said };
}

module.exports = { Check: Check };

// as a program: the repository this tool lies in, and no word from the command line
if (require.main === module) {
	const result = Check(path.resolve(__dirname, '..'));

	if (result.missing) {
		console.log('check-takeouts: ' + result.folder + ' is not there');
		process.exit(2);
	}

	for (const line of result.said) console.log('  REFUSED  ' + line);
	console.log('check-takeouts: ' + result.changesRead + ' changes read, ' + result.refused + ' refused');
	process.exit(result.refused === 0 ? 0 : 1);
}
