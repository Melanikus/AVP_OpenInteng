// make-shader-text.js: THE RENDERER'S SHADERS, BUILT INTO THE EDITOR (the owner's "baked in", 2026-11-19, Bishop's order). Every .vsh, .psh and .fxh of avpx/avpx/shaders/hlsl (the
// pinned AvPx's own) becomes the editor's text of it: openinteng/renderer/shared/shader_text_data.cpp holds the table, every file by the name the renderer asks for it, and
// openinteng/renderer/shared/shader_text_data_1.cpp, _2.cpp and on hold each file's text as a byte array. A CRLF is read as LF, so every checkout makes the same files (the compile's
// code doesn't depend on it). NEVER EDIT them BY HAND: run this from the tree's root after the avpx pin moves.
//   node tools/make-shader-text.js            writes them, and takes away a part file no longer needed
//   node tools/make-shader-text.js --check    exit 0 when they are what avpx/avpx/shaders/hlsl (and glsl) make, 1 (and why) when not
// WHY PARTS (modified 2026-12-06 for the AvP port): Snyk Code skips a source file over about 1 MiB without saying so, and the checks fail any over 900 KB
// (.github/workflows/checks.yml), so nothing goes unscanned. With the black hole's and the water's shaders the one file reached 1.27 MB. Now the arrays are laid
// into parts in the files' order, a new part started when the next array would take one past kPartBudget bytes. Every part must be built, and a part that is
// no longer made must be gone: both commands refuse, and say which to add or take out, when the editor's project (projects/windows/AVP_OpenInteng.vcxproj) or
// host_shader_text_test's list (tests/host_shader_text_test.args) doesn't name exactly the parts made.
// host_shader_text_test checks the same against the files. Written 2026-11-19 by Melanikus (Drake) for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt.
// THE LINUX EDITOR'S SHADERS (added 2026-12-19): the OpenGL renderer asks for the GLSL twins ("vertex.vsh.glsl", its #include's "lightShapes.fxh.glsl"), so the
// 69 files of avpx/avpx/shaders/glsl itself are baked in the same way, into openinteng/renderer/shared/shader_text_glsl_data.cpp and its parts, which only the Linux build compiles
// (projects/linux/linux_extra.txt must name the table and exactly the parts made). Its own folder avpx/ (the card layer's 8 files) is not: the renderer reads those itself.
'use strict';
const fs = require('fs');
const path = require('path');

const root = path.resolve(__dirname, '..');
const host = path.join(root, 'openinteng', 'renderer', 'shared');
const project = path.join(root, 'projects', 'windows', 'AVP_OpenInteng.vcxproj');
const testList = path.join(root, 'tests', 'host_shader_text_test.args');
const linuxList = path.join(root, 'projects', 'linux', 'linux_extra.txt');
const check = process.argv.includes('--check');

// The most bytes of arrays in one part file: well under the checks' 900 KB, so a pin move that adds a few shaders still fits before a part is added
const kPartBudget = 700000;

function fail(words) {
	console.error('make-shader-text: ' + words);
	process.exit(1);
}

// The two sets: Direct3D's HLSL for the Windows editor, and OpenGL's GLSL for the Linux one. Each says where its files are, which names it takes, the files it
// writes, and the lists that must name its parts.
const sets = [
	{
		from: 'avpx/avpx/shaders/hlsl',
		named: /^[A-Za-z0-9_]+\.(vsh|psh|fxh)$/,
		what: 'the pinned AvPx\'s .vsh, .psh and the .fxh they include',
		tableName: 'shader_text_data.cpp',
		partPrefix: 'shader_text_data_',
		space: 'ShaderTextData',
		entries: 'kShaderTexts',
		count: 'kShaderTextCount',
		lists: [
			{ file: project, pattern: /ClCompile Include="\.\.\\\.\.\\openinteng\\renderer\\shared\\shader_text_data_([0-9]+)\.cpp"/g },
			{ file: testList, pattern: /^openinteng\/renderer\/shared\/shader_text_data_([0-9]+)\.cpp\r?$/gm },
		],
	},
	{
		from: 'avpx/avpx/shaders/glsl',
		named: /^[A-Za-z0-9_]+\.(vsh|psh|fxh)\.glsl$/,
		what: 'the OpenGL renderer\'s .vsh.glsl, .psh.glsl and the .fxh.glsl they include, for the Linux editor only',
		tableName: 'shader_text_glsl_data.cpp',
		partPrefix: 'shader_text_glsl_data_',
		space: 'ShaderTextGlslData',
		entries: 'kShaderTextsGlsl',
		count: 'kShaderTextGlslCount',
		lists: [
			{ file: linuxList, pattern: /^openinteng\/renderer\/shared\/shader_text_glsl_data_([0-9]+)\.cpp\b/gm, table: /^openinteng\/renderer\/shared\/shader_text_glsl_data\.cpp\b/m },
		],
	},
];

function partName(set, number) {
	return set.partPrefix + number + '.cpp';
}

// The files a set makes (the table first, then its parts), what its lists get wrong, and any part file of it left on disk that is no longer made
function makeSet(set) {
	const folder = path.join(root, ...set.from.split('/'));
	const table = path.join(host, set.tableName);

	if (!fs.existsSync(folder)) {
		fail('no ' + folder + ' (the avpx submodule is not checked out)');
	}

	// the shader files, in a fixed order (by name, byte order): only plain names of the set's kinds, nothing else
	const names = fs.readdirSync(folder).filter(n => set.named.test(n) && fs.statSync(path.join(folder, n)).isFile()).sort();

	if (names.length === 0) {
		fail('no shader in ' + folder);
	}

	// each file's array, as a part file holds it, and its length
	const arrays = names.map((name, i) => {
		const bytes = Buffer.from(fs.readFileSync(path.join(folder, name), 'latin1').replace(/\r\n/g, '\n'), 'latin1');
		let text = '\t\t// ' + name + ', ' + bytes.length + ' bytes\n\t\textern unsigned char const kText' + i + '[' + bytes.length + '] =\n\t\t{\n';
		for (let at = 0; at < bytes.length; at += 32) {
			text += '\t\t\t' + Array.from(bytes.subarray(at, at + 32)).join(', ') + (at + 32 < bytes.length ? ',' : '') + '\n';
		}
		text += '\t\t};\n\n';
		return { name: name, length: bytes.length, text: text, part: 0 };
	});

	// into parts, in order
	let parts = [];
	arrays.forEach(one => {
		if (one.text.length > kPartBudget) {
			fail(one.name + ' alone takes ' + one.text.length + ' bytes as an array, past a part\'s ' + kPartBudget);
		}
		if (parts.length === 0 || parts[parts.length - 1].used + one.text.length > kPartBudget) {
			parts.push({ arrays: [], used: 0 });
		}
		parts[parts.length - 1].arrays.push(one);
		parts[parts.length - 1].used += one.text.length;
		one.part = parts.length;
	});

	const files = [];
	const notice = 'AVP_OpenInteng\'s own code: see License.txt, "AVP_OpenInteng\'s own code".\n\n';

	parts.forEach((part, i) => {
		let text = '// ' + partName(set, i + 1) + ': GENERATED by tools/make-shader-text.js from ' + set.from + ', part ' + (i + 1) + ' of ' + parts.length + ': the texts of ' +
			part.arrays.length + ' of its ' + names.length + ' files.\n';
		text += '// NEVER EDIT BY HAND: "node tools/make-shader-text.js" makes it, "--check" says whether it is what ' + set.from + ' makes. Each text as its file holds it, a CRLF read as LF.\n';
		text += '// The table that names them is ' + set.tableName + '. ' + notice;
		text += 'namespace host\n{\n\tnamespace ' + set.space + '\n\t{\n';
		part.arrays.forEach(one => { text += one.text; });
		text = text.replace(/\n\n$/, '\n') + '\t}\n}\n';
		files.push({ file: path.join(host, partName(set, i + 1)), text: text });
	});

	let text = '// ' + set.tableName + ': GENERATED by tools/make-shader-text.js from ' + set.from + ' (' + names.length + ' files: ' + set.what + ').\n';
	text += '// NEVER EDIT BY HAND: "node tools/make-shader-text.js" makes it, "--check" says whether it is what ' + set.from + ' makes. The table of every file by its name; their texts\n';
	text += '// are in ' + parts.map((part, i) => partName(set, i + 1)).join(', ') + '. The renderer takes them through R_SetShaderTextSource (shader_text.h). ' + notice;
	text += '#include "shader_text.h"\n\nnamespace host\n{\n\tnamespace ' + set.space + '\n\t{\n';
	arrays.forEach((one, i) => {
		text += '\t\textern unsigned char const kText' + i + '[' + one.length + '];   // ' + one.name + ', in ' + partName(set, one.part) + '\n';
	});
	text += '\t}\n\n\tShaderTextEntry const ' + set.entries + '[] =\n\t{\n';
	arrays.forEach((one, i) => {
		text += '\t\t{ "' + one.name + '", reinterpret_cast<char const *>(' + set.space + '::kText' + i + '), sizeof(' + set.space + '::kText' + i + ') },\n';
	});
	text += '\t};\n\n\tsize_t const ' + set.count + ' = sizeof(' + set.entries + ') / sizeof(' + set.entries + '[0]);\n}\n';
	files.unshift({ file: table, text: text });

	// The parts the lists name must be exactly the parts made: every part built, none missing, none left from an older pin (and the Linux list names the table)
	function namedParts(file, pattern) {
		const words = fs.existsSync(file) ? fs.readFileSync(file, 'latin1') : '';
		const found = [];
		let match;
		pattern.lastIndex = 0;
		while ((match = pattern.exec(words)) !== null) {
			found.push(Number(match[1]));
		}
		return found.sort((a, b) => a - b);
	}

	const wanted = parts.map((part, i) => i + 1);
	const wrong = [];

	set.lists.forEach(list => {
		const found = namedParts(list.file, list.pattern);
		const add = wanted.filter(n => !found.includes(n)).map(n => partName(set, n));
		const takeOut = found.filter(n => !wanted.includes(n)).map(n => partName(set, n));
		if (list.table && !(fs.existsSync(list.file) && list.table.test(fs.readFileSync(list.file, 'latin1')))) {
			add.unshift(set.tableName);
		}
		if (add.length || takeOut.length) {
			wrong.push(path.relative(root, list.file) + (add.length ? ' must name ' + add.join(', ') : '') + (add.length && takeOut.length ? ' and' : '') +
				(takeOut.length ? ' must not name ' + takeOut.join(', ') : ''));
		}
	});

	// part files on disk that are no longer made
	const partFile = new RegExp('^' + set.partPrefix + '[0-9]+\\.cpp$');
	const leftOver = fs.readdirSync(host).filter(n => partFile.test(n) && !files.some(f => path.basename(f.file) === n));

	return { set: set, names: names, parts: parts, files: files, wrong: wrong, leftOver: leftOver };
}

const made = sets.map(makeSet);

if (check) {
	const problems = [];
	made.forEach(m => {
		const differ = m.files.filter(f => !fs.existsSync(f.file) || fs.readFileSync(f.file, 'latin1').replace(/\r\n/g, '\n') !== f.text).map(f => path.relative(root, f.file));
		if (differ.length || m.leftOver.length || m.wrong.length) {
			problems.push((differ.length ? differ.join(', ') + ' NOT what ' + m.set.from + ' makes (' + m.names.length + ' files): run node tools/make-shader-text.js. ' : '') +
				(m.leftOver.length ? 'Left from an older pin: ' + m.leftOver.join(', ') + '. ' : '') + m.wrong.join('. '));
		}
	});
	if (problems.length) {
		fail(problems.join(' '));
	}
	made.forEach(m => console.log('make-shader-text: the table and its ' + m.parts.length + ' parts are what ' + m.set.from + ' makes (' + m.names.length + ' files)'));
} else {
	const wrong = [];
	made.forEach(m => {
		m.files.forEach(f => fs.writeFileSync(f.file, f.text, 'latin1'));
		m.leftOver.forEach(n => fs.unlinkSync(path.join(host, n)));
		console.log('make-shader-text: wrote the table and ' + m.parts.length + ' parts (' + m.names.length + ' files of ' + m.set.from + '): ' +
			m.files.map(f => path.basename(f.file) + ' ' + f.text.length + ' bytes').join(', ') + (m.leftOver.length ? '; took away ' + m.leftOver.join(', ') : ''));
		wrong.push(...m.wrong);
	});
	if (wrong.length) {
		fail(wrong.join('. '));
	}
}
