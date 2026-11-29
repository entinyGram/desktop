#include "entiny/privacy/entiny_sign_up.h"

#include "entiny/config/entiny_config.h"
#include "lang/lang_keys.h"
#include "settings/settings_common.h"
#include "ui/widgets/buttons.h"
#include "ui/wrap/vertical_layout.h"
#include "styles/style_settings.h"

namespace Entiny {

void AddSignUpToggle(not_null<Ui::VerticalLayout*> container) {
	const auto button = ::Settings::AddButtonWithIcon(
		container,
		tr::lng_entiny_silent_signup(),
		st::settingsButtonNoIcon);
	button->toggleOn(
		rpl::single(Config::SilentSignUp.current())
	)->toggledChanges(
	) | rpl::on_next([](bool value) {
		Config::SilentSignUp.set(value);
	}, button->lifetime());
}

} // namespace Entiny
