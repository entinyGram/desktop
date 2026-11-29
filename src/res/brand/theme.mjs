import fs from 'node:fs';
import path from 'node:path';
import zlib from 'node:zlib';
import { Hct, argbFromHex, hexFromArgb } from '@material/material-color-utilities';
import { Resvg } from '@resvg/resvg-js';

const here = import.meta.dirname;
const tree = path.resolve(here, '../../../worktree/Telegram');

const BRAND = '#f20c3c';
const seed = Hct.fromInt(argbFromHex(BRAND));
const oliveHue = Hct.fromInt(argbFromHex('#b9cf7a')).hue;
const semantic = /historyPeer\d|msgFile[1-4]|settingsIconBg|premium|Good|credits|statistics/;
const onPrimary = /^(activeButton(Secondary)?Fg(Over)?|dialogs(Unread|VerifiedIcon)Fg(Active|Over)?|overviewCheckFgActive|profileVerifiedCheckFg|sideBarBadgeFg)$/;

// entiny: the tdesktop accent colorizer only moves colors within 15 HSV degrees of the accent, without wraparound.
function followAccent(hex) {
	let [r, g, b] = [1, 3, 5].map((i) => parseInt(hex.slice(i, i + 2), 16));
	const min = Math.min(g, b);
	if (r > min) {
		g = min;
		b = Math.max(Math.round(g + (r - g) * 13 / 60), g + 1);
		b = Math.min(b, r);
	}
	return '#' + [r, g, b].map((v) => v.toString(16).padStart(2, '0')).join('');
}

const tinted = (chroma, tone) => followAccent(hexFromArgb(Hct.from(seed.hue, chroma, tone).toInt()));
const hueGap = (a, b) => Math.min(Math.abs(a - b), 360 - Math.abs(a - b));
const toneOf = (hex) => Hct.fromInt(argbFromHex(hex)).tone;
const SURFACE_TONE = 40;

function blacken(lines) {
	const floor = toneOf(lines.find((line) => line.startsWith('windowBg: ')).slice(10, 17));
	return lines.map((line) => line.replace(/#[0-9a-f]{6}/i, (hex) => {
		const { hue, chroma, tone } = Hct.fromInt(argbFromHex(hex));
		if (chroma >= 30 || tone >= SURFACE_TONE) {
			return hex;
		}
		const next = Math.max(tone - floor, 0) * SURFACE_TONE / (SURFACE_TONE - floor);
		return next < 0.5 ? '#000000' : followAccent(hexFromArgb(Hct.from(hue, chroma, next).toInt()));
	}));
}

function recolor(key, hex, dark) {
	const color = Hct.fromInt(argbFromHex(hex));
	const { chroma, tone, hue } = color;
	const neutral = chroma < 14 && hue >= 60 && hue <= 160 && tone < 99.5;
	if (!neutral && !(chroma >= 14 && hueGap(hue, oliveHue) <= 22)) {
		return null;
	}
	if (dark && tone < 35 && onPrimary.test(key)) {
		return '#ffffff';
	}
	if (dark && /^msgOutBg/.test(key)) {
		return tinted(20, tone);
	}
	if (neutral) {
		return tinted(Math.min(chroma * 0.6, 7), tone);
	}
	if (chroma < 30) {
		return tinted(chroma * 0.9, tone);
	}
	if (key.includes('Fg')) {
		return dark ? tinted(48, Math.max(tone, 75)) : tinted(seed.chroma, Math.min(tone, 45));
	}
	const shift = key.includes('Ripple') ? -8 : key.includes('Over') ? 4 : 0;
	if (dark) {
		return tone > 55 ? tinted(seed.chroma, seed.tone + shift) : tinted(chroma, tone);
	}
	return tinted(seed.chroma, Math.min(Math.max(tone, 44), seed.tone) + shift);
}

const shared = {
	windowBgActive: BRAND,
	windowFgActive: '#ffffff',
	activeButtonBg: BRAND,
	activeButtonFg: '#ffffff',
	activeButtonFgOver: '#ffffff',
	activeLineFg: 'windowBgActive',
	titleBg: 'windowBg',
	titleBgActive: 'windowBg',
	titleButtonBg: 'windowBg',
	titleButtonBgActive: 'windowBg',
	dialogsUnreadBg: 'windowBgActive',
	dialogsUnreadFg: '#ffffff',
};

const extra = {
	botKbPrimaryBg: `${BRAND}cc`,
	botKbInlinePrimaryBg: `${BRAND}b3`,
	currencyFg: 'windowActiveTextFg',
};

function build(source, dark, amoled) {
	const text = fs.readFileSync(path.join(here, 'materialgram', source), 'utf8');
	const seen = new Set();
	const lines = [];
	for (const line of text.split(/\r?\n/)) {
		const match = line.match(/^([A-Za-z0-9_]+):\s*([^;]+);/);
		if (!match) {
			continue;
		}
		const [, key, raw] = match;
		seen.add(key);
		let value = raw.trim();
		const hex = value.match(/^(#[0-9a-fA-F]{6})([0-9a-fA-F]{2})?$/);
		if (shared[key]) {
			value = shared[key];
		} else if (hex && !semantic.test(key)) {
			const next = recolor(key, hex[1], dark);
			if (next) {
				value = next + (hex[2] ?? '');
			}
		}
		lines.push(`${key}: ${value};`);
	}
	for (const [key, value] of Object.entries({ ...shared, ...extra })) {
		if (!seen.has(key)) {
			lines.push(`${key}: ${value};`);
		}
	}
	assertReferences(source, lines);
	return (amoled ? blacken(lines) : lines).join('\n') + '\n';
}

// entiny: the theme loader silently skips a reference to a key that is not defined above it.
function assertReferences(source, lines) {
	const defined = new Set();
	for (const line of lines) {
		const [key, value] = line.slice(0, -1).split(': ');
		if (!value.startsWith('#') && !defined.has(value)) {
			throw new Error(`${source}: ${key} refers to ${value} before it is defined`);
		}
		defined.add(key);
	}
}

function zip(files) {
	const locals = [];
	const central = [];
	let offset = 0;
	for (const [name, data] of files) {
		const crc = zlib.crc32(data);
		const local = Buffer.alloc(30);
		local.writeUInt32LE(0x04034b50, 0);
		local.writeUInt16LE(20, 4);
		local.writeUInt16LE(0x21, 12);
		local.writeUInt32LE(crc, 14);
		local.writeUInt32LE(data.length, 18);
		local.writeUInt32LE(data.length, 22);
		local.writeUInt16LE(name.length, 26);
		const entry = Buffer.alloc(46);
		entry.writeUInt32LE(0x02014b50, 0);
		entry.writeUInt16LE(20, 4);
		entry.writeUInt16LE(20, 6);
		entry.writeUInt16LE(0x21, 14);
		entry.writeUInt32LE(crc, 16);
		entry.writeUInt32LE(data.length, 20);
		entry.writeUInt32LE(data.length, 24);
		entry.writeUInt16LE(name.length, 28);
		entry.writeUInt32LE(offset, 42);
		locals.push(local, Buffer.from(name), data);
		central.push(entry, Buffer.from(name));
		offset += local.length + name.length + data.length;
	}
	const directory = Buffer.concat(central);
	const end = Buffer.alloc(22);
	end.writeUInt32LE(0x06054b50, 0);
	end.writeUInt16LE(files.length, 8);
	end.writeUInt16LE(files.length, 10);
	end.writeUInt32LE(directory.length, 12);
	end.writeUInt32LE(offset, 16);
	return Buffer.concat([...locals, directory, end]);
}

for (const [source, target, dark, amoled] of [
	['dark.tdesktop-palette', 'entiny-dark.tdesktop-theme', true],
	['dark.tdesktop-palette', 'entiny-amoled.tdesktop-theme', true, true],
	['day.tdesktop-palette', 'entiny-light.tdesktop-theme', false],
]) {
	const colors = build(source, dark, amoled);
	const surface = colors.match(/^windowBg: (#[0-9a-f]{6});/m)[1];
	const background = new Resvg(`<svg xmlns="http://www.w3.org/2000/svg" width="64" height="64"><rect width="64" height="64" fill="${surface}"/></svg>`).render().asPng();
	fs.writeFileSync(path.join(tree, 'Resources', target), zip([
		['colors.tdesktop-theme', Buffer.from(colors)],
		['background.png', background],
	]));
	console.log(`${target}: ${colors.trimEnd().split('\n').length} colors`);
}
