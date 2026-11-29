---
name: patches
description: Create or fix entinyGram Desktop stgit patches in worktree/ with index-only staging (entiny__ names, author, message style, shared files). Use when a change needs its own patch or an existing patch needs a fix.
---

# patches

`worktree/` is the tdesktop clone holding the stgit stack. the base commit is in `upstream-commit`.

`patches/` and `series` are exports of the stack. after every stack change run `bun run export` from the root, never `stg export`, and never edit them by hand. there is no lint script. details: `docs/workflow.md`.

## rules

| rule | detail |
| --- | --- |
| approval | `stg new`, `stg refresh`, `git add` and every other mutating git or stg command need the user's go-ahead each time |
| one feature, one patch | no unrelated fixes bundled in |
| name | `entiny__<name>` |
| message | 1-2 plain sentences starting in lowercase. no prefixes, no essay, no `Co-Authored-By` |
| author | plain name, not the nickname from `git config user.name` |
| index only | never bare `stg refresh` or `stg new -r`: other work may be unstaged in `worktree/` |

## create a patch

```bash
cd worktree
git diff --cached --name-only        # must be empty
stg new entiny__<name> --author "Oleksii Kulinich <$(git config user.email)>" -m "<message>"
git add -- <your paths>
stg refresh --index
stg show --stat
```

## shared files

`Telegram/Resources/langs/lang.strings` and `Telegram/CMakeLists.txt` are touched by most features. when the working copy holds lines of several features, stage the exact content the patch should end with:

```bash
sha=$(git hash-object -w --path=<repo path> <temp file with the wanted content>)
git update-index --cacheinfo 100644,$sha,<repo path>
```

when preparing several patches at once, save each shared file's state after each feature, in stack order. after the last patch `git status --short --ignore-submodules` and `git diff --ignore-submodules` must be empty.

## fix a patch

| case | command |
| --- | --- |
| top patch | stage the paths, `stg refresh --index` |
| lower patch | stage the paths, `stg refresh --index -p <patch>` `[INFERENCE]` not exercised here, check `stg series` and the diff afterwards |

fold fixes into the owning patch instead of adding tiny follow-ups.

## what is not in the stack

`src/fork`, `src/res`, `docs`, `scripts` and `FEATURES.md` belong to the root repository. `src/fork` and `src/res/brand/assets` are excluded from the worktree repository through their links. a patch never carries binary icons: add them to `src/res/brand/assets` and reference `Telegram/Resources/entiny`. root commits need their own approval.

a patch and its fork code must match: do not remove a symbol from `src/fork` while a patch still calls it.

## common mistakes

| mistake | fix |
| --- | --- |
| a patch carries unrelated hunks | restage only its own content |
| the whole file shows as changed | line endings: let git normalise (`git add`, or `--path=` with `hash-object`) |
| stock lines re-indented in the diff | keep stock indentation, use early returns |
