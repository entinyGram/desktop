import fs from 'node:fs';
import path from 'node:path';

const root = path.resolve(import.meta.dirname, '..');
const entries = {
	'src/fork': 'Telegram/SourceFiles/entiny',
	'src/res/brand/assets': 'Telegram/Resources/entiny',
};

function link(from, to) {
	const source = path.join(root, from);
	const target = path.join(root, to);
	const existing = fs.lstatSync(target, { throwIfNoEntry: false });
	if (!existing) {
		fs.mkdirSync(path.dirname(target), { recursive: true });
		fs.symlinkSync(source, target, 'junction');
		console.log(`linked ${to} -> ${from}`);
	} else if (!existing.isSymbolicLink() || fs.realpathSync(target) !== fs.realpathSync(source)) {
		throw new Error(`${to} exists and does not point to ${from}`);
	}
}

for (const [from, to] of Object.entries(entries)) {
	link(from, `worktree/${to}`);
}
link('docs/skills', '.claude/skills');

const exclude = path.join(root, 'worktree/.git/info/exclude');
for (const entry of Object.values(entries)) {
	const text = fs.readFileSync(exclude, 'utf8');
	if (!text.split(/\r?\n/).includes(`/${entry}`)) {
		fs.appendFileSync(exclude, `${text.endsWith('\n') || !text ? '' : '\n'}/${entry}\n`);
		console.log(`excluded ${entry} from the worktree repository`);
	}
}
