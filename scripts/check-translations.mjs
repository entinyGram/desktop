import fs from 'node:fs';
import path from 'node:path';

const root = path.resolve(import.meta.dirname, '..');
const additions = [
	'ar', 'bn', 'ckb', 'fa', 'fil', 'hi', 'ja', 'kk', 'ko',
	'ne', 'ps', 'sw', 'tg', 'tk', 'tr', 'ur', 'uz', 'vi',
];
const languages = ['uk', 'ru', ...additions];

// These optional strings belong to desktop PRs #5, #7 and #8.
// Once present in English they go through the normal checks above the unknown-key check.
const companionKeys = new Set([
	'lng_entiny_copy_markdown',
	'lng_entiny_multi_stash',
	'lng_entiny_desc_multi_stash',
	'lng_entiny_stash_full',
	'lng_entiny_stash_busy',
	'lng_entiny_voice_effects',
	'lng_entiny_voice_original',
	'lng_entiny_voice_echo',
	'lng_entiny_voice_robot',
	'lng_entiny_voice_radio',
	'lng_entiny_voice_tremolo',
	'lng_entiny_voice_working',
	'lng_entiny_voice_failed',
	'lng_entiny_voice_hint',
	'lng_entiny_voice_effects_about',
]);

function read(file) {
	const keys = new Map();
	const pattern = /^"(lng_entiny_[A-Za-z0-9_#]+)"\s*=\s*"((?:[^"\\]|\\.)*)";\s*$/;
	for (const line of fs.readFileSync(path.join(root, file), 'utf8').split(/\r?\n/)) {
		if (!line.startsWith('"lng_entiny_')) {
			continue;
		}
		const match = pattern.exec(line);
		if (!match) {
			throw new Error(`${file}: bad line: ${line}`);
		}
		if (keys.has(match[1])) {
			throw new Error(`${file}: duplicate key ${match[1]}`);
		}
		keys.set(match[1], match[2]);
	}
	return keys;
}

const tags = (value) => (value.match(/\{[a-z_]+\}/g) ?? []).sort().join();

const source = read('worktree/Telegram/Resources/langs/lang.strings');
const errors = [];
const rtl = new Set(['ar', 'ckb', 'fa', 'ps', 'ur']);
for (const language of languages) {
	const translated = read(`src/fork/lang/${language}.strings`);
	if (additions.includes(language)) {
		// Isolate each name so a pair of opposite-direction names cannot swap.
		const arrow = rtl.has(language) ? '←' : '→';
		const change = `{field}: \u2068{old}\u2069 ${arrow} \u2068{new}\u2069`;
		if (translated.get('lng_entiny_contact_change_line') !== change) {
			errors.push(`${language}: check contact change direction and name isolation`);
		}
		for (const [key, text] of translated) {
			if (!text.trim() || text.includes('\uFFFD')) {
				errors.push(`${language}: empty or corrupted string in ${key}`);
			}
			// A leading Latin brand or shortcut can flip Qt's auto direction.
			const plain = text.replace(/\{[a-z_]+\}/g, '');
			if (rtl.has(language) && /\p{Script=Arabic}/u.test(plain)
				&& /^[^\p{L}\u200F]*[A-Za-z]/u.test(plain)) {
				errors.push(`${language}: missing RTL mark before Latin prefix in ${key}`);
			}
		}
	}
	for (const [key, value] of source) {
		if (!translated.has(key)) {
			errors.push(`${language}: missing ${key}`);
		} else if (tags(translated.get(key)) !== tags(value)) {
			errors.push(`${language}: tags differ in ${key}`);
		}
	}
	for (const key of translated.keys()) {
		if (source.has(key)) {
			continue;
		}
		if (additions.includes(language) && companionKeys.has(key)) {
			if (!translated.get(key).trim() || tags(translated.get(key))) {
				errors.push(`${language}: invalid companion string ${key}`);
			}
		} else {
			errors.push(`${language}: unknown ${key}`);
		}
	}
}

if (errors.length) {
	console.error(errors.join('\n'));
	process.exit(1);
}
console.log(`${source.size} keys translated: ${languages.join(', ')}`);
