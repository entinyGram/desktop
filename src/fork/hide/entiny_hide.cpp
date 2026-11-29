#include "entiny/hide/entiny_hide.h"

#include "dialogs/suggestions/suggestion.h"
#include "entiny/config/entiny_config.h"
#include "entiny/menu/entiny_menu_order.h"

#include <rpl/rpl.h>

namespace Entiny {
namespace {

[[nodiscard]] bool HidesSettingsRows(const QStringList &keys) {
	for (const auto &key : keys) {
		if (MenuOrder::Shown(MenuOrder::Menu::Settings, key)) {
			return false;
		}
	}
	return true;
}

} // namespace

bool HidesSettingsPremium() {
	return HidesSettingsRows({
		u"premium"_q,
		u"stars"_q,
		u"ton"_q,
		u"business"_q,
		u"gift"_q,
	});
}

bool HidesSettingsHelp() {
	return HidesSettingsRows({ u"faq"_q, u"features"_q, u"ask"_q });
}

bool HidesSuggestion(Dialogs::TopBarSuggestions::Priority priority) {
	using Priority = Dialogs::TopBarSuggestions::Priority;
	switch (priority) {
	case Priority::PremiumOffer:
	case Priority::PremiumGrace:
		return Config::HidePremiumOffers.current();
	case Priority::BirthdaySetup:
	case Priority::BirthdayContacts:
		return Config::HideBirthdays.current();
	case Priority::GiftAuctions:
		return Config::HideGiftAuctions.current();
	case Priority::CustomPromo:
		return Config::HideServerPromo.current();
	default:
		break;
	}
	return false;
}

rpl::producer<> HiddenSuggestionsChanges() {
	return rpl::merge(
		Config::HidePremiumOffers.changes(),
		Config::HideBirthdays.changes(),
		Config::HideGiftAuctions.changes(),
		Config::HideServerPromo.changes());
}

} // namespace Entiny
