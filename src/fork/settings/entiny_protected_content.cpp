#include "entiny/settings/entiny_protected_content.h"

#include "entiny/config/entiny_config.h"
#include "entiny/settings/entiny_settings.h"
#include "entiny/settings/entiny_chats_settings.h"
#include "entiny/settings/entiny_ghost_mode.h"
#include "entiny/settings/entiny_toggle_row.h"
#include "lang/lang_keys.h"
#include "settings/settings_builder.h"
#include "settings/settings_common_session.h"
#include "ui/wrap/vertical_layout.h"
#include "window/window_session_controller.h"
#include "styles/style_entiny_settings.h"
#include "styles/style_menu_icons.h"
#include "styles/style_settings.h"

namespace Settings {
namespace {

using namespace Builder;

void BuildProtected(SectionBuilder &builder) {
	namespace Config = ::Entiny::Config;

	builder.addSkip();
	builder.addSectionButton({
		.title = tr::lng_entiny_ghost(),
		.targetSection = EntinyGhostModeId(),
		.icon = { &st::entinyIconGhost },
	});
	builder.addSectionButton({
		.title = tr::lng_entiny_anti_deletion(),
		.targetSection = EntinyAntiDeletionId(),
		.icon = { &st::entinyIconAntiDeletion },
	});
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_content_protection());
	AddEntinyToggle(
		builder,
		u"entiny/show-sensitive"_q,
		tr::lng_entiny_show_sensitive(),
		Config::ShowSensitiveMedia);
	AddEntinyToggle(
		builder,
		u"entiny/protected-copy"_q,
		tr::lng_entiny_protected_copy(),
		Config::AllowProtectedCopy);
	AddEntinyToggle(
		builder,
		u"entiny/protected-forward"_q,
		tr::lng_entiny_protected_forward(),
		Config::AllowProtectedForward);
	AddEntinyToggle(
		builder,
		u"entiny/bypass-gif-restrictions"_q,
		tr::lng_entiny_bypass_gif_restrictions(),
		Config::BypassGifRestrictions);
	AddEntinyToggle(
		builder,
		u"entiny/protected-screenshots"_q,
		tr::lng_entiny_protected_screenshots(),
		Config::AllowScreenshots);
	AddEntinyToggle(
		builder,
		u"entiny/save-any-story"_q,
		tr::lng_entiny_save_any_story(),
		::Entiny::Config::SaveAnyStory);
	AddEntinyToggle(
		builder,
		u"entiny/quote-protected"_q,
		tr::lng_entiny_quote_protected(),
		::Entiny::Config::QuoteProtected);
	builder.addSkip();
	builder.addDividerText(tr::lng_entiny_protected_about());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_saved_data());
	AddEntinyToggle(
		builder,
		u"entiny/save-user-info"_q,
		tr::lng_entiny_save_user_info(),
		Config::SaveUserInfo);
	builder.addDividerText(tr::lng_entiny_save_user_info_info());
	AddEntinyToggle(
		builder,
		u"entiny/remember-last-seen"_q,
		tr::lng_entiny_remember_last_seen(),
		Config::RememberLastSeen);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_premium_access());
	AddEntinyToggle(
		builder,
		u"entiny/local-premium"_q,
		tr::lng_entiny_local_premium(),
		Config::LocalPremium);
	AddEntinyToggle(
		builder,
		u"entiny/local-custom-emoji"_q,
		tr::lng_entiny_local_custom_emoji(),
		Config::LocalCustomEmoji);
	builder.addDividerText(tr::lng_entiny_local_custom_emoji_info());
	AddEntinyToggle(
		builder,
		u"entiny/local-reactions"_q,
		tr::lng_entiny_local_reactions(),
		Config::LocalReactions);
	builder.addDividerText(tr::lng_entiny_local_reactions_info());
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_unlimited_limits());
	AddEntinyToggle(
		builder,
		u"entiny/unlimited-favorite-stickers"_q,
		tr::lng_entiny_unlimited_favorite_stickers(),
		Config::UnlimitedFavoriteStickers);
	builder.addSkip();
	builder.addDivider();
	builder.addSkip();
	builder.addSubsectionTitle(tr::lng_entiny_ads_section());
	AddEntinyToggle(
		builder,
		u"entiny/hide-ads"_q,
		tr::lng_entiny_hide_ads(),
		Config::HideAds);
	AddEntinyToggle(
		builder,
		u"entiny/hide-proxy-sponsor"_q,
		tr::lng_entiny_hide_proxy_sponsor(),
		Config::HideProxySponsor);
	builder.addSkip();
}

class ProtectedContent final : public Section<ProtectedContent> {
public:
	ProtectedContent(
		QWidget *parent,
		not_null<Window::SessionController*> controller);

	[[nodiscard]] rpl::producer<QString> title() override;

private:
	void setupContent();

};

const auto kMeta = BuildHelper({
	.id = ProtectedContent::Id(),
	.parentId = EntinyId(),
	.title = &tr::lng_entiny_protected,
	.icon = &st::entinyIconGhost,
}, [](SectionBuilder &builder) {
	BuildProtected(builder);
});

ProtectedContent::ProtectedContent(
	QWidget *parent,
	not_null<Window::SessionController*> controller)
: Section(parent, controller) {
	setupContent();
}

rpl::producer<QString> ProtectedContent::title() {
	return tr::lng_entiny_protected();
}

void ProtectedContent::setupContent() {
	const auto content = Ui::CreateChild<Ui::VerticalLayout>(this);
	build(content, kMeta.build);
	Ui::ResizeFitChild(this, content);
}

} // namespace

Type EntinyProtectedContentId() {
	return ProtectedContent::Id();
}

} // namespace Settings
