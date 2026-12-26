#include "entiny/profile/entiny_profile_restrictions.h"

#include "data/data_changes.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "lang/lang_keys.h"
#include "main/main_session.h"

#include <QtCore/QStringList>

namespace Entiny::ProfileRestrictions {

QString Text(not_null<UserData*> user) {
	if (!Config::ProfileRestrictions.current()
		|| user->isSelf()
		|| user->isBot()
		|| user->isInaccessible()
		|| user->isVerifyCodes()
		|| user->isRepliesChat()
		|| !user->wasFullUpdated()) {
		return {};
	}
	auto parts = QStringList();
	if (user->flags() & UserDataFlag::VoiceMessagesForbidden) {
		parts.push_back(tr::lng_entiny_restriction_no_voice(tr::now));
	}
	if (user->callsStatus() == UserData::CallsStatus::Disabled) {
		parts.push_back(tr::lng_entiny_restriction_no_calls(tr::now));
	}
	if (user->requiresPremiumToWrite()) {
		parts.push_back(tr::lng_entiny_restriction_premium(tr::now));
	}
	if (const auto stars = user->starsPerMessage(); stars > 0) {
		parts.push_back(tr::lng_entiny_restriction_paid(
			tr::now,
			lt_count,
			stars));
	}
	if (user->readDatesPrivate()) {
		parts.push_back(tr::lng_entiny_restriction_read_time(tr::now));
	}
	return parts.join(u"  ·  "_q);
}

rpl::producer<TextWithEntities> Value(not_null<UserData*> user) {
	return rpl::combine(
		Config::ProfileRestrictions.value(),
		user->session().changes().peerFlagsValue(
			user,
			Data::PeerUpdate::Flag::FullInfo)
	) | rpl::map([=](bool, auto) {
		return TextWithEntities{ Text(user) };
	});
}

} // namespace Entiny::ProfileRestrictions
