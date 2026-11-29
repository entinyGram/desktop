#include "entiny/settings/entiny_chats_settings.h"

#include "dialogs/dialogs_entry.h"
#include "entiny/chats/entiny_mention_separator.h"
#include "entiny/chats/entiny_side_button.h"
#include "entiny/chats/entiny_text_cleaner.h"
#include "entiny/config/entiny_config.h"
#include "entiny/deleted/entiny_archive.h"
#include "entiny/menu/entiny_menu_order.h"
#include "entiny/settings/entiny_settings.h"
#include "entiny/settings/entiny_protected_content.h"
#include "entiny/settings/entiny_hide_clutter.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "entiny/translate/entiny_draft_translation.h"
#include "info/profile/info_profile_actions.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"
#include "media/player/media_player_instance.h"
#include "settings/settings_builder.h"
#include "settings/settings_common_session.h"
#include "ui/layers/generic_box.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

namespace Settings {
namespace {

using namespace Builder;

namespace Config = ::Entiny::Config;

void BuildChats(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_formatting());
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
		u"entiny/chats-no-previews"_q,
		tr::lng_entiny_chats_no_previews(),
		Config::NoLinkPreviews);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_forwarding());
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
		u"entiny/saved-media-date"_q,
		tr::lng_entiny_saved_media_date(),
		Config::SavedMediaDate);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_stickers());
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
	builder.addSkip();
}

void BuildPrivacy(SectionBuilder &builder) {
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
	const auto controller = builder.controller();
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
	builder.addSkip();
	builder.addSectionButton({
		.title = tr::lng_entiny_translator(),
		.targetSection = TranslatorId(),
		.icon = { &st::entinyIconTranslator },
	});
	builder.addSkip();
}

void BuildTranslator(SectionBuilder &builder) {
	const auto controller = builder.controller();
	builder.addSkip();
	AddEntinyToggle(
		builder,
		u"entiny/free-translation"_q,
		tr::lng_entiny_free_translation(),
		Config::FreeChatTranslation);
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
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_chat_background());
	AddEntinyToggle(
		builder,
		u"entiny/disable-chat-themes"_q,
		tr::lng_entiny_disable_chat_themes(),
		Config::DisableChatThemes);
	builder.addSkip();
}

void BuildSystem(SectionBuilder &builder) {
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
