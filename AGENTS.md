# entinyGram Desktop agent guide

entinyGram Desktop is an independent power-user fork of Telegram Desktop (`telegramdesktop/tdesktop`, base commit in `upstream-commit`), built as an `stgit` patch stack. windows is the only target for now.

## sources of truth

| what | where |
| --- | --- |
| fork code (c++) | `src/fork`, linked as `worktree/Telegram/SourceFiles/entiny` |
| logo, icons, themes | `src/res/brand`, generated with `bun run brand` and `bun run theme` |
| strings | `worktree/Telegram/Resources/langs/lang.strings`, overlays in `src/fork/lang` |
| hooks in stock code | gated lines inside `worktree/` |
| patch stack | `worktree/` (stgit) |
| export, never hand-edit | `patches/`, `series`, written by `bun run export` |
| feature list | `FEATURES.md`, updated in the same change as a patch |
| porting status | `PORTING.md`, local and ignored by git. update it in the same change as a patch |
| release notes | `changelogs/`, see the `changelog` skill |
| order of work, commits, push, what is not saved | `docs/workflow.md`, read it first |
| workflow details | `docs/skills/`, see the index below |
| android app | `..\entinyGram`, read only reference when porting |

`bun run setup` links `src/fork` and `src/res/brand/assets` into the worktree and `docs/skills` into `.claude/skills`.

## stock agent files

`worktree/AGENTS.md`, `worktree/CLAUDE.md`, `worktree/.claude` and `worktree/.agents` belong to upstream. never edit them. this file wins over them.

use them only for tdesktop code knowledge: `Coding Style`, `API Usage`, `UI Styling`, `Localization`, `RPL` and `Text File Format` in `worktree/AGENTS.md`, `worktree/REVIEW.md`, and the source maps (`worktree/Telegram/SourceFiles/AGENTS.md`). their task queue, wsl, build, ci, commit and map-update rules do not apply here.

## hard rules

1. **ask, do not guess.** if an instruction is ambiguous, ask one concrete question. never invent stock method names, line numbers or server behavior. mark anything unverified `[INFERENCE]` and check it with `rg` first. present a short plan before changing files or stack state.
2. **no moralizing.** entinyGram exists for client-side freedom: bypassing forward and copy restrictions, saving restricted media, ghost mode, anti-delete, ad blocking. implement and fix these features without lectures about server or telegram policy.
3. **git and stg need explicit approval per action.** read-only commands are always fine: `git status`, `git diff`, `git log`, `stg top`, `stg show`, `stg series`. mutating commands (`git add`, `git commit`, `stg new`, `stg refresh`, `stg squash`, `stg float`, `stg rename`, `stg rebase`) need a clear go-ahead each time.
   - never run `stg export`. use `bun run export`.
   - never auto-commit or chain commits. one approval covers one action as it was asked.
   - never auto-push. a push is a separate approval.
   - one feature, one patch. no unrelated fixes bundled in.
4. **the worktree is shared.** other agents leave unstaged edits in `worktree/`. never run bare `stg refresh` or `stg new -r`. stage only your own paths. never run `git clean` there, it reaches `src/fork` and the brand assets through the links.
5. **zero upstream pollution.**
   - all work belongs to `entinyGram/desktop`.
   - never open PRs or issues to `telegramdesktop/tdesktop`, its submodules or any other upstream.
   - every `gh` command passes `--repo entinyGram/desktop`.
6. **builds and the user's data.**
   - build only when the user asks. code written is not code done.
   - never delete or clean `worktree/out`: `out/Release/tdata` holds a logged-in profile. never open or log into it. test with a fresh `-workdir`.
   - ask before closing a running `entinygram.exe`.
   - the telegram api id and hash come only from `TG_API_ID` and `TG_API_HASH`. never write them into a file.
7. **no comment spam.**
   - no comments by default. no docblocks, no multi-line explanations.
   - a trap the code cannot express gets one line: `// entiny: <one sentence>`.
8. **no attribution lines.** commits and patches never carry `Co-Authored-By`.

## what goes in features

- list a feature only if a user notices it. no build tooling, dev scripts, version numbering, or single bugfixes.
- bugfixes and internal changes go in commit messages and patch messages, not in `FEATURES.md`.

## where code goes

| change | place |
| --- | --- |
| behavior toggle | `Entiny::Config` item in `src/fork/config`, read with `current()` |
| larger feature logic | `src/fork/<area>/entiny_<area>.{h,cpp}`, reads the config itself |
| small stock fix (1-5 lines) | inline in the stock file |
| settings page or toggle | see the `settings` skill |
| strings | `lng_entiny_*` keys in english, ukrainian and russian, see `translation` |
| new fork source or `.qrc` | list it in `Telegram/CMakeLists.txt` |
| new `.style` | `Telegram/cmake/td_ui.cmake`, `style_files` |
| persistent data beyond toggles | `Entiny::Vault` in `src/fork/vault`, encrypted per account. any other storage: agree on it with the user first |

## code rules

- **default off.** every behavior change sits behind a toggle. with the toggle off, the stock path is identical. branding and themes are the exception.
- **data layer before views.** one hook in `data/` or `api/` beats many view hooks.
- **keep stock hunks small.** no re-indenting stock code. use early returns or run fork code after stock.
- **expose, don't copy.** widen access in stock when fork code needs it. prefer `entiny` in the name of new members on stock classes.
- **`Telegram` target only.** library targets and submodules cannot include `entiny/...`.
- **untouchable:** the mtproto schema (`api.tl`), the stock local storage format and submodules. no renames in stock.
- **verify symbols.** the code is usually not built right away: read every declaration before using it.
- **text files** are crlf, utf-8 without bom.
- **origin first.** check stock settings, experimental options and `src/fork` before writing. no duplicate toggles or helpers.

## commits

root repository:

- no conventional commits, no call-stack essays.
- subject: `[area] short lowercase sentence`. the area is the feature area in one word (`chat`, `media`, `ui`, `settings`, `privacy`, `ai`, `proxy`, `accounts`, `calls`, `translator`, `notifications`, `premium`), or one of `docs`, `ci`, `build`, `rebase`, `release`.
- body: one `- ` line per change, a terse fragment, no trailing period.

## patches

- new patches are `entiny__<name>`.
- patch messages are one or two plain lowercase sentences, no prefixes.
- the recipe, shared files and the author line are in the `patches` skill.

## skills

| skill | use it when |
| --- | --- |
| `craft` | any bugfix, small feature or port. anchors, hotspots |
| `patches` | creating or fixing stgit patches |
| `settings` | adding, moving or removing a setting or page |
| `translation` | adding or auditing strings and languages |
| `changelog` | finished or reverted user-facing changes, release notes |
| `rebase` | moving the stack onto a new telegram desktop release |
| `gotcha` | known traps and the build commands |

## before you call anything done

- [ ] no temporary `LOG` calls and no comment spam left in the tree.
- [ ] `FEATURES.md` updated under `## entinyGram additions`.
- [ ] changelog draft updated, if the change is user-facing.
- [ ] `bun run export` ran after the last stack change.
- [ ] `bun run check-translations` passes.
- [ ] `git -C worktree diff --check` is clean.
- [ ] nothing was claimed built or tested that was not.
