#include "entiny/settings/entiny_hide_clutter.h"

#include "entiny/settings/entiny_chats_settings.h"

#include "entiny/config/entiny_config.h"
#include "entiny/settings/entiny_settings.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "lang/lang_keys.h"
#include "settings/settings_builder.h"
#include "settings/settings_common_session.h"
#include "ui/controls/compose_ai_button_factory.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_settings.h"

namespace Settings {
namespace {

using namespace Builder;

void BuildChats(SectionBuilder &builder) {
	namespace Config = ::Entiny::Config;

	builder.addSkip();
	builder.addSectionButton({
		.title = tr::lng_entiny_regex_page(),
		.targetSection = EntinyRegexId(),
		.icon = { &st::entinyIconRegexFilter },
	});
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_hide_chats());
	AddEntinyToggle(
		builder,
		u"entiny/hide-send-as"_q,
		tr::lng_entiny_hide_send_as(),
		Config::HideSendAs);
	AddEntinyToggle(
		builder,
		u"entiny/chats-hide-greeting"_q,
		tr::lng_entiny_chats_hide_greeting(),
		Config::HideGreetingSticker);
	AddEntinyToggle(
		builder,
		u"entiny/local-hide-message"_q,
		tr::lng_entiny_local_hide_message(),
		Config::LocalHideMessage);
	AddEntinyToggle(
		builder,
		u"entiny/hide-similar-channels"_q,
		tr::lng_entiny_hide_similar(),
		Config::HideSimilarChannels);
	AddEntinyToggle(
		builder,
		u"entiny/hide-gift-button"_q,
		tr::lng_entiny_hide_gift_button(),
		Config::HideGiftButton);
	AddEntinyToggle(
		builder,
		u"entiny/hide-share-button"_q,
		tr::lng_entiny_hide_share_button(),
		Config::HideShareButton);
	AddEntinyToggle(
		builder,
		u"entiny/hide-channel-bottom-bar"_q,
		tr::lng_entiny_hide_channel_bottom_bar(),
		Config::HideChannelBottomBar);
	AddEntinyToggle(
		builder,
		u"entiny/hide-reactions"_q,
		tr::lng_entiny_hide_reactions(),
		::Entiny::Config::HideReactions);
	AddEntinyToggle(
		builder,
		u"entiny/hide-reaction-animation"_q,
		tr::lng_entiny_hide_reaction_animation(),
		Config::HideReactionAnimation);
	AddEntinyToggle(
		builder,
		u"entiny/hide-business-bot"_q,
		tr::lng_entiny_hide_business_bot(),
		::Entiny::Config::HideBusinessBotBanner);
	AddEntinyToggle(
		builder,
		u"entiny/hide-call-rating"_q,
		tr::lng_entiny_hide_call_rating(),
		::Entiny::Config::HideCallRating);
	AddEntinyToggle(
		builder,
		u"entiny/hide-call-action"_q,
		tr::lng_entiny_hide_call_action(),
		::Entiny::Config::HideCallAction);
	AddEntinyToggle(
		builder,
		u"entiny/hide-gift-messages"_q,
		tr::lng_entiny_hide_gift_messages(),
		::Entiny::Config::HideGiftMessages);
	AddEntinyToggle(
		builder,
		u"entiny/hide-story-entries"_q,
		tr::lng_entiny_hide_story_entries(),
		::Entiny::Config::HideStoryEntries);
	AddEntinyToggle(
		builder,
		u"entiny/hide-live-buttons"_q,
		tr::lng_entiny_hide_live_buttons(),
		::Entiny::Config::HideLiveButtons);
	AddEntinyToggle(
		builder,
		u"entiny/hide-similar-tab"_q,
		tr::lng_entiny_hide_similar_tab(),
		::Entiny::Config::HideSimilarTab);
	AddEntinyOption(
		builder,
		u"entiny/hide-ai-button"_q,
		tr::lng_entiny_hide_ai_button(),
		::Ui::kOptionHideAiButton);
	AddEntinyToggle(
		builder,
		u"entiny/hide-rich-editor-button"_q,
		tr::lng_entiny_hide_rich_editor_button(),
		Config::HideRichEditorButton);
	AddEntinyToggle(
		builder,
		u"entiny/hide-title-phone"_q,
		tr::lng_entiny_hide_title_phone(),
		Config::HideChatTitlePhone);
	AddEntinyToggle(
		builder,
		u"entiny/hide-trending-emoji"_q,
		tr::lng_entiny_hide_trending_emoji(),
		::Entiny::Config::HideTrendingEmoji);
	AddEntinyToggle(
		builder,
		u"entiny/hide-trending-stickers"_q,
		tr::lng_entiny_hide_trending_stickers(),
		::Entiny::Config::HideTrendingStickers);
	AddEntinyToggle(
		builder,
		u"entiny/hide-hashtags"_q,
		tr::lng_entiny_hide_hashtags(),
		Config::HideHashtagSuggestions);
	AddEntinyToggle(
		builder,
		u"entiny/hide-bot-menu"_q,
		tr::lng_entiny_hide_bot_menu(),
		Config::HideBotMenu);
	AddEntinyToggle(
		builder,
		u"entiny/hide-stories-tab"_q,
		tr::lng_entiny_hide_stories_tab(),
		Config::HideStoriesTab);
	builder.addSkip();
}

void BuildChatList(SectionBuilder &builder) {
	namespace Config = ::Entiny::Config;

	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_hide_chat_list());
	AddEntinyToggle(
		builder,
		u"entiny/hide-stories"_q,
		tr::lng_entiny_hide_stories(),
		Config::HideStories);
	AddEntinyToggle(
		builder,
		u"entiny/hide-premium-offers"_q,
		tr::lng_entiny_hide_offers(),
		Config::HidePremiumOffers);
	AddEntinyToggle(
		builder,
		u"entiny/hide-birthdays"_q,
		tr::lng_entiny_hide_birthdays(),
		Config::HideBirthdays);
	AddEntinyToggle(
		builder,
		u"entiny/hide-gift-auctions"_q,
		tr::lng_entiny_hide_auctions(),
		Config::HideGiftAuctions);
	AddEntinyToggle(
		builder,
		u"entiny/hide-server-promo"_q,
		tr::lng_entiny_hide_server_promo(),
		Config::HideServerPromo);
	AddEntinyToggle(
		builder,
		u"entiny/hide-reaction-badges"_q,
		tr::lng_entiny_hide_reaction_badges(),
		::Entiny::Config::HideReactionBadges);
	AddEntinyToggle(
		builder,
		u"entiny/hide-psa-promo"_q,
		tr::lng_entiny_hide_psa(),
		::Entiny::Config::HidePsaPromo);
	builder.addSkip();
}

void BuildPremium(SectionBuilder &builder) {
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_hide_premium());
	AddEntinyToggle(
		builder,
		u"entiny/hide-premium-badge"_q,
		tr::lng_entiny_hide_badge(),
		::Entiny::Config::HidePremiumBadge);
	AddEntinyToggle(
		builder,
		u"entiny/hide-gift-entries"_q,
		tr::lng_entiny_hide_gift_entries(),
		::Entiny::Config::HideGiftEntries);
	AddEntinyToggle(
		builder,
		u"entiny/hide-avatar-gifts"_q,
		tr::lng_entiny_hide_avatar_gifts(),
		::Entiny::Config::HideAvatarGifts);
	AddEntinyToggle(
		builder,
		u"entiny/hide-gifts-tab"_q,
		tr::lng_entiny_hide_gifts_tab(),
		::Entiny::Config::HideGiftsTab);
	AddEntinyToggle(
		builder,
		u"entiny/hide-stars-rating"_q,
		tr::lng_entiny_hide_stars_rating(),
		::Entiny::Config::HideStarsRating);
	AddEntinyToggle(
		builder,
		u"entiny/hide-profile-colors"_q,
		tr::lng_entiny_hide_profile_colors(),
		::Entiny::Config::HideProfileColors);
	AddEntinyToggle(
		builder,
		u"entiny/hide-profile-icons"_q,
		tr::lng_entiny_hide_profile_icons(),
		::Entiny::Config::HideProfileIcons);
	AddEntinyToggle(
		builder,
		u"entiny/hide-caption-limit-upsell"_q,
		tr::lng_entiny_hide_caption_limit_upsell(),
		::Entiny::Config::HideCaptionLimitUpsell);
	AddEntinyToggle(
		builder,
		u"entiny/hide-emoji-premium-upsell"_q,
		tr::lng_entiny_hide_emoji_premium_upsell(),
		::Entiny::Config::HideEmojiPremiumUpsell);
	AddEntinyToggle(
		builder,
		u"entiny/hide-premium-stickers"_q,
		tr::lng_entiny_hide_premium_stickers(),
		::Entiny::Config::HidePremiumStickers);
	AddEntinyToggle(
		builder,
		u"entiny/hide-verification-badge"_q,
		tr::lng_entiny_hide_verification_badge(),
		::Entiny::Config::HideVerificationBadge);
	AddEntinyToggle(
		builder,
		u"entiny/hide-paid-reaction"_q,
		tr::lng_entiny_hide_paid_reaction(),
		::Entiny::Config::HidePaidReactionButton);
	builder.addSkip();
	builder.addDividerText(tr::lng_entiny_hide_about());
}

class HideClutter final : public Section<HideClutter> {
public:
	HideClutter(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

const auto kMeta = BuildHelper({
	.id = HideClutter::Id(),
	.parentId = EntinyId(),
	.title = &tr::lng_entiny_hide_clutter,
	.icon = &st::entinyIconHideClutter,
}, [](SectionBuilder &builder) {
	BuildChats(builder);
	BuildChatList(builder);
	BuildPremium(builder);
});

HideClutter::HideClutter(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> HideClutter::title() {
	return tr::lng_entiny_hide_clutter();
}

void HideClutter::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

} // namespace

Type EntinyHideClutterId() {
	return HideClutter::Id();
}

} // namespace Settings
