import fs from 'node:fs';
import path from 'node:path';

const root = path.resolve(import.meta.dirname, '..');
const languages = ['uk', 'ru'];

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
for (const language of languages) {
	const translated = read(`src/fork/lang/${language}.strings`);
	for (const [key, value] of source) {
		if (!translated.has(key)) {
			errors.push(`${language}: missing ${key}`);
		} else if (tags(translated.get(key)) !== tags(value)) {
			errors.push(`${language}: tags differ in ${key}`);
		}
	}
	for (const key of translated.keys()) {
		if (!source.has(key)) {
			errors.push(`${language}: unknown ${key}`);
		}
	}
}

if (errors.length) {
	console.error(errors.join('\n'));
	process.exit(1);
}
console.log(`${source.size} keys translated: ${languages.join(', ')}`);
