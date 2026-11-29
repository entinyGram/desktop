---
name: craft
description: Fast path for entinyGram Desktop bugfixes, small features and ports from the Android app (tdesktop, C++). Checks stock and src/fork first, uses exact anchors, aims for a small stock hunk.
---

# craft

context bloat is the main risk: stock files run to 12k lines. search narrowly, read little.

## rules

| rule | meaning |
| --- | --- |
| stock first | tdesktop may already ship the feature as a setting or an experimental option (`base::options::toggle`, `settings/settings_experimental.cpp`). expose or skip, do not duplicate |
| src/fork first | check `src/fork/config/entiny_config.h` and `src/fork/<area>/` before reading stock. the hook often exists already |
| default off | with the toggle off the stock path is identical |
| data layer first | one hook in `data/` or `api/` beats many view hooks |
| small hunks | early returns or code after stock, no re-indenting stock blocks |
| fork logic in fork files | more than a one-line check goes to `src/fork/<area>/entiny_<area>.{h,cpp}`, namespace `Entiny` or `Entiny::<Area>` |
| `Telegram` target only | touched stock files must be listed in `Telegram/CMakeLists.txt`. library targets (`cmake/td_*.cmake`, `lib_*`) cannot include `entiny/...` |
| no comments | a trap the code cannot express gets one line: `// entiny: <one sentence>` |
| verify symbols | code is usually not built right away: read every declaration, signature, include and access level. never guess a name |

## where things are

| what | where |
| --- | --- |
| stock sources | `worktree/Telegram/SourceFiles` |
| fork code | `src/fork`, junction at `worktree/Telegram/SourceFiles/entiny`, included as `"entiny/..."` |
| new fork `.cpp`, `.h`, `.qrc` | list them in `Telegram/CMakeLists.txt` |
| new `.style` | `Telegram/cmake/td_ui.cmake`, `style_files` |
| android reference | `..\entinyGram` (read only): `FEATURES.md`, `src/fork`, `src/res/values-uk`, `values-ru` |

## anchors

paths are under `worktree/Telegram/SourceFiles/`. all of them already carry an entinyGram hook.

| need | go to |
| --- | --- |
| message context menu | `history/view/history_view_context_menu.cpp` |
| message bubble, share button | `history/view/history_view_message.cpp` (`displayFastShare`) |
| time, views, replies under a message | `history/view/history_view_bottom_info.cpp` |
| reactions under a message | `history/view/reactions/history_view_reactions.cpp` |
| refresh message views after a toggle | `data/data_session.cpp` (`requestItemViewRefresh`) |
| composer of the main chat | `history/history_widget.cpp` |
| composer of other chat sections | `history/view/controls/history_view_compose_controls.cpp` |
| voice and video recording | `history/view/controls/history_view_voice_record_bar.cpp` |
| outgoing send options | `history/history_item_helpers.cpp` |
| link previews | `history/view/controls/history_view_webpage_processor.cpp`, `apiwrap.cpp` |
| read receipts, played media | `data/data_histories.cpp`, `apiwrap.cpp` |
| typing, post views, story views | `api/api_send_progress.cpp`, `api/api_views.cpp`, `data/data_stories.cpp` |
| sponsored messages, proxy sponsor | `data/components/sponsored_messages.cpp`, `data/components/promo_suggestions.cpp` |
| chat list row, preview, online dot | `dialogs/dialogs_row.cpp`, `dialogs/ui/dialogs_layout.cpp`, `dialogs/ui/dialogs_message_view.cpp` |
| cards above the chat list | `dialogs/dialogs_top_bar_suggestion.cpp` |
| profile | `info/profile/info_profile_actions.cpp`, `info_profile_top_bar.cpp`, `info_profile_values.cpp` |
| chat and profile three-dot menu | `window/window_peer_menu.cpp` |
| shared media | `info/media/info_media_provider.cpp`, `info/media/info_media_list_widget.cpp` |
| media viewer | `media/view/media_view_overlay_widget.cpp` |
| external links | `core/click_handler_types.cpp` |
| calls | `calls/calls_call.cpp` |
| settings entry, login screen settings | `settings/sections/settings_main.cpp`, `settings/settings_intro.cpp` |
| embedded themes | `window/themes/window_themes_embedded.cpp`, `window/themes/window_theme.cpp` |
| language loading | `lang/lang_instance.cpp` |

## hotspots

use `rg` on these, never read them top to bottom.

| lines | file |
| --- | --- |
| 12k | `history/history_widget.cpp` |
| 9k | `media/view/media_view_overlay_widget.cpp`, `history/history_item.cpp` |
| 7k | `history/view/history_view_message.cpp`, `history/view/history_view_list_widget.cpp`, `history/history_inner_widget.cpp`, `history/view/controls/history_view_compose_controls.cpp` |
| 6k | `data/data_session.cpp`, `apiwrap.cpp` |
| 4k | `window/window_peer_menu.cpp`, `window/window_session_controller.cpp`, `info/profile/info_profile_top_bar.cpp` |

## gotchas

- **two composers.** a change to sending usually belongs in both `history_widget.cpp` and `history_view_compose_controls.cpp`.
- **views are cached.** a toggle that changes how messages look needs a refresh on `changes()`, or say that it applies after a restart.
- **lambda lifetime.** tie rpl subscriptions to the owner's `lifetime()`.
- **search scope.** never search from the repo root, `worktree/` or `worktree/out`. scope to `Telegram/SourceFiles`, `Telegram/Resources`, `Telegram/lib_*`.

## bug workflow

1. ask for `log.txt` from the working directory, the version and the toggles that are on.
2. read 30-60 lines around the anchor.
3. if that does not explain it, add one temporary `LOG(("Entiny: ..."))` with the exact values and remove it before finishing.
4. reproduce only with a fresh `-workdir <empty folder>`, never on the user's profile.
5. build only when the user asks, see `gotcha`.

## done

- [ ] toggle off leaves stock behaviour.
- [ ] strings and `FEATURES.md` updated (`settings`, `translation`).
- [ ] `bun run check-translations` passes.
- [ ] `git -C worktree diff --check` is clean.
- [ ] nothing claimed built or tested that was not.
