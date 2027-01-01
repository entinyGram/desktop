# entinyGram desktop features

open **settings → entinyGram** to find the fork’s controls. see the [readme](README.md) for a shorter overview.

## entinyGram additions

- set separate rules for deleted messages and edit history in chat and profile menus, including user and bot exclusions across groups
- keep deleted bot messages in the archive only
- stay at the reading position after replying when unread messages remain below
- send inline Markdown links such as `[text](https://example.com)`
- right-click a mention suggestion to insert a custom visible name, off by default

- disable replying to or quoting locally kept deleted messages, clear the reply bar when a target message is deleted while composing, and strip the reply before sending, off by default
- stop uploading call debug logs (`phone.saveCallDebug`) when Telegram requests them after a call
- warn before opening a link when the destination domain, scheme or Telegram path differs from the visible link text, off by default
- ask for confirmation before sending a tapped bot command from a message or the bot menu, off by default
- show a notice when Telegram keeps failing to deliver a message while the app is still retrying, off by default

- remove location, camera and date tags from outgoing jpeg, png, webp, mp4 and mov copies, including documents, off by default. HEIC, HEIF and AVIF still images up to 64 MiB are supported for standard Exif and XMP items. Unsupported layouts stop the send
- send photos and videos attached as files under photo.ext or video.ext instead of the original file name, off by default
- merge consecutive text messages within two minutes or choose send separately from the send menu, off by default
- review local inuGram JS and exteraGram Python plugins offline and allow compatible scripts to run for one session on Windows x64. Plugin settings, menu actions, text commands and new message events are supported. Off by default
- load custom TTF, OTF and TTC files for the app font and separately for the monospace font, including variable fonts with automatic `wght`, `wdth`, `opsz`, `ital` and `slnt` axis mapping, off by default
- show the percentage, amount transferred and estimated speed on ordinary photos, videos and GIFs during full transfers when space allows, off by default
- show the sender’s avatar next to visible previews from other people in ordinary groups, off by default
- evaluate explicit formulas in plain new messages and captions on-device, e.g. `=2+2*3` becomes `2+2*3 = 8`; invalid or formatted input stays unchanged, off by default
- show the country under a visible phone number when Telegram’s numbering data identifies it, with a separate anonymous label for +888; unknown and hidden numbers keep the stock label, off by default
- add available forward, reply and sender boost counts, media order and processing flags to details for ordinary messages, off by default

- stop automatic playback separately for music and for voice and round video messages, both off by default; explicit music repeat still works
- keep the display awake while recording a voice or round video message, off by default

- keep cached attachments with archived chats that the account lost access to
- record observed presence updates for selected contacts and show them in an encrypted local log
- send one unedited photo as a WebP sticker from the attachment menu
- save AI provider profiles and task assignments in the encrypted account vault
- translate messages through the assigned AI profile, with earlier messages as context, off by default
- rewrite composer text through the assigned AI profile, off by default
- transcribe voice and round video messages through the assigned AI profile without Telegram Premium, including Gemini, off by default
- summarize long incoming posts through the assigned AI profile without Telegram Premium, off by default
- allow plain HTTP for AI providers on a trusted local network, off by default

- edit an editable channel post from its side button
- apply the message font size adjustment to the input field in new chats and threads
- clear the current account’s media cache from the main menu after confirmation
- remember when the device observes a read receipt and show it in outgoing message details
- show an in-app read alert for private chats or groups, optionally limited to chats selected from the chat menu. Muted chats and the chat currently open are skipped. Off by default
- add regex cleanup rules for individual chats alongside account-wide rules
- choose a temporary typing status in the active forum topic or channel direct messages
- show when Ghost Mode affects a chat in its row and header
- translate the main caption in the attachment dialog, from its menu or when sending
- review or revoke consent for external HTTP translation
- disable mirroring for round video previews and recordings

- choose a temporary typing, recording or upload status from the active chat menu
- send photos or documents from a link preview to another chat
- resend view-once media from the cache or a recorded copy in Downloads and preserve voice and round video formats
- bookmark messages in an encrypted list for each account, with filters for channels, groups, people and bots when those kinds are mixed
- override the device model, system version and app version sent at connection setup after restarting

- open and copy message details as JSON
- forward allowed text, photos, videos and albums from protected messages from the main chat menu when protected forwarding is enabled, including several selected messages
- select all loaded messages in chats and replies when the selection limit is off
- hide the message Send As button without changing the selected sender; right-click the emoji button to show it again
- show a no-quote forward button in message selection when there is room
- save up to 50 selected messages as a picture from the selection menu
- find and replace draft text or toggle the link preview from the input menu
- browse dated release notes and read Russian release notes when available
- copy and open direct links to entinyGram settings
- reorder or hide your personal channel, birthday, account ID and estimated registration date with the other profile rows
- show optional entinyGram badges on people and chats from the live registry, including developer, tester, supporter and channel badges; a server verification badge stays in front; clicking a badge opens the card with the supporter number when the registry has one
- add a restart action to the main menu
- save a proxy from a link without connecting to it

- remember playback positions for audio and video from ten seconds, off by default
- show the seek bar and playback controls for GIFs in the media viewer, off by default
- pause playback after 15, 30 or 60 minutes or stop after the current track from the player’s right-click menu, off by default
- boost quiet voice recordings with an adaptive gain setting, off by default
- faster file uploads with a larger upload window
- faster downloads with a larger download window, off by default
- show still photos instead of animated avatars in chats, the chat list and profiles, off by default
- reorder chat actions independently of whether they are grouped in the entinyGram submenu, off by default
- use compact GIF previews in chats, applied after restart
- hide the background fill and decorative pattern inside replies, off by default
- round the corners of ordinary stickers, off by default
- choose the stock sticker size from entinyGram settings, applied after restart
- translate a message via the configurable side button
- hide messages from blocked users in groups, off by default
- hide blocked users' messages in groups with a spoiler instead of removing them, off by default

- choose the size of message text and media captions independently of interface scaling, applied after restart
- hide the join and notification buttons at the bottom of broadcast channels and use the three-dot menu for those actions, off by default
- choose Google Translate, LibreTranslate, Google Cloud Translation, MyMemory, DeepL or Microsoft Azure for messages, ordinary chat auto-translation and outgoing drafts. Telegram remains the default and handles protected chat auto-translation
- test the current translation provider, pick an LLM translation style and optional system prompt, retry Google with Bing then MyMemory when blocked, and translate a message with another configured provider from the message menu. Off by default except Telegram as the provider

- grouped settings navigation, search scoped to entinyGram and an in-app What’s New page for desktop release notes when available

- bundled Overused Grotesk and settings sections ordered like entinyGram for Android
- settings rows styled like entinyGram for Android: a short description under each switch, section rows with icon, description and arrow, and Ghost mode as an expandable row with a count of enabled options

- preview and apply translations of drafts or selected text from the input menu, with undo until the next edit, off by default

- translate outgoing text into a separate target language before sending, off by default
- choose and reset the outgoing translation language per chat, off by default and separate from incoming translation
- use an optional personal glossary for ordinary outgoing translations, with a preview before sending matches, off by default
- preview, import and remove a local JSON glossary plugin for the current account; personal terms take priority and scripts are not supported
- review, save, select and remove local inuGram Desktop packages per account without running scripts

- cut regex matches and strip stacked combining marks in displayed messages, captions, names, profiles, previews, stories and notifications, off by default
- hide messages that match regex rules, keep the chat list preview on the last unfiltered message and skip counting those new hidden messages as unread, off by default

- save a local contact change log and keep previously received country, registration and change dates, off by default
- keep up to 10 previous photos of each contact in that log, off by default and only while saving user info is on

- preserve downloaded attachments from deleted messages and save them again from the encrypted archive, off by default
- search archived messages and edits across chats, set retention and attachment limits, and export permitted records to JSON or a ZIP with attachments, then import that JSON or ZIP, an Android archive, or an AyuGram database back; if Ayu attachments are missing, pick their folder; an unknown negative dialog id is matched to a loaded chat, channel, or message when possible

- keep a readable copy of already loaded messages when access to a group or channel is revoked, off by default

- keep additional reactions and Saved Messages tags on this device up to the Premium reaction count, off by default

- set local display names, usernames, photos, bios and profile emoji badges for people, groups and channels, off by default
- export and import local names as JSON

- keep additional favorite GIFs and stickers on this device, off by default

- send a cached MP4 GIF as regular video when a group bans GIFs and allows video, off by default

- forward text, photos, videos and albums from protected chats as a new message to a supported chat, off by default

- send Premium emoji as local emoji links in messages and supported captions, off by default

- local Premium can set a personal emoji status on this device and keep folder tags enabled if Telegram declines the change
- local Premium can set your name and profile colors on this device without a subscription

- choose whether the share button forwards, forwards without attribution, saves to Saved Messages, copies text, opens message details or deletes

- optional roomier chat list based on the Android chat row layout

- reorder or hide phone, bio and username on your own profile, off by default

- optionally save a copy of downloaded view-once media to Downloads when leaving the viewer or when voice or round video playback stops

- optional aggressive proxy rotation can try the next proxy before availability checks finish

- choose whether global ghost mode applies to private chats, groups and channels

- search a chat’s deleted-message archive by text, sender or attachment name, browse older entries and delete individual records

- override read receipts and typing per chat through the chat and profile menus, off by default
- save a new proxy without connecting to it, off by default
- hide a chat's pinned bar until you show it again, off by default
- mark mutual contacts with a clickable icon in contacts and optionally in member lists
- open a known user's profile from a numeric ID in a message or a `tg://user?id=` link
- jump from a channel's comments to the original post in the discussion group, off by default
- write in linked discussion groups that do not require joining, without joining them, off by default
- send inline bot results as regular messages without the via label, including in chats that restrict inline bots, off by default
- save selected photos, videos and files from shared media and media search, off by default
- hide the Premium offer in the caption-limit dialog and Premium emoji-pack unlock buttons, off by default
- use the message date in saved photo and file names, including files with an original name, off by default
- choose a preset or custom mention separator and optionally apply it to bots, off by default
- hide online dots immediately in frequent chats and the main chat list
- pin extra chats locally beyond Telegram’s limit in the main list, archive and chat folders, with a separate order per account, off by default
- add extra chats to a folder beyond Telegram’s server limit, stored on this device, off by default
- when the pin limit is hit, offer to turn on unlimited pinned chats and pin that chat locally
- keep all unread chats above read chats, including muted chats, and optionally sort unread chats by name, off by default
- underline added words and strike removed words in edit history
- fork settings grouped by chats, home, profile and accounts, media, privacy, appearance, network and app management
- download a sticker pack as a ZIP with its original files and an emoji index, off by default
- refresh a sticker or emoji pack from its preview menu, off by default
- send a sticker from the sticker panel without its pack, including WebM, off by default
- replace preview hosts for links such as x, instagram, tiktok, reddit, bluesky, pixiv and facebook, on by default; optionally rewrite those links on paste and reload a message preview from its menu
- forward all forwardable messages from a chat and select all loaded items from the shared media selection menu, off by default
- select the loaded items between two selected items in shared media, off by default
- warn before adding a ninth or later account, off by default
- allow up to 16 accounts without a Premium requirement, off by default
- remove the message selection cap in shared media and global media search, off by default
- compact edit indicator that shows a pencil beside the send time on edited messages, off by default
- show file sizes on chat photos, including during upload, and beside the duration on ordinary downloaded voice messages when there is room, off by default
- show the wallet when the app configuration marks it unavailable, off by default

- entinyGram name, logo, icons and a minimal intro screen
- About dialog describes the unofficial entinyGram Desktop client and links to our GitHub and updates channel
- entinyGram texts follow the app language in Ukrainian and Russian
- red Material 3 dark, light and AMOLED themes, a red classic theme and chat pattern, AMOLED by default on a new install and in place of the green built-in night theme, based on the [MaterialGram](https://github.com/kukuruzka165/materialgram) themes by kukuruzka165
- entinyGram settings section right under the profile, with the updates channel, source code and support links
- hide sponsored messages by default; other hide clutter settings stay off by default: the similar channels card, the gift button in the message field, the share button next to messages, the stories bar, Premium offer and expiring Premium reminder, birthday, gift auction and custom server suggestions above the chat list, and Premium badges with emoji statuses
- view discussion instead of mute at the bottom of joined channels that have a linked discussion group, off by default
- chats and messages settings: seconds in message time, full numbers for views, replies and reactions, and no greeting sticker in empty chats are on by default; opening links without confirmation except suspicious ones, no link previews attached to messages, stopping after the current track or voice message, unmuted unread chats kept on top and IDs in profiles stay off by default
- ghost mode, off by default, with separate switches for read receipts, played voice and video messages, story views, post views, typing and upload progress, and online status
- ghost mode can hide the mention badge and jump button in chats you already opened locally, off by default
- protected content, off by default: copy and save from chats with copying disabled, and allow screenshots in the media viewer
- hide reactions under messages and the reaction badge in the chat list, both off by default; Saved Messages tags stay visible
- show spoilers directly, off by default: text and media spoilers in chat messages, replies, shared media and media viewer captions open without a click, view-once, sensitive and paid media stay covered
- hide last message preview, off by default: chat list and search previews are shown under a spoiler without media thumbnails
- confirm before sending stickers and GIFs, preview voice and video messages before sending, separate switches, all off by default
- ghost mode can send messages without sound, Saved Messages excluded, off by default
- ghost mode can send messages as scheduled about 12 seconds ahead so sending does not show you online; Saved Messages, bots and paid chats are skipped, off by default
- ghost mode can join a live stream or voice chat as an available channel or group identity instead of yourself, and asks, joins as you, or stays out when that is not possible, including live stories, off by default
- ghost mode can mark chats as read on this computer only and keep that unread counter after a restart, on by default while hiding read receipts
- sign up without notifying your contacts, a switch in the settings of the login screen, off by default
- hide the MTProto proxy sponsor chat and its stories; the business bot panel above chats stays off by default
- skip the rating prompt shown after a call, off by default
- hide gifts, off by default: gift buttons and menu entries in profiles and chats, gifts around the avatar and the gifts tab in profiles
- hide gift messages in chats (stars gifts, Premium, Stars and TON gifts and gift offers), off by default and applied after a restart
- hide profile decorations, each off by default: the Stars rating, colorful and collectible profile backgrounds and their pattern icons
- hide online dots in the chat list, off by default
- datacenter number next to the ID in profiles, taken from the profile photo, off by default and shown together with profile IDs
- move the silent broadcast bell from the message field of channels to the chat menu, off by default
- group ghost mode overrides, deleted messages and local names in the entinyGram chat submenu, off by default
- disable setting reactions by double click, from the message menu, the hover button and reaction chips, off by default; clicking your own reaction chip still removes it, Saved Messages tags still work, and the paid reaction details box does not open
- right click the reactions jump button to mark all reactions as read at once, without the confirmation menu, off by default
- hide a message from the message menu until you leave the chat, off by default; nothing is deleted
- keep and save view-once and self-destructing photos, videos, voice and video messages you receive, in protected content, off by default; kept messages stay in the chat after a restart when this computer already has the media or the saved message
- avatars with stories open the chat, profile or photo instead of the stories, off by default
- estimated registration month in user profiles, worked out from the user id
- hide the post story entry in menus and the add story button on my profile, off by default
- hide video chat and live stream buttons in profiles and the entries that start or schedule one, joining stays available in chats, off by default
- hide the similar channels and bots tab in profiles, off by default
- hide the public service announcement chat in the chat list, off by default
- hide locked Premium stickers in the sticker panel on accounts without Premium, off by default
- hide verification badges given by third party organizations, the official verified check stays, off by default
- open kept view-once media without marking it as viewed, so the sender is not told, off by default and shown together with keeping view-once media; turn it off and open the media again to mark it
- show kept view-once photos and videos in profile media tabs and counters, off by default and shown together with keeping view-once media
- save any story from the story viewer, protected ones included and without Premium, off by default; live stories stay excluded
- quote the text of a message from a protected chat in another chat, as the chat name in bold and the text in a blockquote placed in that chat's message field for you to send, off by default
- keep messages deleted on the server, including from your other devices, marked with a wastebasket next to the time; they stay in the chat after a restart, and their text and file names are saved encrypted on this computer and listed under Deleted messages in the chat menu, off by default
- burn your own message from the message menu: it is deleted for everyone else and your copy stays in the chat, even when keeping deleted messages is off, off by default
- remember previous text versions of edited messages, saved encrypted on this computer, and show them from the message menu, off by default
- ask before opening an unread story while ghost mode is not hiding story views, off by default; stories the viewer moves to on its own are not asked about
- ghost mode can mark a chat as read for the other side when you send a message there; forum topics, comment threads and forwarding through the share box are not covered
- remove known tracking parameters such as utm, fbclid and gclid from web links when they are opened; copied and sent links are left unchanged
- ask before setting a reaction in a group you have not joined, off by default; channel posts are not asked about
- hide the AI tools button in message and caption fields, off by default
- hide the summarize button beside long posts, off by default
- hide the empty paid reaction button under posts and the Star reaction in the reaction picker, off by default; paid reactions already given stay visible
- hide uninstalled trending emoji packs from the emoji panel, updates immediately and is off by default
- hide trending sticker packs in the sticker picker and sticker settings
- hide the call button in the header of one-to-one chats
- streamer mode, off by default: main windows, the media viewer and the app's own notifications are hidden from screen capture; calls, picture in picture and system notifications are not covered
- show notifications without delay, off by default
- keep message drafts from being uploaded to the cloud, off by default; formatted article drafts stay on this computer after a restart, clearing a draft is still synced, article drafts require confirmation before saving to the cloud, and drafts from other devices still arrive
- optionally keep up to three drafts per chat or topic in memory until exit. Press Ctrl+S in the composer or file preview to stash, then use an empty composer to restore the newest or right-click the stash button to choose
- hide the bot menu button in the message field, off by default
- disable per-chat themes and wallpapers, off by default
- hide unread counters on chat folders, off by default
- add a chat to an existing folder from its three-dot menu, off by default
- hide hashtag suggestions in the message field
- hide the stories tab in profiles, off by default
- translate whole chats without Premium, off by default; the server may still limit it
- auto-translate every chat when a foreign language is detected, off by default; turning translation off in one chat is remembered
- show sensitive media without the cover, off by default; reopen the chat to apply
- message details in the message menu, off by default: message, chat, sender, dates, views, album and file information, copyable
- hide reaction animations, off by default: a reaction added to a message appears at once, without the flying emoji or the burst effect; story and group call reactions and message effects still animate
- switch chat date labels to the Persian or Islamic civil calendar after restarting; the Telegram calendar is the default
- change the size of the time and counters on messages after restarting; the stock size is the default
- show the edit time instead of the send time on edited messages, off by default; the send time moves to the message menu, and forwarded messages that show their forward date keep it
- show when the original message was sent in the "Forwarded from" header; not shown in Saved Messages, on forwarded stories or on public service announcements, and a very long sender name can cut it off
- hide the article editor button shown in the message field for long messages, off by default; the keyboard shortcut, the attach menu entry, the paste offer and saved article drafts still open the editor
- hide your own phone number in your profile and the side menu; hide other users' phone numbers in their profiles, the second switch is off by default
- a privacy check lists the current phone, find-by-phone, photo, forwards, calls, peer-to-peer, two-step verification and session settings, and opens the matching stock screen
- show the display name instead of the phone number in the chat header
- show the linked channel and its last post in a discussion group's profile, off by default: for a public channel or one you have joined; reopen the profile after changing the setting
- find a user or chat by typing its numeric id into the chat search, including a user this account has not seen yet
- open a Telegram link or username from chat search, off by default
- keep the search text after picking someone in a contact or member picker, off by default
- create new groups as supergroups right away, off by default: a global setting, members are added after the group is created and there is no description or invite link step
- a button in the jump to date calendar that goes to the start of the chat, off by default
- return to the reading position with the down button after clicking the pinned message bar, off by default; works when the pinned message is above, and an earlier reply return is kept
- save stickers from the sticker panel menu, off by default
- show all recent stickers available from telegram, off by default
- allow wider text-only message bubbles after restarting the app, off by default
- stretch photos, videos and albums in channel posts toward the chat width, off by default
- snowflakes over chats and the chat header, off by default
- open profiles by clicking avatars in the chat list, off by default; wide chat list only; the archive, Saved Messages, forums, communities and direct messages of your channels are unchanged
- a proxy settings menu item that deletes unavailable proxies except the selected one, off by default; they can be restored while the box stays open
- ghost mode switch in the main menu, off by default
- reorder and hide main menu items: drag to move, switch off to hide, with a reset button
- reorder and hide rows of the settings page the same way; settings search still lists hidden rows unless the whole Premium or help group is hidden
- edit the text of any message locally, visible only to you and kept after a restart, with a reset in the message menu, off by default
- remember the last seen time of people who later hide it, from what was visible to you, saved encrypted on this computer, off by default
- a report window after a crash with the log to copy or open, and an optional automatic restart, both off by default; nothing is sent anywhere
- shadow ban: hide messages from selected users, bots and channels across groups, comments and notifications without blocking them on Telegram, stored encrypted per account, off by default
- hidden forum topics: hide selected topics locally in the forum topic list, tabs and side panel and restore one or all from Hidden topics, stored encrypted per account and forum, off by default
- add selected message text to a new or existing regex cleanup rule, when text cutting is on
- view a member's messages in a group from the member list menu, off by default
- show a profile row when voice messages or calls are blocked, writing needs Premium or Stars, or the read time is hidden, off by default
- always ask which identity to join a voice chat as, off by default
- proxy list menu: sort by ping or date added, check all proxies and copy all links, off by default
- system folders for administrator chats, bots, unread, groups and channels, stored per account and off by default
- folder groups that collapse chosen folders into one tab, with a child bar for the combined list or a single folder, stored per account and off by default
- local folders beyond Telegram's folder limit, stored per account and off by default
- tap a highlighted price in a message to convert it, or convert every price from the message menu, off by default
- show conversion percentage on outgoing media while it is being prepared, off by default
- delete all profile photos, your messages in a chat, or your reactions, off by default
- send a single gallery video as a round video note, off by default
- record and convert round videos at 512p instead of 400, off by default
- add a 2K step in the video quality slider when sending videos larger than Full HD, off by default
- send files, photos, videos and music from Saved Messages in the attach menu, off by default
- open a private channel from an invite link to read it, keep it with Join, and leave when the chat is closed, off by default
- hide the sender or caption when forwarding a rich post by sending a copy, off by default; free accounts are asked before the post is converted to text; a single rich post can be edited before it is sent; reply-with-forward uses that copy
- copy a photo or file to the clipboard from the message menu so it can be pasted into another app, including after it finishes downloading, off by default
- hide the three-dot menu button above the chat list, off by default
- clear cache, media, chat databases and saved deleted messages from Storage usage while keeping login keys and settings, after a restart
- type captions up to 65,536 characters on photos and videos, then send the overflow as replies after delivery, off by default
- reject downloads that finish with fewer bytes than requested, off by default
- open call details from the group call menu or by clicking the call key emojis, with peer addresses masked, off by default
- log in from the start screen with a bot token, a TData folder, or a 256-byte auth key and DC id
- hide the avatar in the chat header, off by default
- hide message bubble tails, off by default
- shorten long messages and posts after a few lines, with Show more at the end, off by default
- send the comment typed while forwarding below the forwarded messages, off by default
- play videos sent as files in the built-in player while they download, off by default
- stop silent autoplay of round videos in chats, off by default
- advanced in-chat search with from:, type:, ext:, after:, before:, quoted phrases, exclusions, regex and case-sensitive matching, off by default
- hide messages that did not match while chat search is open, off by default
- open profiles on the Media tab when it is available, on by default
- remember the last multiple-answer, open-answer and shuffle choices when creating a poll, off by default
- cover a link preview with a spoiler when the generating link is hidden under a spoiler, off by default
