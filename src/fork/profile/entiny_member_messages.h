#pragma once

#include "data/data_peer.h"
#include "data/data_session.h"
#include "data/data_user.h"
#include "entiny/config/entiny_config.h"
#include "history/history.h"
#include "window/window_session_controller.h"

namespace Entiny::MemberMessages {

[[nodiscard]] inline bool Available(not_null<PeerData*> peer) {
	return Config::MemberMessages.current()
		&& (peer->isChat() || peer->isMegagroup())
		&& !peer->isForum();
}

inline void Open(
		not_null<Window::SessionNavigation*> navigation,
		not_null<PeerData*> group,
		not_null<UserData*> user) {
	navigation->searchInChat(group->owner().history(group), user);
}

} // namespace Entiny::MemberMessages
