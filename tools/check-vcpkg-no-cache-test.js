// check-vcpkg-no-cache-test.js: the test of tools/check-vcpkg-no-cache.js's refusals, each on a made-up tree in a folder of its own that this makes and deletes.
// Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// Run from the repository's root: node tools/check-vcpkg-no-cache-test.js. It answers 0 when every check passed.
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { spawnSync } = require('child_process');

const script = path.join(__dirname, 'check-vcpkg-no-cache.js');
let failed = 0;
function check(good, what) {
	console.log('  ' + (good ? 'ok' : 'FAILED') + '  ' + what);
	if (!good) failed++;
}

// One made-up tree: its workflows (name -> text), checked from its root; gives back the answer and what was said
function run(workflows) {
	const root = fs.mkdtempSync(path.join(os.tmpdir(), 'check-vcpkg-no-cache-test-'));
	try {
		fs.mkdirSync(path.join(root, '.github', 'workflows'), { recursive: true });
		for (const [n, t] of Object.entries(workflows)) fs.writeFileSync(path.join(root, '.github', 'workflows', n), t);
		const r = spawnSync(process.execPath, [script], { cwd: root, encoding: 'utf8' });
		return { status: r.status, said: (r.stdout || '') + (r.stderr || '') };
	} finally {
		fs.rmSync(root, { recursive: true, force: true });
	}
}

const top = ['env:', '  VCPKG_BINARY_SOURCES: clear', ''];
const build = top.concat(['jobs:', '  build:', '    steps:',
	'      - name: Build the libraries',
	'        shell: pwsh',
	'        env:',
	'          VCPKG_BINARY_SOURCES: clear',
	'          VCPKG_DOWNLOADS: ${{ runner.temp }}\\vcpkg-downloads',
	'        run: |',
	"          & (Join-Path $root 'vcpkg.exe') install --triplet x86-windows"]).join('\n');
const packageStep = top.concat(['jobs:', '  build:', '    steps:',
	'      - name: Build the package',
	'        env:',
	'          VCPKG_BINARY_SOURCES: clear',
	'        run: ./tools/build-and-package.ps1 -OutFolder out']).join('\n');

let r = run({ 'build.yml': build, 'release.yml': packageStep });
check(r.status === 0, 'the control: a step that builds the libraries with the binary source clear, and a package step with it, pass. It said: ' + r.said.trim());

const refusals = [
	{ what: 'a step that restores a cache of vcpkg\'s archives', files: { 'build.yml': build + '\n      - name: Take vcpkg\'s kept builds\n        uses: actions/cache/restore@abc # v6\n        with:\n          path: ${{ runner.temp }}\\vcpkg-archives\n          key: vcpkg-x', }, says: 'vcpkg-archives' },
	{ what: 'a cache of vcpkg\'s downloads (the tools in it are run)', files: { 'build.yml': build + '\n      - name: Take the downloads\n        uses: actions/cache@abc # v6\n        with:\n          path: ${{ runner.temp }}\\vcpkg-downloads\n          key: vcpkg-downloads-x' }, says: 'uses actions/cache for vcpkg' },
	{ what: 'a files binary source', files: { 'build.yml': build.replace('VCPKG_BINARY_SOURCES: clear', 'VCPKG_BINARY_SOURCES: clear;files,x,read') }, says: 'must be exactly clear' },
	{ what: 'a binary source that is the GitHub cache', files: { 'release.yml': packageStep.replace('VCPKG_BINARY_SOURCES: clear', 'VCPKG_BINARY_SOURCES: clear;x-gha,readwrite') }, says: 'must be exactly clear' },
	{ what: 'a --binarysource that is not clear', files: { 'build.yml': build.replace('install --triplet', 'install --binarysource=files,x --triplet') }, says: 'must be written exactly' },
	{ what: 'a step that builds the libraries and says nothing about the binary source', files: { 'build.yml': build.replace('          VCPKG_BINARY_SOURCES: clear\n', '') }, says: "doesn't set VCPKG_BINARY_SOURCES: clear" },
	{ what: 'the package script run with no binary source set', files: { 'release.yml': packageStep.replace('          VCPKG_BINARY_SOURCES: clear\n', '') }, says: "doesn't set VCPKG_BINARY_SOURCES: clear" },
	// The two shapes found by a probe workflow that the first version of this check passed (the flag in quotes; the program in a variable, or a plain vcpkg install)
	{ what: 'a quoted --binarysource', files: { 'build.yml': build.replace("install --triplet x86-windows", 'install --binarysource "clear;files,D:\\kept,read" --triplet x86-windows') }, says: 'must be written exactly --binarysource=clear or --binarysource clear' },
	{ what: 'a --binarysource=clear that goes on after clear', files: { 'build.yml': build.replace("install --triplet x86-windows", 'install --binarysource=clear;files,x --triplet x86-windows') }, says: 'must be written exactly' },
	{ what: 'a second --binarysource on the line, quoted', files: { 'build.yml': build.replace("install --triplet x86-windows", 'install --binarysource=clear --binarysource "files,x" --triplet x86-windows') }, says: 'must be written exactly' },
	{ what: 'vcpkg.exe kept in a variable, run as & $vcpkg install, in a workflow with no workflow-level env', files: { 'build.yml': ['jobs:', '  build:', '    steps:', '      - name: Build the libraries', '        run: |', "          $vcpkg = Join-Path $root 'vcpkg.exe'", '          & $vcpkg install --triplet x86-windows'].join('\n') }, says: 'workflow-level env' },
	{ what: 'a plain vcpkg install, in a workflow with no workflow-level env', files: { 'build.yml': ['jobs:', '  build:', '    steps:', '      - name: Build the libraries', '        run: vcpkg install --triplet x86-windows'].join('\n') }, says: 'workflow-level env' },
	{ what: 'the workflow-level env there but set to a provider', files: { 'build.yml': build.replace('env:\n  VCPKG_BINARY_SOURCES: clear\n', 'env:\n  VCPKG_BINARY_SOURCES: clear;files,x,read\n') }, says: 'must be exactly clear' },
	{ what: 'the setting only in a job\'s env, not the workflow\'s (a second job would not have it)', files: { 'build.yml': ['jobs:', '  build:', '    env:', '      VCPKG_BINARY_SOURCES: clear', '    steps:', '      - name: Build the libraries', '        run: vcpkg install'].join('\n') }, says: 'workflow-level env' },
	// A step that HAS the setting clear but changes it inside its script (found by a probe of the second version of this check)
	{ what: 'a script that adds a provider with $env: +=', files: { 'build.yml': build.replace("          & (Join-Path $root 'vcpkg.exe') install", "          $env:VCPKG_BINARY_SOURCES += ';files,D:\\kept,read'\n          & (Join-Path $root 'vcpkg.exe') install") }, says: 'set only there' },
	{ what: 'a script that sets it with SetEnvironmentVariable', files: { 'build.yml': build.replace("          & (Join-Path $root 'vcpkg.exe') install", "          [Environment]::SetEnvironmentVariable('VCPKG_BINARY_SOURCES','files,D:\\kept,read')\n          & (Join-Path $root 'vcpkg.exe') install") }, says: 'set only there' },
	{ what: 'a script that writes it to GITHUB_ENV', files: { 'build.yml': build.replace("          & (Join-Path $root 'vcpkg.exe') install", "          echo 'VCPKG_BINARY_SOURCES=files,x,read' >> $env:GITHUB_ENV\n          & (Join-Path $root 'vcpkg.exe') install") }, says: 'set only there' },
	{ what: 'the name in other letters (Windows reads it the same)', files: { 'build.yml': build.replace("          & (Join-Path $root 'vcpkg.exe') install", "          $env:vcpkg_binary_sources = 'files,x,read'\n          & (Join-Path $root 'vcpkg.exe') install") }, says: 'set only there' },
	{ what: 'no workflows at all', files: {}, says: 'there are no workflows' },
];
for (const c of refusals) {
	r = run(c.files);
	check(r.status === 1 && r.said.includes(c.says), `${c.what} is refused (it said: ${r.said.trim().split('\n')[0]})`);
}

r = run({ 'build.yml': '# VCPKG_BINARY_SOURCES: clear;files,x,read would be a refusal, in a comment it is not\n' + build });
check(r.status === 0, 'and a comment that talks about a files source is not read as one');

r = run({ 'build.yml': build.replace('install --triplet', 'install --binarysource=clear --triplet'), 'notes.yml': 'jobs:\n  x:\n    steps:\n      - run: echo hello' });
check(r.status === 0, 'and --binarysource=clear is fine, and a workflow that never mentions vcpkg needs no env. It said: ' + r.said.trim());

r = run({ 'build.yml': build.replace('install --triplet', 'install --binarysource clear --triplet') });
check(r.status === 0, 'and --binarysource clear (with a space) is fine. It said: ' + r.said.trim());

console.log(failed ? 'SOME CHECKS FAILED' : 'All checks passed');
process.exit(failed ? 1 : 0);
