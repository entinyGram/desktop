---
name: translation
description: Add or audit entinyGram Desktop strings (lng_entiny_* in lang.strings, uk and ru overlays) and add a new language. Use when strings change or a locale is checked or added.
---

# translation

## files

| file | role |
| --- | --- |
| `worktree/Telegram/Resources/langs/lang.strings` | english, `lng_entiny_*` keys. part of the patch stack |
| `src/fork/lang/uk.strings`, `ru.strings` | overlays, same keys |
| `src/fork/lang/entiny_lang.qrc`, `entiny_lang.cpp` | embed the overlays and pick one by language id or base id |

## add a string

one line per key in all three files:

```
"lng_entiny_something" = "Text";
```

use it as `tr::lng_entiny_something()` (producer) or `tr::lng_entiny_something(tr::now)`.

## check

```bash
bun run check-translations
```

it reports malformed lines, duplicate, missing and unknown keys, and `{tag}` sets that differ from english.

## rules

- fork text always gets a new `lng_entiny_*` key. the server language pack overrides `lang.strings`, so editing a stock string's english does not reach users.
- keep `{tags}`, `\n` and escaped quotes exactly.
- plural keys (`#one`, `#other`, `#few`, `#many`) follow the target language.
- reuse the android wording from `..\entinyGram\src\res\values-uk` and `values-ru` when the feature exists there.
- no emoji in labels.
- edit non-ascii text with the editor tool or a script file, not shell arguments.

## add a language

1. add `src/fork/lang/<code>.strings` with every key.
2. list it in `entiny_lang.qrc`.
3. accept the code in `Entiny::LangContent` (`entiny_lang.cpp`).
4. add it to `languages` in `scripts/check-translations.mjs`.
5. run the check.
