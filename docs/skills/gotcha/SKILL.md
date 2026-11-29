---
name: gotcha
description: Known traps of entinyGram Desktop on this windows machine, including the build commands. Read before building, touching out/, editing icons, styles, themes or strings, and before scripting file edits. Add an entry when the same mistake costs time twice.
---

# gotcha

each entry: the trap, how it bites, what to do instead. mark unproven points `[INFERENCE]`.

## 1. the user's session lives in `out/`

`worktree/out/Release/tdata` holds a logged-in profile. wiping `out/` destroys it. never delete or clean `out/` without asking, never log in or open that profile for the user. test with a fresh `-workdir <empty folder>`.

## 2. a running app blocks linking

a running `entinygram.exe` causes `LNK1104`. check the process list before building and ask the user to close it.

## 3. `git clean` reaches the fork code and the brand assets

`src/fork` is a junction at `worktree/Telegram/SourceFiles/entiny`, `src/res/brand/assets` at `worktree/Telegram/Resources/entiny`. never run `git clean` inside `worktree/`.

## 4. recursive search hangs

searching from the repo root, `worktree/` or `worktree/out` walks build output and the user's data. scope to `Telegram/SourceFiles`, `Telegram/Resources`, `Telegram/lib_*`.

## 5. icons and styles

- style icons are masks read by brightness: draw them white. png alpha is dropped.
- style codegen tracks only `.style` files. after changing an icon file, touch the `.style`, or the old icon stays embedded.

## 6. themes and colors

- embedded themes override `colors.palette`, and the windows accent recolors the default theme.
- the accent colorizer moves only colors within 15 hsv degrees of the accent, without wraparound (see `src/res/brand/theme.mjs`).
- brand assets and themes are generated: `bun run brand`, `bun run theme`. edit the generator, not the output.

## 7. strings

the server language pack overrides `lang.strings`. fork text needs its own `lng_entiny_*` keys.

## 8. library targets

code built by `cmake/td_*.cmake` targets (for example instant view in `td_iv`) cannot include `entiny/...`. hook only files of the `Telegram` target. the one exception is listing a `.style` in `td_ui.cmake`.

## 9. editing files on windows

- working copies are crlf (`core.autocrlf=true`). scripts that edit them must keep crlf.
- bash heredocs and shell arguments mangle backslashes and non-ascii text. write the script to a file with the editor tool, then run it.

## 10. building

only when the user asks. run `bun run setup` first. all steps run in a `cmd` shell after:

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\18\BuildTools\VC\Auxiliary\Build\vcvars64.bat"
```

| step | from | command |
| --- | --- | --- |
| dependencies | `worktree` | `Telegram\build\prepare\win.bat silent` |
| configure | `worktree\Telegram` | `configure.bat x64 -T v145 -D TDESKTOP_API_ID=%TG_API_ID% -D TDESKTOP_API_HASH=%TG_API_HASH%` |
| build | `worktree\out` | `cmake --build . --config Release --target Telegram -- /m /nologo /v:minimal` |

- without `silent` the prepare step stops to ask questions.
- without `-T v145` the configure script forces an older toolset.
- the api id and hash come only from the environment. never write them into a file of either repository.
- the exe is `worktree\out\Release\entinygram.exe`.
- `watch-build.ps1 -Log <log file>` shows prepare progress.
- configure and build output are long: run in the background and log to a file.

## 11. shared experimental options

rows added with `AddEntinyOption` change stock experimental options. resetting settings → experimental turns them off too.
