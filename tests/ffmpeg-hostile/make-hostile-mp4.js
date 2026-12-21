// make-hostile-mp4.js: THE HOSTILE MP4 FILES of the plan's section 9 list, made from ONE clip by editing its bytes (2026-12-21). Our own script, no clip maker, no tool downloaded, nothing run but node.
// Source: source/clip.mp4 (104,284 bytes, 320 x 180 H.264 + AAC, 6 s, sha256 beginning eaee9ef99a8cba5f; the script stops if it is any other file). Every output is the source with ONE change (or one cut),
// named by its recipe; out/<recipe>.mp4 is written beside this script, and rows.md lists every file with its size, SHA-256, what it is and how it is made.
//   node make-hostile-mp4.js            all the recipes, and rows.md
//   node make-hostile-mp4.js <recipe>   one recipe (found among the table's own names below; the argument is never used as a path)
// The files are INPUT FOR A DECODER TO REFUSE: a decoder that takes one of them must not crash, read past a buffer or run long; the clip unbroken ("control-clip") must still decode.
'use strict';
const fs = require('fs');
const crypto = require('crypto');
const path = require('path');
const { Parse, Find, All } = require('./boxes.js');

const kSource = path.join(__dirname, 'source', 'clip.mp4');
const kOut = path.join(__dirname, 'out');

const sha = (b) => crypto.createHash('sha256').update(b).digest('hex');
const source = fs.readFileSync(kSource);

if (!sha(source).startsWith('eaee9ef99a8cba5f')) {
	console.error('source/clip.mp4 is not the clip this script was written for');
	process.exit(2);
}

// ---- helpers --------------------------------------------------------------------------------------------------------------------------------------------------------------------
const tree = (b) => Parse(b, 0, b.length, 0, []);
const box = (b, p) => { const f = Find(tree(b), p); if (!f) throw new Error('no box ' + p); return f; };
const videoTrak = (b) => All(tree(b), 'trak')[0];
const audioTrak = (b) => All(tree(b), 'trak')[1];
const sub = (trak, p) => { const f = Find(trak.kids, p); if (!f) throw new Error('no box ' + p); return f; };
const body = (bx) => bx.at + bx.head;   // the first byte after the box's header

// the samples of a track: [{ off, size }] from stsc, stco and stsz, read before anything is changed
function samples(b, trak) {
	const stsc = sub(trak, 'mdia/minf/stbl/stsc'), stco = sub(trak, 'mdia/minf/stbl/stco'), stsz = sub(trak, 'mdia/minf/stbl/stsz');
	const nStsc = b.readUInt32BE(body(stsc) + 4), nCo = b.readUInt32BE(body(stco) + 4), nSz = b.readUInt32BE(body(stsz) + 8), fixed = b.readUInt32BE(body(stsz) + 4);
	const runs = [];

	for (let i = 0; i < nStsc; i++) {
		runs.push([b.readUInt32BE(body(stsc) + 8 + i * 12), b.readUInt32BE(body(stsc) + 12 + i * 12)]);
	}

	const out = [];
	let s = 0;

	for (let c = 1; c <= nCo; c++) {
		let per = runs[0][1];

		for (const r of runs) {
			if (r[0] <= c) per = r[1];
		}

		let off = b.readUInt32BE(body(stco) + 8 + (c - 1) * 4);

		for (let k = 0; k < per && s < nSz; k++, s++) {
			const size = fixed || b.readUInt32BE(body(stsz) + 12 + s * 4);

			out.push({ off, size });
			off += size;
		}
	}

	return out;
}

// a box's payload replaced by other bytes, every ancestor's size fixed (the moov is after the mdat in this clip, so no chunk offset moves)
function resize(b, bx, newBody) {
	const chain = [];
	const find = (list, target, trail) => {
		for (const x of list) {
			if (x.at === target.at && x.type === target.type) { chain.push(...trail, x); return true; }
			if (find(x.kids, target, [...trail, x])) return true;
		}
		return false;
	};

	find(tree(b), bx, []);

	const delta = newBody.length - (bx.size - bx.head);
	const out = Buffer.concat([b.subarray(0, body(bx)), newBody, b.subarray(bx.at + bx.size)]);

	for (const anc of chain) {
		out.writeUInt32BE(anc.size + delta, anc.at);
	}

	return out;
}

// bits: a reader and a writer for the SPS (Exp-Golomb)
function unescape(nal) {
	const o = [];

	for (let i = 0; i < nal.length; i++) {
		if (i >= 2 && nal[i] === 3 && nal[i - 1] === 0 && nal[i - 2] === 0) continue;
		o.push(nal[i]);
	}

	return Buffer.from(o);
}

function escape(rbsp) {
	const o = [];
	let zeros = 0;

	for (const v of rbsp) {
		if (zeros >= 2 && v <= 3) { o.push(3); zeros = 0; }
		o.push(v);
		zeros = v === 0 ? zeros + 1 : 0;
	}

	return Buffer.from(o);
}

class Bits {
	constructor(buf) { this.b = buf; this.p = 0; }
	bit() { const v = (this.b[this.p >> 3] >> (7 - (this.p & 7))) & 1; this.p++; return v; }
	u(n) { let v = 0; for (let i = 0; i < n; i++) v = v * 2 + this.bit(); return v; }
	ue() { let z = 0; while (this.bit() === 0 && z < 32) z++; return (2 ** z) - 1 + this.u(z); }
	se() { const k = this.ue(); return k & 1 ? (k + 1) / 2 : -k / 2; }
}

const ueBits = (v) => { const x = v + 1; const n = Math.floor(Math.log2(x)); return '0'.repeat(n) + x.toString(2); };

// the SPS with its two picture-size numbers (in macroblocks, minus 1) replaced
function spsWithSize(sps, wMinus1, hMinus1) {
	const rbsp = unescape(sps.subarray(1));
	const r = new Bits(rbsp);
	const profile = rbsp[0];

	r.u(8); r.u(8); r.u(8); r.ue();

	if ([100, 110, 122, 244, 44, 83, 86, 118, 128, 138, 139, 134, 135].includes(profile)) {
		const c = r.ue();

		if (c === 3) r.bit();
		r.ue(); r.ue(); r.bit();
		if (r.bit()) throw new Error('scaling matrices: not handled');
	}

	r.ue();

	const poc = r.ue();

	if (poc === 0) {
		r.ue();
	} else if (poc === 1) {
		r.bit(); r.se(); r.se();
		const n = r.ue();
		for (let i = 0; i < n; i++) r.se();
	}

	r.ue(); r.bit();

	const from = r.p;

	r.ue(); r.ue();

	const to = r.p;
	const total = rbsp.length * 8;
	let bits = '';

	for (let i = 0; i < from; i++) bits += (rbsp[i >> 3] >> (7 - (i & 7))) & 1;
	bits += ueBits(wMinus1) + ueBits(hMinus1);
	for (let i = to; i < total; i++) bits += (rbsp[i >> 3] >> (7 - (i & 7))) & 1;
	while (bits.length % 8) bits += '0';

	const bytes = [];

	for (let i = 0; i < bits.length; i += 8) bytes.push(parseInt(bits.slice(i, i + 8), 2));

	return Buffer.concat([Buffer.from([sps[0]]), escape(Buffer.from(bytes))]);
}

const withSps = (b, wMinus1, hMinus1) => {
	const avcC = sub(videoTrak(b), 'mdia/minf/stbl/stsd/avc1/avcC');
	const p = body(avcC);
	const len = b.readUInt16BE(p + 6);
	const made = spsWithSize(Buffer.from(b.subarray(p + 8, p + 8 + len)), wMinus1, hMinus1);
	const old = b.subarray(p, p + (avcC.size - avcC.head));
	const nb = Buffer.concat([old.subarray(0, 6), Buffer.from([made.length >> 8, made.length & 255]), made, old.subarray(8 + len)]);

	return resize(b, avcC, nb);
};

const put32 = (b, at, v) => { b.writeUInt32BE(v >>> 0, at); return b; };
const copy = () => Buffer.from(source);

// ---- the recipes: name -> { what, how, make } -------------------------------------------------------------------------------------------------------------------------------------
const R = {};
const add = (name, what, how, make) => { R[name] = { what, how, make }; };
const vt = (b) => videoTrak(b);
const st = (b, p) => sub(vt(b), p);
const at_ = (b, p) => sub(audioTrak(b), p);
const nal = (b, k) => ({ s: samples(b, vt(b))[k] });

add('control-clip', 'the clip unbroken: the positive control (it must decode)', 'a copy of source/clip.mp4', () => copy());

// -- a valid film-grain SEI (H.264 payload type 19), put first in the first picture's sample: a decoder that applies it changes the picture, and ours must not (it asks for the grain as side data, so the grain code never runs).
// One luma model, model 0 (frequency filtering), additive blending, one intensity interval 0 to 255, three model values (the intensity scale, the horizontal and the vertical cut-off), a repetition period of 0
// (this picture only). The bits are those of H.264 annex D.2.21 / D.3.21 and of FFmpeg's reader (h2645_sei.c decode_film_grain_characteristics); the NAL is made the way the clip's own NALs are
// (a length in front, as many bytes as the avcC says), with emulation prevention.
function filmGrainSeiNal() {
	let bits = '';
	const u = (v, n) => { bits += v.toString(2).padStart(n, '0'); };
	const ue = (v) => { bits += ueBits(v); };
	const se = (v) => ue(v > 0 ? 2 * v - 1 : -2 * v);

	u(0, 1);                // film_grain_characteristics_cancel_flag: 0, the characteristics follow
	u(0, 2);                // film_grain_model_id: 0, frequency filtering
	u(0, 1);                // separate_colour_description_present_flag: 0
	u(0, 2);                // blending_mode_id: 0, additive
	u(6, 4);                // log2_scale_factor
	u(1, 1); u(0, 1); u(0, 1);   // comp_model_present_flag: luma only
	u(0, 8);                // num_intensity_intervals_minus1: one interval
	u(2, 3);                // num_model_values_minus1: three values
	u(0, 8); u(255, 8);     // the interval: lower and upper bound
	se(40); se(8); se(8);   // the model values: intensity scale, horizontal cut-off, vertical cut-off
	ue(0);                  // film_grain_characteristics_repetition_period: this picture only
	bits += '1';            // the payload's own byte alignment: a one, then zeros
	while (bits.length % 8) bits += '0';

	const payload = [];

	for (let i = 0; i < bits.length; i += 8) payload.push(parseInt(bits.slice(i, i + 8), 2));

	if (payload.length > 254) throw new Error('the film-grain payload is longer than one size byte');

	// sei_message: payload type 19, payload size, the payload; then rbsp_trailing_bits (0x80)
	const rbsp = Buffer.from([19, payload.length, ...payload, 0x80]);

	return Buffer.concat([Buffer.from([0x06]), escape(rbsp)]);   // NAL header: nal_ref_idc 0, nal_unit_type 6 (SEI)
}

add('film-grain-sei', 'the clip with one valid film-grain SEI in front of its first picture: a decoder that applies the grain changes the picture, and ours must not (the grain is asked as side data)', 'one SEI NAL (type 19: luma only, model 0, intensity scale 40) first in the first picture\'s sample; that sample\'s size, every chunk offset after it and the mdat\'s size are moved to fit', () => {
	const b = copy();
	const trak = videoTrak(b);
	const before = samples(b, trak).concat(samples(b, audioTrak(b)));
	const first = samples(b, trak)[0];
	const lengthSize = (b[body(sub(trak, 'mdia/minf/stbl/stsd/avc1/avcC')) + 4] & 3) + 1;
	const nalBytes = filmGrainSeiNal();
	const piece = Buffer.alloc(lengthSize + nalBytes.length);

	piece.writeUIntBE(nalBytes.length, 0, lengthSize);
	nalBytes.copy(piece, lengthSize);

	const delta = piece.length;
	const stsz = sub(trak, 'mdia/minf/stbl/stsz');

	if (b.readUInt32BE(body(stsz) + 4) !== 0) throw new Error('the video stsz has one size for every sample: not handled');
	b.writeUInt32BE(b.readUInt32BE(body(stsz) + 12) + delta, body(stsz) + 12);

	for (const t of All(tree(b), 'trak')) {
		const stco = sub(t, 'mdia/minf/stbl/stco');
		const n = b.readUInt32BE(body(stco) + 4);

		for (let i = 0; i < n; i++) {
			const at = body(stco) + 8 + i * 4;
			const offset = b.readUInt32BE(at);

			if (offset > first.off) b.writeUInt32BE(offset + delta, at);
		}
	}

	const mdat = box(b, 'mdat');

	if (mdat.head !== 8) throw new Error('the mdat has a 64-bit size: not handled');
	b.writeUInt32BE(mdat.size + delta, mdat.at);

	const out = Buffer.concat([b.subarray(0, first.off), piece, b.subarray(first.off)]);

	// SELF-CHECK, from what the made file itself says: the first sample is our NAL then the old sample, every other sample is where it was, `delta` later
	const after = samples(out, videoTrak(out)).concat(samples(out, audioTrak(out)));

	if (after.length !== before.length || after[0].off !== first.off || after[0].size !== before[0].size + delta || out.readUIntBE(after[0].off, lengthSize) !== nalBytes.length || out[after[0].off + lengthSize] !== 0x06) {
		throw new Error('the film-grain clip does not read back as made (first sample)');
	}

	for (let i = 1; i < before.length; i++) {
		if (after[i].size !== before[i].size || (before[i].off > first.off ? after[i].off !== before[i].off + delta : after[i].off !== before[i].off)) {
			throw new Error('the film-grain clip does not read back as made (sample ' + i + ')');
		}
	}

	return out;
});

// -- empty, tiny, cut short
add('empty', 'an empty file', '0 bytes', () => Buffer.alloc(0));
add('one-byte', 'one byte', 'the clip\'s first byte', () => source.subarray(0, 1));
add('twelve-bytes', '12 bytes of a valid header and nothing more', 'the clip\'s first 12 bytes (the ftyp box\'s size, type and major brand)', () => source.subarray(0, 12));
add('cut-in-ftyp', 'cut in the middle of the ftyp box', 'the first 20 bytes', () => source.subarray(0, 20));
add('cut-after-ftyp', 'cut after the ftyp box, nothing else', 'the first 24 bytes', () => source.subarray(0, 24));
add('cut-in-mdat-start', 'cut a hundred bytes into the mdat (the moov, which comes after it, is missing)', 'the first 163 bytes (the mdat starts at 63)', () => source.subarray(0, 163));
add('cut-mdat-half', 'cut half way through the mdat (no moov)', 'the first 50,000 bytes', () => source.subarray(0, 50000));
add('cut-before-moov', 'the mdat whole and no moov', 'the first 100,994 bytes (the moov starts there)', () => source.subarray(0, 100994));
add('cut-in-moov-half', 'the moov cut half way', 'the first 102,600 bytes', () => source.subarray(0, 102600));
add('cut-in-stbl', 'cut inside the video sample tables', 'the first 102,000 bytes', () => source.subarray(0, 102000));
add('cut-last-byte', 'the file one byte short at its end', 'all but the last byte', () => source.subarray(0, source.length - 1));

// -- box sizes
add('moov-size-past-end', 'the moov box claims 1,000,000 bytes more than the file has', 'the moov\'s 32-bit size += 1,000,000', () => { const b = copy(), m = box(b, 'moov'); put32(b, m.at, m.size + 1000000); return b; });
add('moov-size-2g', 'the moov box claims 0x7fffffff bytes', 'the moov\'s 32-bit size = 0x7fffffff', () => { const b = copy(), m = box(b, 'moov'); put32(b, m.at, 0x7fffffff); return b; });
add('mdat-size-past-end', 'the mdat box claims about three times the file', 'the mdat\'s size = 300,000', () => { const b = copy(), m = box(b, 'mdat'); put32(b, m.at, 300000); return b; });
add('mdat-size-1-huge', 'the mdat box uses the 64-bit size and claims 2^62 bytes; the file also gets 8 bytes longer, so every chunk offset is 8 early (damaged twice, on purpose)', 'the mdat\'s header rewritten: size 1, "mdat", a 64-bit size of 2^62, then the old payload', () => {
	const m = box(source, 'mdat');
	const head = Buffer.alloc(16);

	head.writeUInt32BE(1, 0);
	head.write('mdat', 4, 'latin1');
	head.writeBigUInt64BE(1n << 62n, 8);

	return Buffer.concat([source.subarray(0, m.at), head, source.subarray(m.at + 8)]);
});
add('mdat-size-zero', 'the mdat box with size 0 ("to the end of the file"), which swallows the moov', 'the mdat\'s size = 0', () => { const b = copy(), m = box(b, 'mdat'); put32(b, m.at, 0); return b; });
add('box-size-4', 'a box with a size under 8 (the moov)', 'the moov\'s size = 4', () => { const b = copy(); put32(b, box(b, 'moov').at, 4); return b; });
add('trak-size-past-moov', 'the video trak claims more than the moov holds', 'the first trak\'s size += 100,000', () => { const b = copy(), t = vt(b); put32(b, t.at, t.size + 100000); return b; });
add('stbl-size-past-parent', 'the sample table box claims more than its parent holds', 'the video stbl\'s size += 5,000', () => { const b = copy(), s = st(b, 'mdia/minf/stbl'); put32(b, s.at, s.size + 5000); return b; });
add('stsd-size-zero', 'the sample description box with size 0 inside a trak', 'the video stsd\'s size = 0', () => { const b = copy(); put32(b, st(b, 'mdia/minf/stbl/stsd').at, 0); return b; });
add('moov-nested-same', 'a second "moov" box inside the moov (its size covers its own rest)', 'the udta box\'s type rewritten to "moov"', () => { const b = copy(), u = box(b, 'moov').kids.find((x) => x.type === 'udta'); b.write('moov', u.at + 4, 'latin1'); return b; });

// -- sizes of the picture
add('tkhd-65535x65535', 'the track header says the picture is 65535 x 65535', 'the video tkhd\'s width and height = 0xFFFF0000 (16.16)', () => { const b = copy(), t = st(b, 'tkhd'); put32(b, body(t) + 76, 0xFFFF0000); put32(b, body(t) + 80, 0xFFFF0000); return b; });
add('tkhd-0x0', 'the track header says the picture is 0 x 0', 'the video tkhd\'s width and height = 0', () => { const b = copy(), t = st(b, 'tkhd'); put32(b, body(t) + 76, 0); put32(b, body(t) + 80, 0); return b; });
add('avc1-65535x65535', 'the sample entry says 65535 x 65535', 'the avc1\'s width and height = 65535', () => { const b = copy(), a = st(b, 'mdia/minf/stbl/stsd/avc1'); b.writeUInt16BE(65535, body(a) + 24); b.writeUInt16BE(65535, body(a) + 26); return b; });
add('avc1-0x0', 'the sample entry says 0 x 0', 'the avc1\'s width and height = 0', () => { const b = copy(), a = st(b, 'mdia/minf/stbl/stsd/avc1'); b.writeUInt16BE(0, body(a) + 24); b.writeUInt16BE(0, body(a) + 26); return b; });
add('sps-65520x65520', 'the H.264 sequence parameter set (in avcC) says 4095 x 4095 macroblocks: 65,520 x 65,520 pixels', 'the SPS\'s pic_width_in_mbs_minus1 and pic_height_in_map_units_minus1 re-written to 4094, the box sizes fixed', () => withSps(copy(), 4094, 4094));
add('sps-4096x4096', 'the SPS says 256 x 256 macroblocks: 4,096 x 4,096 pixels (16.7 million)', 'the SPS\'s two numbers re-written to 255', () => withSps(copy(), 255, 255));
add('sps-16x16', 'the SPS says 1 x 1 macroblock: 16 x 16 pixels, while the track says 320 x 180', 'the SPS\'s two numbers re-written to 0', () => withSps(copy(), 0, 0));
add('sps-width-only-huge', 'the SPS says 8191 macroblocks wide (131,056 pixels) and 11 high', 'the SPS\'s width number 8190, the height number 10', () => withSps(copy(), 8190, 10));

// -- times, rates, counts
add('mvhd-timescale-0', 'the movie header\'s time scale is 0', 'the mvhd\'s timescale = 0', () => { const b = copy(); put32(b, body(box(b, 'moov/mvhd')) + 12, 0); return b; });
add('mvhd-duration-100h', 'the movie header claims 100 hours', 'the mvhd\'s duration = 360,000 x its time scale', () => { const b = copy(), m = box(b, 'moov/mvhd'); put32(b, body(m) + 16, Math.min(0xffffffff, b.readUInt32BE(body(m) + 12) * 360000)); return b; });
add('mdhd-timescale-0', 'the video media header\'s time scale is 0', 'the video mdhd\'s timescale = 0', () => { const b = copy(); put32(b, body(st(b, 'mdia/mdhd')) + 12, 0); return b; });
add('mdhd-duration-max', 'the video media header\'s duration is 0xFFFFFFFF', 'the video mdhd\'s duration = 0xFFFFFFFF', () => { const b = copy(); put32(b, body(st(b, 'mdia/mdhd')) + 16, 0xffffffff); return b; });
add('stts-count-2g', 'the time-to-sample table claims 2^31 entries (it holds one)', 'the video stts\'s entry count = 0x7fffffff', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stts')) + 4, 0x7fffffff); return b; });
add('stts-delta-0', 'every frame lasts 0 ticks', 'the video stts\'s sample delta = 0', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stts')) + 12, 0); return b; });
add('stts-delta-max', 'every frame lasts 0xFFFFFFFF ticks', 'the video stts\'s sample delta = 0xFFFFFFFF', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stts')) + 12, 0xffffffff); return b; });
add('stts-samplecount-2g', 'the first time run claims 2^31 samples', 'the video stts\'s first sample count = 0x7fffffff', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stts')) + 8, 0x7fffffff); return b; });

// -- the sample tables point past the end, or say something that cannot be
add('stsz-count-2g', 'the sample size table claims 2^31 samples (it holds about 180)', 'the video stsz\'s sample count = 0x7fffffff', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsz')) + 8, 0x7fffffff); return b; });
add('stsz-one-size-max', 'one sample claims 0xFFFFFFFF bytes', 'the 30th entry of the video stsz = 0xFFFFFFFF', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsz')) + 12 + 29 * 4, 0xffffffff); return b; });
add('stsz-one-size-past-end', 'one sample claims to run past the end of the file', 'the 30th entry of the video stsz = 200,000', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsz')) + 12 + 29 * 4, 200000); return b; });
add('stsz-fixed-size-huge', 'every sample claims the same size, 0x7fffffff (the fixed-size field)', 'the video stsz\'s sample_size = 0x7fffffff', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsz')) + 4, 0x7fffffff); return b; });
add('stsz-zero-length-sample', 'one sample has length 0', 'the 30th entry of the video stsz = 0', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsz')) + 12 + 29 * 4, 0); return b; });
add('stsz-first-sample-zero', 'the first sample (the key picture) has length 0', 'the first entry of the video stsz = 0', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsz')) + 12, 0); return b; });
add('stsz-count-short', 'the sample size table says 5 samples fewer than the file has (samples missing at the end)', 'the video stsz\'s sample count -= 5', () => { const b = copy(), z = body(st(b, 'mdia/minf/stbl/stsz')); put32(b, z + 8, b.readUInt32BE(z + 8) - 5); return b; });
add('stco-first-past-end', 'the first chunk offset points past the end of the file', 'the first entry of the video stco = file size + 1000', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stco')) + 8, source.length + 1000); return b; });
add('stco-first-zero', 'the first chunk offset is 0 (the file\'s own header is read as picture data)', 'the first entry of the video stco = 0', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stco')) + 8, 0); return b; });
add('stco-max', 'a chunk offset of 0xFFFFFFFF', 'the 10th entry of the video stco = 0xFFFFFFFF', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stco')) + 8 + 9 * 4, 0xffffffff); return b; });
add('stco-count-2g', 'the chunk offset table claims 2^31 entries', 'the video stco\'s entry count = 0x7fffffff', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stco')) + 4, 0x7fffffff); return b; });
add('stco-count-short', 'the chunk offset table has fewer entries than the sample table needs (chunks missing)', 'the video stco\'s entry count -= 10', () => { const b = copy(), z = body(st(b, 'mdia/minf/stbl/stco')); put32(b, z + 4, b.readUInt32BE(z + 4) - 10); return b; });
add('stsc-per-chunk-huge', 'a chunk claims 2^31 samples', 'the video stsc\'s first samples_per_chunk = 0x7fffffff', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsc')) + 12, 0x7fffffff); return b; });
add('stsc-first-chunk-0', 'the first chunk number is 0 (chunks count from 1)', 'the video stsc\'s first first_chunk = 0', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsc')) + 8, 0); return b; });
add('stsc-count-2g', 'the sample-to-chunk table claims 2^31 entries', 'the video stsc\'s entry count = 0x7fffffff', () => { const b = copy(); put32(b, body(st(b, 'mdia/minf/stbl/stsc')) + 4, 0x7fffffff); return b; });
add('stss-past-count', 'the key-picture table names a sample number that does not exist', 'the video stss\'s last entry = 0x7fffffff', () => { const b = copy(), s = st(b, 'mdia/minf/stbl/stss'); const n = b.readUInt32BE(body(s) + 4); put32(b, body(s) + 8 + (n - 1) * 4, 0x7fffffff); return b; });

// -- the pictures' own bytes: a damaged NAL
add('nal-bytes-flipped', 'the middle of one picture\'s data is damaged', '30 bytes in the middle of the 30th video sample XOR 0xFF', () => { const b = copy(), { s } = nal(b, 29); for (let i = 0; i < 30; i++) b[s.off + 20 + Math.floor(s.size / 2) + i] ^= 0xff; return b; });
add('nal-key-picture-flipped', 'the first (key) picture\'s data is damaged', '30 bytes in the middle of the first video sample XOR 0xFF', () => { const b = copy(), { s } = nal(b, 0); for (let i = 0; i < 30; i++) b[s.off + Math.floor(s.size / 2) + i] ^= 0xff; return b; });
add('nal-length-past-sample', 'the first NAL of one picture says it is longer than the sample', 'the 4-byte NAL length at the start of the 30th sample = its sample size + 1000', () => { const b = copy(), { s } = nal(b, 29); put32(b, s.off, s.size + 1000); return b; });
add('nal-length-max', 'the first NAL of one picture says 0xFFFFFFFF bytes', 'the 4-byte NAL length at the start of the 30th sample = 0xFFFFFFFF', () => { const b = copy(), { s } = nal(b, 29); put32(b, s.off, 0xffffffff); return b; });
add('nal-length-zero', 'the first NAL of one picture has length 0', 'the 4-byte NAL length at the start of the 30th sample = 0', () => { const b = copy(), { s } = nal(b, 29); put32(b, s.off, 0); return b; });
add('nal-forbidden-bit', 'the first NAL of one picture has its forbidden bit set', 'bit 7 of the NAL header byte of the 30th sample set', () => { const b = copy(), { s } = nal(b, 29); b[s.off + 4] |= 0x80; return b; });
add('nal-type-0', 'the first NAL of one picture has type 0 (unspecified)', 'the NAL header byte of the 30th sample: type bits = 0', () => { const b = copy(), { s } = nal(b, 29); b[s.off + 4] &= 0xe0; return b; });
add('nal-type-31', 'the first NAL of one picture has type 31', 'the NAL header byte of the 30th sample: type bits = 31', () => { const b = copy(), { s } = nal(b, 29); b[s.off + 4] |= 0x1f; return b; });
add('sample-all-ff', 'one whole picture is 0xFF bytes', 'the 30th video sample overwritten with 0xFF', () => { const b = copy(), { s } = nal(b, 29); b.fill(0xff, s.off, s.off + s.size); return b; });
add('sample-all-zero', 'one whole picture is zero bytes', 'the 30th video sample overwritten with 0', () => { const b = copy(), { s } = nal(b, 29); b.fill(0, s.off, s.off + s.size); return b; });
add('key-sample-all-zero', 'the key picture is zero bytes (every later picture depends on it)', 'the first video sample overwritten with 0', () => { const b = copy(), { s } = nal(b, 0); b.fill(0, s.off, s.off + s.size); return b; });
add('avcC-nal-length-size-1', 'the avcC says the NAL length prefix is 1 byte (the data has 4)', 'the avcC\'s lengthSizeMinusOne = 0', () => { const b = copy(), a = st(b, 'mdia/minf/stbl/stsd/avc1/avcC'); b[body(a) + 4] = 0xfc; return b; });
add('avcC-sps-length-past', 'the avcC\'s SPS length runs past the box', 'the avcC\'s SPS length = 65535', () => { const b = copy(), a = st(b, 'mdia/minf/stbl/stsd/avc1/avcC'); b.writeUInt16BE(65535, body(a) + 6); return b; });
add('avcC-no-sps', 'the avcC holds no SPS', 'the avcC\'s SPS count = 0', () => { const b = copy(), a = st(b, 'mdia/minf/stbl/stsd/avc1/avcC'); b[body(a) + 5] = 0xe0; return b; });
add('avcC-version-9', 'the avcC has configuration version 9', 'the avcC\'s first byte = 9', () => { const b = copy(), a = st(b, 'mdia/minf/stbl/stsd/avc1/avcC'); b[body(a)] = 9; return b; });

// -- the sound
add('audio-rate-0', 'the sound entry says 0 Hz', 'the mp4a\'s sample rate (16.16) = 0', () => { const b = copy(), a = at_(b, 'mdia/minf/stbl/stsd/mp4a'); put32(b, body(a) + 24, 0); return b; });
add('audio-rate-max', 'the sound entry says 65535 Hz (the most a sample entry holds)', 'the mp4a\'s sample rate (16.16) = 0xFFFF0000', () => { const b = copy(), a = at_(b, 'mdia/minf/stbl/stsd/mp4a'); put32(b, body(a) + 24, 0xFFFF0000); return b; });
add('audio-channels-255', 'the sound entry says 255 channels', 'the mp4a\'s channel count = 255', () => { const b = copy(), a = at_(b, 'mdia/minf/stbl/stsd/mp4a'); b.writeUInt16BE(255, body(a) + 16); return b; });
add('audio-channels-0', 'the sound entry says 0 channels', 'the mp4a\'s channel count = 0', () => { const b = copy(), a = at_(b, 'mdia/minf/stbl/stsd/mp4a'); b.writeUInt16BE(0, body(a) + 16); return b; });
add('audio-stsz-zero', 'one sound sample has length 0', 'the 40th entry of the sound stsz = 0', () => { const b = copy(); put32(b, body(at_(b, 'mdia/minf/stbl/stsz')) + 12 + 39 * 4, 0); return b; });
add('audio-stsz-max', 'one sound sample claims 0xFFFFFFFF bytes', 'the 40th entry of the sound stsz = 0xFFFFFFFF', () => { const b = copy(); put32(b, body(at_(b, 'mdia/minf/stbl/stsz')) + 12 + 39 * 4, 0xffffffff); return b; });
add('audio-stco-past-end', 'the sound\'s first chunk offset points past the end', 'the first entry of the sound stco = file size + 1000', () => { const b = copy(); put32(b, body(at_(b, 'mdia/minf/stbl/stco')) + 8, source.length + 1000); return b; });
add('audio-esds-flipped', 'the AAC decoder configuration is damaged', 'the mp4a\'s esds box (its last 24 bytes) XOR 0xFF', () => { const b = copy(), e = at_(b, 'mdia/minf/stbl/stsd/mp4a/esds'); for (let i = e.at + e.size - 24; i < e.at + e.size; i++) b[i] ^= 0xff; return b; });
add('audio-frame-flipped', 'one sound frame\'s data is damaged', '40 bytes in the first AAC sample XOR 0xFF', () => { const b = copy(), s = samples(b, audioTrak(b))[0]; for (let i = 0; i < Math.min(40, s.size); i++) b[s.off + i] ^= 0xff; return b; });

// -- not what the name says
add('png-named-mp4', 'the start of a PNG under an .mp4 name', 'the 8 bytes of a PNG\'s signature and 3,992 zero bytes', () => Buffer.concat([Buffer.from([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]), Buffer.alloc(3992)]));
add('zeros-1mb', 'a megabyte of zeros', '1,048,576 zero bytes', () => Buffer.alloc(1048576));
add('ftyp-brand-unknown', 'a valid layout whose major brand is not one a player knows', 'the ftyp\'s major brand and its compatible brands = "zzzz"', () => { const b = copy(), f = box(b, 'ftyp'); b.write('zzzz', f.at + 8, 'latin1'); for (let i = f.at + 16; i + 4 <= f.at + f.size; i += 4) b.write('zzzz', i, 'latin1'); return b; });
add('avi-bytes-named-mp4', 'the start of an AVI under an .mp4 name', '"RIFF", a size, "AVI LIST" and zeros: 4,096 bytes', () => { const b = Buffer.alloc(4096); b.write('RIFF', 0, 'latin1'); b.writeUInt32LE(4088, 4); b.write('AVI LIST', 8, 'latin1'); return b; });

// ---- THE LOCKS (added 2026-12-21, for the system's FFmpeg): the editor names the containers and codecs it takes (format_whitelist, codec_whitelist), takes the two decoders by name, and lets no data
// reference open a second file. The system's FFmpeg holds hundreds of decoders, and a file names its streams' codecs itself, so each lock gets files that would walk through it if it were open:
//   lock-*            the film must be REFUSED (tools/ffmpeg-hostile-run.sh fails the run when one is imported): a picture stream of another codec, or another demuxer's file under an .mp4 name
//   swap-audio-*      the sound is of another codec: it is no sound, and the film imports without one (never refused, never a crash)
//   probe-*           a second stream of another codec, and a data reference naming a path: the film imports through its H.264 stream; no verdict can show that the other decoder was kept out,
//                     tools/ffmpeg-whitelist-check.sh measures that in the probe (whitelist_probe.c), and these files run under the sanitizers all the same
// Each is the clip with ONE change, and a SELF-CHECK reads the made file back: it is the same length (or the stated one), the boxes still parse as the clip's do, and only the stated bytes changed,
// so a refusal can only be the lock's and never damage of ours.
const sameExcept = (made, allowed) => {
	if (made.length !== source.length) throw new Error('the made file is not as long as the clip');
	let changed = 0;
	for (let i = 0; i < made.length; i++) if (made[i] !== source[i]) { if (!allowed(i)) throw new Error('a byte changed that should not have, at ' + i); changed++; }
	if (changed === 0) throw new Error('nothing changed');
	return made;
};
const entryAt = (trak, video) => sub(trak, video ? 'mdia/minf/stbl/stsd/avc1' : 'mdia/minf/stbl/stsd/mp4a');
// The place of the object type byte inside the sound's esds box, found by reading its descriptors (tag 3 the ES descriptor, tag 4 the decoder configuration, whose first byte is the object type). FFmpeg's MOV reader
// takes an MPEG-4 sound's codec from that byte (0x40 is AAC) and lets it overrule the four letters of the sample entry, so swapping the letters alone leaves the sound AAC (found by measuring, 2026-12-21).
function objectTypeAt(b, esds) {
	let p = body(esds) + 4;                 // past the box's version and flags
	const end = esds.at + esds.size;
	const length = () => { let n = 0; for (let k = 0; k < 4; k++) { if (p >= end) throw new Error('the esds is cut short'); const c = b[p++]; n = (n << 7) | (c & 0x7f); if (!(c & 0x80)) return n; } throw new Error('an esds length of more than 4 bytes'); };
	if (b[p++] !== 0x03) throw new Error('the esds has no ES descriptor first');
	length();
	p += 2;                                 // ES_ID
	const flags = b[p++];
	if (flags & 0x80) p += 2;
	if (flags & 0x40) p += 1 + b[p];
	if (flags & 0x20) p += 2;
	if (b[p++] !== 0x04) throw new Error('the esds has no decoder configuration after the ES descriptor');
	length();
	if (p >= end || b[p] !== 0x40) throw new Error('the esds object type is not AAC (0x40) as the clip has it');
	return p;
}
// swapEntry(letters, video, objectType): the sample entry's four letters, and for a sound the esds object type byte too (null leaves it)
function swapEntry(fourcc, video, objectType) {
	const b = copy(), tr = video ? videoTrak(b) : audioTrak(b), e = entryAt(tr, video);
	let oti = -1;
	b.write(fourcc, e.at + 4, 'latin1');
	if (objectType !== null && objectType !== undefined) {
		oti = objectTypeAt(b, sub(tr, 'mdia/minf/stbl/stsd/mp4a/esds'));
		b[oti] = objectType;
	}
	return sameExcept(b, (i) => (i >= e.at + 4 && i < e.at + 8) || i === oti);
}
for (const [name, fourcc, what] of [['mp4v', 'mp4v', 'MPEG-4 part 2'], ['vp09', 'vp09', 'VP9'], ['hvc1', 'hvc1', 'HEVC'], ['mjpa', 'mjpa', 'Motion JPEG']]) {
	add('lock-video-' + name, 'the picture\'s sample entry names ' + what + ' ("' + fourcc + '") over H.264 data: the editor takes H.264 only, and its decoder must never be reached', 'the video sample entry\'s four letters avc1 -> ' + fourcc, () => swapEntry(fourcc, true));
}
for (const [name, fourcc, what, oti] of [['mp3', '.mp3', 'MP3', 0x6b], ['alac', 'alac', 'Apple Lossless', 0xff], ['ac3', 'ac-3', 'AC-3', 0xa5]]) {
	add('swap-audio-' + name, 'the sound\'s sample entry names ' + what + ' ("' + fourcc + '", and its esds object type 0x' + oti.toString(16) + ', which FFmpeg lets overrule the letters) over AAC data: no sound the editor takes, so the film imports silent', 'the sound sample entry\'s four letters mp4a -> ' + fourcc + ' and the esds object type 0x40 -> 0x' + oti.toString(16), () => swapEntry(fourcc, false, oti));
}

// a second picture stream, of MPEG-4: the video trak copied whole into the moov with its sample entry swapped and a track number of its own. Its samples are the first stream's bytes (the same chunks).
add('probe-second-video-mp4v', 'a second picture stream beside the H.264 one, naming MPEG-4: the probe is asked to open its decoder, which the whitelist must refuse; the film imports through its H.264 stream', 'the video trak copied once more into the moov, its avc1 -> mp4v and its track number = 9', () => {
	const b = copy(), moov = box(b, 'moov'), t0 = videoTrak(b), tkhd = sub(t0, 'tkhd'), entry = entryAt(t0, true);
	const piece = Buffer.from(b.subarray(t0.at, t0.at + t0.size));

	if (b[body(tkhd)] !== 0) throw new Error('the tkhd is not version 0');

	piece.write('mp4v', entry.at - t0.at + 4, 'latin1');
	piece.writeUInt32BE(9, body(tkhd) - t0.at + 12);

	const out = resize(b, moov, Buffer.concat([b.subarray(body(moov), moov.at + moov.size), piece]));
	const traks = All(tree(out), 'trak');

	if (traks.length !== 3 || out.length !== source.length + piece.length) throw new Error('the second picture stream does not read back as made');

	return out;
});

// a data reference that names a path: the dref's one entry is an external "url " with a location, not the self-contained one. FFmpeg opens it only when asked to (enable_drefs), and the library opens no file at all.
add('probe-dref-external-path', 'the picture\'s data reference names a file path outside the film ("/etc/hostname"): nothing is opened, the film reads from its own bytes', 'the video dref\'s one entry rewritten: a "url " box, flags 0, the path', () => {
	const b = copy(), dref = st(b, 'mdia/minf/dinf/dref'), location = Buffer.from('/etc/hostname\0', 'latin1');
	const entry = Buffer.alloc(12 + location.length);

	entry.writeUInt32BE(entry.length, 0);
	entry.write('url ', 4, 'latin1');
	// 4 bytes of version and flags (flags 0: NOT self-contained), then the location
	location.copy(entry, 12);

	const head = Buffer.alloc(8);

	head.writeUInt32BE(1, 4);

	const out = resize(b, dref, Buffer.concat([head, entry]));

	if (All(tree(out), 'trak').length !== 2) throw new Error('the dref file does not read back as made');

	return out;
});

// another demuxer's file under an .mp4 name: the start of a Matroska file, an FLV file, an MPEG transport stream and a GIF. The format whitelist must stop each at the open.
const padTo = (head, n) => Buffer.concat([head, Buffer.alloc(Math.max(0, n - head.length))]);
add('lock-container-mkv', 'the start of a Matroska file (an EBML header naming "matroska") under an .mp4 name', 'the EBML header, an unknown-size Segment and zeros: 4,096 bytes', () => padTo(Buffer.concat([
	Buffer.from([0x1a, 0x45, 0xdf, 0xa3, 0xa3, 0x42, 0x86, 0x81, 0x01, 0x42, 0xf7, 0x81, 0x01, 0x42, 0xf2, 0x81, 0x04, 0x42, 0xf3, 0x81, 0x08, 0x42, 0x82, 0x88]), Buffer.from('matroska', 'latin1'),
	Buffer.from([0x42, 0x87, 0x81, 0x04, 0x42, 0x85, 0x81, 0x02, 0x18, 0x53, 0x80, 0x67, 0x01, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff])]), 4096));
add('lock-container-flv', 'the start of an FLV file under an .mp4 name', '"FLV", version 1, audio and video flags, the header size 9, a first back-pointer of 0 and zeros: 4,096 bytes', () => padTo(Buffer.from([0x46, 0x4c, 0x56, 0x01, 0x05, 0x00, 0x00, 0x00, 0x09, 0x00, 0x00, 0x00, 0x00]), 4096));
add('lock-container-ts', 'an MPEG transport stream under an .mp4 name: 40 packets of 188 bytes, each starting with the sync byte 0x47', '40 packets of the sync byte, a packet identifier of 0x100 and 0xFF fill', () => {
	const packets = [];

	for (let i = 0; i < 40; i++) {
		const packet = Buffer.alloc(188, 0xff);

		packet[0] = 0x47; packet[1] = 0x41; packet[2] = 0x00; packet[3] = 0x10 | (i & 15);
		packets.push(packet);
	}

	return Buffer.concat(packets);
});
add('lock-container-gif', 'a GIF (1 x 1 picture) under an .mp4 name', 'a whole 1 x 1 GIF89a file of 35 bytes', () => Buffer.concat([Buffer.from('GIF89a', 'latin1'), Buffer.from([0x01, 0x00, 0x01, 0x00, 0x80, 0x00, 0x00, 0xff, 0xff, 0xff, 0x00, 0x00, 0x00, 0x2c, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00, 0x01, 0x00, 0x00, 0x02, 0x02, 0x44, 0x01, 0x00, 0x3b])]));

// ---- the command line: the names are the table's, never the argument -----------------------------------------------------------------------------------------------------------------------
const asked = process.argv[2];
let names = Object.keys(R);

if (asked !== undefined) {
	names = names.filter((n) => n === asked);

	if (names.length === 0) {
		console.error('no such recipe: it is one of ' + Object.keys(R).join(', '));
		process.exit(2);
	}
}

fs.mkdirSync(kOut, { recursive: true });

const rows = [];

for (const name of names) {
	let made;

	try {
		made = R[name].make();
	} catch (e) {
		console.error(name + ': ' + e.message);
		process.exit(1);
	}

	fs.writeFileSync(path.join(kOut, name + '.mp4'), made);
	rows.push({ name, size: made.length, sha: sha(made), what: R[name].what, how: R[name].how });
	console.log(name + '.mp4  ' + made.length + ' bytes  ' + sha(made).slice(0, 16));
}

if (asked === undefined) {
	let md = '# The hostile MP4 files (made by make-hostile-mp4.js from source/clip.mp4, 12-21)\n\nSource: `source/clip.mp4`, 104,284 bytes, sha256 `' + sha(source) + '` (320 x 180 H.264 + AAC, 6 s). Each row is the source with one change (or one cut); `control-clip` is the source itself and must decode. Every file is made again, byte for byte, by `node make-hostile-mp4.js` (the script is deterministic).\n\n| file | bytes | sha256 | what it is | how it is made |\n|---|---|---|---|---|\n';

	for (const r of rows) {
		md += '| out/' + r.name + '.mp4 | ' + r.size + ' | ' + r.sha + ' | ' + r.what.replace(/\|/g, '/') + ' | ' + r.how.replace(/\|/g, '/') + ' |\n';
	}

	fs.writeFileSync(path.join(__dirname, 'rows.md'), md);
	console.log(rows.length + ' files, rows.md written');
}
