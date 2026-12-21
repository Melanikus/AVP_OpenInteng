// make-platform-rim.js <recipe>, run IN the folder the file goes to (the scenarios cd to the editor's own folder first, as the water scenes cd to their data folder): a Platform.rim for the
// acceptance scenarios of Hierarchy's platform floor (issue #205). Written 2026-12-21 for AVP_OpenInteng. AVP_OpenInteng's own code: see License.txt, "AVP_OpenInteng's own code".
// The repository holds no picture, so the scenario makes one: a 128 x 128 RIM in the stock form (IFF ILBM, 8 planes, 256 colours: openinteng/engine/model/rim_write.h) of horizontal bands in four
// bright colours (red, green, blue, yellow; none white), 32 rows each (500 mm of floor), so that a floor running along them shows. THE ARGUMENT IS A RECIPE'S NAME, found among the table's own names below: the file written
// is the table's (the name Platform.rim in the folder the program runs in); none of it comes from the command line.
//   good       the picture
//   truncated  the first 100 bytes of it
//   garbage    600 bytes of 0xA5
//   wide       the picture with its width changed to 1056 (more than the 512 a floor picture takes)
const fs = require('fs');

const kRecipes = {
	good: { kind: 'good', name: 'Platform.rim' },
	truncated: { kind: 'truncated', name: 'Platform.rim' },
	garbage: { kind: 'garbage', name: 'Platform.rim' },
	wide: { kind: 'wide', name: 'Platform.rim' },
};

// the recipe asked for, found among the table's own names, so the file name used below is the table's and none of it comes from the command line
const asked = process.argv[2];
let recipe = null;
for (const name of Object.keys(kRecipes)) {
	if (name === asked) recipe = kRecipes[name];
}
if (!recipe) { console.error('make-platform-rim: no such recipe: it is one of ' + Object.keys(kRecipes).join(', ')); process.exit(2); }
const kind = recipe.kind;

const bytes = [];
const id = (t) => { for (const c of t) { bytes.push(c.charCodeAt(0)); } };
const u32 = (n) => { bytes.push((n >>> 24) & 255, (n >>> 16) & 255, (n >>> 8) & 255, n & 255); };
const u16 = (n) => { bytes.push((n >>> 8) & 255, n & 255); };
const setSize = (at) => { const n = bytes.length - (at + 4); bytes[at] = (n >>> 24) & 255; bytes[at + 1] = (n >>> 16) & 255; bytes[at + 2] = (n >>> 8) & 255; bytes[at + 3] = n & 255; };

const width = 128, height = 128, planes = 8;
const palette = [[255, 0, 0], [0, 255, 0], [0, 0, 255], [255, 255, 0], [0, 255, 255], [255, 0, 255], [255, 128, 0], [128, 0, 255]];

id('LIST'); const listAt = bytes.length; u32(0); id('ILBM');
id('PROP'); u32(20); id('ILBM'); id('TRAN'); u32(8); u32(0); u32(0);
id('FORM'); const formAt = bytes.length; u32(0); id('ILBM');
id('BMHD'); u32(20); u16(width); u16(height); u16(0); u16(0); bytes.push(planes, 0, 0, 0); u16(0); bytes.push(1, 1); u16(width); u16(height);
id('CMAP'); u32(768);
for (let i = 0; i < 256; i++) { const c = i < palette.length ? palette[i] : [0, 0, 0]; bytes.push(c[0], c[1], c[2]); }
id('BODY'); u32((width / 8) * planes * height);
for (let y = 0; y < height; y++) {
  const colour = Math.floor(y / 32) % 4;   // four bands, 32 rows each: red, green, blue, yellow
  for (let plane = 0; plane < planes; plane++) {
    for (let b = 0; b < width / 8; b++) { bytes.push(((colour >> plane) & 1) ? 255 : 0); }
  }
}
setSize(formAt); setSize(listAt);

let result = Buffer.from(bytes);
if (kind === 'truncated') { result = result.subarray(0, 100); }
else if (kind === 'garbage') { result = Buffer.alloc(600, 0xA5); }
else if (kind === 'wide') {
  const at = result.indexOf('BMHD') + 8;
  result[at] = 0x04; result[at + 1] = 0x20;   // 1056
}
fs.writeFileSync(recipe.name, result);
console.log('make-platform-rim: ' + asked + ': ' + recipe.name + ', ' + result.length + ' bytes');
