// check-vcpkg-no-cache.js: NO COMPILED CODE FROM ANOTHER RUN, HELD. Written 2026-12-21 for AVP_OpenInteng (Tao 1). AVP_OpenInteng's own code: see
// License.txt, "AVP_OpenInteng's own code".
//
// WHY: until 2026-12-21 the editor's workflows restored a cache of vcpkg's kept builds (its binary archives) from main's earlier runs, the release's among them. vcpkg takes
// such an archive whenever the hash of its INPUTS (port, version, triplet, compiler) matches and never looks inside it, so a library built by an earlier run went into what
// ships. The libraries are now built from source in every run, with no binary source at all. This keeps it so (Tao 2: a fix nothing enforces comes undone).
//
// It refuses, naming the file and the line:
//   1. an actions/cache step (cache, cache/restore or cache/save) that has anything to do with vcpkg, or any text naming vcpkg-archives;
//   2. any line that names VCPKG_BINARY_SOURCES other than as the YAML key line "VCPKG_BINARY_SOURCES: clear" (a different value, or a script changing it: $env: assignments and +=,
//      SetEnvironmentVariable, a line written to GITHUB_ENV), and any --binarysource that is not written exactly --binarysource=clear or --binarysource clear (files, nuget,
//      x-gha, http: any provider brings built code in; a quoted value, or one that goes on after clear, is refused too, so no shape of the flag hides one);
//   3. a workflow file that mentions vcpkg and does not set VCPKG_BINARY_SOURCES: clear in its WORKFLOW-level env (every step of every job inherits it, whatever the step runs: a
//      variable that holds vcpkg.exe, a plain "vcpkg install", a script that calls it); with none, vcpkg uses its default cache folder of the machine it runs on;
//   4. as an extra, a step that builds the libraries (vcpkg.exe ... install, or AvPx's build-and-package.ps1) that does not set VCPKG_BINARY_SOURCES: clear in its own env.
// Lines that are only a comment are not read. It reads the workflows (and the repository's own actions) line by line, as they are written here: a check of our own files, not
// a YAML reader.
//
// Run from the repository's root: node tools/check-vcpkg-no-cache.js. It answers 0 when everything holds, 1 (and why) when not. Its refusals are shown by
// tools/check-vcpkg-no-cache-test.js.
'use strict';
const fs = require('fs');
const path = require('path');

const root = process.cwd();
const problems = [];

function filesUnder(folder, pattern) {
	if (!fs.existsSync(folder)) return [];
	const found = [];
	for (const entry of fs.readdirSync(folder, { withFileTypes: true })) {
		const full = path.join(folder, entry.name);
		if (entry.isDirectory()) found.push(...filesUnder(full, pattern));
		else if (pattern.test(entry.name)) found.push(full);
	}
	return found.sort();
}

const files = [
	...filesUnder(path.join(root, '.github', 'workflows'), /\.ya?ml$/i),
	...filesUnder(path.join(root, '.github', 'actions'), /\.ya?ml$/i),
];
if (files.length === 0) problems.push('there are no workflows to read in .github/workflows');

for (const file of files) {
	const where = path.relative(root, file).split(path.sep).join('/');
	// The lines, with each one's number, and the comment lines left out
	const lines = fs.readFileSync(file, 'utf8').replace(/\r\n/g, '\n').split('\n').map((text, i) => ({ text, n: i + 1 })).filter(l => !/^\s*#/.test(l.text));

	// A step starts at "- " and goes to the next line with the same or less indent (a step's own lines are indented more than its dash)
	const steps = [];
	let current = null;
	for (const line of lines) {
		const dash = /^(\s*)- /.exec(line.text);
		if (dash && (current === null || dash[1].length <= current.indent)) {
			current = { indent: dash[1].length, lines: [line] };
			steps.push(current);
		} else if (current && line.text.trim() !== '' && /^\s*/.exec(line.text)[0].length <= current.indent && !dash) {
			current = null;
		} else if (current) {
			current.lines.push(line);
		}
	}

	for (const line of lines) {
		if (/vcpkg-archives/i.test(line.text)) problems.push(`${where}:${line.n} names vcpkg-archives, the folder of kept vcpkg builds`);

		// The name may appear only as the YAML key line "VCPKG_BINARY_SOURCES: clear" (the name is read whatever its letters' case: Windows reads it so): any other line that names it
		// is a script changing it (an assignment, +=, SetEnvironmentVariable, a line written to the file GITHUB_ENV) and is refused, whatever value it gives
		if (/VCPKG_BINARY_SOURCES/i.test(line.text) && !/^\s+VCPKG_BINARY_SOURCES: clear\s*$/.test(line.text)) problems.push(`${where}:${line.n} names VCPKG_BINARY_SOURCES other than as the key line "VCPKG_BINARY_SOURCES: clear": it must be exactly clear and set only there (no provider: nothing built is taken from anywhere), never changed by a script`);

		// Every --binarysource on the line is read, and each must be followed by exactly =clear or a space and clear, and nothing that goes on after the word
		for (const after of line.text.split(/--binarysource/i).slice(1)) {
			if (!/^(=|\s+)clear(?![A-Za-z0-9_;,.:\\\/-])/.test(after)) problems.push(`${where}:${line.n} gives vcpkg --binarysource${after.slice(0, 60)}, and it must be written exactly --binarysource=clear or --binarysource clear`);
		}
	}

	// The workflow-level env: the lines of a top-level "env:" (no indent), up to the next top-level key
	if (/^\.github\/workflows\//.test(where) && lines.some(l => /vcpkg/i.test(l.text))) {
		let inEnv = false, clear = false;
		for (const line of lines) {
			if (/^env:\s*$/.test(line.text)) { inEnv = true; continue; }
			if (inEnv && /^\S/.test(line.text)) inEnv = false;
			if (inEnv && /^\s+VCPKG_BINARY_SOURCES\s*:\s*clear\s*$/.test(line.text)) clear = true;
		}
		if (!clear) problems.push(`${where} mentions vcpkg and doesn't set VCPKG_BINARY_SOURCES: clear in its workflow-level env (a top-level env: block), which every step of every job would inherit`);
	}

	for (const step of steps) {
		const text = step.lines.map(l => l.text).join('\n');
		if (/actions\/cache(\/restore|\/save)?@/.test(text) && /vcpkg/i.test(text)) problems.push(`${where}:${step.lines[0].n} uses actions/cache for vcpkg: a kept build of another run would be taken as built here`);
		const builds = /vcpkg\.exe'?\)?\s+install\b/.test(text) || /build-and-package\.ps1/.test(text) && /^\s*(run:|-\s*run:)/m.test(text);
		if (builds && !/VCPKG_BINARY_SOURCES\s*:\s*clear\s*$/m.test(text)) problems.push(`${where}:${step.lines[0].n} builds the libraries and doesn't set VCPKG_BINARY_SOURCES: clear in its own env`);
	}
}

if (problems.length > 0) {
	for (const p of problems) console.log('REFUSED: ' + p);
	process.exit(1);
}
console.log(`ok: ${files.length} workflow files read; no kept vcpkg build, no binary source but clear, every workflow that mentions vcpkg says clear for all its steps`);
