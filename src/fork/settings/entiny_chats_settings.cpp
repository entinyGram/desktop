#include "entiny/settings/entiny_chats_settings.h"
#include "entiny/translate/entiny_ai_profiles.h"
#include "ui/boxes/confirm_box.h"

#include "chat_helpers/stickers_list_widget.h"
#include "base/options.h"
#include "dialogs/dialogs_entry.h"
#include "entiny/chats/entiny_mention_separator.h"
#include "entiny/chats/entiny_bookmarks.h"
#include "entiny/chats/entiny_side_button.h"
#include "entiny/chats/entiny_text_cleaner.h"
#include "entiny/config/entiny_config.h"
#include "entiny/deleted/entiny_archive.h"
#include "entiny/deleted/entiny_archive_media.h"
#include "entiny/menu/entiny_menu_order.h"
#include "entiny/settings/entiny_settings.h"
#include "entiny/settings/entiny_protected_content.h"
#include "entiny/settings/entiny_hide_clutter.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "entiny/translate/entiny_draft_translation.h"
#include "history/view/history_view_message.h"
#include "info/profile/info_profile_actions.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "media/player/media_player_instance.h"
#include "settings/settings_builder.h"
#include "settings/settings_common_session.h"
#include "ui/boxes/single_choice_box.h"
#include "ui/layers/generic_box.h"
#include "ui/widgets/fields/input_field.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"
#include "styles/style_widgets.h"

#include <algorithm>
#include <array>

namespace Settings {
namespace {

using namespace Builder;

namespace Config = ::Entiny::Config;

void BuildMessageTextSize(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/message-text-size"_q,
		.title = tr::lng_entiny_message_text_size(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_message_text_size(),
					.options = {
						u"−4"_q,
						u"−2"_q,
						tr::lng_entiny_message_text_default(tr::now),
						u"+2"_q,
						u"+4"_q,
					},
					.initialSelection = (Config::MessageTextSizeOffset() + 4) / 2,
					.callback = [](int index) {
						Config::SetMessageTextSizeOffset(2 * index - 4);
					},
				});
			}));
		},
	});
}

void BuildChats(SectionBuilder &builder) {
	AddEntinyToggle(
		builder,
		u"entiny/hide-blocked-messages"_q,
		tr::lng_entiny_hide_blocked_messages(),
		Config::HideBlockedMessages);
	AddEntinyToggle(
		builder,
		u"entiny/hide-reply-background"_q,
		tr::lng_entiny_hide_reply_background(),
		Config::HideReplyBackground);
	const auto controller = builder.controller();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_formatting());
	BuildMessageTextSize(builder);
	AddEntinyToggle(
		builder,
		u"entiny/chats-seconds"_q,
		tr::lng_entiny_chats_seconds(),
		Config::ShowSeconds);
	AddEntinyToggle(
		builder,
		u"entiny/chats-exact-counts"_q,
		tr::lng_entiny_chats_exact_counts(),
		Config::ExactCounts);
	AddEntinyToggle(
		builder,
		u"entiny/compact-edited"_q,
		tr::lng_entiny_compact_edited(),
		Config::CompactEdited);
	AddEntinyOption(
		builder,
		u"entiny/unlimited-message-width"_q,
		tr::lng_entiny_unlimited_message_width(),
		HistoryView::kOptionUnlimitedMessageWidth);
	AddEntinyToggle(
		builder,
		u"entiny/show-edit-time"_q,
		tr::lng_entiny_show_edit_time(),
		Config::ShowEditTime);
	AddEntinyToggle(
		builder,
		u"entiny/show-media-size"_q,
		tr::lng_entiny_show_media_size(),
		Config::ShowMediaSize);
	AddEntinyToggle(
		builder,
		u"entiny/message-details"_q,
		tr::lng_entiny_message_details_toggle(),
		Config::MessageDetails);
	AddEntinyToggle(
		builder,
		u"entiny/chats-show-spoilers"_q,
		tr::lng_entiny_chats_show_spoilers(),
		Config::ShowSpoilers);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_confirmations());
	AddEntinyToggle(
		builder,
		u"entiny/confirm-stickers"_q,
		tr::lng_entiny_confirm_stickers(),
		Config::ConfirmSendStickers);
	AddEntinyToggle(
		builder,
		u"entiny/confirm-gifs"_q,
		tr::lng_entiny_confirm_gifs(),
		Config::ConfirmSendGifs);
	AddEntinyToggle(
		builder,
		u"entiny/confirm-voice"_q,
		tr::lng_entiny_confirm_voice(),
		Config::ConfirmSendVoice);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_message_input());
	AddEntinyToggle(
		builder,
		u"entiny/typing-status-spoof"_q,
		tr::lng_entiny_typing_status_spoof(),
		Config::TypingStatusSpoof);
	AddEntinyToggle(
		builder,
		u"entiny/input-actions"_q,
		tr::lng_entiny_input_actions(),
		Config::InputActions);
	AddEntinyToggle(
		builder,
		u"entiny/chats-no-previews"_q,
		tr::lng_entiny_chats_no_previews(),
		Config::NoLinkPreviews);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_forwarding());
	AddEntinyToggle(
		builder,
		u"entiny/send-link-preview-media"_q,
		tr::lng_entiny_send_link_preview_media(),
		Config::SendLinkPreviewMedia);
	AddEntinyToggle(
		builder,
		u"entiny/selection-no-quote-button"_q,
		tr::lng_entiny_selection_no_quote_button(),
		Config::SelectionNoQuoteButton);
	AddEntinyToggle(
		builder,
		u"entiny/show-forward-time"_q,
		tr::lng_entiny_show_forward_time(),
		Config::ShowForwardTime);
	AddEntinyToggle(
		builder,
		u"entiny/no-forward-limit"_q,
		tr::lng_entiny_no_forward_limit(),
		Config::NoForwardLimit);
	AddEntinyToggle(
		builder,
		u"entiny/no-forward-selection-cap"_q,
		tr::lng_entiny_no_forward_selection_cap(),
		Config::NoForwardSelectionCap);
	builder.addButton({
		.id = u"entiny/side-button-action"_q,
		.title = tr::lng_entiny_side_button_action(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::Chats::ChooseSideButtonAction,
				&controller->session()));
		},
	});
	builder.addDividerText(tr::lng_entiny_side_button_action_info());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_navigation());
	AddEntinyToggle(
		builder,
		u"entiny/bookmarks-enabled"_q,
		tr::lng_entiny_bookmarks_enabled(),
		Config::BookmarksEnabled);
	builder.addButton({
		.id = u"entiny/open-bookmarks"_q,
		.title = tr::lng_entiny_bookmarks(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { controller->show(Box(::Entiny::Bookmarks::ShowBox, controller)); },
		.shown = Config::BookmarksEnabled.value(),
	});
	AddEntinyToggle(
		builder,
		u"entiny/jump-to-beginning"_q,
		tr::lng_entiny_jump_to_beginning(),
		Config::JumpToBeginning);
	AddEntinyToggle(
		builder,
		u"entiny/hide-pinned-forever"_q,
		tr::lng_entiny_hide_pinned_forever(),
		Config::HidePinnedForever);
	AddEntinyToggle(
		builder,
		u"entiny/pinned-return"_q,
		tr::lng_entiny_pinned_return(),
		Config::PinnedJumpReturn);
	AddEntinyToggle(
		builder,
		u"entiny/create-supergroup"_q,
		tr::lng_entiny_create_supergroup(),
		Config::CreateAsSupergroup);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_mentions_search());
	AddEntinyToggle(
		builder,
		u"entiny/mention-separator"_q,
		tr::lng_entiny_mention_separator(),
		Config::MentionSeparator);
	builder.addButton({
		.id = u"entiny/mention-separator-picker"_q,
		.title = tr::lng_entiny_mention_separator_picker(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::Chats::ChooseMentionSeparator,
				&controller->session()));
		},
		.shown = Config::MentionSeparator.value(),
	});
	AddEntinyToggle(
		builder,
		u"entiny/mention-separator-bots"_q,
		tr::lng_entiny_mention_separator_bots(),
		Config::MentionSeparatorBots,
		Config::MentionSeparator.value());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_reactions());
	AddEntinyToggle(
		builder,
		u"entiny/disable-set-reactions"_q,
		tr::lng_entiny_disable_set_reactions(),
		Config::DisableSetReactions);
	AddEntinyToggle(
		builder,
		u"entiny/instant-read-reactions"_q,
		tr::lng_entiny_instant_read_reactions(),
		Config::InstantReadReactions);
	AddEntinyToggle(
		builder,
		u"entiny/confirm-reaction"_q,
		tr::lng_entiny_confirm_reaction(),
		Config::ConfirmNonMemberReaction);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_links_browser());
	AddEntinyToggle(
		builder,
		u"entiny/chats-skip-confirm"_q,
		tr::lng_entiny_chats_skip_confirm(),
		Config::SkipLinkConfirm);
	builder.addDividerText(tr::lng_entiny_chats_about());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/zalgo-filter"_q,
		tr::lng_entiny_zalgo_filter(),
		Config::ZalgoFilter);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_chat_actions());
	AddEntinyToggle(
		builder,
		u"entiny/bell-in-chat-menu"_q,
		tr::lng_entiny_bell_in_chat_menu(),
		Config::BellInChatMenu);
	AddEntinyToggle(
		builder,
		u"entiny/add-to-folder-in-chat"_q,
		tr::lng_entiny_add_to_folder_in_chat(),
		Config::AddToFolderInChat);
	AddEntinyToggle(
		builder,
		u"entiny/group-chat-actions"_q,
		tr::lng_entiny_group_chat_actions(),
		Config::GroupEntinyChatActions);
	AddEntinyToggle(
		builder,
		u"entiny/custom-chat-menu-order"_q,
		tr::lng_entiny_custom_chat_menu_order(),
		Config::ChatMenuOrder,
		Config::GroupEntinyChatActions.value());
	builder.addButton({
		.id = u"entiny/chat-menu-order"_q,
		.title = tr::lng_entiny_chat_menu_order(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::MenuOrder::OrderBox,
				::Entiny::MenuOrder::Menu::ChatActions));
		},
		.shown = rpl::combine(
			Config::GroupEntinyChatActions.value(),
			Config::ChatMenuOrder.value(),
			[](bool group, bool order) { return group && order; }),
	});
	AddEntinyToggle(
		builder,
		u"entiny/jump-to-discussion"_q,
		tr::lng_entiny_jump_to_discussion_setting(),
		Config::JumpToDiscussion);
	builder.addSkip();
}

void BuildRegex(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_regex_clean());
	AddEntinyToggle(
		builder,
		u"entiny/regex-clean"_q,
		tr::lng_entiny_regex_clean(),
		Config::RegexClean);
	builder.addButton({
		.id = u"entiny/regex-clean-patterns"_q,
		.title = tr::lng_entiny_regex_pattern(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::TextCleaner::PatternsBox,
				&controller->session()));
		},
		.shown = Config::RegexClean.value(),
	});
	builder.addSkip();
}

void BuildDialogs(SectionBuilder &builder) {
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_folders());
	AddEntinyToggle(
		builder,
		u"entiny/hide-folder-counters"_q,
		tr::lng_entiny_hide_folder_counters(),
		Config::HideFolderCounters);
	AddEntinyToggle(
		builder,
		u"entiny/unread-chats-first"_q,
		tr::lng_entiny_unread_chats_first(),
		Config::UnreadChatsFirst);
	AddEntinyToggle(
		builder,
		u"entiny/unread-chats-alphabetical"_q,
		tr::lng_entiny_unread_chats_alphabetical(),
		Config::UnreadChatsAlphabetical);
	builder.addDividerText(tr::lng_entiny_unread_chats_alphabetical_info());
	AddEntinyOption(
		builder,
		u"entiny/chats-unread-top"_q,
		tr::lng_entiny_chats_unread_top(),
		::Dialogs::kOptionDialogsUnreadOnTop);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_chats_list());
	AddEntinyToggle(
		builder,
		u"entiny/ios-chat-list"_q,
		tr::lng_entiny_ios_chat_list(),
		Config::IosChatList);
	AddEntinyToggle(
		builder,
		u"entiny/chats-hide-preview"_q,
		tr::lng_entiny_chats_hide_preview(),
		Config::HideChatPreview);
	AddEntinyToggle(
		builder,
		u"entiny/avatar-profile"_q,
		tr::lng_entiny_avatar_profile(),
		Config::AvatarOpensProfile);
	AddEntinyToggle(
		builder,
		u"entiny/avatar-skips-stories"_q,
		tr::lng_entiny_avatar_skips_stories(),
		Config::AvatarSkipsStories);
	builder.addSkip();
}

void BuildHome(SectionBuilder &builder) {
	const auto controller = builder.controller();
	const auto open = [=] {
		controller->show(Box(::Entiny::MenuOrder::OrderBox, ::Entiny::MenuOrder::Menu::Main));
	};

	builder.addSkip();
	builder.addSectionButton({
		.title = tr::lng_entiny_chats_list(),
		.targetSection = EntinyDialogsId(),
		.icon = { &st::entinyIconDialogs },
	});
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_online_dots());
	AddEntinyToggle(
		builder,
		u"entiny/hide-online-dots"_q,
		tr::lng_entiny_hide_online_dots(),
		Config::HideOnlineDots);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_mutual_contact_section());
	AddEntinyToggle(
		builder,
		u"entiny/show-mutual-contact-icon"_q,
		tr::lng_entiny_show_mutual_contact_icon(),
		Config::ShowMutualContactIcon);
	AddEntinyToggle(
		builder,
		u"entiny/show-mutual-contact-in-chats"_q,
		tr::lng_entiny_show_mutual_contact_in_chats(),
		Config::ShowMutualContactInChats,
		Config::ShowMutualContactIcon.value());
	AddEntinyToggle(
		builder,
		u"entiny/mutual-contact-icon-left"_q,
		tr::lng_entiny_mutual_contact_icon_left(),
		Config::MutualContactIconLeft,
		Config::ShowMutualContactIcon.value());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_menus());
	builder.addButton({
		.id = u"entiny/main-menu-order"_q,
		.title = tr::lng_entiny_side_menu(),
		.icon = { &st::entinyIconSideMenu },
		.onClick = open,
		.keywords = { u"menu"_q, u"reorder"_q, u"hide"_q },
	});
	builder.addSkip();
}

void BuildProfile(SectionBuilder &builder) {
	AddEntinyToggle(
		builder,
		u"entiny/developer-badges"_q,
		tr::lng_entiny_developer_badges(),
		Config::DeveloperBadges);
	const auto controller = builder.controller();
	const auto open = [=] {
		controller->show(Box(::Entiny::MenuOrder::OrderBox, ::Entiny::MenuOrder::Menu::Settings));
	};

	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_user_profile());
	AddEntinyOption(
		builder,
		u"entiny/chats-peer-id"_q,
		tr::lng_entiny_chats_peer_id(),
		::Info::Profile::kOptionShowPeerIdBelowAbout);
	AddEntinyToggle(
		builder,
		u"entiny/chats-datacenter"_q,
		tr::lng_entiny_show_datacenter(),
		Config::ShowDatacenter);
	AddEntinyToggle(
		builder,
		u"entiny/show-mutual-contacts"_q,
		tr::lng_entiny_show_mutual_contacts(),
		Config::ShowMutualContacts);
	AddEntinyToggle(
		builder,
		u"entiny/registration-date"_q,
		tr::lng_entiny_registration_date(),
		Config::ShowRegistrationDate);
	AddEntinyToggle(
		builder,
		u"entiny/linked-channel"_q,
		tr::lng_entiny_linked_channel(),
		Config::LinkedChannelInProfile);
	AddEntinyToggle(
		builder,
		u"entiny/open-by-id"_q,
		tr::lng_entiny_open_by_id(),
		Config::OpenById);
	AddEntinyToggle(
		builder,
		u"entiny/local-names"_q,
		tr::lng_entiny_local_names(),
		Config::LocalNames);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_menus());
	builder.addButton({
		.id = u"entiny/settings-rows-order"_q,
		.title = tr::lng_entiny_order_settings_rows(),
		.st = &st::settingsButtonNoIcon,
		.onClick = open,
		.keywords = { u"rows"_q, u"reorder"_q, u"hide"_q },
	});
	AddEntinyToggle(
		builder,
		u"entiny/profile-info-order"_q,
		tr::lng_entiny_profile_info_order_toggle(),
		Config::ProfileInfoOrder);
	builder.addButton({
		.id = u"entiny/profile-info-rows-order"_q,
		.title = tr::lng_entiny_profile_info_rows_order(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(
				::Entiny::MenuOrder::ProfileOrderBox,
				&controller->session()));
		},
		.keywords = { u"profile"_q, u"phone"_q, u"bio"_q, u"username"_q },
		.shown = Config::ProfileInfoOrder.value(),
	});
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_accounts());
	AddEntinyToggle(
		builder,
		u"entiny/multi-account"_q,
		tr::lng_entiny_multi_account(),
		Config::MultiAccount);
	AddEntinyToggle(
		builder,
		u"entiny/many-accounts-warning"_q,
		tr::lng_entiny_many_accounts_warning(),
		Config::ManyAccountsWarning);
	AddEntinyToggle(
		builder,
		u"entiny/force-wallet"_q,
		tr::lng_entiny_force_wallet(),
		Config::ForceWallet);
	builder.addSkip();
}

void BuildMedia(SectionBuilder &builder) {
	AddEntinyToggle(
		builder,
		u"entiny/send-photo-as-sticker-enabled"_q,
		tr::lng_entiny_send_photo_as_sticker_enabled(),
		Config::SendPhotoAsSticker);
	AddEntinyToggle(
		builder,
		u"entiny/disable-round-mirror"_q,
		tr::lng_entiny_disable_round_mirror(),
		Config::DisableRoundMirror);
	AddEntinyToggle(
		builder,
		u"entiny/rounded-stickers"_q,
		tr::lng_entiny_rounded_stickers(),
		Config::RoundedStickers);
	AddEntinyToggle(
		builder,
		u"entiny/small-gifs"_q,
		tr::lng_entiny_small_gifs(),
		Config::SmallGifs);
	AddEntinyToggle(
		builder,
		u"entiny/fast-file-upload"_q,
		tr::lng_entiny_fast_file_upload(),
		Config::FastFileUpload);
	AddEntinyToggle(
		builder,
		u"entiny/voice-enhance"_q,
		tr::lng_entiny_voice_enhance(),
		Config::VoiceEnhance);
	AddEntinyToggle(
		builder,
		u"entiny/music-sleep-timer"_q,
		tr::lng_entiny_music_sleep_timer(),
		Config::MusicSleepTimer);
	AddEntinyToggle(
		builder,
		u"entiny/short-media-position"_q,
		tr::lng_entiny_short_media_position(),
		Config::ShortMediaPosition);
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_autoplay());
	AddEntinyOption(
		builder,
		u"entiny/chats-stop-autoplay"_q,
		tr::lng_entiny_chats_stop_autoplay(),
		::Media::Player::kOptionDisableAutoplayNext);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_media_saving());
	AddEntinyToggle(
		builder,
		u"entiny/save-selected-media"_q,
		tr::lng_entiny_save_selected_media(),
		Config::SaveSelectedMedia);
	AddEntinyToggle(
		builder,
		u"entiny/saved-media-date"_q,
		tr::lng_entiny_saved_media_date(),
		Config::SavedMediaDate);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_stickers());
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/sticker-size"_q,
		.title = tr::lng_entiny_sticker_size(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				static const auto sizes = std::array{ 0, 80, 120, 160 };
				auto &option = base::options::lookup<int>("sticker-size");
				const auto index = std::ranges::find(sizes, option.value());
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_sticker_size(),
					.options = {
						tr::lng_entiny_message_text_default(tr::now),
						u"80"_q,
						u"120"_q,
						u"160"_q,
					},
					.initialSelection = (index == sizes.end())
						? -1
						: int(index - sizes.begin()),
					.callback = [](int value) {
						base::options::lookup<int>("sticker-size").set(sizes[value]);
					},
				});
			}));
		},
	});
	AddEntinyToggle(
		builder,
		u"entiny/sticker-pack-zip"_q,
		tr::lng_entiny_sticker_pack_zip(),
		Config::StickerPackZip);
	AddEntinyToggle(
		builder,
		u"entiny/save-stickers"_q,
		tr::lng_entiny_save_stickers(),
		Config::SaveStickers);
	AddEntinyOption(
		builder,
		u"entiny/unlimited-recent-stickers"_q,
		tr::lng_entiny_unlimited_recent_stickers(),
		ChatHelpers::kOptionUnlimitedRecentStickers);
	builder.addSkip();
}

void BuildPrivacy(SectionBuilder &builder) {
	AddEntinyToggle(
		builder,
		u"entiny/contact-presence-enabled"_q,
		tr::lng_entiny_contact_presence_enabled(),
		Config::ContactPresenceLog);
	AddEntinyToggle(
		builder,
		u"entiny/hide-ghost-header-indicator"_q,
		tr::lng_entiny_hide_ghost_header_indicator(),
		Config::HideGhostHeaderIndicator);
	AddEntinyToggle(
		builder,
		u"entiny/ghost-chat-indicators"_q,
		tr::lng_entiny_ghost_chat_indicators(),
		Config::GhostChatIndicators);
	AddEntinyToggle(
		builder,
		u"entiny/observe-read-times"_q,
		tr::lng_entiny_observe_read_times(),
		Config::ObserveReadTimes);
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_privacy_section());
	AddEntinyToggle(
		builder,
		u"entiny/no-cloud-drafts"_q,
		tr::lng_entiny_no_cloud_drafts(),
		Config::NoCloudDrafts);
	AddEntinyToggle(
		builder,
		u"entiny/streamer-mode"_q,
		tr::lng_entiny_streamer_mode(),
		Config::StreamerMode);
	builder.addDividerText(tr::lng_entiny_streamer_about());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_tracking_section());
	AddEntinyToggle(
		builder,
		u"entiny/strip-tracking"_q,
		tr::lng_entiny_strip_tracking(),
		Config::StripTracking);
	builder.addSkip();
}

void BuildAntiDeletion(SectionBuilder &builder) {
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/save-view-once"_q,
		tr::lng_entiny_save_view_once(),
		::Entiny::Config::SaveViewOnce);
	AddEntinyToggle(
		builder,
		u"entiny/peek-view-once"_q,
		tr::lng_entiny_peek_view_once(),
		::Entiny::Config::PeekViewOnce,
		::Entiny::Config::SaveViewOnce.value());
	AddEntinyToggle(
		builder,
		u"entiny/auto-save-one-time"_q,
		tr::lng_entiny_auto_save_one_time(),
		Config::AutoSaveOneTime,
		Config::SaveViewOnce.value());
	AddEntinyToggle(
		builder,
		u"entiny/resend-view-once"_q,
		tr::lng_entiny_resend_view_once_enabled(),
		Config::ResendViewOnce,
		Config::SaveViewOnce.value());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/keep-deleted"_q,
		tr::lng_entiny_keep_deleted(),
		Config::KeepDeletedMessages);
	AddEntinyToggle(
		builder,
		u"entiny/keep-archived-media"_q,
		tr::lng_entiny_keep_archived_media(),
		Config::KeepArchivedMedia,
		Config::KeepDeletedMessages.value());
	AddEntinyToggle(
		builder,
		u"entiny/keep-removed-chats"_q,
		tr::lng_entiny_keep_removed_chats(),
		Config::KeepRemovedChats);
	AddEntinyToggle(
		builder,
		u"entiny/keep-removed-chat-media"_q,
		tr::lng_entiny_keep_removed_chat_media(),
		Config::KeepRemovedChatMedia,
		Config::KeepRemovedChats.value());
	const auto controller = builder.controller();
	builder.addButton({
		.id = u"entiny/archive-media-limit"_q,
		.title = tr::lng_entiny_archive_media_limit(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				static constexpr auto sizes = std::array{ 0, 1, 2, 5 };
				const auto chosen = std::ranges::find(sizes, ::Entiny::ArchiveMedia::LimitGiB());
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_archive_media_limit(),
					.options = {
						tr::lng_entiny_archive_no_limit(tr::now),
						u"1"_q, u"2"_q, u"5"_q,
					},
					.initialSelection = int(chosen - sizes.begin()),
					.callback = [](int index) { ::Entiny::ArchiveMedia::SetLimitGiB(sizes[index]); },
				});
			}));
		},
	});
	builder.addButton({
		.id = u"entiny/archive-retention-days"_q,
		.title = tr::lng_entiny_archive_retention(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([](not_null<Ui::GenericBox*> box) {
				static constexpr auto days = std::array{ 0, 7, 30, 90 };
				const auto chosen = std::ranges::find(days, ::Entiny::Archive::RetentionDays());
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_archive_retention(),
					.options = {
						tr::lng_entiny_archive_no_limit(tr::now),
						u"7"_q, u"30"_q, u"90"_q,
					},
					.initialSelection = int(chosen - days.begin()),
					.callback = [](int index) { ::Entiny::Archive::SetRetentionDays(days[index]); },
				});
			}));
		},
	});
	builder.addButton({
		.id = u"entiny/archive-export-json"_q,
		.title = tr::lng_entiny_archive_export_json(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { ::Entiny::Archive::ExportJson(controller); },
	});
	builder.addButton({
		.id = u"entiny/archive-global-search"_q,
		.title = tr::lng_entiny_archive_global_search(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(::Entiny::Archive::GlobalSearchBox, controller));
		},
	});
	builder.addButton({
		.id = u"entiny/open-removed-chats"_q,
		.title = tr::lng_entiny_keep_removed_chats(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box(::Entiny::Archive::RemovedChatsBox, controller));
		},
		.shown = Config::KeepRemovedChats.value(),
	});
	AddEntinyToggle(
		builder,
		u"entiny/keep-edit-history"_q,
		tr::lng_entiny_keep_edit_history(),
		Config::KeepEditHistory);
	AddEntinyToggle(
		builder,
		u"entiny/show-edit-history-diff"_q,
		tr::lng_entiny_show_edit_history_diff(),
		Config::ShowEditHistoryDiff,
		Config::KeepEditHistory.value());
	AddEntinyToggle(
		builder,
		u"entiny/local-message-edit"_q,
		tr::lng_entiny_local_edit_toggle(),
		Config::LocalMessageEdit);
	builder.addSkip();
}

void BuildNetwork(SectionBuilder &builder) {
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_notifications_section());
	AddEntinyToggle(
		builder,
		u"entiny/instant-notifications"_q,
		tr::lng_entiny_instant_notifications(),
		Config::InstantNotifications);
	builder.addSkip();
}

void BuildProxy(SectionBuilder &builder) {
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_proxy_section());
	AddEntinyToggle(
		builder,
		u"entiny/proxy-aggressive-rotation"_q,
		tr::lng_entiny_proxy_aggressive_rotation(),
		Config::ProxyAggressiveRotation);
	AddEntinyToggle(
		builder,
		u"entiny/proxy-connect-choice"_q,
		tr::lng_entiny_proxy_connect_choice(),
		Config::ProxyConnectChoice);
	AddEntinyToggle(
		builder,
		u"entiny/proxy-cleanup"_q,
		tr::lng_entiny_proxy_cleanup(),
		Config::ProxyCleanup);
	builder.addSkip();
}

Type TranslatorId();

void BuildAi(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addSkip();
	builder.addButton({
		.id = u"entiny/ai-provider-profiles"_q,
		.title = tr::lng_entiny_ai_profiles(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { controller->show(Box(::Entiny::AiProfiles::Show, controller)); },
	});
	builder.addSectionButton({
		.title = tr::lng_entiny_translator(),
		.targetSection = TranslatorId(),
		.icon = { &st::entinyIconTranslator },
	});
	builder.addSkip();
}

void RequestExternalHttpConsent(
		not_null<Window::SessionController*> controller,
		Fn<void()> enabled) {
	controller->show(Ui::MakeConfirmBox({
		.text = tr::lng_entiny_external_http_warning(),
		.confirmed = [=](Fn<void()> close) {
			close();
			Config::SetExternalHttpAllowed(true);
			enabled();
		},
		.confirmText = tr::lng_allow_bot(),
	}));
}

void BuildTranslator(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/free-translation"_q,
		tr::lng_entiny_free_translation(),
		Config::FreeChatTranslation);
	builder.addButton({
		.id = u"entiny/external-http-consent"_q,
		.title = tr::lng_entiny_external_http(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([=](not_null<Ui::GenericBox*> box) {
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_external_http(),
					.options = {
						tr::lng_entiny_external_http_off(tr::now),
						tr::lng_allow_bot(tr::now),
					},
					.initialSelection = Config::ExternalHttpAllowed() ? 1 : 0,
					.callback = [=](int index) {
						if (index == 0) {
							Config::SetExternalHttpAllowed(false);
							Config::GoogleTranslation.set(false);
						} else if (!Config::ExternalHttpAllowed()) {
							RequestExternalHttpConsent(controller, [] {});
						}
					},
				});
			}));
		},
	});
	builder.addButton({
		.id = u"entiny/translation-provider"_q,
		.title = tr::lng_entiny_translation_provider(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			controller->show(Box([=](not_null<Ui::GenericBox*> box) {
				SingleChoiceBox(box, {
					.title = tr::lng_entiny_translation_provider(),
					.options = {
						tr::lng_entiny_translation_stock(tr::now),
						tr::lng_entiny_translation_google(tr::now),
					},
					.initialSelection = Config::GoogleTranslation.current() ? 1 : 0,
					.callback = [=](int index) {
						if (index == 0) {
							Config::GoogleTranslation.set(false);
						} else if (Config::ExternalHttpAllowed()) {
							Config::GoogleTranslation.set(true);
						} else {
							RequestExternalHttpConsent(controller, [] {
								Config::GoogleTranslation.set(true);
							});
						}
					},
				});
			}));
		},
	});
	AddEntinyToggle(
		builder,
		u"entiny/translate-on-send"_q,
		tr::lng_entiny_translate_on_send(),
		Config::TranslateOnSend);
	AddEntinyToggle(
		builder,
		u"entiny/input-translate"_q,
		tr::lng_entiny_input_translate(),
		Config::InputTranslate);
	builder.addButton({
		.id = u"entiny/outgoing-translation-language"_q,
		.title = tr::lng_entiny_outgoing_translation_language(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] {
			::Entiny::DraftTranslation::ChooseLanguage(controller);
		},
		.shown = rpl::combine(
			Config::TranslateOnSend.value(),
			Config::InputTranslate.value(),
			[](bool send, bool input) { return send || input; }),
	});
	builder.addSkip();
}

void BuildAppearance(SectionBuilder &builder) {
	AddEntinyToggle(
		builder,
		u"entiny/match-composer-text-size"_q,
		tr::lng_entiny_match_composer_text_size(),
		Config::MatchComposerTextSize);
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_chat_background());
	AddEntinyToggle(
		builder,
		u"entiny/disable-chat-themes"_q,
		tr::lng_entiny_disable_chat_themes(),
		Config::DisableChatThemes);
	builder.addSkip();
}

void DeviceInfoBox(not_null<Ui::GenericBox*> box) {
	box->setTitle(tr::lng_entiny_edit_device_info());
	const auto current = ::Entiny::StoredDeviceInfo();
	const auto add = [&](rpl::producer<QString> label, const QString &value, int max) {
		const auto field = box->addRow(object_ptr<Ui::InputField>(
			box, st::defaultInputField, std::move(label), value));
		field->setMaxLength(max);
		return field;
	};
	const auto model = add(tr::lng_entiny_device_info_model(), current.model, 64);
	const auto system = add(tr::lng_entiny_device_info_system(), current.system, 64);
	const auto version = add(tr::lng_entiny_device_info_version(), current.version, 32);
	box->addButton(tr::lng_settings_save(), [=] {
		::Entiny::StoreDeviceInfo({
			.model = model->getLastText().trimmed(),
			.system = system->getLastText().trimmed(),
			.version = version->getLastText().trimmed(),
		});
		box->closeBox();
	});
	box->addButton(tr::lng_cancel(), [=] { box->closeBox(); });
}

void BuildSystem(SectionBuilder &builder) {
	AddEntinyToggle(
		builder,
		u"entiny/menu-clear-cache-enabled"_q,
		tr::lng_entiny_menu_clear_cache_enabled(),
		Config::MenuClearCache);
	const auto window = builder.controller();
	AddEntinyToggle(
		builder,
		u"entiny/device-info-enabled"_q,
		tr::lng_entiny_device_info_enabled(),
		Config::DeviceInfoEnabled);
	builder.addButton({
		.id = u"entiny/edit-device-info"_q,
		.title = tr::lng_entiny_edit_device_info(),
		.st = &st::settingsButtonNoIcon,
		.onClick = [=] { window->show(Box(DeviceInfoBox)); },
		.shown = Config::DeviceInfoEnabled.value(),
	});
	AddEntinyToggle(
		builder,
		u"entiny/menu-restart-shortcut"_q,
		tr::lng_entiny_menu_restart_shortcut(),
		Config::MenuRestartShortcut);
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/crash-report"_q,
		tr::lng_entiny_crash_report(),
		Config::CrashReport);
	AddEntinyToggle(
		builder,
		u"entiny/crash-restart"_q,
		tr::lng_entiny_crash_restart(),
		Config::CrashRestart);
	builder.addSkip();
}

template <
	const tr::phrase<> *Title,
	auto Icon,
	void (*Build)(SectionBuilder &),
	Type (*Parent)() = EntinyId>
class Category final : public Section<Category<Title, Icon, Build, Parent>> {
public:
	Category(QWidget *parent, not_null<Window::SessionController*> controller)
	: Section<Category>(parent, controller) {
		const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
		this->build(content, Meta.build);
		Ui::ResizeFitChild(this, content);
	}

	[[nodiscard]] rpl::producer<QString> title() override {
		return (*Title)();
	}

	static const BuildHelper Meta;

};

template <
	const tr::phrase<> *Title,
	auto Icon,
	void (*Build)(SectionBuilder &),
	Type (*Parent)()>
const BuildHelper Category<Title, Icon, Build, Parent>::Meta({
	.id = Category::Id(),
	.parentId = Parent(),
	.title = Title,
	.icon = Icon(),
}, Build);

using HomeSettings = Category<
	&tr::lng_entiny_home,
	[] { return &st::entinyIconHome; },
	BuildHome>;
[[maybe_unused]] const auto &kHomeMeta = HomeSettings::Meta;

using DialogsSettings = Category<
	&tr::lng_entiny_chats_list,
	[] { return &st::entinyIconDialogs; },
	BuildDialogs,
	EntinyHomeId>;
template const BuildHelper DialogsSettings::Meta;

using ProfileSettings = Category<
	&tr::lng_entiny_profile_accounts,
	[] { return &st::entinyIconProfile; },
	BuildProfile>;
[[maybe_unused]] const auto &kProfileMeta = ProfileSettings::Meta;

using MediaSettings = Category<
	&tr::lng_entiny_media_calls,
	[] { return &st::entinyIconMedia; },
	BuildMedia>;
[[maybe_unused]] const auto &kMediaMeta = MediaSettings::Meta;

using PrivacySettings = Category<
	&tr::lng_entiny_privacy_freedom,
	[] { return &st::entinyIconPrivacy; },
	BuildPrivacy>;
[[maybe_unused]] const auto &kPrivacyMeta = PrivacySettings::Meta;

using NetworkSettings = Category<
	&tr::lng_entiny_network_notifications,
	[] { return &st::entinyIconNetwork; },
	BuildNetwork>;
[[maybe_unused]] const auto &kNetworkMeta = NetworkSettings::Meta;

using ProxySettings = Category<
	&tr::lng_entiny_proxy_page,
	[] { return &st::entinyIconProxy; },
	BuildProxy>;
template const BuildHelper ProxySettings::Meta;

using AiSettings = Category<
	&tr::lng_entiny_ai_translator,
	[] { return &st::entinyIconAiTranslator; },
	BuildAi>;
template const BuildHelper AiSettings::Meta;

using TranslatorSettings = Category<
	&tr::lng_entiny_translator,
	[] { return &st::entinyIconTranslator; },
	BuildTranslator,
	EntinyAiId>;
template const BuildHelper TranslatorSettings::Meta;

Type TranslatorId() {
	return TranslatorSettings::Id();
}

using AntiDeletionSettings = Category<
	&tr::lng_entiny_anti_deletion,
	[] { return &st::entinyIconAntiDeletion; },
	BuildAntiDeletion,
	EntinyProtectedContentId>;
template const BuildHelper AntiDeletionSettings::Meta;

using RegexSettings = Category<
	&tr::lng_entiny_regex_page,
	[] { return &st::entinyIconRegexFilter; },
	BuildRegex,
	EntinyHideClutterId>;
template const BuildHelper RegexSettings::Meta;

using AppearanceSettings = Category<
	&tr::lng_entiny_appearance,
	[] { return &st::entinyIconAppearance; },
	BuildAppearance>;
[[maybe_unused]] const auto &kAppearanceMeta = AppearanceSettings::Meta;

using SystemSettings = Category<
	&tr::lng_entiny_app_management,
	[] { return &st::entinyIconSystem; },
	BuildSystem>;
[[maybe_unused]] const auto &kSystemMeta = SystemSettings::Meta;

class ChatsSettings final : public Section<ChatsSettings> {
public:
	ChatsSettings(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

const auto kMeta = BuildHelper({
	.id = ChatsSettings::Id(),
	.parentId = EntinyId(),
	.title = &tr::lng_entiny_chats,
	.icon = &st::entinyIconChats,
}, [](SectionBuilder &builder) {
	BuildChats(builder);
});

ChatsSettings::ChatsSettings(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> ChatsSettings::title() {
	return tr::lng_entiny_chats();
}

void ChatsSettings::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

} // namespace

Type EntinyChatsId() {
	return ChatsSettings::Id();
}

Type EntinyHomeId() {
	return HomeSettings::Id();
}

Type EntinyDialogsId() {
	return DialogsSettings::Id();
}

Type EntinyProfileId() {
	return ProfileSettings::Id();
}

Type EntinyMediaId() {
	return MediaSettings::Id();
}

Type EntinyPrivacyId() {
	return PrivacySettings::Id();
}

Type EntinyNetworkId() {
	return NetworkSettings::Id();
}

Type EntinyProxyId() {
	return ProxySettings::Id();
}

Type EntinyTranslatorId() {
	return TranslatorId();
}

Type EntinyAiId() {
	return AiSettings::Id();
}

Type EntinyAntiDeletionId() {
	return AntiDeletionSettings::Id();
}

Type EntinyRegexId() {
	return RegexSettings::Id();
}

Type EntinyAppearanceId() {
	return AppearanceSettings::Id();
}

Type EntinySystemId() {
	return SystemSettings::Id();
}

} // namespace Settings
