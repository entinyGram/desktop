#include "entiny/config/entiny_config.h"
#include "base/options.h"

#include "logs.h"
#include "settings.h"

#include <rpl/rpl.h>

#include <QtCore/QFile>
#include <QtCore/QJsonArray>
#include <QtCore/QJsonDocument>
#include <QtCore/QJsonObject>
#include <QtCore/QSaveFile>

namespace Entiny {
namespace {

[[nodiscard]] QString Path() {
	return cWorkingDir() + u"tdata/entiny_settings.json"_q;
}

[[nodiscard]] QJsonObject Read() {
	auto file = QFile(Path());
	return file.open(QIODevice::ReadOnly)
		? QJsonDocument::fromJson(file.readAll()).object()
		: QJsonObject();
}

[[nodiscard]] QJsonObject &Stored() {
	static auto result = Read();
	return result;
}

void Write() {
	auto file = QSaveFile(Path());
	const auto json = QJsonDocument(Stored()).toJson(QJsonDocument::Indented);
	if (!file.open(QIODevice::WriteOnly)
		|| (file.write(json) != json.size())
		|| !file.commit()) {
		LOG(("Entiny: Could not write '%1'.").arg(Path()));
	}
}

} // namespace

Toggle::Toggle(const char *key, bool defaultValue)
: _key(key)
, _default(defaultValue)
, _value(defaultValue) {
}

bool Toggle::current() const {
	load();
	return _value.current();
}

rpl::producer<bool> Toggle::value() const {
	load();
	return _value.value();
}

rpl::producer<> Toggle::changes() const {
	load();
	return _value.changes() | rpl::to_empty;
}

void Toggle::set(bool value) {
	if (current() == value) {
		return;
	}
	const auto key = QString::fromLatin1(_key);
	if (value == _default) {
		Stored().remove(key);
	} else {
		Stored().insert(key, value);
	}
	Write();
	_value = value;
}

void Toggle::load() const {
	if (!_loaded) {
		_loaded = true;
		const auto key = QString::fromLatin1(_key);
		_value = Stored().contains(key)
			? Stored().value(key).toBool()
			: _default;
	}
}

DeviceInfo StoredDeviceInfo() {
	const auto values = Stored().value(u"device_info"_q).toObject();
	return {
		.model = values.value(u"model"_q).toString().trimmed().left(64),
		.system = values.value(u"system"_q).toString().trimmed().left(64),
		.version = values.value(u"version"_q).toString().trimmed().left(32),
	};
}

void StoreDeviceInfo(const DeviceInfo &info) {
	const auto key = u"device_info"_q;
	if (info.model.isEmpty() && info.system.isEmpty() && info.version.isEmpty()) {
		Stored().remove(key);
	} else {
		Stored().insert(key, QJsonObject{
			{ u"model"_q, info.model },
			{ u"system"_q, info.system },
			{ u"version"_q, info.version },
		});
	}
	Write();
}

QJsonArray StoredList(const QString &key) {
	return Stored().value(key).toArray();
}

void StoreList(const QString &key, const QJsonArray &list) {
	if (list.isEmpty()) {
		Stored().remove(key);
	} else {
		Stored().insert(key, list);
	}
	Write();
}

namespace Config {

Toggle MergeMessages("merge_messages");
Toggle CleanMediaMetadata("clean_media_metadata");
Toggle AnonymousFileNames("anonymous_file_names");
Toggle SendPhotoAsSticker("send_photo_as_sticker");

Toggle ContactPresenceLog("contact_presence_log");

Toggle KeepRemovedChatMedia("keep_removed_chat_media");

Toggle HideGhostHeaderIndicator("hide_ghost_header_indicator");

Toggle GhostChatIndicators("ghost_chat_indicators");

Toggle MenuClearCache("menu_clear_cache");

Toggle ObserveReadTimes("observe_read_times");
Toggle NotifyOnRead("notify_on_read");
Toggle ReadNotifications("read_notifications");
Toggle GroupReadNotifications("group_read_notifications");
Toggle ReadNotificationsPicked("read_notifications_picked");

Toggle MatchComposerTextSize("match_composer_text_size");

Toggle DisableRoundMirror("disable_round_mirror");
Toggle GalleryRoundVideo("gallery_round_video");
Toggle RoundVideo512p("round_video_512p");
namespace {

auto StartChatCalendar = ChatCalendar::Telegram;
int StartChatTextSize = 0;
int StartMessageTimeSize = kDefaultMessageTimeSize;
bool StartSmallGifs = false;
int StartStickerSize = 0;

} // namespace

ChatCalendar SelectedChatCalendar() {
	const auto mode = Stored().value(u"chat_calendar"_q).toInt();
	return (mode == int(ChatCalendar::Persian)
		|| mode == int(ChatCalendar::IslamicCivil))
		? ChatCalendar(mode)
		: ChatCalendar::Telegram;
}

void SetChatCalendar(ChatCalendar calendar) {
	const auto key = u"chat_calendar"_q;
	if (calendar == ChatCalendar::Telegram) {
		Stored().remove(key);
	} else {
		Stored().insert(key, int(calendar));
	}
	Write();
}

void ReadStartupChatCalendar() {
	StartChatCalendar = SelectedChatCalendar();
}

ChatCalendar StartupChatCalendar() {
	return StartChatCalendar;
}

void ReadStartupChatTextSize() {
	StartChatTextSize = MessageTextSizeOffset();
	StartMessageTimeSize = MessageTimeSize();
}

void ReadStartupSmallGifs() {
	StartSmallGifs = SmallGifs.current();
}

void ReadStartupStickerSize() {
	StartStickerSize = base::options::value<int>("sticker-size");
}

int StartupChatTextSize() {
	return StartChatTextSize;
}

bool StartupSmallGifs() {
	return StartSmallGifs;
}

int StartupStickerSize() {
	return StartStickerSize;
}

Toggle ResendViewOnce("resend_view_once");

Toggle DeviceInfoEnabled("device_info_enabled");

Toggle BookmarksEnabled("bookmarks_enabled");

Toggle SendLinkPreviewMedia("send_link_preview_media");

Toggle TypingStatusSpoof("typing_status_spoof");

Toggle MenuRestartShortcut("menu_restart_shortcut");

Toggle DeveloperBadges("developer_badges");

Toggle InputActions("input_actions");

Toggle SelectionNoQuoteButton("selection_no_quote_button");

Toggle MessageShot("message_shot");

Toggle HideSendAs("hide_send_as");

Toggle HideBlockedMessages("hide_blocked_messages");
Toggle HideBlockedSpoiler("hide_blocked_spoiler");

Toggle RoundedStickers("rounded_stickers");

Toggle HideReplyBackground("hide_reply_background");

Toggle ChatSnowflakes("chat_snowflakes");
Toggle ActionBarSnowflakes("action_bar_snowflakes");

Toggle SmallGifs("small_gifs");

Toggle FastFileUpload("fast_file_upload", true);
Toggle FastFileDownload("fast_file_download");
Toggle DisableAnimatedAvatars("disable_animated_avatars");
Toggle SendVideo2k("send_video_2k");
Toggle StrictDownloads("strict_downloads");
Toggle SmartLongCaptions("smart_long_captions");
Toggle CallInsights("call_insights");

Toggle VoiceEnhance("voice_enhance");
Toggle VoiceEffects("voice_effects");

Toggle MusicSleepTimer("music_sleep_timer");
Toggle StopSongAutoplayNext("stop_song_autoplay_next");
Toggle StopVoiceAutoplayNext("stop_voice_autoplay_next");
Toggle DisableRoundVideoAutoplay("disable_round_video_autoplay");
Toggle KeepScreenOnRecording("keep_screen_on_recording");

Toggle ShortMediaPosition("short_media_position");
Toggle SeekableGifs("seekable_gifs");
Toggle TransferProgressText("transfer_progress_text");

Toggle HideAds("hide_ads", true);
Toggle HideSimilarChannels("hide_similar_channels");
Toggle HideGiftButton("hide_gift_button");
Toggle HideStories("hide_stories");
Toggle HidePremiumOffers("hide_premium_offers");
Toggle HideBirthdays("hide_birthdays");
Toggle HideGiftAuctions("hide_gift_auctions");
Toggle HideServerPromo("hide_server_promo");
Toggle HidePremiumBadge("hide_premium_badge");
Toggle GhostMode("ghost_mode_enabled");
Toggle GhostExcludeUsers("ghost_scope_exclude_users");
Toggle GhostExcludeGroups("ghost_scope_exclude_groups");
Toggle GhostExcludeChannels("ghost_scope_exclude_channels");
Toggle GhostHideReads("ghost_hide_read");
Toggle GhostHidePlayed("ghost_hide_voice_read");
Toggle GhostHideStoryViews("ghost_hide_story_read");
Toggle GhostHidePostViews("ghost_hide_post_views");
Toggle GhostHideTyping("ghost_hide_typing");
Toggle GhostHideOnline("ghost_hide_online");
Toggle GhostHideSeenMentions("ghost_hide_seen_mentions");
Toggle AllowProtectedCopy("allow_protected_copy");
Toggle AllowProtectedForward("allow_protected_forward");
Toggle BypassGifRestrictions("bypass_gif_restrictions");
Toggle AllowScreenshots("allow_screenshots");
int MessageTimeSize() {
	const auto size = Stored().value(u"message_time_size"_q).toInt();
	return (size >= kMinMessageTimeSize && size <= kMaxMessageTimeSize)
		? size
		: kDefaultMessageTimeSize;
}

int StartupMessageTimeSize() {
	return StartMessageTimeSize;
}

void SetMessageTimeSize(int size) {
	if (size < kMinMessageTimeSize
		|| size > kMaxMessageTimeSize
		|| size == MessageTimeSize()) {
		return;
	}
	if (size == kDefaultMessageTimeSize) {
		Stored().remove(u"message_time_size"_q);
	} else {
		Stored().insert(u"message_time_size"_q, size);
	}
	Write();
}

int MessageTextSizeOffset() {
	const auto offset = Stored().value(u"message_text_size_offset"_q).toInt();
	return (offset >= -4 && offset <= 4 && offset % 2 == 0) ? offset : 0;
}

void SetMessageTextSizeOffset(int offset) {
	if (offset == MessageTextSizeOffset()) {
		return;
	}
	if (offset) {
		Stored().insert(u"message_text_size_offset"_q, offset);
	} else {
		Stored().remove(u"message_text_size_offset"_q);
	}
	Write();
}

Toggle ShowSeconds("show_seconds", true);
Toggle ExactCounts("exact_counts", true);
Toggle SkipLinkConfirm("skip_link_confirm");
Toggle HideGreetingSticker("hide_greeting_sticker", true);
Toggle NoLinkPreviews("no_link_previews");
Toggle HideShareButton("hide_share_button");
Toggle HideChannelBottomBar("hide_channel_bottom_bar");
Toggle ChannelBottomDiscuss("channel_bottom_discuss");
Toggle SendToDiscussWithoutJoin("send_to_discuss_without_join");
Toggle SendInlineWithoutVia("send_inline_without_via");
Toggle AttachSavedMessages("attach_saved_messages");
Toggle RichPostForwardCopy("rich_post_forward_copy");
Toggle HideReactions("hide_reactions");
Toggle HideReactionBadges("hide_reaction_badges");
Toggle ShowSpoilers("show_spoilers");
Toggle HideChatPreview("hide_chat_preview");
Toggle IosChatList("ios_chat_list");
Toggle ConfirmSendStickers("confirm_send_sticker");
Toggle ConfirmSendGifs("confirm_send_gif");
Toggle ConfirmSendVoice("confirm_send_voice");
Toggle GhostSilentSend("ghost_silent_send");
Toggle GhostScheduleSend("ghost_schedule_send");
Toggle GhostLiveAnonymous("ghost_live_anonymous");

GhostLiveFallback SelectedGhostLiveFallback() {
	const auto mode = Stored().value(u"ghost_live_fallback"_q).toInt();
	return (mode == int(GhostLiveFallback::Join)
		|| mode == int(GhostLiveFallback::Skip))
		? GhostLiveFallback(mode)
		: GhostLiveFallback::Ask;
}

void SetGhostLiveFallback(GhostLiveFallback fallback) {
	const auto key = u"ghost_live_fallback"_q;
	if (fallback == GhostLiveFallback::Ask) {
		Stored().remove(key);
	} else {
		Stored().insert(key, int(fallback));
	}
	Write();
}
Toggle SilentSignUp("silent_sign_up");
Toggle HideProxySponsor("hide_proxy_sponsor_chat", true);
Toggle HideBusinessBotBanner("hide_business_bot_banner");
Toggle HideCallRating("disable_call_rating");
Toggle HideGiftEntries("hide_profile_gift_button");
Toggle HideAvatarGifts("hide_gifts_around_avatar");
Toggle HideGiftsTab("hide_profile_gifts_tab");
Toggle HideGiftMessages("hide_gift_cards_in_chat");
Toggle HideStarsRating("hide_stars_rating");
Toggle HideProfileColors("hide_profile_colorful_background");
Toggle HideProfileIcons("hide_profile_icons");
Toggle HideOnlineDots("hide_online_dots");
Toggle ShowDatacenter("show_profile_dc");
Toggle BellInChatMenu("bell_in_chat_menu");
Toggle AddToFolderInChat("add_to_folder_in_chat");
Toggle GroupEntinyChatActions("group_entiny_chat_actions");
Toggle ChatMenuOrder("chat_menu_order");
Toggle JumpToDiscussion("jump_to_discussion");
Toggle SaveSelectedMedia("save_selected_media");
Toggle DisableSetReactions("disable_set_reactions");
Toggle InstantReadReactions("instant_read_reactions");
Toggle LocalHideMessage("local_hide_message");
Toggle ShowMutualContacts("show_mutual_contacts");
Toggle ShowMutualContactIcon("show_mutual_contact_icon", true);
Toggle ShowMutualContactInChats("show_mutual_contact_in_chats", true);
Toggle MutualContactIconLeft("mutual_contact_icon_left");
Toggle SaveViewOnce("save_view_once_media");
Toggle TimedProfileMedia("timed_profile_media");
Toggle AvatarSkipsStories("avatar_skips_stories");
Toggle ShowRegistrationDate("show_registration_date", true);
Toggle HideStoryEntries("hide_profile_story_button");
Toggle HideLiveButtons("hide_profile_live_actions_button");
Toggle HideSimilarTab("hide_similar_channels_tab");
Toggle HidePsaPromo("hide_psa_promo_chat");
Toggle HidePremiumStickers("hide_premium_stickers");
Toggle HideCaptionLimitUpsell("hide_caption_limit_upsell");
Toggle HideEmojiPremiumUpsell("hide_emoji_premium_upsell");
Toggle HideVerificationBadge("hide_verification_badge");
Toggle PeekViewOnce("peek_view_once");
Toggle AutoSaveOneTime("auto_save_one_time");
Toggle SaveAnyStory("save_any_story");
Toggle QuoteProtected("quote_protected");
Toggle ArchiveRulesEnabled("archive_rules_enabled");
Toggle OnlySelectedDeleted("only_selected_deleted");
Toggle OnlySelectedEdits("only_selected_edits");
Toggle SkipDeletedBots("skip_deleted_bots");
Toggle KeepReplyPosition("keep_reply_position");
Toggle MarkdownLinks("markdown_links");
Toggle KeepDeletedMessages("keep_deleted_messages");
Toggle BurnMessage("burn_message");
Toggle KeepRemovedChats("keep_removed_chats");
Toggle KeepArchivedMedia("keep_archived_media");
Toggle KeepEditHistory("keep_edit_history");
Toggle GhostStoryAlert("ghost_story_alert");
Toggle GhostReadOnSend("ghost_read_on_send", true);
Toggle GhostMarkReadLocally("ghost_mark_read_locally", true);
Toggle StripTracking("strip_tracking", true);
Toggle ConfirmNonMemberReaction("confirm_non_member_reaction");
Toggle HidePaidReactionButton("hide_paid_reaction_button");
Toggle HideMessageSummary("hide_message_summary");
Toggle HideTrendingEmoji("hide_trending_emoji");
Toggle HideTrendingStickers("hide_trending_stickers", true);
Toggle HideCallAction("hide_call_action", true);
Toggle StreamerMode("streamer_mode");
Toggle HideMyPhoneNumber("hide_my_phone_number", true);
Toggle HideOtherPhoneNumbers("hide_other_phone_numbers");
Toggle InstantNotifications("instant_notifications");
Toggle NoCloudDrafts("no_cloud_drafts");
Toggle HideBotMenu("hide_bot_menu_button");
Toggle DisableChatThemes("disable_chat_themes");
Toggle HideFolderCounters("hide_folder_counters");
Toggle ChatListSenderAvatar("chat_list_sender_avatar");
Toggle HideHashtagSuggestions("hide_hashtag_suggestions", true);
Toggle HideStoriesTab("hide_profile_stories_tab");
Toggle FreeChatTranslation("free_chat_translation");
Toggle AutoTranslateAll("auto_translate_all");
Toggle GoogleTranslation("google_translation");

bool ExternalHttpAllowed() {
	return Stored().value(u"external_http_allowed"_q).toBool(GoogleTranslation.current());
}

void SetExternalHttpAllowed(bool allowed) {
	Stored().insert(u"external_http_allowed"_q, allowed);
	if (!allowed) {
		Stored().remove(u"translation_provider"_q);
		GoogleTranslation.set(false);
	}
	Write();
}

QString TranslationProvider() {
	const auto value = Stored().value(u"translation_provider"_q).toString();
	if (value == u"google"_q
		|| value == u"libre"_q
		|| value == u"cloud"_q
		|| value == u"mymemory"_q
		|| value == u"deepl"_q
		|| value == u"microsoft"_q) {
		return value;
	}
	return GoogleTranslation.current() ? u"google"_q : u"telegram"_q;
}

void SetTranslationProvider(const QString &provider) {
	if (provider == u"google"_q
		|| provider == u"libre"_q
		|| provider == u"cloud"_q
		|| provider == u"mymemory"_q
		|| provider == u"deepl"_q
		|| provider == u"microsoft"_q) {
		Stored().insert(u"translation_provider"_q, provider);
	} else {
		Stored().remove(u"translation_provider"_q);
	}
	GoogleTranslation.set(provider == u"google"_q);
	Write();
}

QString LibreTranslateUrl() {
	return Stored().value(u"libre_translate_url"_q).toString().trimmed();
}

void SetLibreTranslateUrl(const QString &url) {
	const auto value = url.trimmed();
	if (value.isEmpty()) {
		Stored().remove(u"libre_translate_url"_q);
	} else {
		Stored().insert(u"libre_translate_url"_q, value);
	}
	Write();
}

QString LibreTranslateKey() {
	return Stored().value(u"libre_translate_key"_q).toString();
}

void SetLibreTranslateKey(const QString &key) {
	if (key.isEmpty()) {
		Stored().remove(u"libre_translate_key"_q);
	} else {
		Stored().insert(u"libre_translate_key"_q, key);
	}
	Write();
}

QString GoogleCloudTranslateKey() {
	return Stored().value(u"google_cloud_translate_key"_q).toString();
}

void SetGoogleCloudTranslateKey(const QString &key) {
	if (key.isEmpty()) {
		Stored().remove(u"google_cloud_translate_key"_q);
	} else {
		Stored().insert(u"google_cloud_translate_key"_q, key);
	}
	Write();
}

QString DeepLTranslateKey() {
	return Stored().value(u"deepl_translate_key"_q).toString().trimmed();
}

void SetDeepLTranslateKey(const QString &key) {
	const auto value = key.trimmed();
	if (value.isEmpty()) {
		Stored().remove(u"deepl_translate_key"_q);
	} else {
		Stored().insert(u"deepl_translate_key"_q, value);
	}
	Write();
}

QString MicrosoftTranslateKey() {
	return Stored().value(u"microsoft_translate_key"_q).toString().trimmed();
}

void SetMicrosoftTranslateKey(const QString &key) {
	const auto value = key.trimmed();
	if (value.isEmpty()) {
		Stored().remove(u"microsoft_translate_key"_q);
	} else {
		Stored().insert(u"microsoft_translate_key"_q, value);
	}
	Write();
}

QString MicrosoftTranslateRegion() {
	return Stored().value(u"microsoft_translate_region"_q).toString();
}

void SetMicrosoftTranslateRegion(const QString &region) {
	const auto value = region.trimmed();
	if (value.isEmpty()) {
		Stored().remove(u"microsoft_translate_region"_q);
	} else {
		Stored().insert(u"microsoft_translate_region"_q, value);
	}
	Write();
}

int TranslationStyle() {
	const auto style = Stored().value(u"translation_style"_q).toInt();
	return (style >= 0 && style <= 6) ? style : 0;
}

void SetTranslationStyle(int style) {
	const auto key = u"translation_style"_q;
	if (style <= 0 || style > 6) {
		Stored().remove(key);
	} else {
		Stored().insert(key, style);
	}
	Write();
}

QString TranslationLlmPrompt() {
	return Stored().value(u"translation_llm_prompt"_q).toString();
}

void SetTranslationLlmPrompt(const QString &prompt) {
	const auto value = prompt.trimmed();
	if (value.isEmpty()) {
		Stored().remove(u"translation_llm_prompt"_q);
	} else {
		Stored().insert(u"translation_llm_prompt"_q, value);
	}
	Write();
}

Toggle GoogleTranslateFallback("google_translate_fallback");
Toggle HideDialogsMenu("hide_dialogs_menu");
Toggle MediaShare("media_share");
Toggle LocalPremium("local_premium");
Toggle LocalCustomEmoji("local_custom_emoji");
Toggle LocalNames("local_names");
Toggle SaveUserInfo("save_user_info");
Toggle SaveContactPhotos("save_contact_photos");
Toggle PreviewPrivateChannels("preview_private_channels");
Toggle LocalReactions("local_reactions");
Toggle RegexClean("regex_clean");
Toggle RegexHide("regex_hide");
Toggle TranslateOnSend("translate_on_send");
Toggle InputTranslate("input_translate");
Toggle DesktopPlugins("desktop_plugins");
Toggle TranslationGlossary("translation_glossary");
Toggle TranslateChatControls("translate_chat_controls");
Toggle ZalgoFilter("zalgo_filter");
Toggle UnlimitedFavoriteStickers("unlimited_favorite_stickers");
Toggle ShowSensitiveMedia("show_sensitive_media");
Toggle MessageDetails("message_details");
Toggle MessageCalculator("message_calculator");
Toggle PhoneCountry("phone_country");
Toggle MessageInsights("message_insights");
Toggle HideReactionAnimation("hide_reactions_entry");
Toggle ShowEditTime("show_edit_time");
Toggle CompactEdited("compact_edited");
Toggle ShowMediaSize("show_media_size");
Toggle ForceWallet("force_wallet");
Toggle ManyAccountsWarning("many_accounts_warning");
Toggle MultiAccount("multi_account");
Toggle NoForwardSelectionCap("no_forward_selection_cap");
Toggle SharedMediaRange("shared_media_range");
Toggle NoForwardLimit("no_forward_limit");
Toggle ShowForwardTime("show_forward_time", true);
Toggle HideRichEditorButton("hide_rich_editor_button");
Toggle MentionSeparator("mention_separator_comma");
Toggle MentionSeparatorBots("mention_separator_bots");
Toggle UnlimitedPinnedChats("unlimited_pinned_chats");
Toggle UnlimitedFolderChats("unlimited_folder_chats");
Toggle UnreadChatsFirst("unread_chats_first");
Toggle UnreadChatsAlphabetical("unread_chats_alphabetical");
Toggle ShowEditHistoryDiff("show_edit_history_diff", true);
Toggle HideChatTitlePhone("disable_chat_title_phone", true);
Toggle HideChatHeaderAvatar("hide_chat_header_avatar");
Toggle HideBubbleTails("hide_bubble_tails");
Toggle CollapseLongMessages("collapse_long_messages");
Toggle ForwardCommentAfter("forward_comment_after");
Toggle PlayVideoFiles("play_video_files");
Toggle AdvancedChatSearch("advanced_chat_search");
Toggle SearchOnlyMatches("search_only_matches");
Toggle SearchRegex("search_regex");
Toggle SearchCaseSensitive("search_case_sensitive");
Toggle DeeplinkInSearch("deeplink_in_search");
Toggle KeepSearchPeerSelect("keep_search_peer_select");
Toggle MentionNameInsert("mention_name_insert");
Toggle PreferMediaTab("prefer_media_tab", true);
Toggle RememberPollSettings("remember_poll_settings");
Toggle WebPreviewSpoiler("web_preview_spoiler");
Toggle LinkedChannelInProfile("linked_channel_in_profile");
Toggle OpenById("open_by_user_id", true);
Toggle ProfileInfoOrder("profile_info_order");
Toggle CreateAsSupergroup("create_as_supergroup");
Toggle JumpToBeginning("jump_to_beginning");
Toggle SavedMediaDate("saved_media_date");
Toggle PinnedJumpReturn("pinned_jump_return");
Toggle HidePinnedForever("hide_pinned_forever");
Toggle GhostMenuSwitch("ghost_menu_switch");
Toggle GhostChatOverrides("ghost_chat_overrides");
Toggle ProxyCleanup("proxy_cleanup");
Toggle ProxyConnectChoice("proxy_connect_choice");
Toggle ProxyAggressiveRotation("proxy_aggressive_rotation");
Toggle SaveStickers("save_stickers");
Toggle SendStickerWithoutPack("send_sticker_without_pack");
Toggle WebPreviewReplacements("web_preview_replacements", true);
Toggle WebPreviewReplaceOnPaste("web_preview_replace_on_paste");
Toggle StickerPackZip("sticker_pack_zip");
Toggle RefreshStickerSet("refresh_sticker_set");
Toggle AvatarOpensProfile("avatar_opens_profile");
Toggle CrashReport("crash_report");
Toggle CrashRestart("crash_restart");
Toggle RememberLastSeen("remember_last_seen");
Toggle LocalMessageEdit("local_message_edit");
Toggle ShadowBan("shadow_ban");
Toggle HiddenForumTopics("hidden_forum_topics");

Toggle FolderGroups("folder_groups");
Toggle LocalFolders("local_folders");
Toggle CurrencyLens("currency_lens");
Toggle WideChannelMedia("wide_channel_media");
Toggle MassDelete("mass_delete");
Toggle ConversionProgress("conversion_progress");
Toggle LlmTranslate("llm_translate");
Toggle AiCompose("ai_compose");
Toggle FreeTranscription("free_transcription");
Toggle AiSummary("ai_summary");
Toggle AllowInsecureAi("ai_allow_insecure");

QString CurrencyLensTarget() {
	const auto value = Stored().value(u"currency_lens_target"_q).toString().trimmed().toUpper();
	return value.isEmpty() ? u"AUTO"_q : value;
}

void SetCurrencyLensTarget(const QString &code) {
	const auto value = code.trimmed().toUpper();
	if (value.isEmpty() || value == u"AUTO"_q) {
		Stored().remove(u"currency_lens_target"_q);
	} else {
		Stored().insert(u"currency_lens_target"_q, value);
	}
	Write();
}

Toggle CustomAppFont("custom_app_font");
Toggle CustomMonospaceFont("custom_monospace_font");
Toggle DisableDeletedReplies("disable_deleted_replies");
Toggle DisableCallDebugUpload("disable_call_debug_upload", true);
Toggle WarnLinkMismatch("warn_link_mismatch");
Toggle ConfirmBotCommands("confirm_bot_commands");
Toggle SendServerError("send_server_error");
Toggle MemberMessages("member_messages");
Toggle ProfileRestrictions("profile_restrictions");
Toggle AskVoiceChatIdentity("ask_voice_chat_identity");
Toggle ProxyListMenu("proxy_list_menu");
Toggle ProxySortByPing("proxy_sort_by_ping");

QString CustomAppFontPath() {
	return Stored().value(u"custom_app_font_path"_q).toString().trimmed();
}

void SetCustomAppFontPath(const QString &path) {
	const auto key = u"custom_app_font_path"_q;
	const auto trimmed = path.trimmed();
	if (trimmed.isEmpty()) {
		Stored().remove(key);
	} else {
		Stored().insert(key, trimmed);
	}
	Write();
}

QString CustomMonospaceFontPath() {
	return Stored().value(u"custom_monospace_font_path"_q).toString().trimmed();
}

void SetCustomMonospaceFontPath(const QString &path) {
	const auto key = u"custom_monospace_font_path"_q;
	const auto trimmed = path.trimmed();
	if (trimmed.isEmpty()) {
		Stored().remove(key);
	} else {
		Stored().insert(key, trimmed);
	}
	Write();
}

} // namespace Config
} // namespace Entiny
