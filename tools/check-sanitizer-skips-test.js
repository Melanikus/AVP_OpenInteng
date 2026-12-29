// check-sanitizer-skips-test.js: tries tools/check-sanitizer-skips.js on made-up lists, ctest logs and tests' sources, each case against what it should give, then
// on the repository's own list and tests. Written 2026-12-29 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Run from the repository's root: node tools/check-sanitizer-skips-test.js. The last line counts the cases; it gives back 1 when any failed.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execFileSync } = require('child_process');

const tool = path.join(__dirname, 'check-sanitizer-skips.js');
// (its made-up files lie in a folder of its own inside the tree's root, the folder it is run from, as the tool reads only paths inside it; let go at the end)
const tmp = fs.mkdtempSync(path.join(process.cwd(), 'check-sanitizer-skips-test-'));
let cases = 0, failures = 0;

// Runs the tool with these words; gives its exit code and words
function Run(args, env) {
	try {
		const out = execFileSync(process.execPath, [tool, ...args], { encoding: 'latin1', stdio: 'pipe', env: Object.assign({}, process.env, { GITHUB_STEP_SUMMARY: '' }, env || {}) });
		return { code: 0, out };
	} catch (e) {
		return { code: e.status, out: String(e.stdout || '') + String(e.stderr || '') };
	}
}

function Expect(what, got, wantCode, wantWords) {
	cases++;
	const good = got.code === wantCode && (!wantWords || got.out.includes(wantWords));
	if (good) { console.log('  ok  ' + what); return; }
	failures++;
	console.log('  FAILED  ' + what + ': exit ' + got.code + ', wanted ' + wantCode + (wantWords ? ' with "' + wantWords + '"' : ''));
	console.log(got.out.split('\n').map(l => '        ' + l).join('\n'));
}

function Write(file, text) {
	fs.mkdirSync(path.dirname(file), { recursive: true });
	fs.writeFileSync(file, text, 'latin1');
}

const list = path.join(tmp, 'skips.txt');
Write(list, [
	'# a made-up list',
	'windows | win_test | (17) | a Windows row',
	'linux | crash_test | (nomemory) | a Linux row',
	'linux | other_test | (deep) | a row of another test',
	''].join('\n'));

// ctest's own lines around one test's output, as its LastTest.log holds them
function OneTest(n, of, name, lines) {
	return [n + '/' + of + ' Testing: ' + name, n + '/' + of + ' Test: ' + name, 'Command: "/build/' + name + '"', 'Output:', '----------',
		...lines, '<end of output>', 'Test time =   0.10 sec', '----------', 'Test Passed.', '"' + name + '" end time: Dec 29 14:23 -03'];
}

let n = 0;
function Log(lines) {
	const file = path.join(tmp, 'log' + (++n) + '.log');
	Write(file, ['Start testing: Dec 29 14:23 -03', ...lines, 'End testing: Dec 29 14:25 -03'].join('\n') + '\n');
	return file;
}

const clean = [...OneTest(1, 2, 'crash_test', ['  ok a crash leaves its record']), ...OneTest(2, 2, 'other_test', ['  ok a second test'])];
const skipNamed = '  SKIPPED UNDER THE SANITIZER (nomemory) a crash with no memory: the plain build runs it';

console.log('The Linux run, from ctest\'s log:');
Expect('two tests that leave nothing out: taken 0', Run(['linux', Log(clean), '--list', list]), 0, 'Rows left out under ASan and UBSan on Linux: 0');
Expect('a row the list names for its test: taken, and counted', Run(['linux', Log([...OneTest(1, 1, 'crash_test', [skipNamed])]), '--list', list]), 0,
	'Rows left out under ASan and UBSan on Linux: 1, each named in tests/sanitizer-skips.txt and run by the plain build: crash_test (nomemory)');
Expect('a row the list does not name: refused', Run(['linux', Log([...OneTest(1, 1, 'crash_test', ['  SKIPPED UNDER THE SANITIZER (other) not named'])]), '--list', list]), 1, 'does not name');
Expect('a row the list names for ANOTHER test: refused', Run(['linux', Log([...OneTest(1, 1, 'crash_test', ['  SKIPPED UNDER THE SANITIZER (deep) another test\'s row'])]), '--list', list]), 1, 'does not name');
Expect('a row named for windows only, on Linux: refused', Run(['linux', Log([...OneTest(1, 1, 'win_test', ['  SKIPPED UNDER THE SANITIZER (17) a Windows row'])]), '--list', list]), 1, 'does not name');
Expect('the same row left out twice: refused', Run(['linux', Log([...OneTest(1, 1, 'crash_test', [skipNamed, skipNamed])]), '--list', list]), 1, 'twice');
Expect('the words in other letters: refused', Run(['linux', Log([...OneTest(1, 1, 'crash_test', ['  skipped under the sanitizer (nomemory) other letters'])]), '--list', list]), 1, 'not in the words');
Expect('the words with other spaces: refused', Run(['linux', Log([...OneTest(1, 1, 'crash_test', ['  SKIPPED  UNDER THE\tSANITIZER (nomemory) other spaces'])]), '--list', list]), 1, 'not in the words');
Expect('the words split across two lines (no line says a row was left out): taken 0', Run(['linux', Log([...OneTest(1, 1, 'crash_test', ['  ok a note: a row is never skipped under', '  the sanitizer, as the list says'])]), '--list', list]), 0, 'on Linux: 0');
Expect('a row said before any test began: refused', Run(['linux', Log([skipNamed, ...clean]), '--list', list]), 1, 'before any test');
Expect('no log at all: refused', Run(['linux', path.join(tmp, 'none.log'), '--list', list]), 1, 'is not there');
const empty = path.join(tmp, 'empty.log'); Write(empty, '');
Expect('an empty log: refused', Run(['linux', empty, '--list', list]), 1, 'is empty');
Expect('a log that names no test (ctest ran nothing): refused', Run(['linux', Log(['No tests were found!!!']), '--list', list]), 1, 'names no test');
const summary = path.join(tmp, 'summary.md');
Run(['linux', Log([...OneTest(1, 1, 'crash_test', [skipNamed])]), '--list', list], { GITHUB_STEP_SUMMARY: summary });
cases++;
if (fs.existsSync(summary) && fs.readFileSync(summary, 'latin1').includes('Rows left out under ASan and UBSan on Linux: 1')) { console.log('  ok  the count is written to the job\'s summary'); }
else { failures++; console.log('  FAILED  the count is not in the job\'s summary'); }

console.log('The tests\' source, every branch on the sanitizer:');
let m = 0;
function Tests(files, theList) {
	const folder = path.join(tmp, 'tests' + (++m));
	for (const [name, text] of Object.entries(files)) { Write(path.join(folder, name), text); }
	return ['branches', '--list', theList || list, '--tests', folder];
}
const crashNamed = ['#ifndef __SANITIZE_ADDRESS__   // a remark', '\tOneCrash("nomemory");', '#else', '\tputs("  SKIPPED UNDER THE SANITIZER (nomemory) no memory: the plain build runs it");', '#endif', ''].join('\n');
const winNamed = ['#if defined(__SANITIZE_ADDRESS__)', '\tprintf("  SKIPPED UNDER THE SANITIZER (17) the address space: the plain build runs it\\n");', '#else', '\tRunIt();', '#endif', ''].join('\n');
const otherNamed = ['#ifdef __SANITIZE_ADDRESS__', '\tputs("  SKIPPED UNDER THE SANITIZER (deep) deep: the plain build runs it");', '#endif', ''].join('\n');
const all = { 'linux/crash_test.cpp': crashNamed, 'win_test.cpp': winNamed, 'other_test.cpp': otherNamed };

Expect('every branch prints a row the list names for its test, and every row is printed: passes', Run(Tests(all)), 0, '3 read');
Expect('a branch that prints a row the list does not name: refused', Run(Tests(Object.assign({}, all, { 'linux/crash_test.cpp': crashNamed.replace('(nomemory)', '(other)') }))), 1, 'does not name for crash_test');
Expect('a branch that prints nothing (a case left out without a word): refused', Run(Tests(Object.assign({}, all, { 'win_test.cpp': '#ifndef __SANITIZE_ADDRESS__\n\tRunIt();\n#endif\n' }))), 1, 'prints no row');
Expect('a row printed on the plain side only (the sanitizer side prints nothing): refused', Run(Tests(Object.assign({}, all, { 'linux/crash_test.cpp': crashNamed.replace('#ifndef', '#ifdef') }))), 1, 'prints no row');
Expect('another test\'s row printed: refused', Run(Tests(Object.assign({}, all, { 'win_test.cpp': winNamed.replace('(17)', '(deep)') }))), 1, 'does not name for win_test');
Expect('__has_feature(address_sanitizer) is read as a branch too', Run(Tests(Object.assign({}, all, { 'helper_test.cpp': '#if __has_feature(address_sanitizer)\n\tRunIt();\n#endif\n' }))), 1, 'prints no row');
Expect('a condition with more in it than the sanitizer: refused, as one it cannot read', Run(Tests(Object.assign({}, all, { 'helper_test.cpp': '#if defined(_WIN32) && defined(__SANITIZE_ADDRESS__)\n\tputs("  SKIPPED UNDER THE SANITIZER (17) x");\n#endif\n' }))), 1, 'cannot read');
Expect('an #elif in a branch on the sanitizer: refused', Run(Tests(Object.assign({}, all, { 'win_test.cpp': winNamed.replace('#else', '#elif defined(_WIN32)') }))), 1, '#elif');
Expect('a branch not closed before the file ends: refused', Run(Tests(Object.assign({}, all, { 'helper_test.cpp': '#ifdef __SANITIZE_ADDRESS__\n\tputs("  SKIPPED UNDER THE SANITIZER (17) x");\n' }))), 1, 'not closed');
Expect('a row of the list that no branch prints: refused', Run(Tests({ 'linux/crash_test.cpp': crashNamed, 'win_test.cpp': winNamed })), 1, 'a row no branch of other_test prints');
Expect('a row left out printed in every build, outside any branch on the sanitizer: refused (a plain run would leave it out)', Run(Tests(Object.assign({}, all, { 'helper_test.cpp': '\tputs("  SKIPPED UNDER THE SANITIZER (17) x");\n' }))), 1, 'no sanitizer branch holds it');
Expect('a named row on the sanitizer side and another on the plain side: the plain one refused', Run(Tests(Object.assign({}, all, { 'win_test.cpp': winNamed.replace('\tRunIt();', '\tputs("  SKIPPED UNDER THE SANITIZER (17) plain");') }))), 1, 'no sanitizer branch holds it');
Expect('a branch nested in another #if is read the same', Run(Tests(Object.assign({}, all, { 'win_test.cpp': '#ifdef _WIN32\n' + winNamed + '#endif\n' }))), 0, '3 read');
const badList = path.join(tmp, 'bad.txt'); Write(badList, 'windows | win_test | (17)\n');
Expect('a list row that is not <system> | <test> | <row> | <why>: refused', Run(Tests(all, badList)), 1, 'a row that is not');
const badSystem = path.join(tmp, 'bad2.txt'); Write(badSystem, 'mac | win_test | (17) | why\n');
Expect('a list row of a system that is none of ours: refused', Run(Tests(all, badSystem)), 1, 'a row that is not');

console.log('A path outside the tree:');
Expect('a tests folder up and out of the tree: refused whole, in words, nothing read', Run(['branches', '--tests', path.join(tmp, '..', '..', 'elsewhere')]), 2, 'must be a path inside the folder this is run from');
Expect('a list in the system\'s own temporary folder: refused', Run(['branches', '--list', path.join(os.tmpdir(), 'skips.txt')]), 2, 'must be a path inside the folder this is run from');
Expect('a log named with .. in it: refused', Run(['linux', 'build-sanitizers/../../x.log']), 2, 'must be a path inside the folder this is run from');

// (the way in that was open: a script that calls the tool's Linux or Branches with a path of its own; held at the file's own door)
function Calls(code) {
	try {
		const out = execFileSync(process.execPath, ['-e', code], { encoding: 'latin1', stdio: 'pipe' });
		return { code: 0, out };
	} catch (e) {
		return { code: e.status, out: String(e.stdout || '') + String(e.stderr || '') };
	}
}
const required = JSON.stringify(tool);
Expect('a script calling Linux() with a log outside the tree: refused at the file\'s own door', Calls('require(' + required + ').Linux(' + JSON.stringify(path.join(os.tmpdir(), 'x.log')) + ', "tests/sanitizer-skips.txt")'), 2, 'must be a path inside the folder this is run from');
Expect('a script calling Branches() with a list outside the tree: refused there too', Calls('require(' + required + ').Branches(' + JSON.stringify(path.join(os.tmpdir(), 'skips.txt')) + ', "tests")'), 2, 'must be a path inside the folder this is run from');

console.log('The repository\'s own list and tests:');
Expect('every branch on the sanitizer in tests/ prints a row tests/sanitizer-skips.txt names, and every row of it is printed', Run(['branches']), 0, 'each branch prints a row the list names, and each row is printed');

fs.rmSync(tmp, { recursive: true, force: true });
console.log(cases + ' cases, ' + failures + ' failed');
process.exit(failures === 0 ? 0 : 1);
