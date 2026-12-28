// check-takeouts-test.js: the test of tools/check-takeouts.js. Written 2026-12-27 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// It makes its own little tree in a new temporary folder (a source file and tests/takeouts files) and runs the checker on it as a person would (the command line): nothing outside the
// temporary folder is read or written, and no git is used. A change whose text is in its file passes; a change whose text is not there is REFUSED, in words, naming its row and its file;
// so is a file that is not there, a path that goes out of the tree, a file that is not JSON, and a row with no changes. Gives back 0 when every check held.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const childProcess = require('child_process');

const tool = path.join(__dirname, 'check-takeouts.js');
let failed = 0;

function Check(good, what) {
	console.log('  ' + (good ? 'ok' : 'FAILED') + '  ' + what);
	failed += good ? 0 : 1;
}

const temp = fs.mkdtempSync(path.join(os.tmpdir(), 'takeouts-test-'));
fs.mkdirSync(path.join(temp, 'src'), { recursive: true });
fs.mkdirSync(path.join(temp, 'tests', 'takeouts'), { recursive: true });
fs.writeFileSync(path.join(temp, 'src', 'a.cpp'), 'int Add(int a, int b)\n{\n\treturn a + b;\n}\n');

function Run() {
	const result = childProcess.spawnSync(process.execPath, [tool, temp], { encoding: 'utf8' });
	return { code: result.status, words: (result.stdout || '') + (result.stderr || '') };
}

function Put(name, spec) {
	fs.writeFileSync(path.join(temp, 'tests', 'takeouts', name + '.json'), typeof spec === 'string' ? spec : JSON.stringify(spec));
}

function Clear() {
	for (const n of fs.readdirSync(path.join(temp, 'tests', 'takeouts'))) fs.unlinkSync(path.join(temp, 'tests', 'takeouts', n));
}

const good = { file: 'src/a.cpp', from: 'return a + b;', to: 'return a - b;' };

Put('one_test', { copy: [], rows: [{ name: 'add subtracts', changes: [good] }] });
let r = Run();
Check(r.code === 0 && r.words.includes('1 changes read, 0 refused'), 'a change whose text is in its file passes');

Clear();
Put('one_test', { copy: [], rows: [{ name: 'add subtracts', changes: [good, { file: 'src/a.cpp', from: 'return a * b;', to: 'return 0;' }] }, { name: 'second row', changes: [good] }] });
r = Run();
Check(r.code === 1 && r.words.includes('one_test.json | add subtracts') && r.words.includes('the text to change is not in src/a.cpp') && r.words.includes('return a * b;') && r.words.includes('1 refused'),
	'a change whose text is not in its file is refused, naming the test, the row, the file and the text; the others are read');

Clear();
Put('one_test', { rows: [{ name: 'no file', changes: [{ file: 'src/gone.cpp', from: 'x', to: 'y' }] }] });
r = Run();
Check(r.code === 1 && r.words.includes('src/gone.cpp is not there'), 'a file that is not there is refused');

for (const bad of ['../outside.cpp', '/etc/passwd', 'C:/Windows/win.ini', 'src\\a.cpp', 'src//a.cpp', 'src/./a.cpp', '']) {
	Clear();
	Put('one_test', { rows: [{ name: 'out', changes: [{ file: bad, from: 'x', to: 'y' }] }] });
	r = Run();
	Check(r.code === 1 && r.words.includes('is not a path under the root'), 'the path "' + bad + '" is refused');
}

Clear();
Put('one_test', 'this is not JSON');
r = Run();
Check(r.code === 1 && r.words.includes('not JSON'), 'a file that is not JSON is refused');

Clear();
Put('one_test', { copy: [] });
r = Run();
Check(r.code === 1 && r.words.includes('no list of rows'), 'a file with no list of rows is refused');

Clear();
Put('one_test', { rows: [{ name: 'empty', changes: [] }, { changes: [good] }, { name: 'no from', changes: [{ file: 'src/a.cpp', to: 'y' }] }] });
r = Run();
Check(r.code === 1 && r.words.includes('no changes') && r.words.includes('a row with no name') && r.words.includes('no "from" text'), 'a row with no changes, a row with no name and a change with no text are each refused');

fs.rmSync(temp, { recursive: true, force: true });
console.log(failed === 0 ? 'All checks passed' : failed + ' checks failed');
process.exit(failed === 0 ? 0 : 1);
