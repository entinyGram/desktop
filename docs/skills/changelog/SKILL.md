---
name: changelog
description: Write entinyGram Desktop release notes and keep FEATURES.md current. Use when a user-facing change is finished or reverted, or when release notes are asked for.
---

# changelog

release notes are hand-written. never generate them from commits or with a model unless the user asks for a draft.

desktop has no release tooling and no published release yet.

## files

| file | role |
| --- | --- |
| `FEATURES.md` | the feature list. one bullet per feature under `## entinyGram additions`, updated with the change |
| `changelogs/unreleased.md` | draft notes, one bullet per finished user-facing change. create it with the first bullet, it does not exist yet |
| `changelogs/<YYYYMMDD>.md` | notes of a release, UTC date |

## bullets

write under both `## uk` and `## en`.

| rule | detail |
| --- | --- |
| language | ukrainian and english only |
| content | one short sentence on what the user gets. no mechanics, no `(beta)` or `experimental` labels |
| groups | optional `### new`, `### fixed`, `### removed` |
| attribution | ported or inspired features end with `- *ported from <Fork>*` or `- *inspired by <Fork> (@author)*` |
| reverted | delete the bullet |
| unverified | end the bullet with `⚠️` and a short note that it is not tested |

## what to list

only what a user notices. no build tooling, scripts or single internal fixes in `FEATURES.md`.
