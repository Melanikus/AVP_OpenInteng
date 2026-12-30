// check-sanitizer-skips.js: NO ROW OF A TEST IS LEFT OUT UNDER A SANITIZER UNLESS tests/sanitizer-skips.txt NAMES IT (OI #133). Written 2026-12-29 for AVP_OpenInteng.
// AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
//
// A test may say, in one line of its output, that a row of it cannot run under a sanitizer ("SKIPPED UNDER THE SANITIZER <row>: <why>"); the list
// (tests/sanitizer-skips.txt) names each row that may be, by system, test and the start of its words. This holds both ends of that rule:
//
//   node tools/check-sanitizer-skips.js linux <ctest's LastTest.log>
//       THE LINUX RUN (build.yml, after the tests under ASan and UBSan): every line of the tests' own output that says a row was left out must be in the runner's
//       words and name a linux row of the list for the test it is in (ctest opens each test's output with "N/M Testing: <name>"); a row not named, named for another
//       test, left out twice, or a line in other letters or spacing is refused. A log that is missing, empty or names no test is refused too, so a run that ran
//       nothing never reads as clean. It says how many rows it took, and writes that line to the job's summary when GitHub gives one.
//   node tools/check-sanitizer-skips.js branches
//       THE SOURCE (checks.yml): every branch a test makes on a sanitizer (#if, #ifdef or #ifndef on __SANITIZE_ADDRESS__, or __has_feature(address_sanitizer)
//       or (undefined_behavior_sanitizer)) is read. Its side that the sanitizer's build takes must print the runner's line for a row the list names for that test,
//       and print no row the list does not name: a branch that prints nothing would leave a case out without a word, so it is refused. A branch this cannot read (an
//       #elif, a condition with more in it than the sanitizer) is refused, in words. A row of the list that no branch prints is refused too: it would let a skip in
//       unseen later. And a row left out ANYWHERE ELSE, printed in every build or on a branch's plain side, is refused: a plain run would leave it out.
//   --list <file> and --tests <folder> read another list or tests folder (tools/check-sanitizer-skips-test.js gives them its own); run from the repository's root.
//   Every path named (the log, the list, the tests) must lie inside the folder this is run from, each part a plain name (tools/tree-path.js): one that does not
//   stops the run, in words, with nothing read.
//
// It exits 0 when everything holds, 1 (and why, line by line) when not, 2 when it is asked wrongly. It reads files as text and runs nothing.
'use strict';
const fs = require('fs');
const path = require('path');
const { insideTree } = require('./tree-path.js');   // every path named on the command line is held inside the tree's root, the folder this is run from

const kWords = 'SKIPPED UNDER THE SANITIZER ';
const kMostFileBytes = 4 * 1024 * 1024;   // a test's source or ctest's log past this is refused, not read (Tao 3)

function Usage(why) {
	console.log('check-sanitizer-skips: ' + why);
	console.log('usage: node tools/check-sanitizer-skips.js linux <LastTest.log> [--list <file>]');
	console.log('       node tools/check-sanitizer-skips.js branches [--list <file>] [--tests <folder>]');
	process.exit(2);
}

// (every file is read through here, and held inside the tree at this door whoever names it: the command line's paths, the tests folder's own files, and a
// caller of Linux or Branches from another script alike; tree-path.js says how, and a path outside stops the run, in words, with nothing read)
function ReadText(given, what) {
	const file = insideTree(given, what);
	let st;
	try { st = fs.lstatSync(file); } catch (e) { return { error: what + ' is not there: ' + file }; }
	if (!st.isFile()) { return { error: what + ' is not a plain file: ' + file }; }
	if (st.size > kMostFileBytes) { return { error: what + ' is over ' + kMostFileBytes + ' bytes, not read: ' + file }; }
	return { text: fs.readFileSync(file, 'latin1').replace(/\r\n/g, '\n') };
}

// THE LIST: one row a line, <system> | <test> | <row> | <why>; # starts a remark. A row in any other shape is refused, with its line
function ReadList(file, refused) {
	const got = ReadText(file, 'the list of skips');
	if (got.error) { refused.push(got.error); return []; }
	const rows = [];
	got.text.split('\n').forEach((line, i) => {
		if (/^\s*(#|$)/.test(line)) { return; }
		const field = line.split(' | ');
		if (field.length !== 4 || (field[0] !== 'windows' && field[0] !== 'linux') || !field[1] || !field[2] || !field[3] || /\s$/.test(field[2]) || /^\s/.test(field[2])) {
			refused.push(path.basename(file) + ':' + (i + 1) + ': a row that is not <system> | <test> | <row> | <why>: ' + line);
			return;
		}
		rows.push({ system: field[0], test: field[1], row: field[2], why: field[3], line: i + 1 });
	});
	return rows;
}

// The row a line names, when it is in the runner's words: the words after them; null when the line is not one
function RowOf(line) {
	const m = /^\s*SKIPPED UNDER THE SANITIZER (.+)$/.exec(line);
	return m ? m[1] : null;
}

function Named(rows, test, row) {
	return rows.filter(r => r.test === test && row.startsWith(r.row));
}

// ---- linux: ctest's log ---------------------------------------------------------------------------------------------------------------------------------------
function Linux(logFile, listFile) {
	const refused = [];
	const rows = ReadList(listFile, refused).filter(r => r.system === 'linux');
	const got = ReadText(logFile, "ctest's log of the tests' output");
	let tests = 0;
	const taken = [];

	if (got.error) {
		refused.push(got.error);
	} else if (got.text.length === 0) {
		refused.push("ctest's log of the tests' output is empty: " + logFile);
	} else {
		const seen = new Set();
		let test = '';

		got.text.split('\n').forEach((line, i) => {
			const opened = /^[0-9]+\/[0-9]+ Testing: (\S+)\s*$/.exec(line);
			if (opened) { test = opened[1]; tests++; return; }
			if (!/skipped\s+under\s+the\s+sanitizer/i.test(line)) { return; }   // every form of the words is looked at, so another form cannot pass unjudged
			const where = 'line ' + (i + 1) + (test ? ' (' + test + ')' : ' (before any test)');
			const row = RowOf(line);
			if (row === null) { refused.push(where + ': a row left out, not in the words the runner reads: ' + line.trim()); return; }
			const named = Named(rows, test, row);
			if (named.length !== 1) { refused.push(where + ': a row left out that the list (tests/sanitizer-skips.txt) does not name for linux and this test: ' + row); return; }
			const key = test + ' ' + named[0].row;
			if (seen.has(key)) { refused.push(where + ': the same row left out twice: ' + row); return; }
			seen.add(key);
			taken.push(key);
		});

		if (tests === 0) { refused.push("ctest's log names no test (no \"N/M Testing: <name>\" line): nothing ran"); }
	}

	const said = 'Rows left out under ASan and UBSan on Linux: ' + taken.length + ', each named in tests/sanitizer-skips.txt and run by the plain build' +
		(taken.length > 0 ? ': ' + taken.join('; ') : '') + ' (' + tests + ' tests in ctest\'s log)';
	return { refused, said };
}

// ---- branches: the tests' own source --------------------------------------------------------------------------------------------------------------------------
const kSanitizerWord = /__SANITIZE_ADDRESS__|__has_feature\s*\(\s*(address_sanitizer|undefined_behavior_sanitizer)\s*\)|__SANITIZE_UNDEFINED__/;

// What a directive is: its kind and its condition, with any remark taken off
function Directive(line) {
	const m = /^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$/.exec(line);
	if (!m) { return null; }
	return { kind: m[1], cond: m[2].replace(/\/\/.*$/, '').replace(/\/\*.*?\*\//g, '').trim() };
}

// Which side of a branch on the sanitizer its build takes: 'if' (the first), 'else', or null when the condition is not one this reads
function SanitizedSide(kind, cond) {
	const name = '(?:__SANITIZE_ADDRESS__|__SANITIZE_UNDEFINED__)';
	const feature = '__has_feature\\s*\\(\\s*(?:address_sanitizer|undefined_behavior_sanitizer)\\s*\\)';
	if (kind === 'ifdef') { return new RegExp('^' + name + '$').test(cond) ? 'if' : null; }
	if (kind === 'ifndef') { return new RegExp('^' + name + '$').test(cond) ? 'else' : null; }
	if (new RegExp('^(?:defined\\s*\\(\\s*' + name + '\\s*\\)|defined\\s+' + name + '|' + feature + ')$').test(cond)) { return 'if'; }
	if (new RegExp('^!\\s*(?:defined\\s*\\(\\s*' + name + '\\s*\\)|defined\\s+' + name + '|' + feature + ')$').test(cond)) { return 'else'; }
	return null;
}

function SourceFiles(folder, out) {
	for (const name of fs.readdirSync(folder).sort()) {
		const full = path.join(folder, name);
		const st = fs.lstatSync(full);
		if (st.isSymbolicLink()) { continue; }
		if (st.isDirectory()) { SourceFiles(full, out); }
		else if (/\.(c|cc|cpp|h|hpp)$/.test(name)) { out.push(full); }
	}
	return out;
}

function Branches(listFile, testsFolder) {
	const refused = [];
	const rows = ReadList(listFile, refused);
	const used = new Set();
	let branches = 0;

	for (const file of SourceFiles(testsFolder, [])) {
		const got = ReadText(file, 'a test\'s source');
		if (got.error) { refused.push(got.error); continue; }
		if (!kSanitizerWord.test(got.text) && !/SKIPPED UNDER THE SANITIZER/.test(got.text)) { continue; }   // (a file with neither has no branch and no row left out)
		const test = path.basename(file).replace(/\.[^.]+$/, '');
		const rel = path.relative(testsFolder, file).split(path.sep).join('/');
		const stack = [];

		got.text.split('\n').forEach((line, i) => {
			const d = Directive(line);
			const at = rel + ':' + (i + 1);

			if (d) {
				if (d.kind === 'if' || d.kind === 'ifdef' || d.kind === 'ifndef') {
					if (!kSanitizerWord.test(d.cond)) { stack.push(null); return; }
					const side = SanitizedSide(d.kind, d.cond);
					branches++;
					if (side === null) { refused.push(at + ': a branch on the sanitizer this check cannot read (its condition has more in it than the sanitizer): #' + d.kind + ' ' + d.cond); stack.push(null); return; }
					stack.push({ at, side, now: 'if', printed: [] });
					return;
				}
				if (d.kind === 'elif') {
					const top = stack[stack.length - 1];
					if (top || kSanitizerWord.test(d.cond)) { refused.push(at + ': an #elif in or on a branch on the sanitizer: this check reads only #if and #else'); }
					if (top) { stack[stack.length - 1] = null; }
					return;
				}
				if (d.kind === 'else') { const top = stack[stack.length - 1]; if (top) { top.now = 'else'; } return; }
				if (d.kind === 'endif') {
					const top = stack.pop();
					if (!top) { return; }
					if (top.printed.length === 0) { refused.push(top.at + ': a branch on the sanitizer whose sanitizer side prints no row left out: a case would be left out without a word'); return; }
					for (const row of top.printed) {
						const named = Named(rows, test, row);
						if (named.length !== 1) { refused.push(top.at + ': a branch on the sanitizer prints a row the list (tests/sanitizer-skips.txt) does not name for ' + test + ': ' + row); continue; }
						used.add(named[0]);
					}
					return;
				}
			}

			// a line inside: what it prints in the runner's words, on each branch whose sanitizer side this is
			const m = /SKIPPED UNDER THE SANITIZER ([^"\\]+)/.exec(line);
			if (!m) { return; }
			// (a row left out where no branch's sanitizer side holds it, printed in every build or on the plain side: a plain run would leave it out, where it is
			// proven, so it is refused; the Linux plain job's log is read by nothing else)
			if (!stack.some(frame => frame && frame.now === frame.side)) { refused.push(at + ': a row left out where no sanitizer branch holds it (a plain build would leave it out too): ' + m[1].trim()); return; }
			for (const frame of stack) {
				if (frame && frame.now === frame.side) { frame.printed.push(m[1].trim()); }
			}
		});

		if (stack.length > 0) { refused.push(rel + ': a branch on the sanitizer is not closed (#endif) before the file ends'); }
	}

	for (const r of rows) {
		if (!used.has(r)) { refused.push('tests/sanitizer-skips.txt:' + r.line + ': a row no branch of ' + r.test + ' prints: ' + r.row); }
	}

	return { refused, said: 'The tests\' branches on the sanitizer: ' + branches + ' read; ' + rows.length + ' rows in tests/sanitizer-skips.txt' + (refused.length === 0 ? ': each branch prints a row the list names, and each row is printed' : '') };
}

// ---- the command --------------------------------------------------------------------------------------------------------------------------------------------
function Main(argv) {
	const mode = argv[0];
	let list = 'tests/sanitizer-skips.txt', tests = 'tests', log = null;   // (each held inside the tree below: tree-path.js says how)
	for (let i = 1; i < argv.length; i++) {
		if (argv[i] === '--list' && i + 1 < argv.length) { list = argv[++i]; }
		else if (argv[i] === '--tests' && i + 1 < argv.length) { tests = argv[++i]; }
		else if (mode === 'linux' && log === null && !argv[i].startsWith('--')) { log = argv[i]; }
		else { Usage('what is ' + argv[i] + '?'); }
	}

	// (a path from the command line is outside input: held inside the folder this is run from, each part a plain name, or the run stops, in words)
	list = insideTree(list, '--list');
	tests = insideTree(tests, '--tests');
	if (log !== null) { log = insideTree(log, "ctest's log"); }

	let result;
	if (mode === 'linux') { if (log === null) { Usage('linux needs ctest\'s log'); } result = Linux(log, list); }
	else if (mode === 'branches') { result = Branches(list, tests); }
	else { Usage('the first word is linux or branches'); }

	for (const why of result.refused) { console.log('REFUSED  ' + why); }
	console.log(result.said);
	if (mode === 'linux' && process.env.GITHUB_STEP_SUMMARY) {
		try { fs.appendFileSync(process.env.GITHUB_STEP_SUMMARY, result.said + '\n'); } catch (e) { console.log('REFUSED  the job\'s summary could not be written: ' + e.message); result.refused.push('summary'); }
	}
	if (result.refused.length > 0) {
		console.log('::error::check-sanitizer-skips ' + mode + ': ' + result.refused.length + ' refused (the lines above)');
		process.exit(1);
	}
	process.exit(0);
}

if (require.main === module) { Main(process.argv.slice(2)); }
module.exports = { Linux, Branches };
