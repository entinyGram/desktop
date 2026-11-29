---
name: rebase
description: Move the entinyGram Desktop stgit stack onto a newer Telegram Desktop release and resolve its conflicts. Use when asked to update the base or when worktree files show conflict markers after stg rebase or stg push.
---

# rebase

a new base is its own change, never mixed with features. this has not been done on desktop yet and there are no helper scripts, so steps marked `[INFERENCE]` need checking as they are run.

## before

- the current base is in `upstream-commit` (7.4.6 at the time of writing).
- `git -C worktree status --short --ignore-submodules` is clean.
- save a backup ref: `git -C worktree branch -f stack-before-<version> HEAD`.
- ask the user: every step here changes the stack.

## run

```bash
cd worktree
git fetch --tags upstream      # upstream is telegramdesktop/tdesktop, fetch only
stg rebase <new tag>
```

drop a patch of ours only when stock now does the same thing, not when it merely edits nearby. remove its row from `FEATURES.md` and its fork code.

## conflicts

1. `stg top` names the patch. its message is the intent.
2. read both sides with enough context to see the enclosing block.
3. keep the new stock code, re-apply only our delta.
4. `git add <file>`, `stg refresh --index`, then `stg push -a` `[INFERENCE]`.

| conflict | fix |
| --- | --- |
| both sides add at one spot | keep both |
| stock rewrote the line | take the new line, re-add our delta |
| stock moved the code | apply the intent at the new place |
| stock removed the target | drop our change, search for dangling references in `src/fork` |
| two incompatible approaches | ask the user |

likely hot spots: `Telegram/build/prepare/prepare.py` (two of our patches), `lang.strings`, `Telegram/CMakeLists.txt`.

## after

| check | how |
| --- | --- |
| stack applied | `stg series` shows no `-` lines |
| no markers | search `Telegram/SourceFiles` and `Telegram/Resources` for `<<<<<<<` |
| submodules | `git submodule update --init --recursive` `[INFERENCE]` |
| dependencies | rerun prepare if `Telegram/build/prepare` changed, then configure |
| base file | write the new base commit to `upstream-commit` |
| export | `bun run export`, after the base file is updated |
| fork code | stock api renames also break `src/fork`: search it for old names |
| build | only when the user asks |

say which patches were dropped or changed by judgment. do not commit or push.
