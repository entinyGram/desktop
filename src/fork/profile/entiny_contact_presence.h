#pragma once

#include "window/window_peer_menu.h"

class UserData;

namespace Main {
class Session;
} // namespace Main

namespace Entiny::ContactPresence {

void WatchSetting(not_null<Main::Session*> session);
void RecordStatus(not_null<UserData*> user, bool online);
void AddAction(
	not_null<Window::SessionController*> controller,
	PeerData *peer,
	const Window::PeerMenuCallback &add);

} // namespace Entiny::ContactPresence
