#include "entiny/chats/entiny_mutual_contact.h"

#include "data/data_peer.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "lang/lang_keys.h"
#include "ui/toast/toast.h"

#include <QtWidgets/QWidget>

namespace Entiny::Chats {

TextWithEntities MarkMutualContact(
		not_null<PeerData*> peer,
		TextWithEntities status) {
	const auto user = peer->asUser();
	if (!Config::ShowMutualContacts.current()
		|| !user
		|| user->isSelf()
		|| !(user->flags() & UserDataFlag::MutualContact)) {
		return status;
	}
	status.append(QString::fromUtf8(" \xC2\xB7 "));
	status.append(tr::lng_entiny_mutual_contact(tr::now));
	return status;
}

void ShowMutualContactDescription(not_null<QWidget*> parent) {
	Ui::Toast::Show(parent, tr::lng_entiny_mutual_contact_description(tr::now));
}

} // namespace Entiny::Chats
