#pragma once

#include "window/window_peer_menu.h"

class PeerData;

namespace Entiny::LocalNames {

[[nodiscard]] const QString *Name(const PeerData &peer);
[[nodiscard]] const QString *ShortName(const PeerData &peer);
[[nodiscard]] const QString *About(const PeerData &peer);
[[nodiscard]] QString Badge(const PeerData &peer);
void AddAction(
	not_null<Window::SessionController*> controller,
	PeerData *peer,
	const Window::PeerMenuCallback &add);

}
